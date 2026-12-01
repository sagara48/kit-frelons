/* Estimation du nid par fusion de toutes les sources (relevements, points, anneaux d'aller-retour) et distance
 * d'apres le temps d'aller-retour. Port exact de appli/src/calc/estim.ts (memes constantes, memes resultats). */
#include "toit_app.h"
#include <stdlib.h>
#include <string.h>

#define MAXL 200
#define MAXP 32
#define MAXR 8

fres_t est_fuse(const eline_t *L, int nl, const epoint_t *P, int np, const ering_t *R, int nr)
{
	fres_t fail = { 0 };
	if (nr > MAXR) nr = MAXR;
	if (nl + np + nr == 0 || nl > MAXL || np > MAXP) return fail;
	double la0 = np ? P[0].lat : nl ? L[0].lat : R[0].lat, lo0 = np ? P[0].lon : nl ? L[0].lon : R[0].lon, kx = kx_of(la0);
	static double grx[MAXR], gry[MAXR], lx[MAXL], ly[MAXL], lsin[MAXL], lcos[MAXL], ltan[MAXL], px[MAXP], py[MAXP];
	for (int i = 0; i < nr; i++) { grx[i] = (R[i].lon - lo0) * kx; gry[i] = (R[i].lat - la0) * KY; }
	for (int i = 0; i < nl; i++) {
		lx[i] = (L[i].lon - lo0) * kx; ly[i] = (L[i].lat - la0) * KY;
		double a = L[i].deg * D2R; lsin[i] = sin(a); lcos[i] = cos(a); ltan[i] = tan(L[i].sig_deg * D2R);
	}
	for (int i = 0; i < np; i++) { px[i] = (P[i].lon - lo0) * kx; py[i] = (P[i].lat - la0) * KY; }

#define COST(X, Y, OUT) do { double _x = (X), _y = (Y), _c = 0; \
	for (int i = 0; i < nr; i++) { double d = hypot(_x - grx[i], _y - gry[i]); double e = (d - R[i].r) / fmax(R[i].sig, 10); _c += R[i].w * fmin(e * e, 9); } \
	for (int i = 0; i < nl; i++) { double dx = _x - lx[i], dy = _y - ly[i], along = dx * lsin[i] + dy * lcos[i], perp = dx * lcos[i] - dy * lsin[i], t; \
		if (along < -20) t = 9; else { double sg = fmax(15, fabs(along) * ltan[i]); t = fmin(perp * perp / (sg * sg), 9); } _c += L[i].w * t; } \
	for (int i = 0; i < np; i++) { double dx = _x - px[i], dy = _y - py[i], e = fmax(P[i].err, 3); _c += P[i].w * fmin((dx * dx + dy * dy) / (e * e) * 4, 25); } \
	OUT = _c; } while (0)

	/* assez d'information ? un point, ou deux relevements croises a plus de 15 deg */
	bool crossed = false;
	for (int i = 0; i < nl && !crossed; i++)
		for (int j = i + 1; j < nl; j++) if (fabs(sin((L[i].deg - L[j].deg) * D2R)) > 0.26) { crossed = true; break; }
	if (np == 0 && !crossed && !(nr >= 1 && nl >= 1) && nr < 2) return fail;

	/* zone de recherche : points + intersections de relevements, +-200 m */
	double xmin = 1e9, xmax = -1e9, ymin = 1e9, ymax = -1e9; int ns = 0;
#define SEED(X, Y) do { double _a = (X), _b = (Y); if (fabs(_a) < 3000 && fabs(_b) < 3000) { \
	xmin = fmin(xmin, _a); xmax = fmax(xmax, _a); ymin = fmin(ymin, _b); ymax = fmax(ymax, _b); ns++; } } while (0)
	for (int i = 0; i < np; i++) SEED(px[i], py[i]);
	int step = nl > 40 ? nl / 40 : 1;
	for (int i = 0; i < nl; i += step)
		for (int j = i + step; j < nl; j += step) {
			double ux = lsin[i], uy = lcos[i], vx = lsin[j], vy = lcos[j];
			double det = ux * -vy - uy * -vx;
			if (fabs(det) < 0.26) continue;
			double bx = lx[j] - lx[i], by = ly[j] - ly[i];
			double t = (bx * -vy - by * -vx) / det, u = (ux * by - uy * bx) / det;
			if (t > 0 && u > 0) SEED(lx[i] + t * ux, ly[i] + t * uy);
		}
	for (int i = 0; i < nr; i++) { SEED(grx[i] - R[i].r, gry[i] - R[i].r); SEED(grx[i] + R[i].r, gry[i] + R[i].r); }
	if (!ns) return fail;
	xmin -= 200; xmax += 200; ymin -= 200; ymax += 200;
	double W = xmax - xmin, H = ymax - ymin, cs = fmax(4, fmax(W, H) / 120);
	int nx = (int)floor(W / cs) + 1, ny = (int)floor(H / cs) + 1;
	float *grid = malloc(sizeof(float) * nx * ny);
	if (!grid) return fail;
	double best = 1e30; int bi = 0, bj = 0;
	for (int j = 0; j < ny; j++)
		for (int i = 0; i < nx; i++) {
			double c; COST(xmin + i * cs, ymin + j * cs, c);
			grid[j * nx + i] = (float)c;
			if (c < best) { best = c; bi = i; bj = j; }
		}
	double fx = xmin + bi * cs, fy = ymin + bj * cs, fb = best;
	for (double dy = -cs; dy <= cs; dy += 1)
		for (double dx = -cs; dx <= cs; dx += 1) {
			double c; COST(xmin + bi * cs + dx, ymin + bj * cs + dy, c);
			if (c < fb) { fb = c; fx = xmin + bi * cs + dx; fy = ymin + bj * cs + dy; }
		}
	/* incertitude : zone ou le cout depasse le minimum de moins de 6 (95 %, 2 parametres) */
	int inreg = 0; double far2 = 0;
	for (int j = 0; j < ny; j++)
		for (int i = 0; i < nx; i++)
			if (grid[j * nx + i] - fb < 6) {
				inreg++;
				double ddx = xmin + i * cs - fx, ddy = ymin + j * cs - fy;
				far2 = fmax(far2, ddx * ddx + ddy * ddy);
			}
	free(grid);
	double err = fmax(sqrt(inreg * cs * cs / M_PI), 0.85 * sqrt(far2));
	if (inreg <= 9) {
		inreg = 0; far2 = 0;
		for (double dy = -2 * cs; dy <= 2 * cs; dy += 1)
			for (double dx = -2 * cs; dx <= 2 * cs; dx += 1) {
				double c; COST(fx + dx, fy + dy, c);
				if (c - fb < 6) { inreg++; far2 = fmax(far2, dx * dx + dy * dy); }
			}
		err = fmax(sqrt(inreg / M_PI), 0.85 * sqrt(far2));
	}
	if (err < 3) err = 3;
	return (fres_t){ true, la0 + fy / KY, lo0 + fx / kx, (float)err };
}

/* temps d'aller-retour a l'appat -> distance du nid */
static int cmpu(const void *a, const void *b) { return (int)*(const uint16_t *)a - (int)*(const uint16_t *)b; }
bool est_roundtrip(const uint16_t *trips_s, int n, float v, float p, rtres_t *out)
{
	uint16_t t[32]; int m = 0;
	for (int i = 0; i < n && m < 32; i++) if (trips_s[i] >= 40 && trips_s[i] <= 2400) t[m++] = trips_s[i];   /* 40 s .. 40 min */
	memset(out, 0, sizeof *out);
	if (!m) return false;
	qsort(t, m, sizeof t[0], cmpu);
	int k = 0;
	if (m >= 3) for (k = 0; k < m - 1; k++) if (t[k + 1] <= t[k] * 1.3) break;
	if (k >= m - 1) k = 0;
	int tm = t[k];
	double fly = fmax(tm - p, 10), r = v * fly / 2, sv = 0.2 * r, sp = v * 30 / 2;
	double sig = sqrt(sv * sv + sp * sp);
	if (m == 1) sig *= 1.5; else if (m >= 3) sig *= 0.85;
	*out = (rtres_t){ true, (float)r, (float)fmax(sig, 25), m, tm };
	return true;
}
