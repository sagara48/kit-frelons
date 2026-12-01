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

typedef struct { uint8_t tag, seq, etat, pile; bool lp; int8_t r[NV + 1]; int64_t vu; uint8_t fen; } acc_t;
static acc_t acc[MAX_TAGS];

static float modele(float d, float beam)
{
	float x = 2 * d / beam, p = -3 * x * x;
	return p < -25 ? -25 : p;
}
static float ecart(float a, float b) { float d = fmodf(a - b + 540.f, 360.f) - 180.f; return d; }

static float residu(const float *obs, const bool *ok, float th, float *A)
{
	float s = 0; int n = 0;
	for (int i = 0; i < NV; i++) if (ok[i]) { s += obs[i] - modele(ecart(th, g_cfg.fwd + 90 * i), g_cfg.beam); n++; }
	*A = s / n;
	float e = 0;
	for (int i = 0; i < NV; i++) if (ok[i]) { float d = obs[i] - *A - modele(ecart(th, g_cfg.fwd + 90 * i), g_cfg.beam); e += d * d; }
	return e;
}
/* r[i] en dBm (-128 = absent). Renvoie l'angle relatif a l'avant de la voiture (0-360) et la qualite 0-100 ; -1 si moins de 2 voies. */
float angle_relatif(const float r[NV], float *q)
{
	float obs[NV]; bool ok[NV]; int n = 0; float mx = -200;
	for (int i = 0; i < NV; i++) {
		ok[i] = r[i] > -127; obs[i] = r[i] - g_cfg.gain[i];
		if (ok[i]) { n++; if (obs[i] > mx) mx = obs[i]; }
	}
	*q = 0;
	if (n == 0) return -1;
	if (n == 1) {                                         /* une seule voie : direction de son axe, qualite faible */
		for (int i = 0; i < NV; i++) if (ok[i]) { *q = 15; return fmodf(g_cfg.fwd + 90 * i + 360, 360); }
	}
	float best = 1e9f, bth = 0, A, e2 = 0;
	for (float th = 0; th < 360; th += 3) { float e = residu(obs, ok, th, &A); if (e < best) { best = e; bth = th; } }
	for (float th = bth - 3; th <= bth + 3; th += 0.5f) { float e = residu(obs, ok, th, &A); if (e < best) { best = e; bth = th; } }
	/* qualite : residu faible, contraste entre voies, niveau suffisant, nombre de voies */
	float mn = 200; for (int i = 0; i < NV; i++) if (ok[i] && obs[i] < mn) mn = obs[i];
	float rms = sqrtf(best / n), contraste = mx - mn;
	/* courbure : un minimum net (le residu remonte vite a +-20 deg) */
	float ec = residu(obs, ok, bth + 20, &A); float ed = residu(obs, ok, bth - 20, &A); e2 = (ec + ed) / 2 - best;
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
	float rel = a->lp ? -1 : angle_relatif(r, &q);
	if (a->lp) q = 0;
	gps_t *g = &g_gps;
	bool cap_ok = g->fix && g->cap >= 0 && g->kmh >= g_cfg.vmin;
	float ab = rel >= 0 && cap_ok ? fmodf(rel + g->cap + 360, 360) : -1;
	char l[200];
	int64_t u = gps_utc();
	snprintf(l, sizeof l, "R,%lld,%u,%u,%d,%d,%d,%d,%d,%.1f,%.1f,%.0f,%.7f,%.7f,%.1f,%.1f,%d,%u,%d",
		 u, a->tag, a->seq, a->r[0], a->r[1], a->r[2], a->r[3], a->r[4], (double)rel, (double)ab, (double)q,
		 g->fix ? g->lat : 0.0, g->fix ? g->lon : 0.0, (double)(g->cap >= 0 ? g->cap : -1), (double)g->kmh,
		 tag_pile_pct(a->pile), a->etat, a->lp ? 1 : 0);
	lien_printf("%s", l);
	boite_ecrire(l, u);
	g_n_releves_session++; g_cfg.n_releves++;
	if (!a->lp) calib_mesure(a->tag, r);
	for (int i = 0; i <= NV; i++) a->r[i] = -128;
	a->fen = 0; a->lp = false;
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
		if (m->max > a->r[voie]) a->r[voie] = m->max;
		a->seq = m->seq; a->etat = m->etat; a->pile = m->pile; a->vu = k_uptime_get();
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
