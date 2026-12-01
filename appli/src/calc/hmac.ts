/** SHA-256 et HMAC-SHA-256 en TypeScript pur (mêmes résultats que commun_secu/sha256.c des firmwares, vérifiés contre
 *  node:crypto dans scripts/test_services.ts). Sert à l'authentification du téléphone auprès du toit et du portatif. */
const K = new Uint32Array([
  0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
  0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
  0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
  0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
  0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
  0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2]);
const ror = (x: number, n: number) => (x >>> n) | (x << (32 - n));

export function sha256(d: Uint8Array): Uint8Array {
  const l = d.length, nb = ((l + 9 + 63) >> 6) << 6;
  const m = new Uint8Array(nb); m.set(d); m[l] = 0x80;
  const bits = l * 8; const dv = new DataView(m.buffer);
  dv.setUint32(nb - 8, Math.floor(bits / 0x100000000)); dv.setUint32(nb - 4, bits >>> 0);
  const h = new Uint32Array([0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19]);
  const w = new Uint32Array(64);
  for (let o = 0; o < nb; o += 64) {
    for (let i = 0; i < 16; i++) w[i] = dv.getUint32(o + 4 * i);
    for (let i = 16; i < 64; i++) {
      const s0 = ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ (w[i - 15] >>> 3), s1 = ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ (w[i - 2] >>> 10);
      w[i] = (w[i - 16] + s0 + w[i - 7] + s1) >>> 0;
    }
    let [a, b, c, e0, e, f, g, hh] = h;
    for (let i = 0; i < 64; i++) {
      const t1 = (hh + (ror(e, 6) ^ ror(e, 11) ^ ror(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i]) >>> 0;
      const t2 = ((ror(a, 2) ^ ror(a, 13) ^ ror(a, 22)) + ((a & b) ^ (a & c) ^ (b & c))) >>> 0;
      hh = g; g = f; f = e; e = (e0 + t1) >>> 0; e0 = c; c = b; b = a; a = (t1 + t2) >>> 0;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += e0; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
  }
  const out = new Uint8Array(32); const ov = new DataView(out.buffer);
  for (let i = 0; i < 8; i++) ov.setUint32(4 * i, h[i]);
  return out;
}

export function hmacSha256(cle: Uint8Array, msg: Uint8Array): Uint8Array {
  let k = cle.length > 64 ? sha256(cle) : cle;
  const kk = new Uint8Array(64); kk.set(k); k = kk;
  const ip = new Uint8Array(64 + msg.length), op = new Uint8Array(64 + 32);
  for (let i = 0; i < 64; i++) { ip[i] = k[i] ^ 0x36; op[i] = k[i] ^ 0x5c; }
  ip.set(msg, 64); op.set(sha256(ip), 64);
  return sha256(op);
}

export const utf8 = (s: string) => new TextEncoder().encode(s);
export const versHex = (d: Uint8Array) => Array.from(d, (b) => b.toString(16).padStart(2, '0')).join('');
export const deHex = (h: string) => new Uint8Array((h.match(/../g) ?? []).map((x) => parseInt(x, 16)));

/** Code du kit : lettres et chiffres seulement, en majuscules (tirets et espaces ignorés), comme l'écran de la voiture. */
export const normaliserCode = (c: string) => c.toUpperCase().replace(/[^A-Z0-9]/g, '');
/** Code acceptable : 16 caractères au moins après normalisation (80 bits pour un code tiré par l'appli). */
export const codeValide = (c: string) => normaliserCode(c).length >= 16 && normaliserCode(c).length <= 39;
/** Clé du kit (32 octets) tirée du code : SHA-256("frelons-kit:" + code normalisé). */
export const cleDuCode = (c: string) => sha256(utf8(`frelons-kit:${normaliserCode(c)}`));
/** Réponse au défi d'un appareil : 16 premiers octets de HMAC-SHA-256(clé, défi), en hexadécimal. */
export const reponseDefi = (cle: Uint8Array, defiHex: string) => versHex(hmacSha256(cle, deHex(defiHex)).slice(0, 16));
/** Mise en forme d'un code : XXXX-XXXX-XXXX-XXXX. */
export const formaterCode = (c: string) => (normaliserCode(c).match(/.{1,4}/g) ?? []).join('-');

/** Lignes de sécurité des appareils (secu.c) : défi, résultats. null si ce n'en est pas une. */
export type LigneSecu = { defi: string; cle: boolean; ok: boolean } | { quoi: 'AUTH' | 'CLE' | 'MAJOK'; val: string };
export function lireLigneSecu(l: string): LigneSecu | null {
  let m = /^A,([0-9a-f]{32}),([01]),([01])$/.exec(l);
  if (m) return { defi: m[1], cle: m[2] === '1', ok: m[3] === '1' };
  m = /^K,(AUTH|CLE|MAJOK),(\w+)$/.exec(l);
  if (m) return { quoi: m[1] as 'AUTH', val: m[2] };
  if (l.startsWith('{"type":"defi"') || l.startsWith('{"type":"secu"')) {
    try {
      const j = JSON.parse(l) as Record<string, unknown>;
      if (j.type === 'defi' && typeof j.n === 'string' && /^[0-9a-f]{32}$/.test(j.n)) return { defi: j.n, cle: j.cle === 1, ok: j.ok === 1 };
      for (const q of ['AUTH', 'CLE', 'MAJOK'] as const) if (typeof j[q] === 'string') return { quoi: q, val: j[q] as string };
    } catch { return null; }
  }
  return null;
}
