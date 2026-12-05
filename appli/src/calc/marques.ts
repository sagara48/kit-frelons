/**
 * Chrono à l'appât par la caméra, sans tag : le téléphone posé au-dessus de l'appât reconnaît les frelons marqués d'un
 * point de peinture (une couleur par frelon) et note seul leurs arrivées et leurs départs ; calc/appat.ts en tire la
 * distance du nid comme pour un tag.
 * Une image par seconde environ, réduite à 320 points de large (cadre d'une soucoupe : le point de peinture fait alors
 * 6 à 10 points). Un point de peinture = petite tache de la bonne couleur, entourée de sombre (le thorax du frelon),
 * à un endroit qui a changé par rapport au fond (appât vide appris au fil des images) — un reflet fixe sur l'appât ne
 * compte donc pas.
 * Dix frelons distincts : un point (4 couleurs) ou deux points de couleurs différentes côte à côte (6 paires). On dit
 * à l'appli quelles marques sont en jeu ; un seul point vu d'une paire en jeu (l'autre caché) désigne cette paire si
 * aucune autre marque en jeu n'a cette couleur.
 * Les seuils de couleur sont à régler sur de vraies images (bouton « Garder des images » de l'écran).
 * Sans dépendance au téléphone (testé).
 */
import { unzlibSync } from 'fflate';

export const COULEURS = ['blanc', 'jaune', 'bleu', 'rose'] as const;
export type Couleur = (typeof COULEURS)[number];
/** Marque d'un frelon : une couleur, ou deux couleurs différentes (« bleu+rose », dans l'ordre de COULEURS). */
export type Marque = string;
export const MARQUES: Marque[] = [...COULEURS, ...COULEURS.flatMap((a, i) => COULEURS.slice(i + 1).map((b) => `${a}+${b}`))];
export const couleursDe = (m: Marque) => m.split('+') as Couleur[];
/** Faux numéros de tag des frelons marqués, 901 à 910 (le chrono et la carte les traitent comme des tags jamais entendus). */
export const TAG_MARQUE: Record<Marque, number> = Object.fromEntries(MARQUES.map((m, i) => [m, 901 + i]));
export const estMarque = (tag: number) => tag >= 901 && tag < 901 + MARQUES.length;
export const couleurDe = (tag: number): Marque | null => (estMarque(tag) ? MARQUES[tag - 901] : null);

export type Image = { l: number; h: number; rgba: Uint8Array };

/** Lit une image PNG simple (8 bits, RVB ou RVBA, non entrelacée : ce que rend le redimensionnement du téléphone). */
export function lirePng(d: Uint8Array): Image | null {
  if (d.length < 33 || d[0] !== 0x89 || d[1] !== 0x50) return null;
  const u32 = (i: number) => ((d[i] << 24) | (d[i + 1] << 16) | (d[i + 2] << 8) | d[i + 3]) >>> 0;
  let i = 8, l = 0, h = 0, canaux = 0; const idat: Uint8Array[] = [];
  while (i + 8 <= d.length) {
    const n = u32(i), type = String.fromCharCode(d[i + 4], d[i + 5], d[i + 6], d[i + 7]);
    if (type === 'IHDR') {
      l = u32(i + 8); h = u32(i + 12);
      const bits = d[i + 16], ct = d[i + 17], entrelace = d[i + 20];
      if (bits !== 8 || entrelace || (ct !== 2 && ct !== 6)) return null;
      canaux = ct === 2 ? 3 : 4;
    } else if (type === 'IDAT') idat.push(d.subarray(i + 8, i + 8 + n));
    else if (type === 'IEND') break;
    i += 12 + n;
  }
  if (!l || !h || !canaux || !idat.length || l * h > 4e6) return null;
  const tout = new Uint8Array(idat.reduce((a, x) => a + x.length, 0)); let o = 0;
  for (const x of idat) { tout.set(x, o); o += x.length; }
  let brut: Uint8Array;
  try { brut = unzlibSync(tout); } catch { return null; }
  const pas = l * canaux;
  if (brut.length < (pas + 1) * h) return null;
  const rgba = new Uint8Array(l * h * 4), ligne = new Uint8Array(pas), avant = new Uint8Array(pas);
  for (let y = 0; y < h; y++) {
    const f = brut[y * (pas + 1)], src = y * (pas + 1) + 1;
    for (let x = 0; x < pas; x++) {
      const a = x >= canaux ? ligne[x - canaux] : 0, b = avant[x], c = x >= canaux ? avant[x - canaux] : 0, v = brut[src + x];
      let p = 0;
      if (f === 1) p = a; else if (f === 2) p = b; else if (f === 3) p = (a + b) >> 1;
      else if (f === 4) { const q = a + b - c, pa = Math.abs(q - a), pb = Math.abs(q - b), pc = Math.abs(q - c); p = pa <= pb && pa <= pc ? a : pb <= pc ? b : c; }
      ligne[x] = (v + p) & 255;
    }
    for (let x = 0; x < l; x++) { const k = (y * l + x) * 4; rgba[k] = ligne[x * canaux]; rgba[k + 1] = ligne[x * canaux + 1]; rgba[k + 2] = ligne[x * canaux + 2]; rgba[k + 3] = 255; }
    avant.set(ligne);
  }
  return { l, h, rgba };
}

/** Teinte (0-360), saturation et valeur (0-1). */
function tsv(r: number, g: number, b: number): [number, number, number] {
  const mx = Math.max(r, g, b), mn = Math.min(r, g, b), d = mx - mn;
  let t = 0;
  if (d > 0) t = mx === r ? ((g - b) / d + 6) % 6 : mx === g ? (b - r) / d + 2 : (r - g) / d + 4;
  return [t * 60, mx ? d / mx : 0, mx / 255];
}
/** Seuils de couleur (réglables : REGLAGES_MARQUES). Le jaune de la peinture est citron, plus vert que l'orangé du
 *  frelon ; le rose va du magenta au rouge. */
export type ReglagesMarques = {
  blancSatMax: number; blancValMin: number;
  jaune: [number, number]; bleu: [number, number]; rose: [number, number]; satMin: number; valMin: number;
  sombreValMax: number; partSombreMin: number; partChangeMin: number; changeMin: number;
  /** surface d'une tache, en points pour une image de 320 de large */
  aireMin: number; aireMax: number;
};
export const REGLAGES_MARQUES: ReglagesMarques = {
  blancSatMax: 0.16, blancValMin: 0.82, jaune: [48, 72], bleu: [195, 255], rose: [295, 352], satMin: 0.5, valMin: 0.45,
  sombreValMax: 0.38, partSombreMin: 0.3, partChangeMin: 0.5, changeMin: 40, aireMin: 8, aireMax: 500,
};
function couleurPoint(r: number, g: number, b: number, R: ReglagesMarques): number {
  const [t, s, v] = tsv(r, g, b);
  if (s <= R.blancSatMax && v >= R.blancValMin) return 1;
  if (s < R.satMin || v < R.valMin) return 0;
  if (t >= R.jaune[0] && t <= R.jaune[1]) return 2;
  if (t >= R.bleu[0] && t <= R.bleu[1]) return 3;
  if (t >= R.rose[0] && t <= R.rose[1]) return 4;
  return 0;
}

/** Fond appris (appât sans frelon marqué) : moyenne lente de chaque point, figée là où une marque est vue. */
export type Fond = { l: number; h: number; rvb: Float32Array; n: number };
export type Tache = { couleur: Couleur; x: number; y: number; aire: number };

/** Cherche les points de peinture d'une image et met le fond à jour. Les 3 premières images ne servent qu'au fond. */
export function chercherMarques(im: Image, fond: Fond | null, R: ReglagesMarques = REGLAGES_MARQUES): { taches: Tache[]; fond: Fond } {
  const { l, h, rgba } = im, N = l * h;
  if (!fond || fond.l !== l || fond.h !== h) {
    const rvb = new Float32Array(N * 3);
    for (let i = 0; i < N; i++) { rvb[i * 3] = rgba[i * 4]; rvb[i * 3 + 1] = rgba[i * 4 + 1]; rvb[i * 3 + 2] = rgba[i * 4 + 2]; }
    return { taches: [], fond: { l, h, rvb, n: 1 } };
  }
  const ech = (l / 320) ** 2, aMin = Math.max(4, R.aireMin * ech), aMax = R.aireMax * ech;
  const cl = new Uint8Array(N), sombre = new Uint8Array(N), change = new Uint8Array(N);
  for (let i = 0; i < N; i++) {
    const r = rgba[i * 4], g = rgba[i * 4 + 1], b = rgba[i * 4 + 2];
    cl[i] = couleurPoint(r, g, b, R);
    if (Math.max(r, g, b) / 255 <= R.sombreValMax) sombre[i] = 1;
    if (Math.abs(r - fond.rvb[i * 3]) + Math.abs(g - fond.rvb[i * 3 + 1]) + Math.abs(b - fond.rvb[i * 3 + 2]) >= R.changeMin) change[i] = 1;
  }
  // taches : points voisins de même couleur
  const vu = new Uint8Array(N), pile = new Int32Array(N), taches: Tache[] = [], fige = new Uint8Array(N);
  for (let d = 0; d < N; d++) {
    if (!cl[d] || vu[d]) continue;
    const c = cl[d]; let n = 0, sx = 0, sy = 0, x0 = l, x1 = 0, y0 = h, y1 = 0, nc = 0, sp = 0;
    pile[sp++] = d; vu[d] = 1;
    while (sp) {
      const i = pile[--sp], x = i % l, y = (i - x) / l;
      n++; sx += x; sy += y; nc += change[i];
      if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y;
      if (x > 0 && cl[i - 1] === c && !vu[i - 1]) { vu[i - 1] = 1; pile[sp++] = i - 1; }
      if (x < l - 1 && cl[i + 1] === c && !vu[i + 1]) { vu[i + 1] = 1; pile[sp++] = i + 1; }
      if (y > 0 && cl[i - l] === c && !vu[i - l]) { vu[i - l] = 1; pile[sp++] = i - l; }
      if (y < h - 1 && cl[i + l] === c && !vu[i + l]) { vu[i + l] = 1; pile[sp++] = i + l; }
    }
    if (n < aMin || n > aMax) continue;
    const lg = x1 - x0 + 1, ht = y1 - y0 + 1;
    if (Math.max(lg, ht) > 3.5 * Math.min(lg, ht) || nc < R.partChangeMin * n) continue;
    // couronne autour de la tache : le thorax sombre du frelon
    const m = Math.max(2, Math.round(Math.max(lg, ht) * 0.6)); let ns = 0, nt = 0;
    for (let y = Math.max(0, y0 - m); y <= Math.min(h - 1, y1 + m); y++) for (let x = Math.max(0, x0 - m); x <= Math.min(l - 1, x1 + m); x++) {
      if (x >= x0 && x <= x1 && y >= y0 && y <= y1) continue;
      nt++; ns += sombre[y * l + x];
    }
    if (!nt || ns < R.partSombreMin * nt) continue;
    taches.push({ couleur: COULEURS[c - 1], x: sx / n, y: sy / n, aire: n });
    // le fond ne s'apprend pas sous le frelon (25 points autour)
    for (let y = Math.max(0, y0 - 25); y <= Math.min(h - 1, y1 + 25); y++) for (let x = Math.max(0, x0 - 25); x <= Math.min(l - 1, x1 + 25); x++) fige[y * l + x] = 1;
  }
  const a = fond.n < 3 ? 0.5 : 0.03, rvb = fond.rvb;
  for (let i = 0; i < N; i++) {
    if (fige[i]) continue;
    rvb[i * 3] += a * (rgba[i * 4] - rvb[i * 3]); rvb[i * 3 + 1] += a * (rgba[i * 4 + 1] - rvb[i * 3 + 1]); rvb[i * 3 + 2] += a * (rgba[i * 4 + 2] - rvb[i * 3 + 2]);
  }
  fond.n++;
  return { taches: fond.n <= 3 ? [] : taches, fond };
}

/** Taches → marques vues. Deux taches de couleurs différentes à moins de `ecartMax` points (34 pour une image de 320)
 *  forment une paire. `enJeu` (marques posées sur des frelons) lève les doutes : une paire qui n'est pas en jeu est lue
 *  comme deux frelons à un point ; un point seul dont la couleur n'est pas en jeu seule désigne la paire en jeu qui la
 *  contient, s'il n'y en a qu'une. Sans `enJeu`, tout est permis. */
export function identifier(taches: Tache[], enJeu: Marque[] | null = null, largeur = 320): Marque[] {
  const ecartMax = 34 * (largeur / 320), permis = (m: Marque) => !enJeu || !enJeu.length || enJeu.includes(m);
  const pris = new Array<boolean>(taches.length).fill(false), vues = new Set<Marque>();
  // paires : les plus serrées d'abord
  const cand: { i: number; j: number; d: number; m: Marque }[] = [];
  for (let i = 0; i < taches.length; i++) for (let j = i + 1; j < taches.length; j++) {
    const a = taches[i], b = taches[j];
    if (a.couleur === b.couleur) continue;
    const d = Math.hypot(a.x - b.x, a.y - b.y);
    if (d > ecartMax) continue;
    const [u, v] = COULEURS.indexOf(a.couleur) < COULEURS.indexOf(b.couleur) ? [a.couleur, b.couleur] : [b.couleur, a.couleur];
    if (permis(`${u}+${v}`)) cand.push({ i, j, d, m: `${u}+${v}` });
  }
  for (const c of cand.sort((x, y) => x.d - y.d)) if (!pris[c.i] && !pris[c.j]) { pris[c.i] = pris[c.j] = true; vues.add(c.m); }
  taches.forEach((t, i) => {
    if (pris[i]) return;
    if (permis(t.couleur)) { vues.add(t.couleur); return; }
    const paires = (enJeu ?? []).filter((m) => m.includes('+') && couleursDe(m).includes(t.couleur));
    if (paires.length === 1) vues.add(paires[0]);
  });
  return [...vues];
}

/** Suivi des présences : une marque est « à l'appât » après 2 images en 4 s, « partie » après `absentS` sans la voir
 *  (heure du départ = dernière image où elle a été vue). */
export type Presence = { present: boolean; premiereMs: number; derniereMs: number; vues: number };
export type Suivi = Record<Marque, Presence>;
export type Passage = { marque: Marque; quoi: 'arrive' | 'parti'; t: number };
export const suiviVide = (): Suivi => Object.fromEntries(MARQUES.map((m) => [m, { present: false, premiereMs: 0, derniereMs: 0, vues: 0 }]));
export function suivre(s: Suivi, t: number, vues: Marque[], absentS = 8): Passage[] {
  const ev: Passage[] = [];
  for (const c of MARQUES) {
    const p = s[c], la = vues.includes(c);
    if (la) {
      if (!p.present) {
        if (p.vues && t - p.derniereMs <= 4000) { p.present = true; ev.push({ marque: c, quoi: 'arrive', t: p.premiereMs }); }
        else { p.premiereMs = t; p.vues = 0; }
      }
      p.vues++; p.derniereMs = t;
    } else if (p.present && t - p.derniereMs >= absentS * 1000) { p.present = false; p.vues = 0; ev.push({ marque: c, quoi: 'parti', t: p.derniereMs }); }
    else if (!p.present && p.vues && t - p.derniereMs > 4000) p.vues = 0;
  }
  return ev;
}

/** base64 → octets (sans dépendance). */
export function octetsDeBase64(b: string): Uint8Array {
  const A = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/', T = new Int16Array(128).fill(-1);
  for (let i = 0; i < 64; i++) T[A.charCodeAt(i)] = i;
  const propre = b.replace(/[^A-Za-z0-9+/]/g, ''), n = Math.floor((propre.length * 3) / 4), o = new Uint8Array(n);
  let k = 0;
  for (let i = 0; i + 1 < propre.length; i += 4) {
    const a = T[propre.charCodeAt(i)], c = T[propre.charCodeAt(i + 1)], d = i + 2 < propre.length ? T[propre.charCodeAt(i + 2)] : -1, e = i + 3 < propre.length ? T[propre.charCodeAt(i + 3)] : -1;
    if (k < n) o[k++] = (a << 2) | (c >> 4);
    if (d >= 0 && k < n) o[k++] = ((c & 15) << 4) | (d >> 2);
    if (e >= 0 && k < n) o[k++] = ((d & 3) << 6) | e;
  }
  return o.subarray(0, k);
}
