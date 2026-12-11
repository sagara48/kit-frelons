#!/usr/bin/env python3
"""Controle des photos de montage que le monteur envoie avant de continuer (« sample pictures »).

La photo est redressee dans le repere de la carte a partir des trous de fixation (ou de quatre reperes donnes a la
main), puis les ouvertures du vernis (pastilles), la serigraphie et les points du fichier de placement sont traces
par-dessus : chaque composant se compare a sa place, et le repere de broche 1 des puces se lit dans le sens de la carte.

Un composant haut parait decale sur la photo (parallaxe). Avec la focale de l'appareil (EXIF), la position de
l'appareil au-dessus de la carte se retrouve, et un point vu a une hauteur connue se ramene a sa vraie place : c'est
ce qui permet de mesurer l'ecart entre un connecteur de bord et le bord de la carte.

    python3 photo_montage.py toit_voie photo.jpg sortie/              # image redressee, superposition, une image par zone
    python3 photo_montage.py toit_voie photo.jpg sortie/ --dessous    # photo de la face de dessous
    python3 photo_montage.py toit_voie photo.jpg sortie/ --reperes "3.5,3.5:256,666 30.5,3.5:219,2315 3.5,49.5:3060,702 30.5,49.5:3064,2339"
    python3 photo_montage.py toit_voie photo.jpg sortie/ --zone U3:14.5,41.5,19.5,46.5 --gamma 0.45   # boitier noir eclairci
    python3 photo_montage.py toit_voie photo.jpg sortie/ --point 20,54.17,3.56    # vraie place d'un point vu a 3,56 mm de haut
    python3 photo_montage.py toit_voie photo.jpg sortie/ --barrettes J4,J5        # la parallaxe calculee se retrouve-t-elle sur les broches ?
    python3 photo_montage.py --verifier                               # essai sur deux photos de synthese (dessus, dessous)

Les coordonnees sont celles du fichier de placement : mm, origine au coin bas gauche de la carte vue de dessus, y vers
le haut. Une photo de dessous est redressee dans ce meme repere (elle est donc rendue comme vue par transparence).
"""
import sys, os, re, csv, glob, math, itertools
import numpy as np
H = os.path.dirname(os.path.abspath(__file__)); M = os.path.join(H, "..")
sys.path.insert(0, H)
import gbr

# carte : (base des Gerber, fichier de placement)
CARTES = {
    "toit_voie": ("toit_voie/gerber/toit_voie", "toit_voie/toit_voie_centroid.csv"),
    "nacelle": ("nacelle/gerber/nacelle_drone", "nacelle/nacelle_drone_centroid.csv"),
    "dos_ecran": ("dos_ecran/gerber_v11/dos_ecran_v11", "dos_ecran/dos_ecran_centroid.csv"),
    "toit_chef": ("toit_chef/gerber_v11/toit_chef_v11", "toit_chef/toit_chef_centroid.csv"),
    "portatif": ("portatif/gerber_v213/recepteur_v213", "portatif/recepteur_v21_centroid.csv"),
}
DIAG_24x36 = math.hypot(36.0, 24.0)     # la focale « equivalente 24 x 36 » de l'EXIF se rapporte a cette diagonale (43,27 mm)
VERT = (50, 135, 70)                    # vernis vert : teinte entre 70 et 190 degres (0-255 chez PIL), saturation > 70


class Dessin:
    """ce que les Gerber et le fichier de placement disent de la carte"""

    def __init__(self, nom):
        base, cpl = CARTES[nom]
        self.nom = nom; self.base = base = os.path.join(M, base)
        un = lambda motif: (sorted(glob.glob(base + motif)) or [None])[0]
        pts = self._contour(un("-Edge_Cuts*"))
        (self.x0, self.y0), (self.x1, self.y1) = pts.min(axis=0), pts.max(axis=0)
        self.trous = gbr.percages(un("-NPTH*")) if un("-NPTH*") else []                # (x, y, diametre)
        self.perces = gbr.percages(un("-PTH*")) if un("-PTH*") else []                 # trous metallises
        self.pastilles = {bas: (gbr.regions(un(m)) if un(m) else []) for bas, m in ((False, "-F_Mask*"), (True, "-B_Mask*"))}
        self.seri = {bas: (gbr.couche(un(m)) if un(m) else []) for bas, m in ((False, "-F_Silk*"), (True, "-B_Silk*"))}
        self.cpl = {}
        for r in csv.DictReader(open(os.path.join(M, cpl))):
            self.cpl[r["Designator"]] = (float(r["Mid X"].replace("mm", "")), float(r["Mid Y"].replace("mm", "")),
                                         r["Layer"].lower().startswith("b"), float(r["Rotation"]))

    @staticmethod
    def _contour(path):
        """points du contour (les coordonnees d'un Gerber sont modales : X ou Y peut manquer)"""
        txt = open(path).read()
        dec = int(re.search(r'%FSLAX\d(\d)Y\d\d\*%', txt).group(1))
        x = y = 0; pts = []
        for m in re.finditer(r'(?:X(-?\d+))?(?:Y(-?\d+))?D0?[12]\*', txt):
            if m.group(1) is None and m.group(2) is None: continue
            if m.group(1) is not None: x = int(m.group(1))
            if m.group(2) is not None: y = int(m.group(2))
            pts.append((x, y))
        return np.array(pts, float) / 10 ** dec

    @property
    def zone(self): return (self.x0, self.y0, self.x1, self.y1)


# ---------------------------------------------------------------- geometrie
def homographie(src, dst):
    """homographie src -> dst par quatre points ou plus (moindres carres)"""
    A, b = [], []
    for (x, y), (u, v) in zip(src, dst):
        A += [[x, y, 1, 0, 0, 0, -u * x, -u * y], [0, 0, 0, x, y, 1, -v * x, -v * y]]; b += [u, v]
    h = np.linalg.lstsq(np.array(A, float), np.array(b, float), rcond=None)[0]
    return np.append(h, 1.0).reshape(3, 3)


def projeter(Hm, pts):
    p = np.column_stack([np.asarray(pts, float), np.ones(len(pts))]) @ Hm.T
    return p[:, :2] / p[:, 2:3]


def jacobien(Hm, x, y, d=0.5):
    """derivee de la photo (px) par rapport a la carte (mm) au point (x, y)"""
    a, b, c = projeter(Hm, [(x, y), (x + d, y), (x, y + d)])
    return np.column_stack([(b - a) / d, (c - a) / d])


def echelle(Hm, dessin):
    """pixels de la photo par mm, au centre de la carte"""
    return math.sqrt(abs(np.linalg.det(jacobien(Hm, (dessin.x0 + dessin.x1) / 2, (dessin.y0 + dessin.y1) / 2))))


def redresser(img, Hm, zone, e, fond=(0, 0, 0)):
    """image de la zone (x0, y0, x1, y1) de la carte, a e pixels par mm, y vers le haut. Hm : mm -> indices de pixel"""
    from PIL import Image
    x0, y0, x1, y1 = zone
    taille = (max(1, int(round((x1 - x0) * e))), max(1, int(round((y1 - y0) * e))))
    S = np.array([[1 / e, 0, x0], [0, -1 / e, y1], [0, 0, 1.0]])            # sortie (coordonnee continue) -> mm
    D = np.array([[1, 0, 0.5], [0, 1, 0.5], [0, 0, 1.0]])                   # indice de pixel -> coordonnee continue
    T = D @ Hm @ S; T = T / T[2, 2]
    return img.transform(taille, Image.Transform.PERSPECTIVE, tuple(T.flatten()[:8]), resample=Image.Resampling.BICUBIC, fillcolor=fond)


def appareil(Hm, taille, f35):
    """position (x, y, hauteur) de l'appareil dans le repere de la carte ; hauteur negative : photo prise par dessous.
    f35 : focale equivalente 24 x 36 (EXIF) ; le centre optique est suppose au milieu de l'image (photo non recadree)"""
    w, h = taille
    f = f35 / DIAG_24x36 * math.hypot(w, h)
    K = np.array([[f, 0, (w - 1) / 2], [0, f, (h - 1) / 2], [0, 0, 1.0]])
    A = np.linalg.inv(K) @ Hm
    A = A * 2 / (np.linalg.norm(A[:, 0]) + np.linalg.norm(A[:, 1]))
    if A[2, 2] < 0: A = -A                                                  # la carte est devant l'appareil
    r1, r2, t = A[:, 0], A[:, 1], A[:, 2]
    U, _, Vt = np.linalg.svd(np.column_stack([r1, r2, np.cross(r1, r2)]))
    return -(U @ Vt).T @ t


def vraie_place(vu, C, h):
    """un point situe a la hauteur h (mm, comptee du plan photographie vers l'appareil) est vu en `vu` sur l'image
    redressee : sa vraie place se trouve sur la droite qui le joint au pied de l'appareil, plus pres de ce pied"""
    k = (abs(C[2]) - h) / abs(C[2])
    return C[0] + (vu[0] - C[0]) * k, C[1] + (vu[1] - C[1]) * k


# ---------------------------------------------------------------- lecture de la photo
def non_vert(im):
    hsv = np.asarray(im.convert("HSV")).astype(int)
    return ~((hsv[..., 0] > VERT[0]) & (hsv[..., 0] < VERT[1]) & (hsv[..., 1] > VERT[2]))


def trous_photo(img, dessin, diametres):
    """centres (indices de pixel) des disques non verts de la taille des trous de fixation, a l'interieur de la carte"""
    from scipy import ndimage
    r = 2 if max(img.size) > 2400 else 1
    vert = ~non_vert(img.reduce(r) if r > 1 else img)
    vert = ndimage.binary_closing(vert, np.ones((5, 5), bool))             # la serigraphie fine ne compte pas
    lab, n = ndimage.label(vert)
    if not n: return []
    carte = lab == 1 + int(np.argmax(ndimage.sum(vert, lab, range(1, n + 1))))
    plein = ndimage.binary_fill_holes(carte)
    px_mm = math.sqrt(plein.sum() / ((dessin.x1 - dessin.x0) * (dessin.y1 - dessin.y0)))
    lab, n = ndimage.label(plein & ~carte)
    out = []
    for i, sl in enumerate(ndimage.find_objects(lab), 1):
        h, w = sl[0].stop - sl[0].start, sl[1].stop - sl[1].start
        d = max(w, h); tache = lab[sl] == i
        if abs(w - h) > 0.12 * d or tache.sum() < 0.9 * math.pi * d * d / 4: continue           # pas un disque
        if not any(0.85 * dm * px_mm <= d <= 1.45 * dm * px_mm for dm in diametres): continue      # pas la bonne taille
        cy, cx = ndimage.center_of_mass(tache)
        out.append(((sl[1].start + cx) * r + (r - 1) / 2, (sl[0].start + cy) * r + (r - 1) / 2))
    return out


def masque(polys, zone, e):
    from PIL import Image, ImageDraw
    x0, y0, x1, y1 = zone
    im = Image.new("1", (max(1, int(round((x1 - x0) * e))), max(1, int(round((y1 - y0) * e)))), 0); d = ImageDraw.Draw(im)
    P = lambda a: [((x - x0) * e, (y1 - y) * e) for x, y in a.coords]
    for p in polys:
        d.polygon(P(p.exterior), fill=1)
        for t in p.interiors: d.polygon(P(t), fill=0)
    return np.asarray(im, bool)


def accord(img, Hm, dessin, dessous, e=8.0):
    """part des pastilles et de la serigraphie qui tombe sur du non vert, moins la part du reste de la carte : proche
    de 1 quand la photo est calee dans le bon sens, proche de 0 quand elle est calee a l'envers"""
    r = max(1, int(echelle(Hm, dessin) / (1.5 * e)))
    petit = img.reduce(r) if r > 1 else img
    nv = non_vert(redresser(petit, np.diag([1 / r, 1 / r, 1.0]) @ Hm, dessin.zone, e))
    attendu = masque(dessin.pastilles[dessous] + dessin.seri[dessous], dessin.zone, e)
    if not attendu.any() or attendu.all(): return 0.0
    return float(nv[attendu].mean() - nv[~attendu].mean())


def caler(img, dessin, dessous, vus=None):
    """homographie carte (mm) -> photo (indices de pixel) par les trous de fixation. Quatre trous en rectangle laissent
    deux sens possibles (un demi-tour), et la photo peut montrer d'autres disques de la meme taille (prise coaxiale) :
    c'est l'accord de la photo avec les pastilles et la serigraphie qui tranche.
    Renvoie (homographie, disques vus, [(accord, homographie)] du meilleur au moins bon)"""
    if len(dessin.trous) < 4: raise ValueError("moins de quatre trous non metallises dans les Gerber : donner --reperes")
    grand = max(d for _, _, d in dessin.trous)
    T = [(x, y) for x, y, d in dessin.trous if d >= 0.8 * grand]
    if vus is None: vus = trous_photo(img, dessin, sorted({d for _, _, d in dessin.trous if d >= 0.8 * grand}))
    if len(T) < 4 or len(vus) < len(T):
        raise ValueError(f"{len(vus)} trous trouves sur la photo pour {len(T)} dans les Gerber : donner --reperes")
    coins = [max(T, key=lambda p: sx * p[0] + sy * p[1]) for sx, sy in ((-1, -1), (1, -1), (-1, 1), (1, 1))]
    if len(set(coins)) < 4: raise ValueError("trous de fixation alignes : donner --reperes")
    autres = [p for p in T if p not in coins]
    cx, cy = (dessin.x0 + dessin.x1) / 2, (dessin.y0 + dessin.y1) / 2
    essais = []
    for perm in itertools.permutations(range(len(vus)), 4):
        Hm = homographie(coins, [vus[i] for i in perm])
        J = jacobien(Hm, cx, cy); s = np.linalg.svd(J, compute_uv=False)
        if s[1] <= 0 or s[0] / s[1] > 1.3: continue                         # pas une vue de face
        if (np.linalg.det(J) > 0) != dessous: continue                      # vue de dessus : y monte sur la carte, descend sur la photo
        if autres:
            reste = [vus[i] for i in range(len(vus)) if i not in perm]
            if any(min(math.hypot(u - a, v - b) for a, b in reste) > 0.5 * s[0] for u, v in projeter(Hm, autres)): continue
        essais.append((accord(img, Hm, dessin, dessous), Hm))
    if not essais: raise ValueError("les trous trouves ne se superposent pas a ceux des Gerber : donner --reperes")
    essais.sort(key=lambda t: -t[0])
    return essais[0][1], vus, essais


# ---------------------------------------------------------------- images de controle
def superposer(im, dessin, dessous, zone, e):
    """trace sur l'image redressee : pastilles (jaune), serigraphie (bleu), points de placement (rouge), regle en mm"""
    from PIL import ImageDraw, ImageFont
    from shapely.geometry import box
    d = ImageDraw.Draw(im); x0, y0, x1, y1 = zone; cadre = box(*zone)
    P = lambda x, y: ((x - x0) * e, (y1 - y) * e)
    ep = max(1, int(round(e / 40)))
    def police(taille):
        try: return ImageFont.load_default(size=taille)
        except TypeError: return ImageFont.load_default()
    for polys, couleur in ((dessin.pastilles[dessous], (255, 255, 0)), (dessin.seri[dessous], (0, 150, 255))):
        for p in polys:
            if not p.intersects(cadre): continue
            for a in [p.exterior, *p.interiors]: d.line([P(x, y) for x, y in a.coords], fill=couleur, width=ep)
    f = police(max(11, min(22, int(e * 0.42)))); k = max(4, min(12, int(e * 0.2)))
    for ref, (x, y, bas, _) in dessin.cpl.items():
        if bas != dessous or not (x0 <= x <= x1 and y0 <= y <= y1): continue
        u, v = P(x, y)
        d.line([(u - k, v), (u + k, v)], fill=(255, 0, 0), width=ep + 1); d.line([(u, v - k), (u, v + k)], fill=(255, 0, 0), width=ep + 1)
        d.text((u + k, v - k), ref, fill=(255, 0, 0), font=f, anchor="lb", stroke_width=1, stroke_fill=(255, 255, 255))
    f = police(max(10, min(22, int(e * 0.35)))); pas = 1 if e >= 50 else 5
    for n in range(math.ceil(x0), math.floor(x1) + 1):                      # regle : x en bas, y a gauche
        u = P(n, 0)[0]; L = (0.35 if n % 5 == 0 else 0.15) * min(e, 60)
        d.line([(u, im.height - 1), (u, im.height - 1 - L)], fill=(255, 255, 255), width=ep)
        if n % pas == 0: d.text((u + 3, im.height - 2 - L), str(n), fill=(255, 255, 255), font=f, anchor="lb", stroke_width=2, stroke_fill=(0, 0, 0))
    for n in range(math.ceil(y0), math.floor(y1) + 1):
        v = P(0, n)[1]; L = (0.35 if n % 5 == 0 else 0.15) * min(e, 60)
        d.line([(0, v), (L, v)], fill=(255, 255, 255), width=ep)
        if n % pas == 0: d.text((L + 3, v), str(n), fill=(255, 255, 255), font=f, anchor="lm", stroke_width=2, stroke_fill=(0, 0, 0))
    return im


def groupes(dessin, dessous, lien=4.0):
    """composants voisins reunis de proche en proche : une zone par groupe"""
    G = []
    for r, (x, y, bas, _) in dessin.cpl.items():
        if bas != dessous: continue
        proches = [g for g in G if any(math.hypot(x - dessin.cpl[s][0], y - dessin.cpl[s][1]) <= lien for s in g)]
        for g in proches: G.remove(g)
        G.append(sum(proches, []) + [r])
    rang = lambda ref: (0 if ref.startswith("U") else 1 if ref.startswith(("LED", "D", "Q")) else 2 if ref.startswith("J") else 3, ref)
    return [sorted(g, key=rang) for g in G]


def zones(dessin, dessous, autour=3.0, debord=6.0):
    """[(nom, (x0, y0, x1, y1), composants)] : chaque groupe avec 3 mm autour de ses points de placement ; un groupe
    qui contient un connecteur proche du bord est prolonge au-dela du bord (un connecteur de bord depasse).
    Les grands composants (module, connecteurs) se regardent sur l'image entiere ou avec --zone."""
    out = []
    for g in groupes(dessin, dessous):
        X = [dessin.cpl[r][0] for r in g]; Y = [dessin.cpl[r][1] for r in g]
        z = [min(X) - autour, min(Y) - autour, max(X) + autour, max(Y) + autour]
        if any(r.startswith("J") for r in g):
            if z[0] < dessin.x0: z[0] = dessin.x0 - debord
            if z[1] < dessin.y0: z[1] = dessin.y0 - debord
            if z[2] > dessin.x1: z[2] = dessin.x1 + debord
            if z[3] > dessin.y1: z[3] = dessin.y1 + debord
        out.append((g[0], tuple(z), g))
    return out


def image_zone(img, Hm, dessin, dessous, zone, largeur=900, gamma=None):
    """la zone seule a gauche, avec la superposition a droite. gamma < 1 eclaircit les tons sombres de l'image de gauche :
    le marquage et le point de broche 1 d'un boitier noir ressortent (0,45 convient)"""
    from PIL import Image
    e = min(1.6 * echelle(Hm, dessin), largeur / (zone[2] - zone[0]))
    nu = redresser(img, Hm, zone, e); sup = superposer(nu.copy(), dessin, dessous, zone, e)
    if gamma: nu = nu.point([int(round(255 * (v / 255) ** gamma)) for v in range(256)] * 3)
    out = Image.new("RGB", (2 * nu.width + 10, nu.height), (255, 255, 255))
    out.paste(nu, (0, 0)); out.paste(sup, (nu.width + 10, 0))
    return out


def sommets(img, Hm, dessin, C, refs, h=8.5, e=60.0):
    """controle de la position de l'appareil sur des barrettes droites : le sommet de chaque broche, a h mm au-dessus de
    la carte (8,5 mm pour une barrette au pas de 2,54), doit etre vu la ou la parallaxe le place.
    Renvoie [(repere, x, y, (dx, dy) vu, (dx, dy) attendu)], les decalages etant comptes depuis le trou"""
    from scipy import ndimage
    out = []
    for x, y, dia in dessin.perces:
        if not 0.8 <= dia <= 1.2: continue
        ref = min((r for r, v in dessin.cpl.items() if not v[2]), key=lambda r: math.hypot(dessin.cpl[r][0] - x, dessin.cpl[r][1] - y))
        if ref not in refs: continue
        k = h / (abs(C[2]) - h); ax, ay = x + (x - C[0]) * k, y + (y - C[1]) * k        # place attendue du sommet
        zone = (ax - 0.7, ay - 0.7, ax + 0.7, ay + 0.7)
        hsv = np.asarray(redresser(img, Hm, zone, e).convert("HSV")).astype(int)
        lab, n = ndimage.label((hsv[..., 2] > 150) & (hsv[..., 1] < 110))               # metal clair sur plastique noir
        if not n: out.append((ref, x, y, None, (ax - x, ay - y))); continue
        i = 1 + int(np.argmax(ndimage.sum(lab > 0, lab, range(1, n + 1))))
        gy, gx = ndimage.center_of_mass(lab == i)
        out.append((ref, x, y, (zone[0] + (gx + 0.5) / e - x, zone[3] - (gy + 0.5) / e - y), (ax - x, ay - y)))
    return out


def focale_exif(img):
    try: return float(img.getexif().get_ifd(0x8769).get(0xA405) or 0) or None
    except Exception: return None


# ---------------------------------------------------------------- essai sur une photo de synthese
def photo_de_synthese(dessin, dessous, C, taille=(2000, 1500), f35=100.0, vise=(18.5, 25.0), droite=(0.0, 1.0, 0.0)):
    """photo fabriquee a partir des Gerber, l'appareil etant en C (mm, repere de la carte) et tourne d'un quart de
    tour : la reponse est connue. Renvoie (photo, homographie vraie mm -> px, K, R, t)"""
    from PIL import Image, ImageDraw
    e, m = 20.0, 15.0
    x0, y0, x1, y1 = dessin.x0 - m, dessin.y0 - m, dessin.x1 + m, dessin.y1 + m
    fond, vernis = (205, 205, 200), (30, 120, 60)
    im = Image.new("RGB", (int((x1 - x0) * e), int((y1 - y0) * e)), fond); d = ImageDraw.Draw(im)
    P = lambda x, y: ((x - x0) * e, (y1 - y) * e)
    d.rectangle([P(dessin.x0, dessin.y1), P(dessin.x1, dessin.y0)], fill=vernis)
    for p in dessin.pastilles[dessous]: d.polygon([P(x, y) for x, y in p.exterior.coords], fill=(205, 175, 70))
    for p in dessin.seri[dessous]:
        d.polygon([P(x, y) for x, y in p.exterior.coords], fill=(235, 240, 235))
        for t in p.interiors: d.polygon([P(x, y) for x, y in t.coords], fill=vernis)
    for x, y, dia in dessin.trous: d.ellipse([P(x - dia / 2 - 0.15, y + dia / 2 + 0.15), P(x + dia / 2 + 0.15, y - dia / 2 - 0.15)], fill=fond)
    w, h = taille; f = f35 / DIAG_24x36 * math.hypot(w, h)
    K = np.array([[f, 0, (w - 1) / 2], [0, f, (h - 1) / 2], [0, 0, 1.0]])
    C = np.array(C, float); z = np.array([*vise, 0.0]) - C; z /= np.linalg.norm(z)
    x = np.array(droite) - np.dot(droite, z) * z; x /= np.linalg.norm(x); y = np.cross(z, x)
    R = np.vstack([x, y, z]); t = -R @ C
    Hv = K @ np.column_stack([R[:, 0], R[:, 1], t]); Hv = Hv / Hv[2, 2]
    N = np.array([[e, 0, -x0 * e], [0, -e, y1 * e], [0, 0, 1.0]])           # mm -> image du dessin (coordonnee continue)
    T = N @ np.linalg.inv(Hv) @ np.array([[1, 0, -0.5], [0, 1, -0.5], [0, 0, 1.0]]); T = T / T[2, 2]
    photo = im.transform(taille, Image.Transform.PERSPECTIVE, tuple(T.flatten()[:8]), resample=Image.Resampling.BICUBIC, fillcolor=fond)
    return photo, Hv, K, R, t


def verifier():
    ok = True
    dessin = Dessin("toit_voie")
    for dessous, C in ((False, (37.0, 22.0, 190.0)), (True, (-17.0, 22.0, -215.0))):
        face = "dessous" if dessous else "dessus"
        photo, Hv, K, R, t = photo_de_synthese(dessin, dessous, C)
        Hm, vus, essais = caler(photo, dessin, dessous)
        pts = [v[:2] for v in dessin.cpl.values()] + [(dessin.x0, dessin.y0), (dessin.x1, dessin.y0), (dessin.x0, dessin.y1), (dessin.x1, dessin.y1)]
        ecart = float(np.abs(projeter(Hm, pts) - projeter(Hv, pts)).max()) / echelle(Hv, dessin)
        Ce = appareil(Hm, photo.size, 100.0)
        h = 3.5; Q = np.array([20.0, 53.8, h if not dessous else -h])        # un point haut, du cote de l'appareil
        q = K @ (R @ Q + t); vu = projeter(np.linalg.inv(Hm), [q[:2] / q[2]])[0]
        vrai = vraie_place(vu, Ce, h)
        brut, corrige = math.hypot(vu[0] - Q[0], vu[1] - Q[1]), math.hypot(vrai[0] - Q[0], vrai[1] - Q[1])
        marge = essais[0][0] - (essais[1][0] if len(essais) > 1 else 0.0)
        print(f"Photo de synthese, {face} : {len(vus)} trous, {len(essais)} sens possibles, accord {essais[0][0]:.2f} contre "
              f"{essais[1][0] if len(essais) > 1 else 0:.2f} ; recalage a {ecart:.3f} mm pres")
        print(f"  appareil retrouve en ({Ce[0]:.1f}, {Ce[1]:.1f}, {Ce[2]:.1f}) mm pour ({C[0]:.1f}, {C[1]:.1f}, {C[2]:.1f}) ; "
              f"point a {h} mm de haut : vu a {brut:.2f} mm de sa place, ramene a {corrige:.3f} mm")
        if len(vus) != 4 or len(essais) != 2 or marge < 0.2: ok = False; print("  ERREUR : sens de la carte mal assure")
        if ecart > 0.05: ok = False; print("  ERREUR : recalage a plus de 0,05 mm")
        if abs(Ce[0] - C[0]) > 3 or abs(Ce[1] - C[1]) > 3 or abs(Ce[2] - C[2]) > 0.02 * abs(C[2]): ok = False; print("  ERREUR : position de l'appareil")
        if brut < 0.2 or corrige > 0.05: ok = False; print("  ERREUR : correction de parallaxe")
        nu = redresser(photo, Hm, dessin.zone, 10.0); sup = superposer(nu.copy(), dessin, dessous, dessin.zone, 10.0)
        Z = zones(dessin, dessous); vues = [image_zone(photo, Hm, dessin, dessous, z[1], largeur=300) for z in Z]
        trace = int((np.asarray(nu, int) != np.asarray(sup, int)).any(axis=2).sum())
        print(f"  images de controle : superposition tracee sur {trace} points, {len(Z)} zones")
        if trace < 2000 or len(Z) != len(groupes(dessin, dessous)) or any(v.width < 210 or v.height < 100 for v in vues): ok = False; print("  ERREUR : images de controle")
    return ok


if __name__ == "__main__":
    if "--verifier" in sys.argv:
        bon = verifier()
        print("Controle des photos de montage :", "conforme" if bon else "NON CONFORME")
        sys.exit(0 if bon else 1)
    from PIL import Image
    A = sys.argv[1:]
    def option(nom, plusieurs=False):
        vals = [A[i + 1] for i, a in enumerate(A) if a == nom and i + 1 < len(A)]
        return vals if plusieurs else (vals[0] if vals else None)
    libres = [a for i, a in enumerate(A) if not a.startswith("--") and (i == 0 or A[i - 1] not in ("--reperes", "--zone", "--point", "--focale", "--echelle", "--gamma", "--barrettes", "--hauteur"))]
    if len(libres) != 3 or libres[0] not in CARTES:
        print(__doc__); print("Cartes :", ", ".join(CARTES)); sys.exit(2)
    dessin = Dessin(libres[0]); sortie = libres[2]; dessous = "--dessous" in A
    os.makedirs(sortie, exist_ok=True)
    brute = Image.open(libres[1]); f35 = float(option("--focale") or focale_exif(brute) or 0) or None
    img = brute.convert("RGB")
    if option("--reperes"):
        paires = [[tuple(float(v) for v in c.split(",")) for c in r.split(":")] for r in option("--reperes").split()]
        Hm = homographie([p[0] for p in paires], [p[1] for p in paires])
        print(f"Calage sur {len(paires)} reperes donnes a la main")
    else:
        Hm, vus, essais = caler(img, dessin, dessous)
        print("Trous de fixation trouves (px) :", ", ".join(f"({u:.1f}, {v:.1f})" for u, v in vus))
        print("Accord avec les pastilles et la serigraphie, par sens possible :", ", ".join(f"{a:.2f}" for a, _ in essais))
        print("Reperes retenus :", " ".join(f"{x:g},{y:g}:{u:.1f},{v:.1f}" for (x, y, _), (u, v) in zip(dessin.trous, projeter(Hm, [t[:2] for t in dessin.trous]))))
    ech = echelle(Hm, dessin); e = float(option("--echelle") or min(60, round(ech)))
    print(f"Photo : {img.width} x {img.height}, {ech:.1f} px par mm au centre de la carte")
    m = 12.0; zone = (dessin.x0 - m, dessin.y0 - m, dessin.x1 + m, dessin.y1 + m)
    nu = redresser(img, Hm, zone, e); nu.save(os.path.join(sortie, "redressee.jpg"), quality=90)
    superposer(nu, dessin, dessous, zone, e).save(os.path.join(sortie, "superposee.jpg"), quality=90)
    Z = zones(dessin, dessous)
    for z in option("--zone", True):
        nom, boite = z.split(":"); Z.append((nom, tuple(float(v) for v in boite.split(",")), None))
    for nom, boite, g in Z:
        image_zone(img, Hm, dessin, dessous, boite, gamma=float(option("--gamma") or 0) or None).save(os.path.join(sortie, f"zone_{nom}.jpg"), quality=90)
        print(f"  zone_{nom}.jpg : x {boite[0]:g} a {boite[2]:g}, y {boite[1]:g} a {boite[3]:g}" + (" (" + ", ".join(g) + ")" if g else ""))
    if f35:
        C = appareil(Hm, img.size, f35)
        print(f"Appareil (focale equivalente {f35:g} mm) : a la verticale de x = {C[0]:.1f}, y = {C[1]:.1f} mm, a {abs(C[2]):.0f} mm "
              f"{'sous' if C[2] < 0 else 'au-dessus de'} la carte")
        loin = max(math.hypot(x - C[0], y - C[1]) for x in (dessin.x0, dessin.x1) for y in (dessin.y0, dessin.y1))
        print(f"  parallaxe : jusqu'a {loin / abs(C[2]):.2f} mm de decalage par mm de hauteur, au coin le plus eloigne")
        for p in option("--point", True):
            x, y, h = (float(v) for v in p.split(","))
            vx, vy = vraie_place((x, y), C, h)
            print(f"  point vu en ({x:g}, {y:g}) a {h:g} mm de haut : vraie place ({vx:.2f}, {vy:.2f})")
        if option("--barrettes") and not dessous:
            S = sommets(img, Hm, dessin, C, option("--barrettes").split(","), float(option("--hauteur") or 8.5))
            E = [math.hypot(vu[0] - att[0], vu[1] - att[1]) for _, _, _, vu, att in S if vu]
            for ref, x, y, vu, att in S:
                print(f"  {ref}, broche en ({x:g}, {y:g}) : sommet attendu a ({att[0]:+.2f}, {att[1]:+.2f}) mm du trou, "
                      + (f"vu a ({vu[0]:+.2f}, {vu[1]:+.2f})" if vu else "non trouve"))
            if E: print(f"  sommets des broches : {sum(E) / len(E):.2f} mm d'ecart moyen entre vu et attendu, {max(E):.2f} mm au plus, "
                        f"pour des decalages de {min(math.hypot(*a) for *_, a in S):.1f} a {max(math.hypot(*a) for *_, a in S):.1f} mm")
    elif option("--point", True):
        print("Pas de focale dans la photo : donner --focale (equivalent 24 x 36, en mm) pour corriger la parallaxe")
