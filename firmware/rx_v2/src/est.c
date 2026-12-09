/* Nid estime en marchant : grille de positions candidates (61 x 61 cases de 20 m, soit 600 m de chaque cote). Elle
 * part de la premiere mesure et suit le marcheur : des qu'il s'eloigne de plus de 300 m de son centre, elle est
 * recentree sur lui et reconstruite a partir des mesures gardees (les 600 dernieres), une par dixieme de seconde.
 * Pendant la reconstruction, la derniere estimation reste affichee.
 * Modele du niveau : N = P1m - 10 n log10(d) - 6 (1 - cos t) ; n = exposant du terrain (nexp, appris par l'appli),
 * t = ecart entre le cap de l'antenne (boussole) et la direction de la case (12 dB de l'avant a l'arriere ; terme omis
 * si la boussole manque, mesure ignoree si elle est perturbee). Pour chaque case on
 * garde les sommes des residus r = N + 10 n log10(d) ; P1m s'en deduit (moyenne, bornee a [-75, -35] dBm, ou a +-6 dB
 * de la valeur etalonnee du tag) et l'ecart quadratique dit si la case explique les mesures. Vraisemblance exp(-e / 2 s^2), s = bruit
 * estime (au moins 6 dB) ; position = moyenne ponderee, erreur = ecart-type de la zone. Comme nid3D de l'appli, en 2D.
 * Une mesure toutes les 2 s au plus (moyenne des trames), seulement apres 3 m de marche. Ligne « est » toutes les 5 s. */
#include "porta.h"
#include <math.h>
#include <string.h>

#define G 61
#define PAS 20.0f
#define DECALE 300.0f                                    /* ecart du marcheur au centre de la grille qui la fait recentrer (m) */
#define NM 600                                           /* mesures gardees : 40 min de marche a 1 m/s */
#define LOIN 16000.0f                                    /* au-dela (m depuis la premiere mesure), le codage ne suit plus */
est_t g_est;
static float S1[G][G], S2[G][G];                         /* sommes des residus et de leurs carres, par case */
static int N;                                            /* mesures entrees dans la grille */
static bool init; static double la0, lo0, kx;            /* premiere mesure : origine des distances */
static float cx, cy;                                     /* centre de la grille (m depuis l'origine, multiple de PAS) */
/* Mesures gardees, telles qu'elles entrent dans la grille : position en demi-metres depuis l'origine, niveau en
 * demi-dB au-dessus de -128 dBm, cap de l'antenne par pas de 1,5 deg (255 : inconnu). */
typedef struct { int16_t x, y; uint8_t niv, cap; } mesure_t;
static mesure_t M[NM]; static int nm;
static int fait;                                         /* mesures gardees deja dans la grille ; moins que nm : reconstruction en cours */
static int tag_est = -1; static float p1m_tag;
static float acc, acc_s, acc_c; static int nacc, ncap; static int64_t dern_mes;
static double dern_lat, dern_lon; static bool dern_ok;

void est_raz(void)
{
	init = false; g_est = (est_t){ 0 }; nacc = ncap = 0; acc = acc_s = acc_c = 0; dern_ok = false; N = 0;
	nm = fait = 0; cx = cy = 0;
	memset(S1, 0, sizeof S1); memset(S2, 0, sizeof S2);
}

/* une mesure gardee entre dans la grille */
static void appliquer(const mesure_t *m)
{
	float ox = m->x * 0.5f, oy = m->y * 0.5f, niv = m->niv * 0.5f - 128, k = 10 * g_cfg.nexp;
	bool dir = m->cap != 255;                               /* sinon : antenne sans direction connue */
	float sh = dir ? sinf(m->cap * 1.5f * 0.0174533f) : 0, ch = dir ? cosf(m->cap * 1.5f * 0.0174533f) : 0;
	for (int i = 0; i < G; i++) for (int j = 0; j < G; j++) {
		float x = cx + (i - G / 2) * PAS, y = cy + (j - G / 2) * PAS, dx = x - ox, dy = y - oy, d = hypotf(dx, dy);
		if (d < 3) d = 3;
		float r = niv + k * log10f(d);
		if (dir) r += 6 * (1 - (dx * sh + dy * ch) / d);     /* perte de l'antenne hors de son axe */
		S1[i][j] += r; S2[i][j] += r * r;
	}
	N++;
}
/* Garde la mesure. Memoire pleine : le quart le plus ancien est oublie (ces mesures restent dans la grille en cours,
 * elles manqueront seulement a la prochaine reconstruction). cap < 0 : antenne sans direction connue. */
static void garder(float ox, float oy, float niv, float cap)
{
	if (nm == NM) {
		memmove(M, M + NM / 4, sizeof M[0] * (NM - NM / 4));
		nm -= NM / 4; fait = fait > NM / 4 ? fait - NM / 4 : 0;
	}
	float v = (niv + 128) * 2;
	M[nm++] = (mesure_t){ (int16_t)lrintf(ox * 2), (int16_t)lrintf(oy * 2), (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : lrintf(v)),
			      cap < 0 ? 255 : (uint8_t)((int)lrintf(cap / 1.5f) % 240) };
}
/* A appeler dix fois par seconde : pendant une reconstruction, fait entrer dans la grille une mesure gardee a la fois
 * (de l'ordre de 20 ms de calcul chacune, estime), pour ne pas arreter la boucle principale. */
void est_pas(void)
{
	if (!init || fait >= nm) return;
	appliquer(&M[fait++]);
	if (fait == nm) g_est.n = N;
}

/* ecart quadratique de la case avec le meilleur P1m admissible */
static float ecart_case(int i, int j)
{
	/* P1m libre entre -75 et -35 dBm ; s'il est etalonne, libre a +-6 dB pres (antenne tenue a la main, vegetation) */
	float p = S1[i][j] / N, lo = p1m_tag ? p1m_tag - 6 : -75, hi = p1m_tag ? p1m_tag + 6 : -35;
	if (p < lo) p = lo;
	if (p > hi) p = hi;
	float e = S2[i][j] - 2 * p * S1[i][j] + N * p * p;
	return e < 0 ? 0 : e;
}

void est_mesure(double lat, double lon, float niveau, float p1m)
{
	if (g_cfg.tag != tag_est) { est_raz(); tag_est = g_cfg.tag; }
	if (!gps_frais() || g_gps.hdop > 5) return;
	if (g_cmp == 1) return;                                     /* boussole perturbee (metal proche) : mesure ecartee */
	acc += niveau; nacc++;
	if (g_cap >= 0 && g_cmp == 0) { acc_s += sinf(g_cap * 0.0174533f); acc_c += cosf(g_cap * 0.0174533f); ncap++; }
	if (k_uptime_get() - dern_mes < 2000) return;
	dern_mes = k_uptime_get();
	float niv = acc / nacc;
	/* cap moyen de l'antenne pendant ces 2 s, s'il est connu tout du long et assez stable */
	float cap = -1, rr = ncap ? hypotf(acc_s, acc_c) / ncap : 0;
	if (ncap == nacc && rr > 0.8f) cap = fmodf(atan2f(acc_s, acc_c) * 57.29578f + 360, 360);
	acc = acc_s = acc_c = 0; nacc = ncap = 0;
	if (!init) { la0 = lat; lo0 = lon; kx = 111320.0 * cos(lat * 0.017453292519943295); init = true; }
	p1m_tag = p1m;
	if (dern_ok) {
		float d = distance_m(dern_lat, dern_lon, lat, lon);
		if (d < 3) return;                                     /* sur place : une seule mesure par endroit */
		if (d < 200) g_est.marche += d;
	}
	dern_lat = lat; dern_lon = lon; dern_ok = true;
	float ox = (float)((lon - lo0) * kx), oy = (float)((lat - la0) * 110540.0);
	if (fabsf(ox) > LOIN || fabsf(oy) > LOIN) { est_raz(); return; }   /* tres loin du depart : l'estimation repart d'ici */
	garder(ox, oy, niv, cap);
	if (fabsf(ox - cx) > DECALE || fabsf(oy - cy) > DECALE) {
		/* le marcheur s'eloigne du centre : la grille est recentree sur lui (sur une case, pour que les cases communes
		 * gardent leur place) et reconstruite par est_pas() */
		cx = roundf(ox / PAS) * PAS; cy = roundf(oy / PAS) * PAS;
		memset(S1, 0, sizeof S1); memset(S2, 0, sizeof S2); N = 0; fait = 0;
	} else if (fait == nm - 1) { appliquer(&M[fait++]); g_est.n = N; }   /* pas de reconstruction en cours : elle entre tout de suite */
}

void est_tick(void)
{
	static int n;
	if (!init || fait < nm || N < 3 || ++n % 5) return;         /* pendant une reconstruction, l'estimation precedente reste */
	float emin = 1e30f; int bi = 0, bj = 0;
	for (int i = 0; i < G; i++) for (int j = 0; j < G; j++) { float e = ecart_case(i, j); if (e < emin) { emin = e; bi = i; bj = j; } }
	/* bruit estime d'apres le meilleur ajustement (au moins 6 dB) : la zone retenue suit la qualite reelle des mesures */
	float s2 = emin / (N > 4 ? N - 3 : 1); if (s2 < 36) s2 = 36;
	/* position : meilleure case, affinee par la moyenne ponderee de ses voisines (5 x 5) ;
	 * erreur : distance maximale des cases encore plausibles (ecart < 6 s^2, environ 95 %), comme nid3D de l'appli */
	double sw = 0, mx = 0, my = 0;
	for (int i = bi - 2; i <= bi + 2; i++) for (int j = bj - 2; j <= bj + 2; j++) {
		if (i < 0 || j < 0 || i >= G || j >= G) continue;
		double q = exp(-(ecart_case(i, j) - emin) / (2 * s2));
		sw += q; mx += q * (double)((i - G / 2) * PAS); my += q * (double)((j - G / 2) * PAS);
	}
	mx /= sw; my /= sw;
	float err = PAS;
	for (int i = 0; i < G; i++) for (int j = 0; j < G; j++) if ((ecart_case(i, j) - emin) / s2 < 6) {
		float d = hypotf((i - G / 2) * PAS - (float)mx, (j - G / 2) * PAS - (float)my);
		if (d > err) err = d;
	}
	bool bord = bi == 0 || bj == 0 || bi == G - 1 || bj == G - 1;
	g_est.lat = la0 + ((double)cy + my) / 110540.0; g_est.lon = lo0 + ((double)cx + mx) / kx; g_est.err = err;
	g_est.ok = N >= 15 && g_est.marche >= 50 && err < 80 && !bord;
	float p = S1[bi][bj] / N;
	lien_printf("{\"type\":\"est\",\"tag\":%d,\"lat\":%.7f,\"lon\":%.7f,\"err\":%.0f,\"ok\":%d,\"n\":%d,\"marche\":%.0f,\"p1m\":%.0f}",
		    tag_est, g_est.lat, g_est.lon, (double)g_est.err, g_est.ok, g_est.n, (double)g_est.marche, (double)p);
	static bool diffuse;
	if (g_est.ok && !diffuse) { diffuse = true; fp_diffuser((uint8_t)tag_est, g_est.lat, g_est.lon, g_est.err); }
	if (!g_est.ok) diffuse = false;
}
