/* Essais du chef du toit : direction d'un tag par les 4 voies (angle_relatif) et etalonnage (calib_fin) sur des
 * mesures simulees a partir du modele des panneaux, avec bruit. */
#include "essai.h"
#include <math.h>
#include <stdarg.h>
#include "chef.h"
#include <stdlib.h>

int64_t essai_ms;
cfg_t g_cfg = { .fwd = 0, .beam = 70, .vmin = 4 };
gps_t g_gps;
static char derniere[256];
void lien_printf(const char *fmt, ...) { va_list a; va_start(a, fmt); vsnprintf(derniere, sizeof derniere, fmt, a); va_end(a); }
bool lien_connecte(void) { return true; }
void boite_ecrire(const char *l, int64_t u) { (void)l; (void)u; }
int64_t gps_utc(void) { return 1764600000 + essai_ms / 1000; }
void cfg_save(void) {}
bool gps_position_a(int64_t t, double *lat, double *lon, float *cap, float *kmh) { (void)t; (void)lat; (void)lon; (void)cap; (void)kmh; return false; }
ecoute_t g_ecoute;
static bool voies_v3 = true;
bool voies_ecoute_possible(void) { return voies_v3; }
float cap_voiture(int *s) { *s = 0; return g_gps.cap >= 0 && g_gps.kmh >= g_cfg.vmin ? g_gps.cap : -1; }

static double modele(double d, double beam) { double x = 2 * d / beam, p = -3 * x * x; return p < -25 ? -25 : p; }
static double ecart(double a, double b) { return fmod(a - b + 540.0, 360.0) - 180.0; }
static uint32_t graine = 12345;

/* diagramme « reel » des panneaux pour l'essai du diagramme mesure : ondulations et lobe arriere plus fort que le modele */
static int reel;
static double panneau(double e, double beam)
{
	double p = modele(e, beam);
	if (reel) { p += 2.5 * sin(e * 0.06) + (fabs(e) > 110 ? 9 : 0); if (fabs(e) < 30) p += e > 0 ? 1.5 : -1.5; }
	return p;
}
static void mesures(double phi, double niv, double fwd, double beam, const double g[4], double bruit, float r[4])
{
	for (int i = 0; i < 4; i++) {
		double v = niv + panneau(ecart(phi, fwd + 90 * i), beam) + g[i] + bruit * gauss(&graine);
		r[i] = v < -100 ? -128 : (float)v;                    /* sous la sensibilite : voie absente */
	}
}
static int cmpf(const void *a, const void *b) { float x = *(const float *)a, y = *(const float *)b; return (x > y) - (x < y); }

static void essai_direction(void)
{
	const double g[4] = { 1.5, -2, 0.5, 0 };
	g_cfg.fwd = 10; g_cfg.beam = 70; for (int i = 0; i < 4; i++) g_cfg.gain[i] = (float)g[i];
	float err[400]; int n = 0, sans = 0;
	for (double th = 0; th < 360; th += 1.9) {
		float r[4], q; mesures(th, -72, 10, 70, g, 1.5, r);
		float a = angle_relatif(r, &q);
		if (a < 0) { sans++; continue; }
		err[n++] = fabsf((float)ecart(a, th));
	}
	qsort(err, n, sizeof err[0], cmpf);
	printf("  direction (bruit 1,5 dB) : erreur mediane %.1f deg, 90 %% sous %.1f deg, max %.1f deg\n", err[n / 2], err[n * 9 / 10], err[n - 1]);
	VERIF(sans == 0, "%d directions sans reponse", sans);
	VERIF(err[n / 2] < 6, "erreur mediane %.1f deg", err[n / 2]);
	VERIF(err[n * 9 / 10] < 15, "erreur a 90 %% : %.1f deg", err[n * 9 / 10]);
	/* signal faible : deux voies seulement */
	float r[4] = { -90, -96, -128, -128 }, q;
	float a = angle_relatif(r, &q);
	VERIF(a >= 0 && q < 70, "2 voies faibles : angle %.0f qualite %.0f (qualite attendue faible)", a, q);
}

static float etalonner(double fwd, double beam, const double g[4], double bruit)
{
	g_cfg.fwd = 0; g_cfg.beam = 70; g_cfg.pat_ok = false; for (int i = 0; i < 4; i++) g_cfg.gain[i] = 0;
	const double tla = 45.05, tlo = 3.88, kx = 111320 * cos(tla * M_PI / 180), ky = 110540;
	g_gps = (gps_t){ .fix = true, .lat = tla, .lon = tlo, .vu_ms = essai_ms };
	calib_pos(); calib_debut(7);
	for (int k = 0; k < 8; k++) {
		double cap = k * 45 + 10, c = cap * M_PI / 180, off = 25 + 5 * k;
		for (double s = -250; s <= 250; s += 2.8) {
			double x = s * sin(c) + off * cos(c), y = s * cos(c) - off * sin(c);
			essai_ms += 500;
			g_gps.lat = tla + y / ky; g_gps.lon = tlo + x / kx; g_gps.cap = (float)cap; g_gps.kmh = 20; g_gps.vu_ms = essai_ms;
			double b = atan2(-x, -y) * 180 / M_PI, phi = fmod(b - cap + 720, 360);
			double d = hypot(x, y), niv = -45 - 22 * log10(d / 10);
			float r[4]; mesures(phi, niv, fwd, beam, g, bruit, r);
			calib_mesure(7, r);
		}
	}
	calib_fin();
	return 0;
}
/* erreur mediane de direction sur des trames neuves */
static float erreur_mediane(double fwd, double beam, const double g[4], double bruit)
{
	float err[200]; int n = 0;
	for (double th = 0; th < 360; th += 1.9) {
		float r[4], q; mesures(th, -70, fwd, beam, g, bruit, r);
		float a = angle_relatif(r, &q);
		if (a >= 0) err[n++] = fabsf((float)ecart(a, th));
	}
	qsort(err, n, sizeof err[0], cmpf);
	return err[n / 2];
}
static void essai_diagramme(void)
{
	const double g[4] = { 1, -1, 0.5, -0.5 };
	reel = 1;
	etalonner(15, 75, g, 1.0);
	printf("  panneaux non ideaux, etalonnage : %s\n", derniere);
	int nchamps = 0; for (const char *p = derniere; *p; p++) nchamps += *p == ',';
	VERIF(nchamps == 9, "ligne K a %d champs (10 attendus)", nchamps + 1);
	float diag_err = (float)atof(strrchr(derniere, ',') + 1);
	VERIF(g_cfg.pat_ok && diag_err >= 0, "diagramme mesure non retenu (%s)", derniere);
	float avec = erreur_mediane(15, 75, g, 1.0);
	g_cfg.pat_ok = false; float sans = erreur_mediane(15, 75, g, 1.0); g_cfg.pat_ok = true;
	printf("  erreur mediane : %.1f deg avec le modele, %.1f deg avec le diagramme mesure\n", sans, avec);
	VERIF(avec < sans, "le diagramme mesure n'ameliore pas (%.1f contre %.1f)", avec, sans);
	reel = 0; g_cfg.pat_ok = false;
}

static void essai_etalonnage(void)
{
	/* vrais reglages, inconnus du chef */
	const double fwd = 25, beam = 80, g[4] = { 2, -1.5, 0, -0.5 };
	g_cfg.fwd = 0; g_cfg.beam = 70; for (int i = 0; i < 4; i++) g_cfg.gain[i] = 0;
	const double tla = 45.05, tlo = 3.88, kx = 111320 * cos(tla * M_PI / 180), ky = 110540;
	g_gps = (gps_t){ .fix = true, .lat = tla, .lon = tlo, .vu_ms = essai_ms };
	calib_pos();
	VERIF(!strcmp(derniere, "K,POS"), "calpos : %s", derniere);
	calib_debut(7);
	VERIF(!strcmp(derniere, "K,GO"), "cal : %s", derniere);
	/* passages en ligne droite devant le tag, dans 8 directions, a 25-60 m de lui */
	for (int k = 0; k < 8; k++) {
		double cap = k * 45 + 10, c = cap * M_PI / 180, off = 25 + 5 * k;
		for (double s = -250; s <= 250; s += 2.8) {           /* 20 km/h, une mesure toutes les 500 ms */
			double x = s * sin(c) + off * cos(c), y = s * cos(c) - off * sin(c);
			essai_ms += 500;
			g_gps.lat = tla + y / ky; g_gps.lon = tlo + x / kx; g_gps.cap = (float)cap; g_gps.kmh = 20; g_gps.vu_ms = essai_ms;
			double b = atan2(-x, -y) * 180 / M_PI, phi = fmod(b - cap + 720, 360);
			double d = hypot(x, y), niv = -45 - 22 * log10(d / 10);
			float r[4]; mesures(phi, niv, fwd, beam, g, 2.0, r);
			calib_mesure(7, r);
		}
	}
	int n = calib_n();
	calib_fin();
	printf("  etalonnage sur %d trames : %s\n", n, derniere);
	VERIF(n >= 300, "trames retenues : %d", n);
	VERIF(derniere[0] == 'K' && derniere[2] != 'E', "resultat : %s", derniere);
	VERIF(fabs(ecart(g_cfg.fwd, fwd)) < 4, "orientation %.1f au lieu de %.0f", g_cfg.fwd, fwd);
	VERIF(fabs(g_cfg.beam - beam) < 12, "ouverture %.1f au lieu de %.0f", g_cfg.beam, beam);
	for (int i = 0; i < 4; i++) VERIF(fabs(g_cfg.gain[i] - g[i]) < 1.0, "gain voie %d : %.2f au lieu de %.1f", i, g_cfg.gain[i], g[i]);
	/* trop peu de trames : refus */
	calib_debut(7); for (int i = 0; i < 10; i++) { essai_ms += 500; float r[4] = { -60, -70, -80, -75 }; g_gps.vu_ms = essai_ms; g_gps.lat += 0.0005; calib_mesure(7, r); }
	calib_fin();
	VERIF(!strncmp(derniere, "K,ERR", 5), "10 trames acceptees : %s", derniere);
}

/* trames longue portee : pas de relevement en ecoute double, relevement de qualite reduite en ecoute « loin » */
static void essai_longue_portee(void)
{
	g_cfg.fwd = 0; g_cfg.beam = 70; g_cfg.pat_ok = false; for (int i = 0; i < 4; i++) g_cfg.gain[i] = 0;
	static rapport_t r[NV + 1], lp[NV + 1];
	float rel, ab, q; int tag, seq, v[5], drap; long long u;
	/* le tag est a 40 deg de l'avant : niveaux des 4 voies d'apres le modele, vers -92 dBm */
	const double g0[4] = { 0, 0, 0, 0 }; float niv[4]; graine = 777; mesures(40, -90, 0, 70, g0, 0, niv);
	for (int mode = 0; mode < 3; mode++) {
		/* 0 : ecoute double ; 1 : ecoute loin etablie ; 2 : ecoute loin mais une voie ancienne */
		essai_ms += 60000; ecoute_init(&g_ecoute, (uint32_t)essai_ms); ecoute_regler(&g_ecoute, true, (uint32_t)essai_ms);   /* reglage automatique */
		if (mode) { g_ecoute.loin = true; g_ecoute.depuis = (uint32_t)essai_ms - 5000; }
		voies_v3 = mode != 2;
		derniere[0] = 0;
		for (int f = 0; f < 8; f++) {
			memset(r, 0, sizeof r); memset(lp, 0, sizeof lp);
			if (f == 1) for (int k = 0; k < NV; k++) if (niv[k] > -127) { lp[k].n = 1; lp[k].m[0] = (mes_t){ 31, (int8_t)niv[k], (int8_t)niv[k], 1, 5, 0x80 | 60, 95 }; }
			essai_ms += 200; releve_fenetre(r, lp);
		}
		int n = sscanf(derniere, "R,%lld,%d,%d,%d,%d,%d,%d,%d,%f,%f,%f", &u, &tag, &seq, &v[0], &v[1], &v[2], &v[3], &v[4], &rel, &ab, &q);
		int est_lp = 0; { int v = 0; const char *c = derniere; while (*c && v < 18) if (*c++ == ',') v++; est_lp = *c == '1'; }   /* 19e champ */
		if (mode == 1) {
			printf("  longue portee, ecoute loin : relevement %.0f deg (vrai 40), qualite %.0f\n", rel, q);
			VERIF(n == 11 && tag == 31 && est_lp && fabsf(rel - 40) < 12 && q >= 40 && q <= 60, "relevement longue portee : %s", derniere);
		} else VERIF(n == 11 && tag == 31 && est_lp && rel < 0 && q == 0, "mode %d : relevement donne a tort : %s", mode, derniere);
	}
	{
		/* chrono du tag (firmware 5) : les deux derniers champs de la ligne R, une fois, quand l'omni l'a entendu */
		int prec = -1, cours = -1;
		for (int tour = 0; tour < 2; tour++) {
			derniere[0] = 0;
			for (int f = 0; f < 8; f++) {
				memset(r, 0, sizeof r); memset(lp, 0, sizeof lp);
				for (int k = 0; k < NV; k++) { r[k].n = 1; r[k].m[0] = (mes_t){ 44, -70, -70, 1, (uint8_t)f, 62, 95 }; }
				if (tour == 0 && f == 2) { r[NV].n = 1; r[NV].m[0] = (mes_t){ 44, -75, -75, 1, 2, 62, 95, 55, 171 }; }   /* omni : sejour 55 s, dehors depuis 360 s */
				essai_ms += 200; releve_fenetre(r, lp);
			}
			const char *c = derniere; int v = 0; while (*c && v < 19) if (*c++ == ',') v++;
			sscanf(c, "%d,%d", &prec, &cours);
			if (tour == 0) VERIF(prec == 55 && cours == 171 && tag_duree_s(55) == 55 && tag_duree_s(171) == 360, "chrono du tag absent de la ligne R : %s", derniere);
			else VERIF(prec == 0 && cours == 0, "chrono du tag repete sans avoir ete entendu : %s", derniere);
		}
		VERIF(tag_duree_code(0) == 1 && tag_duree_code(150) == 150 && tag_duree_code(154) == 150 && tag_duree_code(156) == 151 && tag_duree_code(1190) == 254 && tag_duree_code(5000) == 255
		      && tag_duree_s(0) == -1 && tag_duree_s(254) == 1190, "code des durees");
	}
	/* une trame 1M ramene les regles habituelles et dit a l'ecoute qu'un tag est pres */
	uint32_t avant = g_ecoute.dernier_1m;
	memset(r, 0, sizeof r); memset(lp, 0, sizeof lp);
	r[0].n = 1; r[0].m[0] = (mes_t){ 31, -70, -70, 1, 6, 62, 95 };
	essai_ms += 200; releve_fenetre(r, lp);
	VERIF(g_ecoute.dernier_1m != avant, "trame 1M pas vue par l'ecoute");
}

int main(void)
{
	essai_direction();
	essai_longue_portee();
	essai_etalonnage();
	essai_diagramme();
	return BILAN("toit");
}
