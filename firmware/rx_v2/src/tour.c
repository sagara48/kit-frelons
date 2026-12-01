/* Tour sur soi-meme : on tourne lentement, antenne a l'horizontale ; le niveau du tag suivi est range par cap (36 cases
 * de 10 deg). Meilleure direction = sommet lisse ; contraste = sommet - moyenne du secteur oppose.
 * « Ajouter le point » garde (position, direction) ; a partir de 2 points, les directions sont croisees (moindres carres). */
#include "porta.h"
#include <math.h>
#include <string.h>

#define NB 36
#define NFIX 16
#define NTOURS 20
tour_t g_tour;
static float somme[NB]; static uint8_t nb[NB];
static int64_t t0, dern_sw;
typedef struct { double lat, lon; float brg, sig; } fix_t;
static fix_t F[NFIX]; static int nf;
typedef struct { uint8_t tag; float brg, ctr; int n; bool fix; double lat, lon; int64_t utc; bool envoye; } tourmem_t;
static tourmem_t T[NTOURS]; static int nt;

static float sigma(float ctr) { if (!(ctr >= 4)) return -1; float s = 28 - 1.8f * ctr; return s < 8 ? 8 : s > 20 ? 20 : s; }   /* calc/fusion.ts */

int tour_nfix(void) { return nf; }
static void ligne_sw(void)
{
	lien_printf("{\"type\":\"sw\",\"act\":%d,\"pct\":%d,\"ok\":%d,\"brg\":%.0f,\"nfix\":%d}", g_tour.actif, g_tour.pct, g_tour.ok, (double)g_tour.brg, nf);
}
static void ligne_tour(tourmem_t *t)
{
	lien_printf("{\"type\":\"tour\",\"tag\":%d,\"brg\":%.0f,\"ctr\":%.1f,\"n\":%d,\"fix\":%d,\"lat\":%.7f,\"lon\":%.7f,\"utc\":%lld}",
		    t->tag, (double)t->brg, (double)t->ctr, t->n, t->fix, t->lat, t->lon, t->utc);
	t->envoye = lien_connecte();
}
void tour_renvoyer(void) { for (int i = 0; i < nt; i++) if (!T[i].envoye) ligne_tour(&T[i]); ligne_sw(); }

void tour_debut(void)
{
	if (g_cfg.tag < 0) { ui_message("Choisir d'abord un tag", 2000); return; }
	if (g_cap < 0) { ui_message("Boussole absente", 2000); return; }
	memset(somme, 0, sizeof somme); memset(nb, 0, sizeof nb);
	g_tour = (tour_t){ .actif = true };
	t0 = k_uptime_get();
	g_page = PAGE_TOUR;
	bip(1800, 60);
	ligne_sw();
}

void tour_trame(float niveau)
{
	if (!g_tour.actif || g_cap < 0 || g_cmp == 1) return;
	int b = (int)(g_cap / 10) % NB;
	somme[b] += niveau; nb[b]++;
}

static void terminer(void)
{
	g_tour.actif = false;
	float v[NB], l[NB]; int n = 0;
	for (int i = 0; i < NB; i++) { v[i] = nb[i] ? somme[i] / nb[i] : NAN; n += nb[i] > 0; }
	/* lissage circulaire sur 3 cases (cases vides ignorees) */
	for (int i = 0; i < NB; i++) {
		float s = 0, w = 0;
		for (int k = -1; k <= 1; k++) { float x = v[(i + k + NB) % NB]; if (!isnan(x)) { float p = k ? 0.5f : 1; s += x * p; w += p; } }
		l[i] = w ? s / w : NAN;
	}
	int m = -1;
	for (int i = 0; i < NB; i++) if (!isnan(l[i]) && (m < 0 || l[i] > l[m])) m = i;
	g_tour.n = n;
	if (m < 0 || n < 24) { g_tour.ok = false; ui_message("Tour incomplet :\ntournez plus lentement", 2500); ligne_sw(); return; }
	/* direction : ajustement du lobe de l'antenne (60 deg a -3 dB, plancher -15 dB) sur toutes les cases, au degre pres ;
	 * plus sur qu'un simple sommet quand il n'y a qu'une trame par case */
	float best = 1e30f, bth = 0;
	for (int th = 0; th < 360; th++) {
		float sa = 0, sw = 0, p[NB];
		for (int i = 0; i < NB; i++) if (nb[i]) {
			float e = fabsf(ecart_deg(th, i * 10 + 5.f)), x = 2 * e / 60, q = -3 * x * x;
			p[i] = q < -15 ? -15 : q; sa += nb[i] * (v[i] - p[i]); sw += nb[i];
		}
		float A = sa / sw, r = 0;
		for (int i = 0; i < NB; i++) if (nb[i]) { float d = v[i] - A - p[i]; r += nb[i] * d * d; }
		if (r < best) { best = r; bth = th; }
	}
	g_tour.brg = bth;
	float so = 0; int no = 0;
	for (int k = 12; k <= 24; k++) { float x = l[(m + k) % NB]; if (!isnan(x)) { so += x; no++; } }
	g_tour.ctr = no ? l[m] - so / no : 0;
	g_tour.ok = true;
	bip(2200, 120);
	ligne_sw();
	tourmem_t *t = &T[nt < NTOURS ? nt++ : (memmove(T, T + 1, sizeof T[0] * (NTOURS - 1)), NTOURS - 1)];
	*t = (tourmem_t){ .tag = (uint8_t)g_cfg.tag, .brg = g_tour.brg, .ctr = g_tour.ctr, .n = n, .fix = gps_frais(),
			  .lat = g_gps.lat, .lon = g_gps.lon, .utc = gps_utc() };
	ligne_tour(t);
}

void tour_tick(void)
{
	if (!g_tour.actif) return;
	int c = 0; for (int i = 0; i < NB; i++) c += nb[i] > 0;
	g_tour.pct = c * 100 / NB;
	if (c >= 34 || k_uptime_get() - t0 > 60000) terminer();
	else if (k_uptime_get() - dern_sw > 1000) { dern_sw = k_uptime_get(); ligne_sw(); }
}

/* ---------- points et croisement ---------- */
int tour_fixer(void)
{
	if (!g_tour.ok || !gps_frais()) { ui_message(g_tour.ok ? "Pas de position GPS" : "Faire d'abord un tour", 2000); return -1; }
	float s = sigma(g_tour.ctr); if (s < 0) s = 25;
	if (nf == NFIX) { memmove(F, F + 1, sizeof F[0] * (NFIX - 1)); nf--; }
	F[nf++] = (fix_t){ g_gps.lat, g_gps.lon, g_tour.brg, s };
	g_tour.ok = false;                                         /* un tour = un point */
	bip(2600, 80);
	ligne_sw();
	double la, lo; float e;
	if (tour_nid(&la, &lo, &e)) {
		lien_printf("{\"type\":\"nest\",\"lat\":%.7f,\"lon\":%.7f,\"err\":%.0f}", la, lo, (double)e);
		fp_diffuser((uint8_t)g_cfg.tag, la, lo, e);
		cible_poser(la, lo, "Nid (tours)");
	}
	return nf;
}
void tour_effacer(void) { nf = 0; ligne_sw(); }

bool tour_nid(double *lat, double *lon, float *err)
{
	if (nf < 2) return false;
	double la0 = F[0].lat, lo0 = F[0].lon, kx = 111320.0 * cos(la0 * 0.017453292519943295), ky = 110540.0;
	double A = 0, B = 0, C = 0, D = 0, E = 0;
	for (int i = 0; i < nf; i++) {
		double px = (F[i].lon - lo0) * kx, py = (F[i].lat - la0) * ky, b = (double)F[i].brg * 0.017453292519943295;
		double nx = cos(b), ny = -sin(b), w = 1.0 / (double)(F[i].sig * F[i].sig), c = nx * px + ny * py;
		A += w * nx * nx; B += w * nx * ny; C += w * ny * ny; D += w * nx * c; E += w * ny * c;
	}
	double det = A * C - B * B;
	if (det < 1e-9 * (A + C) * (A + C)) return false;          /* directions presque paralleles */
	double x = (C * D - B * E) / det, y = (A * E - B * D) / det;
	double inv = 0; int devant = 0;
	for (int i = 0; i < nf; i++) {
		double px = (F[i].lon - lo0) * kx, py = (F[i].lat - la0) * ky, b = (double)F[i].brg * 0.017453292519943295;
		double dx = x - px, dy = y - py, dist = hypot(dx, dy);
		if (dx * sin(b) + dy * cos(b) > 0) devant++;
		double e = dist * tan((double)F[i].sig * 0.017453292519943295); if (e < 5) e = 5;
		inv += 1 / (e * e);
	}
	if (devant < nf - (nf > 3)) return false;                  /* croisement derriere les observateurs */
	/* geometrie : angle maximal entre deux directions */
	float amax = 0;
	for (int i = 0; i < nf; i++) for (int j = i + 1; j < nf; j++) { float a = fabsf(ecart_deg(F[i].brg, F[j].brg)); if (a > 90) a = 180 - a; if (a > amax) amax = a; }
	if (amax < 15) return false;
	double e = sqrt(1 / inv) / sin((double)amax * 0.017453292519943295);
	if (e > 2000) return false;
	*lat = la0 + y / ky; *lon = lo0 + x / kx; *err = (float)e;
	return true;
}
