/**
 * A priori du terrain pour la recherche du nid par le drone : un nid de frelon asiatique est presque toujours dans un
 * arbre (souvent haut), parfois sur un bâtiment (sous un toit, bas), dans une haie ou des broussailles — jamais sur
 * l'eau, rarement en plein champ. La carte d'OpenStreetMap (bois, arbres, haies, bâtiments, plans d'eau) pèse donc sur
 * la carte de probabilité de départ (calc/recherche.ts, appliquerApriori).
 * L'a priori reste doux : la carte libre oublie beaucoup d'arbres isolés et de haies, il ne doit jamais interdire un
 * endroit. Sans bois ni arbre cartographié dans le secteur, le « terrain nu » n'est pas pénalisé du tout.
 * Sans dépendance au téléphone (testé ; services/terrainOsm.ts fait la demande).
 */
import type { XY } from './recherche';

export const NU = 0, ARBRE = 1, BATI = 2, EAU = 3;
export type Classe = 0 | 1 | 2 | 3;
/** Forme en mètres autour du centre : surface fermée, ligne (haie, alignement) ou point (arbre), avec une marge. */
export type Forme = { classe: Classe; poly?: XY[]; ligne?: XY[]; point?: XY; margeM: number };
export type Trame = { n: number; pasM: number; rayonM: number; classes: Uint8Array; nArbres: number; nBatis: number; nEaux: number };

type Elt = { type: string; tags?: Record<string, string>; lat?: number; lon?: number; geometry?: ({ lat: number; lon: number } | null)[];
  members?: { type: string; role?: string; geometry?: ({ lat: number; lon: number } | null)[] }[] };

function classeDe(t: Record<string, string> | undefined): { classe: Classe; marge: number } | null {
  if (!t) return null;
  if (t.building && t.building !== 'no') return { classe: BATI, marge: 4 };
  if (t.natural === 'water') return { classe: EAU, marge: -3 }; // les berges restent aux arbres
  if (t.natural === 'tree') return { classe: ARBRE, marge: 8 };
  if (t.natural === 'tree_row') return { classe: ARBRE, marge: 8 };
  if (t.barrier === 'hedge') return { classe: ARBRE, marge: 5 };
  if (t.natural === 'wood' || t.natural === 'scrub' || t.landuse === 'forest' || t.landuse === 'orchard') return { classe: ARBRE, marge: 5 };
  return null;
}
const ferme = (p: XY[]) => p.length >= 4 && Math.hypot(p[0].x - p[p.length - 1].x, p[0].y - p[p.length - 1].y) < 0.5;

/** Réponse d'Overpass (out geom) → formes en mètres autour de (lat0, lon0). */
export function formesOsm(elements: unknown[], lat0: number, lon0: number): Forme[] {
  const KY = 111320, kx = KY * Math.cos((lat0 * Math.PI) / 180);
  const xy = (g: ({ lat: number; lon: number } | null)[] | undefined): XY[] => (g ?? []).filter((p): p is { lat: number; lon: number } => !!p).map((p) => ({ x: (p.lon - lon0) * kx, y: (p.lat - lat0) * KY }));
  const f: Forme[] = [];
  for (const e of elements as Elt[]) {
    const c = classeDe(e.tags);
    if (!c) continue;
    if (e.type === 'node' && e.lat != null && e.lon != null) f.push({ classe: c.classe, point: { x: (e.lon - lon0) * kx, y: (e.lat - lat0) * KY }, margeM: Math.abs(c.marge) });
    else if (e.type === 'way') {
      const p = xy(e.geometry);
      if (p.length < 2) continue;
      if (ferme(p) && e.tags?.natural !== 'tree_row' && e.tags?.barrier !== 'hedge') f.push({ classe: c.classe, poly: p, margeM: c.marge });
      else f.push({ classe: c.classe, ligne: p, margeM: Math.abs(c.marge) });
    } else if (e.type === 'relation') {
      // contours extérieurs : morceaux recousus bout à bout (les clairières intérieures sont ignorées : a priori doux)
      let bouts = (e.members ?? []).filter((m) => m.type === 'way' && m.role !== 'inner').map((m) => xy(m.geometry)).filter((p) => p.length >= 2);
      const proche = (a: XY, b: XY) => Math.hypot(a.x - b.x, a.y - b.y) < 0.5;
      while (bouts.length) {
        let a = bouts.shift()!, colle = true;
        while (!ferme(a) && colle) {
          colle = false;
          for (let i = 0; i < bouts.length; i++) {
            const b = bouts[i], fin = a[a.length - 1];
            if (proche(fin, b[0])) a = [...a, ...b.slice(1)];
            else if (proche(fin, b[b.length - 1])) a = [...a, ...[...b].reverse().slice(1)];
            else continue;
            bouts = bouts.filter((_, k) => k !== i); colle = true; break;
          }
        }
        // contour coupé par le bord de la zone demandée : au moins sa lisière
        if (ferme(a)) f.push({ classe: c.classe, poly: a, margeM: c.marge }); else f.push({ classe: c.classe, ligne: a, margeM: 10 });
      }
    }
  }
  return f;
}

function dansPoly(p: XY[], x: number, y: number) {
  let d = false;
  for (let i = 0, j = p.length - 1; i < p.length; j = i++) if ((p[i].y > y) !== (p[j].y > y) && x < ((p[j].x - p[i].x) * (y - p[i].y)) / (p[j].y - p[i].y) + p[i].x) d = !d;
  return d;
}
function distLigne(p: XY[], x: number, y: number) {
  let m = Infinity;
  for (let i = 1; i < p.length; i++) {
    const ax = p[i - 1].x, ay = p[i - 1].y, bx = p[i].x - ax, by = p[i].y - ay, l2 = bx * bx + by * by;
    const t = l2 > 0 ? Math.max(0, Math.min(1, ((x - ax) * bx + (y - ay) * by) / l2)) : 0;
    m = Math.min(m, Math.hypot(x - ax - t * bx, y - ay - t * by));
  }
  return m;
}

/** Classe de chaque case de la carte (même quadrillage que calc/recherche.ts). Priorité : eau < arbre < bâti… sauf l'eau
 *  franche (à plus de 3 m des berges), qui l'emporte sur tout sauf un arbre ou un bâtiment cartographié dessus. */
export function tramer(formes: Forme[], rayonM: number, pasM: number): Trame {
  const n = Math.round((2 * rayonM) / pasM) + 1, classes = new Uint8Array(n * n);
  const ordre = [EAU, ARBRE, BATI] as const; // la dernière posée l'emporte
  let nArbres = 0, nBatis = 0, nEaux = 0;
  for (const cl of ordre) for (const f of formes) {
    if (f.classe !== cl) continue;
    const pts = f.poly ?? f.ligne ?? (f.point ? [f.point] : []);
    if (!pts.length) continue;
    const m = Math.abs(f.margeM);
    let x0 = Infinity, x1 = -Infinity, y0 = Infinity, y1 = -Infinity;                 // (boucle : un contour de forêt peut avoir des milliers de points)
    for (const q of pts) { if (q.x < x0) x0 = q.x; if (q.x > x1) x1 = q.x; if (q.y < y0) y0 = q.y; if (q.y > y1) y1 = q.y; }
    x0 -= m; x1 += m; y0 -= m; y1 += m;
    const i0 = Math.max(0, Math.ceil((x0 + rayonM) / pasM)), i1 = Math.min(n - 1, Math.floor((x1 + rayonM) / pasM));
    const j0 = Math.max(0, Math.ceil((y0 + rayonM) / pasM)), j1 = Math.min(n - 1, Math.floor((y1 + rayonM) / pasM));
    let pose = false;
    for (let j = j0; j <= j1; j++) for (let i = i0; i <= i1; i++) {
      const x = -rayonM + i * pasM, y = -rayonM + j * pasM;
      let dedans: boolean;
      if (f.poly) { const d = dansPoly(f.poly, x, y); dedans = f.margeM >= 0 ? d || distLigne(f.poly, x, y) <= f.margeM : d && distLigne(f.poly, x, y) >= -f.margeM; }
      else if (f.ligne) dedans = distLigne(f.ligne, x, y) <= m;
      else dedans = Math.hypot(x - f.point!.x, y - f.point!.y) <= m;
      if (dedans) { classes[j * n + i] = cl; pose = true; }
    }
    if (pose) { if (cl === ARBRE) nArbres++; else if (cl === BATI) nBatis++; else nEaux++; }
  }
  return { n, pasM, rayonM, classes, nArbres, nBatis, nEaux };
}

/** Poids (logarithme) d'une case selon sa classe et la hauteur supposée du nid. `arbresConnus` : au moins un bois, arbre
 *  ou haie cartographié dans le secteur (sinon la carte ne dit rien des arbres : terrain nu non pénalisé). */
export function poidsApriori(classe: number, hauteurNidM: number, arbresConnus: boolean): number {
  switch (classe) {
    case ARBRE: return 0;
    case BATI: return hauteurNidM <= 10 ? 0 : Math.log(0.25);            // sous un toit, dans un abri : pas à 20 m
    case EAU: return Math.log(0.05);
    default: return !arbresConnus ? 0 : hauteurNidM <= 5 ? Math.log(0.5) : Math.log(0.3); // haie ou arbre oublié par la carte
  }
}
export function texteTrame(t: Trame): string {
  const p = (cl: number) => Math.round((100 * t.classes.reduce((a, c) => a + (c === cl ? 1 : 0), 0)) / t.classes.length);
  return `Terrain (OpenStreetMap) : arbres ${p(ARBRE)} %, bâtiments ${p(BATI)} %, eau ${p(EAU)} % du secteur`;
}

/** Le terrain appliqué à une estimation faite en voiture ou à pied (point et incertitude) : où sont les arbres (ou un
 *  bâtiment) les plus probables dans la zone d'incertitude ? `formes` en mètres autour de `centre` (qui peut être à
 *  côté de l'estimation : même demande à la carte tant qu'on reste dans le secteur) ; `est` : estimation dans ce repère,
 *  errM = 2 σ. null s'il n'y a rien à dire : pas d'arbre cartographié dans la zone, ou l'endroit le plus probable est
 *  déjà à moins de 10 m de l'estimation. L'estimation elle-même n'est pas modifiée : c'est une indication en plus. */
export type IndicationTerrain = { x: number; y: number; deplaceM: number; capDeg: number; classe: Classe; part: number };
export function affinerParTerrain(est: { x: number; y: number; errM: number }, formes: Forme[]): IndicationTerrain | null {
  const rayon = Math.min(300, Math.max(60, 2 * est.errM)), pas = rayon > 150 ? 10 : 5, sig = Math.max(10, est.errM / 2);
  const local = formes.map((f) => ({ ...f, poly: f.poly?.map((p) => ({ x: p.x - est.x, y: p.y - est.y })), ligne: f.ligne?.map((p) => ({ x: p.x - est.x, y: p.y - est.y })), point: f.point ? { x: f.point.x - est.x, y: f.point.y - est.y } : undefined }));
  const t = tramer(local, rayon, pas), n = t.n;
  if (!t.classes.some((c) => c === ARBRE)) return null;
  const P = [Math.log(0.3), 0, Math.log(0.6), Math.log(0.05)]; // nu, arbre, bâtiment, eau
  const w = new Float64Array(n * n); let total = 0;
  for (let j = 0; j < n; j++) for (let i = 0; i < n; i++) {
    const x = -rayon + i * pas, y = -rayon + j * pas, d2 = x * x + y * y;
    if (d2 > rayon * rayon) continue;
    w[j * n + i] = Math.exp(-d2 / (2 * sig * sig) + P[t.classes[j * n + i]]); total += w[j * n + i];
  }
  if (!(total > 0)) return null;
  // endroit le plus probable : meilleur total sur 15 m autour d'une case, puis centre de gravité des 25 m autour
  const k = Math.max(1, Math.round(15 / pas)); let best = -1, bi = 0, bj = 0;
  for (let j = 0; j < n; j++) for (let i = 0; i < n; i++) {
    if (!w[j * n + i]) continue;
    let sum = 0;
    for (let b = Math.max(0, j - k); b <= Math.min(n - 1, j + k); b++) for (let a = Math.max(0, i - k); a <= Math.min(n - 1, i + k); a++) sum += w[b * n + a];
    if (sum > best) { best = sum; bi = i; bj = j; }
  }
  const cx = -rayon + bi * pas, cy = -rayon + bj * pas; let sx = 0, sy = 0, sw = 0, s30 = 0;
  for (let j = 0; j < n; j++) for (let i = 0; i < n; i++) {
    const x = -rayon + i * pas, y = -rayon + j * pas, d = Math.hypot(x - cx, y - cy);
    if (d <= 25) { sx += w[j * n + i] * x; sy += w[j * n + i] * y; sw += w[j * n + i]; }
    if (d <= 30) s30 += w[j * n + i];
  }
  const x = sx / sw, y = sy / sw, dep = Math.hypot(x, y);
  if (dep < 10) return null;
  const classe = t.classes[Math.round((y + rayon) / pas) * n + Math.round((x + rayon) / pas)] as Classe;
  return { x: est.x + x, y: est.y + y, deplaceM: Math.round(dep), capDeg: Math.round(((Math.atan2(x, y) * 180) / Math.PI + 360) % 360), classe, part: Math.round((100 * s30) / total) / 100 };
}
