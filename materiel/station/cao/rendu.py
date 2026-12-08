"""Rendu ombré des pièces sans carte graphique : projection parallèle, tampon de profondeur, traits aux arêtes.

Sert aux plans cotés (la projection est exacte : une cote en millimètres tombe au bon endroit sur l'image) et aux vues 3D.
"""
import numpy as np
from numba import njit


def maillage(elements, tol=0.4, ang=0.35):
    """Triangles de tous les éléments : sommets (n, 3, 3), couleur (n, 3), numéro d'élément (n)."""
    tris, cols, ids = [], [], []
    for i, e in enumerate(elements):
        sommets, faces = e.solide.val().tessellate(tol, ang)
        if not faces:
            continue
        v = np.array([(p.x, p.y, p.z) for p in sommets])
        f = np.array(faces)
        tris.append(v[f])
        cols.append(np.tile(np.array(e.couleur, dtype=np.float64), (len(f), 1)))
        ids.append(np.full(len(f), i + 1))
    return np.vstack(tris), np.vstack(cols), np.concatenate(ids)


def repere(vue):
    """Vers la caméra, vers la droite de l'image, vers le haut de l'image. vue = nom ou (azimut, hauteur) en degrés."""
    if vue == "face":            # on regarde la station de devant : sa gauche (+Y) est à droite de l'image
        c = np.array([1.0, 0.0, 0.0])
    elif vue == "profil":        # vue du côté droit : l'avant (+X) est à droite de l'image
        c = np.array([0.0, -1.0, 0.0])
    elif vue == "dessus":        # vue de dessus : avant à droite, gauche de la station en haut
        return np.array([0.0, 0.0, 1.0]), np.array([1.0, 0.0, 0.0]), np.array([0.0, 1.0, 0.0])
    else:
        az, el = np.radians(vue[0]), np.radians(vue[1])
        c = np.array([np.cos(el) * np.cos(az), np.cos(el) * np.sin(az), np.sin(el)])
    d = np.cross([0.0, 0.0, 1.0], c)
    d /= np.linalg.norm(d)
    return c, d, np.cross(c, d)


@njit(cache=True)
def _trame(x, y, z, ombre, ids, normales, larg, haut):
    prof = np.full((haut, larg), 1e18)
    idb = np.zeros((haut, larg), np.int32)
    lum = np.zeros((haut, larg))
    nb = np.zeros((haut, larg, 3))
    for t in range(x.shape[0]):
        x0, x1, x2 = x[t, 0], x[t, 1], x[t, 2]
        y0, y1, y2 = y[t, 0], y[t, 1], y[t, 2]
        aire = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)
        if abs(aire) < 1e-12:
            continue
        ix0, ix1 = max(int(np.floor(min(x0, x1, x2))), 0), min(int(np.ceil(max(x0, x1, x2))), larg - 1)
        iy0, iy1 = max(int(np.floor(min(y0, y1, y2))), 0), min(int(np.ceil(max(y0, y1, y2))), haut - 1)
        for py in range(iy0, iy1 + 1):
            cy = py + 0.5
            for px in range(ix0, ix1 + 1):
                cx = px + 0.5
                w0 = ((x1 - cx) * (y2 - cy) - (x2 - cx) * (y1 - cy)) / aire
                w1 = ((x2 - cx) * (y0 - cy) - (x0 - cx) * (y2 - cy)) / aire
                w2 = 1.0 - w0 - w1
                if w0 >= -1e-9 and w1 >= -1e-9 and w2 >= -1e-9:
                    p = w0 * z[t, 0] + w1 * z[t, 1] + w2 * z[t, 2]
                    if p < prof[py, px]:
                        prof[py, px] = p
                        idb[py, px] = ids[t]
                        lum[py, px] = ombre[t]
                        nb[py, px, 0], nb[py, px, 1], nb[py, px, 2] = normales[t, 0], normales[t, 1], normales[t, 2]
    return prof, idb, lum, nb


def rend(mail, vue, cadre=None, px_par_mm=1.0, marge=20.0, sur=2, traits=True, fond=(255, 255, 255)):
    """Image (hauteur, largeur, 3) et cadre (u0, u1, v0, v1) en millimètres dans le plan de l'image."""
    tris, cols, ids = mail
    c, d, h = repere(vue)
    u, v, w = tris @ d, tris @ h, -(tris @ c)
    if cadre is None:
        cadre = (u.min() - marge, u.max() + marge, v.min() - marge, v.max() + marge)
    u0, u1, v0, v1 = cadre
    s = px_par_mm * sur
    larg, haut = int(round((u1 - u0) * s)), int(round((v1 - v0) * s))
    n = np.cross(tris[:, 1] - tris[:, 0], tris[:, 2] - tris[:, 0])
    n /= np.maximum(np.linalg.norm(n, axis=1), 1e-12)[:, None]
    n[(n @ c) < 0] *= -1                                  # normale tournée vers la caméra
    l1 = 0.55 * c + 0.70 * h - 0.45 * d
    l2 = 0.60 * c + 0.15 * h + 0.80 * d
    l1, l2 = l1 / np.linalg.norm(l1), l2 / np.linalg.norm(l2)
    ombre = np.clip(0.30 + 0.58 * np.clip(n @ l1, 0, 1) + 0.24 * np.clip(n @ l2, 0, 1), 0, 1.08)
    prof, idb, lum, nb = _trame((u - u0) * s, (v1 - v) * s, w, ombre, ids.astype(np.int32), n, larg, haut)
    img = np.empty((haut, larg, 3))
    img[:] = fond
    plein = idb > 0
    table = np.zeros((int(ids.max()) + 1, 3))
    table[ids] = cols
    img[plein] = np.clip(table[idb[plein]] * lum[plein][:, None], 0, 255)
    if traits:
        bord = np.zeros((haut, larg), bool)
        for axe in (0, 1):
            a, b = [slice(None)] * 2, [slice(None)] * 2
            a[axe], b[axe] = slice(0, -1), slice(1, None)
            a, b = tuple(a), tuple(b)
            saut = (idb[a] != idb[b]) | (np.abs(prof[a] - prof[b]) > 6.0 / max(px_par_mm, 0.2) + 1.5) & (plein[a] | plein[b])
            saut |= ((nb[a] * nb[b]).sum(axis=-1) < 0.86) & plein[a] & plein[b]
            bord[a] |= saut
        img[bord] = img[bord] * 0.28
    if sur > 1:
        img = img.reshape(haut // sur, sur, larg // sur, sur, 3).mean(axis=(1, 3)) if haut % sur == 0 and larg % sur == 0 else \
            img[: haut - haut % sur, : larg - larg % sur].reshape(haut // sur, sur, larg // sur, sur, 3).mean(axis=(1, 3))
    return img.astype(np.uint8), cadre
