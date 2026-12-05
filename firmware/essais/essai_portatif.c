/* Essais du portatif : tour sur soi-meme (meilleure direction), croisement de 2 a 3 tours (nid), estimation du nid
 * en marchant (filtre a particules), sur des mesures simulees : antenne directive, affaiblissement en 10 n log(d), bruit. */
#include "essai.h"
#include <math.h>
#include <stdarg.h>
#include "porta.h"
#ifndef P1M
#define P1M -45
#endif
#ifndef ANT
#define ANT 40
#endif
#ifndef BRUIT
#define BRUIT 6
#endif

int64_t essai_ms;
cfg_t g_cfg = { .nexp = 2.5f, .tag = 7 };
gps_t g_gps;
float g_cap = 0; uint8_t g_cmp = 0;
int g_page;
static char derniere[256]; static int n_nest;
void lien_printf(const char *fmt, ...) { va_list a; va_start(a, fmt); vsnprintf(derniere, sizeof derniere, fmt, a); va_end(a); if (strstr(derniere, "\"nest\"")) n_nest++; }
bool lien_connecte(void) { return true; }
void ui_message(const char *t, int ms) { (void)t; (void)ms; }
void bip(int hz, int ms) { (void)hz; (void)ms; }
void vibrer(int ms) { (void)ms; }
bool gps_frais(void) { return true; }
int64_t gps_utc(void) { return 1764600000 + essai_ms / 1000; }
void fp_diffuser(uint8_t tag, double lat, double lon, float err) { (void)tag; (void)lat; (void)lon; (void)err; }
void cfg_save(void) {}

#ifndef GRAINE
#define GRAINE 777
#endif
static uint32_t graine = GRAINE;
static const double LA = 45.05, LO = 3.88;
static double KX, KY = 110540;
static void placer(double x, double y) { g_gps.lat = LA + y / KY; g_gps.lon = LO + x / KX; g_gps.fix = true; g_gps.hdop = 1.2f; g_gps.vu_ms = essai_ms; }
static bool parabole;                                       /* antenne simulee : la directive d'origine, ou une parabole */
static double sensibilite = -1000;                          /* niveau sous lequel le portatif ne recoit plus la trame (dBm) */
/* niveau recu (dBm) a la position (x, y) antenne vers « cap », tag en (tx, ty) */
static double niveau(double x, double y, double cap, double tx, double ty, double bruit)
{
	double d = hypot(tx - x, ty - y); if (d < 1) d = 1;
	double b = atan2(tx - x, ty - y) * 180 / M_PI, e = fmod(cap - b + 540, 360) - 180;
	double ant = -3 * pow(2 * e / 60, 2); if (ant < -15) ant = -15;   /* Yagi : 60 deg a -3 dB, 15 dB avant/arriere */
	if (parabole) {                                           /* parabole grillagee de 24 dBi : lobe de 12 deg, lobes secondaires ondules vers -24 dB */
		double lat = -24 + 4 * cos(e * M_PI / 9) - 4 * fabs(e) / 180;
		ant = -3 * pow(2 * e / 12, 2); if (ant < lat) ant = lat;
	}
	return P1M - 25 * log10(d) + ant + bruit * gauss(&graine);
}

/* un tour complet a la position (x, y), a `vitesse` deg/s ; renvoie l'erreur de direction */
static double un_tour_a(double x, double y, double tx, double ty, double vitesse)
{
	placer(x, y);
	double cap0 = alea01(&graine) * 360;
	g_cap = (float)cap0;                                      /* boussole en marche avant de commencer */
	tour_debut();
	for (int i = 0; i < 1800 && g_tour.actif; i++) {          /* 10 Hz, jusqu'a la fin du tour ou a son delai */
		essai_ms += 100; placer(x, y);
		g_cap = (float)fmod(cap0 + i * vitesse / 10 + 2 * gauss(&graine) + 7200, 360);   /* boussole a +-2 deg */
		if (i % 5 == 0 && alea01(&graine) > 0.1) {            /* trame toutes les 500 ms, 10 % perdues */
			double nv = niveau(x, y, g_cap, tx, ty, 3);
			if (nv >= sensibilite) tour_trame((float)nv);
		}
		tour_tick();
	}
	double vrai = atan2(tx - x, ty - y) * 180 / M_PI;
	return fabs(fmod(g_tour.brg - vrai + 540, 360) - 180);
}
/* un tour complet en 30 s (12 deg/s) */
static double un_tour(double x, double y, double tx, double ty) { return un_tour_a(x, y, tx, ty, 12); }

static void essai_tours(void)
{
	double tx = 60, ty = 90;                                  /* nid a ~108 m */
	double e1 = un_tour(0, 0, tx, ty);
	printf("  tour 1 : direction %.0f deg, erreur %.1f deg, contraste %.1f dB, %d cases\n", g_tour.brg, e1, g_tour.ctr, g_tour.n);
	VERIF(g_tour.ok, "tour 1 pas abouti");
	VERIF(e1 < 15, "tour 1 : erreur %.1f deg", e1);
	VERIF(g_tour.ctr > 6, "contraste %.1f dB", g_tour.ctr);
	VERIF(tour_fixer() == 1, "point 1 refuse");
	double e2 = un_tour(50, 0, tx, ty);
	VERIF(e2 < 15, "tour 2 : erreur %.1f deg", e2);
	tour_fixer();
	double la, lo; float err;
	bool ok = tour_nid(&la, &lo, &err);
	double dx = (lo - LO) * KX - tx, dy = (la - LA) * KY - ty;
	printf("  2 tours a 50 m l'un de l'autre : nid a %.0f m du vrai, erreur annoncee %.0f m\n", hypot(dx, dy), err);
	VERIF(ok, "croisement impossible");
	VERIF(hypot(dx, dy) < 40, "nid a %.0f m du vrai", hypot(dx, dy));
	VERIF(hypot(dx, dy) < 2.5 * err, "erreur annoncee %.0f m trop optimiste (ecart reel %.0f m)", err, hypot(dx, dy));
	VERIF(n_nest == 1 && g_cible, "ligne nest %d, cible %d", n_nest, g_cible);
	un_tour(20, 60, tx, ty); tour_fixer();
	tour_nid(&la, &lo, &err);
	dx = (lo - LO) * KX - tx; dy = (la - LA) * KY - ty;
	printf("  3 tours : nid a %.0f m du vrai, erreur annoncee %.0f m\n", hypot(dx, dy), err);
	VERIF(hypot(dx, dy) < 25, "3 tours : nid a %.0f m", hypot(dx, dy));
	/* directions presque paralleles : pas de croisement */
	tour_effacer();
	un_tour(0, 0, tx, ty); tour_fixer(); un_tour(3, 3, tx, ty); tour_fixer();
	VERIF(!tour_nid(&la, &lo, &err) || err > 30, "2 tours au meme endroit donnent un nid trop sur (%.0f m)", err);
}

/* on part a 180 m du nid et on se rapproche en zigzag (cap vers le nid a +-60 deg pres, change toutes les 20 s),
 * 1 m/s, une trame toutes les 500 ms ; arret a 15 m du nid ou au bout de 15 min */
static double une_marche(double p1m_connu, int *n)
{
	double tx = 40, ty = 90, x = tx - 150, y = ty - 100, cap = 0;
	est_raz();
	for (int i = 0; i < 1800 && hypot(x - tx, y - ty) > 15; i++) {
		essai_ms += 500;
		if (i % 40 == 0) cap = atan2(tx - x, ty - y) * 180 / M_PI + 60 * gauss(&graine);
		x += 0.5 * sin(cap * M_PI / 180); y += 0.5 * cos(cap * M_PI / 180);
		placer(x, y);
		double ant = atan2(tx - x, ty - y) * 180 / M_PI + ANT * gauss(&graine);   /* antenne a peu pres vers le signal */
		g_cap = (float)fmod(ant + 720, 360);                   /* la boussole donne la direction de l'antenne */
		double v = niveau(x, y, ant, tx, ty, BRUIT);
		if (v > -100) est_mesure(g_gps.lat, g_gps.lon, (float)v, (float)p1m_connu);
		if (i % 2 == 0) est_tick();
	}
	for (int k = 0; k < 5; k++) est_tick();
	*n = g_est.n;
	double dx = (g_est.lon - LO) * KX - tx, dy = (g_est.lat - LA) * KY - ty;
	return hypot(dx, dy);
}
static int cmpd(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }
static void essai_marche(void)
{
	/* 12 marches differentes par cas : precision mediane et honnetete de l'erreur annoncee */
	for (int etal = 0; etal < 2; etal++) {
		double ds[12]; int valides = 0, menteuses = 0, n;
		for (int k = 0; k < 12; k++) {
			double d = une_marche(etal ? P1M - 5 : 0, &n);    /* P1m etalonne de la meme facon (antenne a la main : ~5 dB de perte) */
			ds[k] = d;
			if (g_est.ok) { valides++; if (d > 3 * g_est.err + 10 || d > 80) menteuses++; }
		}
		qsort(ds, 12, sizeof ds[0], cmpd);
		printf("  marche vers le nid (P1m %s) : ecart median %.0f m, pire %.0f m, %d/12 validees, %d trop optimistes\n",
		       etal ? "etalonne" : "inconnu", ds[6], ds[11], valides, menteuses);
		VERIF(menteuses == 0, "%d estimations validees mais fausses", menteuses);
		VERIF(ds[6] < (etal ? 40 : 60), "ecart median %.0f m", ds[6]);
		if (etal) VERIF(valides >= 7, "seulement %d/12 estimations validees", valides);
	}
	/* marche sans s'approcher (reste a 120-180 m) : l'estimation ne doit pas se dire fiable a tort */
	double tx = 40, ty = 90; est_raz();
	for (int i = 0; i < 1200; i++) {
		essai_ms += 500;
		double a = i * 0.25 * M_PI / 180, r = 150 + 30 * sin(i / 50.0);
		double x = tx + r * sin(a), y = ty + r * cos(a);
		placer(x, y);
		g_cap = -1;                                           /* sans boussole : antenne supposee sans direction */
		double v = niveau(x, y, 0, tx, ty, BRUIT);
		if (v > -100) est_mesure(g_gps.lat, g_gps.lon, (float)v, 0);
		if (i % 2 == 0) est_tick();
	}
	if (g_est.n < 3) return;                                  /* rien entendu : rien a verifier */
	double dx = (g_est.lon - LO) * KX - tx, dy = (g_est.lat - LA) * KY - ty;
	printf("  tour du nid a 150 m sans s'approcher : nid a %.0f m, erreur annoncee %.0f m, ok=%d\n", hypot(dx, dy), g_est.err, g_est.ok);
	VERIF(!g_est.ok || hypot(dx, dy) < 60, "validee a tort (%.0f m)", hypot(dx, dy));
}

/* Parabole de 24 dBi sur le portatif : NP tours d'une minute (6 deg/s), nid a 300 m dans une direction quelconque.
 * Avec le reglage « parabole », la direction doit etre nettement meilleure qu'avec l'antenne directive ; avec l'ancien
 * reglage (lobe de 60 deg ajuste sur un lobe de 12 deg), elle est mauvaise : c'est ce que le reglage corrige.
 * La boussole simulee a 2 deg de bruit et aucun biais : sur le terrain, un biais (metal proche, etalonnage) s'ajoute
 * tel quel a l'erreur. */
#define NP 200
static int cmpd(const void *a, const void *b);
static void essai_parabole(void)
{
	static double e[2][NP], d[NP];
	parabole = true;
	for (int reglage = 1; reglage >= 0; reglage--) {
		g_cfg.antenne = (uint8_t)reglage;
		for (int k = 0; k < NP; k++) {
			double a = alea01(&graine) * 2 * M_PI;
			e[reglage][k] = un_tour_a(0, 0, 300 * sin(a), 300 * cos(a), 6);
			VERIF(g_tour.ok, "tour %d pas abouti (reglage %d)", k, reglage);
		}
		qsort(e[reglage], NP, sizeof e[0][0], cmpd);
	}
	printf("  parabole 24 dBi, %d tours d'une minute : erreur mediane %.1f deg, 9 sur 10 sous %.1f, pire %.1f avec le reglage parabole ;\n"
	       "    %.1f deg, %.1f et %.1f sans\n", NP, e[1][NP / 2], e[1][NP * 9 / 10], e[1][NP - 1], e[0][NP / 2], e[0][NP * 9 / 10], e[0][NP - 1]);
	VERIF(e[1][NP / 2] < 2 && e[1][NP * 9 / 10] < 5 && e[1][NP - 1] < 15, "parabole : erreur mediane %.1f deg, pire %.1f", e[1][NP / 2], e[1][NP - 1]);
	VERIF(e[0][NP / 2] > 2 * e[1][NP / 2], "le reglage parabole n'apporte rien (%.1f contre %.1f deg)", e[1][NP / 2], e[0][NP / 2]);
	VERIF(g_tour.ctr > 15, "contraste d'une parabole : %.1f dB", g_tour.ctr);
	parabole = false; g_cfg.antenne = 0;
	/* l'antenne directive d'origine reste aussi precise qu'avant */
	for (int k = 0; k < NP; k++) { double a = alea01(&graine) * 2 * M_PI; d[k] = un_tour(0, 0, 150 * sin(a), 150 * cos(a)); }
	qsort(d, NP, sizeof d[0], cmpd);
	printf("  antenne directive, %d tours de 30 s : erreur mediane %.1f deg, 9 sur 10 sous %.1f, pire %.1f\n", NP, d[NP / 2], d[NP * 9 / 10], d[NP - 1]);
	VERIF(d[NP / 2] < 4 && d[NP * 9 / 10] < 8 && d[NP - 1] < 20, "antenne directive : erreur mediane %.1f deg, pire %.1f", d[NP / 2], d[NP - 1]);
	tour_effacer();
}

/* Limite de portee : le tag n'est recu que lorsque l'antenne pointe a peu pres vers lui (le sommet du lobe depasse la
 * sensibilite de 8 dB, tout le reste du tour est muet). Le tour doit aboutir quand meme, des que tous les caps ont ete
 * explores, et donner la direction avec une precision annoncee honnete. */
static void essai_secteur(void)
{
	static double e[NP];
	for (int ant = 1; ant >= 0; ant--) {
		parabole = ant; g_cfg.antenne = (uint8_t)ant;
		double dist = ant ? 2000 : 600, sommet = P1M - 25 * log10(dist);
		sensibilite = sommet - 8;
		int aboutis = 0, dans3 = 0; double ctr_min = 1e9, sig_moy = 0;
		for (int k = 0; k < NP; k++) {
			double a = alea01(&graine) * 2 * M_PI;
			e[k] = un_tour_a(0, 0, dist * sin(a), dist * cos(a), ant ? 6 : 12);
			if (!g_tour.ok) { e[k] = 180; continue; }
			aboutis++; sig_moy += g_tour.sig;
			if (e[k] <= 3 * g_tour.sig) dans3++;
			if (g_tour.ctr < ctr_min) ctr_min = g_tour.ctr;
		}
		qsort(e, NP, sizeof e[0], cmpd);
		printf("  limite de portee, %s : %d tours sur %d aboutis, erreur mediane %.1f deg, 9 sur 10 sous %.1f, pire %.1f ; precision annoncee %.1f deg\n",
		       ant ? "parabole" : "antenne directive", aboutis, NP, e[NP / 2], e[NP * 9 / 10], e[NP - 1], sig_moy / (aboutis ? aboutis : 1));
		VERIF(aboutis >= NP * 95 / 100, "limite de portee (%s) : %d tours aboutis sur %d", ant ? "parabole" : "directive", aboutis, NP);
		VERIF(e[NP / 2] < (ant ? 3 : 12) && e[NP * 9 / 10] < (ant ? 8 : 30), "limite de portee : erreur mediane %.1f deg, 9 sur 10 sous %.1f", e[NP / 2], e[NP * 9 / 10]);
		VERIF(dans3 >= aboutis * 95 / 100, "precision annoncee trop optimiste : %d tours sur %d dans 3 sigma", dans3, aboutis);
		VERIF(ctr_min >= 4, "contraste envoye a l'appli sous 4 dB (%.1f) : elle rejetterait le tour", ctr_min);
	}
	/* tour bacle : la moitie des caps seulement, rien d'entendu ailleurs -> refuse */
	parabole = true; g_cfg.antenne = 1; sensibilite = P1M - 25 * log10(2000.0) - 8;
	placer(0, 0); g_cap = 10; tour_debut();
	for (int i = 0; i < 1600 && g_tour.actif; i++) {
		essai_ms += 100; g_cap = (float)fmod(10 + (i % 300) * 0.6, 360);   /* va-et-vient sur 180 deg, tag au nord */
		if (i % 5 == 0) { double nv = niveau(0, 0, g_cap, 0, 2000, 3); if (nv >= sensibilite) tour_trame((float)nv); }
		tour_tick();
	}
	VERIF(!g_tour.actif && !g_tour.ok, "un demi-tour ne doit pas donner de direction (ok=%d)", g_tour.ok);
	parabole = false; g_cfg.antenne = 0; sensibilite = -1000;
	tour_effacer();
}

static void essai_geo(void)
{
	float d = distance_m(45.0, 3.0, 45.009, 3.0);
	VERIF(fabsf(d - 1000.8f) < 2, "distance %.1f m", d);
	VERIF(fabsf(cap_vers(45, 3, 45, 3.01) - 90) < 0.5f, "cap vers l'est %.1f", cap_vers(45, 3, 45, 3.01));
	VERIF(fabsf(niveau_dist(-70, -50) - 6.3f) < 0.1f, "distance d'apres le niveau : %.2f m", niveau_dist(-70, -50));
}
float niveau_dist(float niveau, float p1m) { return p1m ? powf(10, (p1m - niveau) / (10 * g_cfg.nexp)) : -1; }

int main(void)
{
	KX = 111320 * cos(LA * M_PI / 180);
	essai_geo();
	essai_tours();
	essai_marche();
	essai_parabole(); essai_secteur();
	return BILAN("portatif");
}
