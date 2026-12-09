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
 * Une mesure toutes les 2 s au plus (moyenne des trames), seulement apres 3 m de marche. Ligne « est » toutes les 5 s.
 *
 * Trames manquees. Pres de la limite de portee, seules les trames les plus fortes sont recues : leur moyenne depasse
 * le niveau reel, le tag parait plus pres qu'il n'est, et ces mesures tirent le nid vers le marcheur. Le compteur des
 * trames (un par groupe de trois canaux) dit combien de groupes le tag a emis : la part recue donne la correction.
 * Si seule la part p la plus forte d'une loi normale d'ecart-type s passe, sa moyenne depasse la vraie de
 * s f(z) / p, avec z le seuil tel que p = 1 - F(z) (f, F : densite et repartition de la loi normale).
 *   - s = 6 dB : dispersion supposee des trames d'un meme endroit (a mesurer sur le terrain, trames brutes « f ») ;
 *   - p : trames recues par groupe emis, sur les 18 derniers groupes (9 s). A fort signal le portatif, qui ecoute un
 *     canal a la fois, recoit en moyenne une trame par groupe ; 0,62 quand le tag est en recherche a cadence double
 *     (4 groupes par seconde ; essai_portatif.c le recalcule d'apres le plan du tag) ;
 *   - au-dessus de -72 dBm aucune correction, et la correction entiere seulement sous -80 dBm : a fort niveau, des
 *     trames qui manquent ont une autre cause (radio occupee par un ordre ou par le telephone, brouillage).
 * Peser moins ces mesures au lieu de les corriger ne sert presque a rien : loin du nid, elles le sont toutes. */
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
#define HIST 18                                          /* groupes de trames observes */
#ifndef DISPERSION
#define DISPERSION 6.0f                                  /* dB ; 0 : pas de correction (essais : pour comparer) */
#endif
static uint8_t recu[HIST];                               /* trames recues dans chacun des derniers groupes emis */
static int hn, hi;                                       /* groupes connus, place du dernier */
static uint8_t seq_d; static int64_t seq_ms; static bool seq_ok;   /* derniere trame : compteur, instant */
static int grp_fen;                                      /* groupes emis depuis la mesure precedente */
static double dern_lat, dern_lon; static bool dern_ok;

void est_raz(void)
{
	init = false; g_est = (est_t){ 0 }; nacc = ncap = 0; acc = acc_s = acc_c = 0; dern_ok = false; N = 0;
	nm = fait = 0; cx = cy = 0;
	hn = hi = grp_fen = 0; seq_ok = false; memset(recu, 0, sizeof recu);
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

/* ---------- trames manquees ---------- */
static void groupe(uint8_t trames) { hi = (hi + 1) % HIST; recu[hi] = trames; if (hn < HIST) hn++; }
/* une trame du tag suivi, de compteur seq : les groupes emis depuis la precedente et non recus comptent pour zero */
static void compter(uint8_t seq)
{
	int64_t t = k_uptime_get();
	int g = (uint8_t)(seq - seq_d);
	/* premiere trame, silence d'une minute, ou saut du compteur que le temps ecoule n'explique pas (4 groupes par
	 * seconde au plus ; tag redemarre) : ce qui precede ne dit plus rien */
	if (!seq_ok || t - seq_ms > 60000 || g > (t - seq_ms) / 230 + 2) { hn = 0; g = 1; }
	if (g == 0) { if (recu[hi] < 255) recu[hi]++; }            /* autre canal du meme groupe */
	else {
		grp_fen += g;
		if (g > HIST) g = HIST;
		while (--g) groupe(0);
		groupe(1);
	}
	seq_d = seq; seq_ms = t; seq_ok = true;
}
/* Trames recues par groupe emis, sur les derniers groupes. Le groupe de la trame qui vient d'arriver compte : il
 * compense les groupes manques juste avant elle, qu'on ne voit qu'a son arrivee. Le tout premier groupe connu, lui, ne
 * compte pas : il est recu par construction. -1 tant qu'on connait moins de 4 groupes apres lui. */
float est_part(void)
{
	int n = hn < HIST ? hn - 1 : HIST, s = 0;
	if (n < 4) return -1;
	for (int k = 0; k < n; k++) s += recu[(hi + HIST - k) % HIST];
	return (float)s / n;
}
/* de combien la moyenne des trames recues depasse le niveau reel (dB) ; niv : cette moyenne, p : trames recues par
 * groupe emis, cadence : groupes emis par seconde */
static float exces(float niv, float p, float cadence)
{
	/* f(z) / p pour p = 0,1 0,2 ... 1 */
	static const float T[10] = { 1.755f, 1.400f, 1.159f, 0.966f, 0.798f, 0.644f, 0.497f, 0.350f, 0.195f, 0 };
	if (niv >= -72) return 0;
	p /= cadence > 3 ? EST_PAR_GROUPE_RAPIDE : EST_PAR_GROUPE;
	if (p >= 1) return 0;
	if (p < 0.1f) p = 0.1f;
	int k = (int)(p * 10) - 1; if (k < 0) k = 0;
	float f = p * 10 - 1 - k;
	float c = DISPERSION * (T[k] + f * (T[k + 1] - T[k]));
	return niv <= -80 ? c : c * (-72 - niv) / 8;
}

void est_mesure(double lat, double lon, float niveau, float p1m, uint8_t seq)
{
	if (g_cfg.tag != tag_est) { est_raz(); tag_est = g_cfg.tag; }
	compter(seq);                                              /* meme sans position : c'est la radio qu'on observe */
	if (!gps_frais() || g_gps.hdop > 5) return;
	if (g_cmp == 1) return;                                     /* boussole perturbee (metal proche) : mesure ecartee */
	acc += niveau; nacc++;
	if (g_cap >= 0 && g_cmp == 0) { acc_s += sinf(g_cap * 0.0174533f); acc_c += cosf(g_cap * 0.0174533f); ncap++; }
	if (k_uptime_get() - dern_mes < 2000) return;
	float cadence = grp_fen * 1000.0f / (float)(k_uptime_get() - dern_mes);
	dern_mes = k_uptime_get(); grp_fen = 0;
	float niv = acc / nacc, part = est_part();
	/* cap moyen de l'antenne pendant ces 2 s, s'il est connu tout du long et assez stable */
	float cap = -1, rr = ncap ? hypotf(acc_s, acc_c) / ncap : 0;
	if (ncap == nacc && rr > 0.8f) cap = fmodf(atan2f(acc_s, acc_c) * 57.29578f + 360, 360);
	acc = acc_s = acc_c = 0; nacc = ncap = 0;
	if (part < 0) return;                                      /* tag entendu depuis 2 s a peine : on ne sait pas encore ce qui manque */
	niv -= exces(niv, part, cadence);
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
