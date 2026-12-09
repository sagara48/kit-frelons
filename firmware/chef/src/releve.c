/* Releves : niveaux des 4 voies + omni par tag, direction relative par ajustement du diagramme des panneaux,
 * direction absolue avec le cap GPS, lignes R vers l'appli (une par tag et par seconde, ou par fenetre en mode brut).
 *
 * Modele d'un panneau : P(d) = -3 (2 d / beam)^2 dB, plancher -25 dB (lobe arriere), d = ecart a l'axe du panneau.
 * Pour chaque angle candidat, l'ecart moyen A entre mesures et modele est retire ; l'angle retenu minimise le residu. */
#include "chef.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

bool g_brut;
uint32_t g_n_releves_session;
#define D2R 0.017453292f

typedef struct { uint8_t tag, seq, etat, pile; bool lp; int8_t r[NV + 1]; int64_t vu, t_mes; uint8_t fen; uint8_t prec, cours; } acc_t;
/* reflets : ecart habituel entre la meilleure voie directive et l'omni (appris en continu) */
static float ecart_omni = -1000;
static acc_t acc[MAX_TAGS];

float modele_panneau(float d, float beam)
{
	float x = 2 * d / beam, p = -3 * x * x;
	return p < -25 ? -25 : p;
}
/* Les reglages des antennes (orientation, ouverture, gains, diagramme mesure) sont passes aux calculs : l'etalonnage
 * essaie les siens sur une copie, pendant que les relevements continuent avec ceux en service. */
/* diagramme mesure a l'etalonnage s'il est retenu (interpolation entre secteurs de 10 deg), sinon le modele */
float diag(const cfg_t *c, int voie, float e)
{
	if (!c->pat_ok) return modele_panneau(e, c->beam);
	float u = (e + 180) / 10 - 0.5f; int i0 = (int)floorf(u); float f = u - i0;
	int a = (i0 % 36 + 36) % 36, b = (a + 1) % 36;
	return (c->pat[voie][a] * (1 - f) + c->pat[voie][b] * f) / 2;
}
static float ecart(float a, float b) { float d = fmodf(a - b + 540.f, 360.f) - 180.f; return d; }

static float residu(const cfg_t *c, const float *obs, const bool *ok, float th, float *A)
{
	float s = 0; int n = 0;
	for (int i = 0; i < NV; i++) if (ok[i]) { s += obs[i] - diag(c, i, ecart(th, c->fwd + 90 * i)); n++; }
	*A = s / n;
	float e = 0;
	for (int i = 0; i < NV; i++) if (ok[i]) { float d = obs[i] - *A - diag(c, i, ecart(th, c->fwd + 90 * i)); e += d * d; }
	return e;
}
/* r[i] en dBm (-128 = absent). Renvoie l'angle relatif a l'avant de la voiture (0-360) et la qualite 0-100 ; -1 si moins de 2 voies. */
float angle_relatif(const float r[NV], float *q) { return angle_relatif_avec(&g_cfg, r, q); }
float angle_relatif_avec(const cfg_t *c, const float r[NV], float *q)
{
	float obs[NV]; bool ok[NV]; int n = 0; float mx = -200;
	for (int i = 0; i < NV; i++) {
		ok[i] = r[i] > -127; obs[i] = r[i] - c->gain[i];
		if (ok[i]) { n++; if (obs[i] > mx) mx = obs[i]; }
	}
	*q = 0;
	if (n == 0) return -1;
	if (n == 1) {                                         /* une seule voie : direction de son axe, qualite faible */
		for (int i = 0; i < NV; i++) if (ok[i]) { *q = 15; return fmodf(c->fwd + 90 * i + 360, 360); }
	}
	float best = 1e9f, bth = 0, A, e2 = 0;
	for (float th = 0; th < 360; th += 3) { float e = residu(c, obs, ok, th, &A); if (e < best) { best = e; bth = th; } }
	for (float th = bth - 3; th <= bth + 3; th += 0.5f) { float e = residu(c, obs, ok, th, &A); if (e < best) { best = e; bth = th; } }
	/* qualite : residu faible, contraste entre voies, niveau suffisant, nombre de voies */
	float mn = 200; for (int i = 0; i < NV; i++) if (ok[i] && obs[i] < mn) mn = obs[i];
	float rms = sqrtf(best / n), contraste = mx - mn;
	/* courbure : un minimum net (le residu remonte vite a +-20 deg) */
	float ec = residu(c, obs, ok, bth + 20, &A); float ed = residu(c, obs, ok, bth - 20, &A); e2 = (ec + ed) / 2 - best;
	float v = 100 - rms * 10 - (contraste < 3 ? 30 : contraste < 6 ? 12 : 0) - (mx < -95 ? 25 : mx < -88 ? 10 : 0) - (n < 3 ? 15 : 0) - (e2 < 4 ? 20 : 0);
	*q = v < 0 ? 0 : v > 100 ? 100 : v;
	return fmodf(bth + 360, 360);
}

static acc_t *trouver(uint8_t tag)
{
	acc_t *libre = NULL, *vieux = &acc[0];
	for (int i = 0; i < MAX_TAGS; i++) {
		if (acc[i].tag == tag) return &acc[i];
		if (!acc[i].tag && !libre) libre = &acc[i];
		if (acc[i].vu < vieux->vu) vieux = &acc[i];
	}
	acc_t *a = libre ? libre : vieux;
	memset(a, 0, sizeof *a); a->tag = tag;
	for (int i = 0; i <= NV; i++) a->r[i] = -128;
	return a;
}
static void emettre(acc_t *a)
{
	float r[NV], q; for (int i = 0; i < NV; i++) r[i] = a->r[i];
	/* trames longue portee : relevement seulement en ecoute « loin » etablie (les 4 voies n'ecoutent que la PHY codee
	 * et entendent donc la meme trame) ; une seule trame par voie, niveaux faibles : qualite moins 10, 60 au plus
	 * (l'appli et l'ecran ne gardent un relevement qu'a partir de 40).
	 * En ecoute double, chaque voie manque une trame sur deux a son rythme : pas de relevement (-1). */
	bool cap_lp = a->lp && g_ecoute.loin && k_uptime_get_32() - g_ecoute.depuis >= 1500 && voies_ecoute_possible();
	float rel = a->lp && !cap_lp ? -1 : angle_relatif(r, &q);
	if (a->lp) q = !cap_lp ? 0 : q - 10 > 60 ? 60 : q > 10 ? q - 10 : 0;
	/* reflets : si l'ecart meilleure voie - omni s'effondre de plus de 6 dB par rapport a l'habitude (signal qui arrive
	 * de partout), la direction est peu fiable : qualite divisee par 2 */
	int mx = -128; for (int i = 0; i < NV; i++) if (a->r[i] > mx) mx = a->r[i];
	if (!a->lp && mx > -95 && a->r[NV] > -128) {
		float e = mx - a->r[NV];
		if (ecart_omni > -100 && e < ecart_omni - 6) q /= 2;
		ecart_omni = ecart_omni < -100 ? e : ecart_omni * 0.98f + e * 0.02f;
	}
	/* position et cap de la voiture a l'instant de la mesure (interpolation des points GPS) ; cap du gyroscope s'il y en a un */
	gps_t *g = &g_gps;
	double lat = g->lat, lon = g->lon; float capg = g->cap, kmh = g->kmh;
	bool pos = g->fix && gps_position_a(a->t_mes ? a->t_mes : k_uptime_get(), &lat, &lon, &capg, &kmh);
	bool instant = pos;                                   /* position et route de l'instant de la mesure, pas les dernieres connues */
	if (!pos && g->fix) { lat = g->lat; lon = g->lon; pos = true; }
	int source; float cap = cap_voiture(&source);
	if (source == 0) cap = capg >= 0 && kmh >= g_cfg.vmin ? capg : -1;   /* cap GPS de l'instant de la mesure */
	bool cap_ok = cap >= 0;
	float ab = rel >= 0 && cap_ok ? fmodf(rel + cap + 360, 360) : -1;
	char l[200];
	int64_t u = gps_utc();
	/* deux derniers champs (toit 1.8.0) : chrono du tag, durees codees (tag.h) ; 0 = pas entendu dans cette periode */
	snprintf(l, sizeof l, "R,%lld,%u,%u,%d,%d,%d,%d,%d,%.1f,%.1f,%.0f,%.7f,%.7f,%.1f,%.1f,%d,%u,%d,%u,%u",
		 u, a->tag, a->seq, a->r[0], a->r[1], a->r[2], a->r[3], a->r[4], (double)rel, (double)ab, (double)q,
		 pos ? lat : 0.0, pos ? lon : 0.0, (double)(cap_ok ? cap : capg >= 0 ? capg : -1), (double)kmh,
		 tag_pile_pct(a->pile), a->etat, a->lp ? 1 : 0, a->prec, a->cours);
	a->prec = 0; a->cours = 0;
	lien_printf("%s", l);
	boite_ecrire(l, u);
	g_n_releves_session++; g_cfg.n_releves++;
	/* etalonnage : seulement avec la position et la route GPS de l'instant de la mesure (le cap tenu par le gyroscope
	 * est celui du moment, jusqu'a une seconde plus tard) */
	if (!a->lp && instant && source == 0 && cap_ok) calib_mesure(a->tag, r, lat, lon, cap);
	for (int i = 0; i <= NV; i++) a->r[i] = -128;
	a->fen = 0; a->lp = false; a->t_mes = 0;
}
static void ajouter(const rapport_t *r, int voie, bool lp)
{
	for (int i = 0; i < r->n; i++) {
		const mes_t *m = &r->m[i];
		if (!m->tag) continue;
		acc_t *a = trouver(m->tag);
		if (lp && !a->lp) {                                   /* trame longue portee seulement si rien en 1M */
			bool rien = true; for (int k = 0; k <= NV; k++) if (a->r[k] > -128) rien = false;
			if (!rien) continue;
			a->lp = true;
		}
		if (!lp && a->lp) { for (int k = 0; k <= NV; k++) a->r[k] = -128; a->lp = false; }
		if (m->max > a->r[voie]) {
			a->r[voie] = m->max;
			/* instant de la mesure : milieu de la fenetre qui vient de se fermer (meilleure voie directive) */
			if (voie < NV) { int best = -128; for (int k = 0; k < NV; k++) if (k != voie && a->r[k] > best) best = a->r[k]; if (m->max >= best) a->t_mes = k_uptime_get() - FENETRE_MS / 2; }
		}
		a->seq = m->seq; a->etat = m->etat; a->pile = m->pile; a->vu = k_uptime_get();
		if (m->cours) { a->prec = m->prec; a->cours = m->cours; }  /* chrono du tag (firmware 5), entendu par l'omni */
		if (voie < NV) ecoute_trame(&g_ecoute, lp, m->max, k_uptime_get_32());
	}
}
/* r[0..3] voies, r[4] omni */
void releve_fenetre(rapport_t r[NV + 1], rapport_t lp[NV + 1])
{
	for (int v = 0; v <= NV; v++) { ajouter(&r[v], v, false); ajouter(&lp[v], v, true); }
	int par = g_brut ? 1 : 1000 / FENETRE_MS;                 /* une ligne par seconde et par tag */
	for (int i = 0; i < MAX_TAGS; i++) {
		acc_t *a = &acc[i];
		if (!a->tag) continue;
		bool vu = false; for (int k = 0; k <= NV; k++) if (a->r[k] > -128) vu = true;
		if (!vu) { a->fen = 0; continue; }
		if (++a->fen >= par) emettre(a);
	}
}
