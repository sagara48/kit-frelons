/* Nid estime en marchant : filtre a particules sur (position du nid, niveau a 1 m). Modele du niveau :
 * N = P1m - 10 n log10(d), bruit 6 dB ; n = exposant du terrain (nexp, appris par l'appli). Une mesure toutes les 2 s
 * au plus (moyenne des trames), position GPS de l'observateur. Ligne « est » toutes les 5 s. */
#include "porta.h"
#include <zephyr/random/random.h>
#include <math.h>
#include <string.h>

#define NP 400
#define SIG_DB 6.0f
est_t g_est;
typedef struct { float x, y, p, w; } part_t;
static part_t P[NP], Q[NP];
static bool init; static double la0, lo0, kx;
static int tag_est = -1;
static float acc; static int nacc; static int64_t dern_mes;
static double dern_lat, dern_lon; static bool dern_ok;
static uint32_t gr;

static uint32_t alea(void) { gr ^= gr << 13; gr ^= gr >> 17; gr ^= gr << 5; return gr; }
static float u01(void) { return (alea() >> 8) * (1.0f / 16777216.0f); }
static float gauss(void) { float a = u01() + 1e-7f, b = u01(); return sqrtf(-2 * logf(a)) * cosf(6.2831853f * b); }

void est_raz(void)
{
	init = false; g_est = (est_t){ 0 }; nacc = 0; acc = 0; dern_ok = false;
}

static void demarrer(double lat, double lon, float p1m)
{
	if (!gr) gr = sys_rand32_get() | 1;
	la0 = lat; lo0 = lon; kx = 111320.0 * cos(lat * 0.017453292519943295);
	for (int i = 0; i < NP; i++) {
		float r = 600 * sqrtf(u01()), a = 6.2831853f * u01();
		P[i].x = r * sinf(a); P[i].y = r * cosf(a);
		P[i].p = p1m ? p1m + 3 * gauss() : -70 + 30 * u01();
		P[i].w = 1.0f / NP;
	}
	init = true;
}

static void appliquer(double lat, double lon, float niv)
{
	float ox = (float)((lon - lo0) * kx), oy = (float)((lat - la0) * 110540.0), n = g_cfg.nexp, s = 0;
	for (int i = 0; i < NP; i++) {
		float d = hypotf(P[i].x - ox, P[i].y - oy); if (d < 1) d = 1;
		float e = (niv - (P[i].p - 10 * n * log10f(d))) / SIG_DB;
		P[i].w *= expf(-0.5f * e * e) + 1e-6f;                 /* plancher : une mesure aberrante ne tue pas tout */
		s += P[i].w;
	}
	if (s <= 0) { demarrer(lat, lon, 0); return; }
	float ess = 0;
	for (int i = 0; i < NP; i++) { P[i].w /= s; ess += P[i].w * P[i].w; }
	if (1 / ess < NP / 2) {                                    /* reechantillonnage systematique + agitation */
		float pas = 1.0f / NP, u = u01() * pas, c = P[0].w; int j = 0;
		for (int i = 0; i < NP; i++) {
			while (u > c && j < NP - 1) c += P[++j].w;
			Q[i] = P[j]; Q[i].x += 4 * gauss(); Q[i].y += 4 * gauss(); Q[i].p += 0.5f * gauss(); Q[i].w = pas;
			u += pas;
		}
		memcpy(P, Q, sizeof P);
	}
	g_est.n++;
}

void est_mesure(double lat, double lon, float niveau, float p1m)
{
	if (g_cfg.tag != tag_est) { est_raz(); tag_est = g_cfg.tag; }
	if (!gps_frais() || g_gps.hdop > 5) return;
	acc += niveau; nacc++;
	if (k_uptime_get() - dern_mes < 2000) return;
	dern_mes = k_uptime_get();
	float niv = acc / nacc; acc = 0; nacc = 0;
	if (!init) demarrer(lat, lon, p1m);
	if (dern_ok) {
		float d = distance_m(dern_lat, dern_lon, lat, lon);
		if (d < 3) return;                                     /* sur place : une seule mesure par endroit */
		if (d < 200) g_est.marche += d;
	}
	dern_lat = lat; dern_lon = lon; dern_ok = true;
	appliquer(lat, lon, niv);
}

void est_tick(void)
{
	static int n;
	if (!init || ++n % 5) return;
	double mx = 0, my = 0, mp = 0;
	for (int i = 0; i < NP; i++) { mx += (double)(P[i].w * P[i].x); my += (double)(P[i].w * P[i].y); mp += (double)(P[i].w * P[i].p); }
	double v = 0;
	for (int i = 0; i < NP; i++) { double w = P[i].w; mx += w * (double)P[i].x; my += w * (double)P[i].y; mp += w * (double)P[i].p; }
	g_est.lat = la0 + my / 110540.0; g_est.lon = lo0 + mx / kx; g_est.err = (float)sqrt(v);
	g_est.ok = g_est.n >= 15 && g_est.marche >= 50 && g_est.err < 150;
	lien_printf("{\"type\":\"est\",\"tag\":%d,\"lat\":%.7f,\"lon\":%.7f,\"err\":%.0f,\"ok\":%d,\"n\":%d,\"marche\":%.0f,\"p1m\":%.0f}",
		    tag_est, g_est.lat, g_est.lon, (double)g_est.err, g_est.ok, g_est.n, (double)g_est.marche, mp);
	static bool diffuse;
	if (g_est.ok && !diffuse) { diffuse = true; fp_diffuser((uint8_t)tag_est, g_est.lat, g_est.lon, g_est.err); }
	if (!g_est.ok) diffuse = false;
}
