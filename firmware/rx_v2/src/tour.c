/* Tour sur soi-meme : on tourne lentement, antenne a l'horizontale ; le niveau du tag suivi est range par cap (36 cases
 * de 10 deg) pour suivre l'avancement et le contraste (sommet lisse - moyenne du secteur oppose). La direction vient de
 * l'ajustement du lobe de l'antenne sur toutes les trames du tour, chacune avec son cap exact.
 * Deux antennes (reglage « antenne », menu ou commande « ant ») : la directive d'origine (60 deg a -3 dB, plancher
 * -15 dB) et une parabole grillagee de 24 dBi (12 deg, plancher -22 dB), qui demande un tour en une minute environ.
 * Tag entendu dans une partie du tour seulement (limite de portee, cas normal avec la parabole) : le tour est valable
 * des que tous les caps ont ete explores assez longtemps ; la direction est cherchee la ou des trames sont arrivees
 * et la precision vient de la largeur du secteur entendu.
 * « Ajouter le point » garde (position, direction) ; a partir de 2 points, les directions sont croisees (moindres carres).
 * Les points sont ecrits dans les reglages a chaque changement et repris au demarrage s'ils sont du meme tag et de la
 * meme sortie (moins de 12 h) : une extinction, un changement d'accu ou un redemarrage ne les fait plus perdre. */
#include "porta.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define NB 36
#define NFIX 16
#define NTOURS 20
#define NE 720                              /* trames gardees pour l'ajustement : 3 minutes a 4 trames par seconde */
tour_t g_tour;
static float somme[NB]; static uint8_t nb[NB];
static uint8_t dw[NB];                      /* temps passe dans chaque case de cap (dixiemes de seconde, 255 au plus) */
#define EXPLORE 12                          /* 1,2 s dans une case sans rien recevoir (2 a 3 trames manquees) : tag inaudible la */
static uint16_t e_cap[NE]; static int16_t e_niv[NE]; static int ne;   /* cap en dixiemes de degre, niveau en dixiemes de dB */
static int e_pas = 1, e_saut;               /* memoire pleine : on garde une trame sur deux, puis sur quatre... */
/* lobe de l'antenne : largeur a -3 dB (deg), plancher (dB), duree maximale du tour (ms) */
static float lobe_deg(void) { return g_cfg.antenne ? 12.f : 60.f; }
static float lobe_plancher(void) { return g_cfg.antenne ? 22.f : 15.f; }
static int64_t tour_max_ms(void) { return g_cfg.antenne ? 150000 : 90000; }
static int64_t t0, dern_sw;
static points_t P;                          /* points de relevement, tels qu'ils sont gardes dans les reglages (porta.h) */
_Static_assert(NFIX == sizeof P.p / sizeof P.p[0], "NFIX : taille du tableau des points gardes");
#define POINTS_MAX_S (12 * 3600)            /* points plus vieux que cela au demarrage : une autre sortie, ils ne sont pas repris */
static const points_t *attente;             /* points relus au demarrage, ni repris ni ecartes encore */
typedef struct { uint8_t tag; float brg, ctr; int n; bool fix; double lat, lon; int64_t utc; bool envoye; } tourmem_t;
static tourmem_t T[NTOURS]; static int nt;

/* precision d'un tour d'apres son contraste (deg). Directive : comme calc/fusion.ts. Parabole : lobe cinq fois plus fin,
 * precision tenue a 3 deg au mieux (boussole, calage du portatif sur la parabole). */
static float sigma(float ctr)
{
	if (!(ctr >= 4)) return -1;
	if (g_cfg.antenne) { float s = 12 - 0.5f * ctr; return s < 3 ? 3 : s > 8 ? 8 : s; }
	float s = 28 - 1.8f * ctr; return s < 8 ? 8 : s > 20 ? 20 : s;
}

/* choix de l'antenne branchee sur le portatif (garde en memoire) : 0 = directive d'origine, 1 = parabole de 24 dBi */
void antenne_choisir(int a)
{
	g_cfg.antenne = a ? 1 : 0; cfg_save();
	ui_message(g_cfg.antenne ? "Antenne : parabole 24 dBi\n(tour en 1 minute)" : "Antenne : directive", 2500);
}

int tour_nfix(void) { return P.n; }
/* direction en degres entiers de 0 a 359, comme l'appli l'a toujours recue (359,75 ne doit pas devenir 360) */
static int brg_entier(float b) { return (((int)lrintf(b)) % 360 + 360) % 360; }
static void ligne_sw(void)
{
	lien_printf("{\"type\":\"sw\",\"act\":%d,\"pct\":%d,\"ok\":%d,\"brg\":%d,\"nfix\":%d}", g_tour.actif, g_tour.pct, g_tour.ok, brg_entier(g_tour.brg), P.n);
}
static void ligne_tour(tourmem_t *t)
{
	lien_printf("{\"type\":\"tour\",\"tag\":%d,\"brg\":%d,\"ctr\":%.1f,\"n\":%d,\"fix\":%d,\"lat\":%.7f,\"lon\":%.7f,\"utc\":%lld}",
		    t->tag, brg_entier(t->brg), (double)t->ctr, t->n, t->fix, t->lat, t->lon, t->utc);
	t->envoye = lien_connecte();
}
void tour_renvoyer(void) { for (int i = 0; i < nt; i++) if (!T[i].envoye) ligne_tour(&T[i]); ligne_sw(); }

void tour_debut(void)
{
	if (g_cfg.tag < 0) { ui_message("Choisir d'abord un tag", 2000); return; }
	if (g_cap < 0) { ui_message("Boussole absente", 2000); return; }
	memset(somme, 0, sizeof somme); memset(nb, 0, sizeof nb); memset(dw, 0, sizeof dw); ne = 0; e_pas = 1; e_saut = 0;
	g_tour = (tour_t){ .actif = true };
	t0 = k_uptime_get();
	g_page = PAGE_TOUR;
	bip(1800, 60);
	if (g_cfg.antenne) ui_message("Parabole : tournez tres\nlentement (1 tour par minute)", 2500);
	ligne_sw();
}

void tour_trame(float niveau)
{
	if (!g_tour.actif || g_cap < 0 || g_cmp == 1) return;
	int b = (int)(g_cap / 10) % NB;
	somme[b] += niveau; if (nb[b] < 255) nb[b]++;
	if (++e_saut < e_pas) return;
	e_saut = 0;
	if (ne == NE) {                                           /* tour tres lent : une trame sur deux suffit, sur tout le tour */
		for (int i = 0; i < NE / 2; i++) { e_cap[i] = e_cap[2 * i]; e_niv[i] = e_niv[2 * i]; }
		ne = NE / 2; e_pas *= 2;
	}
	e_cap[ne] = (uint16_t)(g_cap * 10); e_niv[ne] = (int16_t)(niveau * 10); ne++;
}

/* ecart quadratique entre les trames du tour et le lobe de l'antenne pointe vers `th` (le niveau au sommet est libre).
 * Une seule passe : somme des carres moins carre de la somme, sur des niveaux recentres (`ref`) pour garder la
 * precision en simple precision. */
static float residu(float th, float ouv, float plancher, float ref)
{
	float k = 2 / ouv, s = 0, s2 = 0;
	for (int i = 0; i < ne; i++) {
		float x = k * ecart_deg(th, e_cap[i] * 0.1f), q = -3 * x * x;
		float d = e_niv[i] * 0.1f - ref - (q < -plancher ? -plancher : q);
		s += d; s2 += d * d;
	}
	return s2 - s * s / ne;
}

static bool pres_d_une_trame(float th, float demi)
{
	for (int i = 0; i < ne; i++) if (fabsf(ecart_deg(th, e_cap[i] * 0.1f)) <= demi) return true;
	return false;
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
	/* tag entendu sur moins des deux tiers du tour : valable si presque tous les caps ont ete explores (entendus, ou
	 * tenus 1,2 s sans rien recevoir) et s'il y a au moins 3 trames */
	bool secteur = n < 24;
	int ex = 0; for (int i = 0; i < NB; i++) ex += nb[i] > 0 || dw[i] >= EXPLORE;
	if (m < 0 || (secteur && (ex < 30 || ne < 3))) { g_tour.ok = false; ui_message("Tour incomplet :\ntournez plus lentement", 2500); ligne_sw(); return; }
	/* direction : ajustement du lobe de l'antenne sur toutes les trames, tous les 2 deg puis au quart de degre ;
	 * plus sur qu'un simple sommet quand il n'y a qu'une ou deux trames dans le lobe */
	float ouv = lobe_deg(), plancher = lobe_plancher(), best = 1e30f, bth = 0, ref = 0;
	for (int i = 0; i < ne; i++) ref += e_niv[i] * 0.1f;
	ref = ne ? ref / ne : 0;
	/* secteur : la direction n'est cherchee qu'a moins d'un demi-lobe d'une trame recue (loin de toute trame, le lobe
	 * ajuste serait a plat sur son plancher et n'importe quelle direction conviendrait) */
	for (int th = 0; th < 360; th += 2) {
		if (secteur && !pres_d_une_trame(th, ouv / 2)) continue;
		float r = residu(th, ouv, plancher, ref); if (r < best) { best = r; bth = th; }
	}
	float fin = bth;
	for (int q = -8; q <= 8; q++) {
		float th = bth + q * 0.25f;
		if (secteur && !pres_d_une_trame(th, ouv / 2)) continue;
		float r = residu(th, ouv, plancher, ref); if (r < best) { best = r; fin = th; }
	}
	g_tour.brg = fin < 0 ? fin + 360 : fin >= 360 ? fin - 360 : fin;
	float so = 0, nivmin = 1e9f; int no = 0;
	for (int i = 0; i < ne; i++) if (e_niv[i] * 0.1f < nivmin) nivmin = e_niv[i] * 0.1f;
	/* contraste : sommet - moyenne du secteur oppose ; une case exploree sans rien recevoir vaut au plus la trame la
	 * plus faible du tour */
	for (int k = 12; k <= 24; k++) {
		int i = (m + k) % NB; float x = l[i];
		if (!isnan(x)) { so += x; no++; } else if (dw[i] >= EXPLORE) { so += nivmin; no++; }
	}
	g_tour.ctr = no ? l[m] - so / no : 0;
	g_tour.sig = sigma(g_tour.ctr);
	if (secteur) {
		/* Le contraste mesure n'est qu'un minimum (l'arriere est inaudible) : un sommet a peine au-dessus de la
		 * sensibilite donnerait « direction peu nette » alors que le tag n'est entendu que dans un secteur etroit.
		 * On retient donc la meilleure de deux precisions : celle du contraste, et celle de la largeur du secteur
		 * entendu (ecart quadratique des caps des trames a la direction, jamais mieux qu'un quart de lobe).
		 * Le contraste envoye a l'appli est au moins celui qui lui donne cette precision
		 * (calc/fusion.ts : 28 - 1,8 x contraste, de 8 a 20 deg). */
		float q = 0;
		for (int i = 0; i < ne; i++) { float e = ecart_deg(g_tour.brg, e_cap[i] * 0.1f); q += e * e; }
		float sg = sqrtf(q / ne), mini = g_cfg.antenne ? 3 : 8;
		if (sg < ouv / 4) sg = ouv / 4;
		sg = sg < mini ? mini : sg > 20 ? 20 : sg;
		if (g_tour.sig < 0 || sg < g_tour.sig) g_tour.sig = sg;
		float equiv = (28 - (g_tour.sig < 8 ? 8 : g_tour.sig)) / 1.8f;
		if (g_tour.ctr < equiv) g_tour.ctr = equiv;
	}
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
	if (g_cap >= 0 && g_cmp != 1) { int b = (int)(g_cap / 10) % NB; if (dw[b] < 255) dw[b]++; }
	/* case faite : une trame recue, ou 1,2 s passees sans rien recevoir */
	int c = 0; for (int i = 0; i < NB; i++) c += nb[i] > 0 || dw[i] >= EXPLORE;
	g_tour.pct = c * 100 / NB;
	/* parabole : le tour complet, sinon un tag situe dans les 20 derniers degres ne serait jamais vise */
	if (c >= (g_cfg.antenne ? NB : 34) || k_uptime_get() - t0 > tour_max_ms()) terminer();
	else if (k_uptime_get() - dern_sw > 1000) { dern_sw = k_uptime_get(); ligne_sw(); }
}

/* ---------- points et croisement ---------- */
/* Au demarrage : les points gardes attendent que l'heure soit connue (horloge, sinon GPS) pour etre repris. */
void tour_init(void)
{
	P.n = 0;
	attente = points_gardes();
	if (attente && (attente->n == 0 || attente->n > NFIX)) attente = NULL;
}
/* Chaque seconde. Les points gardes sont repris s'ils sont du tag suivi et de la meme sortie ; sinon ils sont ecartes
 * (un autre tag, ou le meme numero pose plus tard sur un autre frelon : ce n'est pas le meme nid). */
void tour_points_tick(void)
{
	if (!attente) return;
	int64_t u = gps_utc();
	if (!u) return;
	const points_t *g = attente;
	attente = NULL;
	if (P.n) return;                                           /* un point a deja ete pris depuis le demarrage */
	if (g_cfg.tag < 0 || g->tag != (uint8_t)g_cfg.tag || !g->utc || u < g->utc || u - g->utc > POINTS_MAX_S) return;
	for (int i = 0; i < g->n; i++) {
		const point_t *q = &g->p[i];
		if (!(fabs(q->lat) <= 90 && fabs(q->lon) <= 180 && q->brg >= 0 && q->brg < 360 && q->sig > 0 && q->sig <= 90)) return;
	}
	P = *g;
	char m[64]; snprintf(m, sizeof m, "%d point%s de releve repris\n(menu : les effacer)", P.n, P.n > 1 ? "s" : "");
	ui_message(m, 3000);
	ligne_sw();
}
int tour_fixer(void)
{
	if (!g_tour.ok || !gps_frais()) { ui_message(g_tour.ok ? "Pas de position GPS" : "Faire d'abord un tour", 2000); return -1; }
	tour_points_tick();                                        /* le GPS vient de donner l'heure : points gardes repris d'abord */
	float s = g_tour.sig; if (s < 0) s = 25;
	if (P.n && P.tag != (uint8_t)g_cfg.tag) P.n = 0;           /* les points d'un autre tag ne se croisent pas avec celui-ci */
	if (P.n == NFIX) { memmove(P.p, P.p + 1, sizeof P.p[0] * (NFIX - 1)); P.n--; }
	P.p[P.n++] = (point_t){ g_gps.lat, g_gps.lon, g_tour.brg, s };
	P.tag = (uint8_t)g_cfg.tag; P.utc = (uint32_t)gps_utc();
	points_ecrire(&P);
	g_tour.ok = false;                                         /* un tour = un point */
	bip(2600, 80);
	ligne_sw();
	double la, lo; float e;
	if (tour_nid(&la, &lo, &e)) {
		lien_printf("{\"type\":\"nest\",\"lat\":%.7f,\"lon\":%.7f,\"err\":%.0f}", la, lo, (double)e);
		fp_diffuser((uint8_t)g_cfg.tag, la, lo, e);
		cible_poser(la, lo, "Nid (tours)");
	}
	return P.n;
}
void tour_effacer(void)
{
	attente = NULL;                                            /* effaces avant d'avoir ete repris : ils ne reviendront pas */
	P.n = 0; P.utc = (uint32_t)gps_utc();
	points_ecrire(&P);
	ligne_sw();
}

bool tour_nid(double *lat, double *lon, float *err)
{
	if (P.n < 2) return false;
	double la0 = P.p[0].lat, lo0 = P.p[0].lon, kx = 111320.0 * cos(la0 * 0.017453292519943295), ky = 110540.0;
	double A = 0, B = 0, C = 0, D = 0, E = 0;
	for (int i = 0; i < P.n; i++) {
		double px = (P.p[i].lon - lo0) * kx, py = (P.p[i].lat - la0) * ky, b = (double)P.p[i].brg * 0.017453292519943295;
		double nx = cos(b), ny = -sin(b), w = 1.0 / (double)(P.p[i].sig * P.p[i].sig), c = nx * px + ny * py;
		A += w * nx * nx; B += w * nx * ny; C += w * ny * ny; D += w * nx * c; E += w * ny * c;
	}
	double det = A * C - B * B;
	if (det < 1e-9 * (A + C) * (A + C)) return false;          /* directions presque paralleles */
	double x = (C * D - B * E) / det, y = (A * E - B * D) / det;
	double inv = 0; int devant = 0;
	for (int i = 0; i < P.n; i++) {
		double px = (P.p[i].lon - lo0) * kx, py = (P.p[i].lat - la0) * ky, b = (double)P.p[i].brg * 0.017453292519943295;
		double dx = x - px, dy = y - py, dist = hypot(dx, dy);
		if (dx * sin(b) + dy * cos(b) > 0) devant++;
		double e = dist * tan((double)P.p[i].sig * 0.017453292519943295); if (e < 5) e = 5;
		inv += 1 / (e * e);
	}
	if (devant < P.n - (P.n > 3)) return false;                  /* croisement derriere les observateurs */
	/* geometrie : angle maximal entre deux directions */
	float amax = 0;
	for (int i = 0; i < P.n; i++) for (int j = i + 1; j < P.n; j++) { float a = fabsf(ecart_deg(P.p[i].brg, P.p[j].brg)); if (a > 90) a = 180 - a; if (a > amax) amax = a; }
	if (amax < 15) return false;
	double e = sqrt(1 / inv) / sin((double)amax * 0.017453292519943295);
	if (e > 2000) return false;
	*lat = la0 + y / ky; *lon = lo0 + x / kx; *err = (float)e;
	return true;
}
