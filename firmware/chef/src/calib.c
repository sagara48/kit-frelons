/* Etalonnage des voies : le tag est pose au sol (« calpos » memorise la position de la voiture), la voiture tourne
 * autour (« cal <tag> ») puis « calfin » calcule l'orientation (fwd), l'ouverture (beam) et les gains des 4 voies.
 * Pour chaque trame on connait la direction vraie du tag vue de la voiture ; on cherche les reglages qui expliquent
 * le mieux les niveaux mesures (modele de releve.c, ecart A propre a chaque trame), puis on mesure l'erreur obtenue. */
#include "chef.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define MAXT 600
#define D2R 0.017453292f
typedef struct { float phi; int8_t r[NV]; } tr_t;
static tr_t *T; static int nt = -1;
static double tag_lat, tag_lon; static bool pos_ok; static uint8_t tag_cal;
static int64_t dern_ms;
static int ncal;                                           /* trames figees pour le calcul (calib_fin) */

void calib_pos(void)
{
	if (!g_gps.fix) { lien_printf("K,ERR,pas de GPS"); return; }
	tag_lat = g_gps.lat; tag_lon = g_gps.lon; pos_ok = true;
	lien_printf("K,POS");
}
int calib_debut(uint8_t tag)
{
	if (!pos_ok) { lien_printf("K,ERR,position du tag inconnue (calpos)"); return -1; }
	if (!T) T = k_malloc(sizeof(tr_t) * MAXT);
	if (!T) { lien_printf("K,ERR,memoire"); return -1; }
	nt = 0; tag_cal = tag;
	lien_printf("K,GO");
	return 0;
}
int calib_n(void) { return nt; }

void calib_mesure(uint8_t tag, const float r[NV])
{
	if (nt < 0 || tag != tag_cal || nt >= MAXT) return;
	gps_t *g = &g_gps;
	if (!g->fix || g->cap < 0 || g->kmh < g_cfg.vmin || k_uptime_get() - g->vu_ms > 2000) return;
	if (k_uptime_get() - dern_ms < 400) return;
	double kx = 111320.0 * cos(g->lat * 0.017453292519943295), dy = (tag_lat - g->lat) * 110540.0, dx = (tag_lon - g->lon) * kx;
	if (hypot(dx, dy) < 10) return;                           /* trop pres : direction mal definie */
	float b = atan2f(dx, dy) / D2R, phi = fmodf(b - g->cap + 720, 360);
	int n = 0; tr_t *t = &T[nt];
	for (int i = 0; i < NV; i++) { t->r[i] = r[i] > -127 ? (int8_t)r[i] : -128; n += t->r[i] > -128; }
	if (n < 2) return;
	t->phi = phi; nt++; dern_ms = k_uptime_get();
}

static float modele(float d, float beam) { float x = 2 * d / beam, p = -3 * x * x; return p < -25 ? -25 : p; }
static float ecart(float a, float b) { return fmodf(a - b + 540.f, 360.f) - 180.f; }

/* cout d'un couple (fwd, beam) ; calcule les gains (moyenne nulle) par 3 passes alternees */
static float cout(float fwd, float beam, float g[NV])
{
	for (int i = 0; i < NV; i++) g[i] = 0;
	float e = 0;
	for (int pass = 0; pass < 3; pass++) {
		float sg[NV] = { 0 }; int ng[NV] = { 0 }; e = 0;
		for (int k = 0; k < ncal; k++) {
			tr_t *t = &T[k]; float s = 0; int n = 0, m[NV];
			float p[NV];
			for (int i = 0; i < NV; i++) { m[i] = t->r[i] > -128; p[i] = modele(ecart(t->phi, fwd + 90 * i), beam); if (m[i]) { s += t->r[i] - g[i] - p[i]; n++; } }
			float A = s / n;
			for (int i = 0; i < NV; i++) if (m[i]) { float d = t->r[i] - A - p[i]; sg[i] += d; ng[i]++; float rr = d - g[i]; e += rr * rr; }
		}
		float moy = 0; int c = 0;
		for (int i = 0; i < NV; i++) if (ng[i]) { g[i] = sg[i] / ng[i]; moy += g[i]; c++; }
		if (c) for (int i = 0; i < NV; i++) g[i] -= moy / c;
	}
	return e;
}
void calib_fin(void)
{
	int n = nt;
	if (n < 0) { lien_printf("K,ERR,pas d'etalonnage en cours"); return; }
	nt = -1;
	if (n < 40) { lien_printf("K,ERR,trop peu de trames (%d)", n); return; }
	ncal = n;
	float best = 1e30f, bf = g_cfg.fwd, bb = g_cfg.beam, g[NV], bg[NV] = { 0 };
	for (float f = 0; f < 360; f += 4) for (float b = 40; b <= 120; b += 10) {
		float c = cout(f, b, g); if (c < best) { best = c; bf = f; bb = b; memcpy(bg, g, sizeof g); }
	}
	for (float f = bf - 4; f <= bf + 4; f += 1) for (float b = bb - 10; b <= bb + 10; b += 2.5f) {
		if (b < 30) continue;
		float c = cout(f, b, g); if (c < best) { best = c; bf = f; bb = b; memcpy(bg, g, sizeof g); }
	}
	/* erreur obtenue avec les nouveaux reglages */
	cfg_t sauve = g_cfg;
	g_cfg.fwd = fmodf(bf + 360, 360); g_cfg.beam = bb; memcpy(g_cfg.gain, bg, sizeof bg);
	double se = 0; int ne = 0;
	for (int k = 0; k < n; k++) {
		float r[NV], q; for (int i = 0; i < NV; i++) r[i] = T[k].r[i];
		float a = angle_relatif(r, &q);
		if (a >= 0) { float d = ecart(a, T[k].phi); se += (double)(d * d); ne++; }
	}
	nt = -1;
	float err = ne ? sqrtf(se / ne) : 999;
	if (err > 60) { g_cfg = sauve; lien_printf("K,ERR,etalonnage incoherent (erreur %.0f deg), reglages conserves", (double)err); return; }
	cfg_save();
	lien_printf("K,%.0f,%.0f,%.1f,%.1f,%.1f,%.1f,%.0f,%d", (double)g_cfg.fwd, (double)g_cfg.beam, (double)g_cfg.gain[0], (double)g_cfg.gain[1],
		    (double)g_cfg.gain[2], (double)g_cfg.gain[3], (double)err, n);
}
