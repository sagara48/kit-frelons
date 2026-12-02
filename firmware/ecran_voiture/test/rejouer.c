/* Rejeu sur PC d'une sortie enregistree par l'ecran (carte SD : RELEV/Rnnnn.CSV) : les lignes du toit repassent dans le
 * meme code que sur l'ecran (data.c, estim.c, pfroute.c, fusion.c) au rythme de leur heure GPS.
 *   ./rejouer.sh R0012.CSV                      -> estimations finales de chaque tag
 *   ./rejouer.sh R0012.CSV 44.8123 3.4567       -> + ecart avec le vrai nid (lat lon)
 *   ./rejouer.sh R0012.CSV 44.8123 3.4567 9     -> + suivi.csv : evolution du nid en roulant du tag 9, trame par trame
 * Sert a regler pfroute.c (ecarts types, plancher des reflets, modele de niveau) sur de vraies sorties. */
#include "toit_app.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int64_t horloge_us;
int64_t esp_timer_get_time(void) { return horloge_us += 1000; }   /* +1 ms par appel, recale sur l'heure GPS */

static void ligne_tag(const char *nom, bool ok, double la, double lo, float err, double vla, double vlo)
{
	if (!ok) { printf("  %-22s -\n", nom); return; }
	printf("  %-22s %.6f %.6f  annonce +- %4.0f m", nom, la, lo, err);
	if (vla != 0) printf("   ecart reel %5.0f m", geo_dist_m(la, lo, vla, vlo));
	printf("\n");
}

int main(int argc, char **argv)
{
	if (argc < 2) { fprintf(stderr, "usage : %s Rnnnn.CSV [lat lon du vrai nid [tag suivi]]\n", argv[0]); return 2; }
	FILE *f = fopen(argv[1], "r"); if (!f) { perror(argv[1]); return 2; }
	double vla = argc >= 4 ? atof(argv[2]) : 0, vlo = argc >= 4 ? atof(argv[3]) : 0;
	int suivi = argc >= 5 ? atoi(argv[4]) : -1;
	FILE *cs = suivi >= 0 ? fopen("suivi.csv", "w") : NULL;
	if (cs) fprintf(cs, "heure,trames,sur,lat,lon,annonce_m,ecart_reel_m\n");
	char l[512], c[512]; long n = 0, nr = 0; long long u0 = 0;
	while (fgets(l, sizeof l, f)) {
		if (l[0] != 'R' && l[0] != 'S' && l[0] != 'N' && l[0] != 'E') continue;   /* @ = evenements de l'ecran */
		if (l[0] == 'R') {
			long long u = atoll(l + 2);
			if (u > 1000000000LL) { if (!u0) u0 = u; int64_t t = (u - u0 + 1) * 1000000LL; if (t > horloge_us) horloge_us = t; }
			nr++;
		}
		strcpy(c, l); data_line(c); n++;
		if (n % 50 == 0) fusion_tick();
		if (cs && l[0] == 'R' && atoi(strchr(l + 2, ',') + 1) == suivi) {
			double la, lo; float e; bool ok = pfr_get((uint8_t)suivi, &la, &lo, &e);
			if (pfr_frames((uint8_t)suivi) > 1)
				fprintf(cs, "%lld,%d,%d,%.6f,%.6f,%.0f,%.0f\n", atoll(l + 2), pfr_frames((uint8_t)suivi), ok, la, lo, e, vla != 0 ? geo_dist_m(la, lo, vla, vlo) : -1);
		}
	}
	fclose(f); fusion_tick();
	if (cs) { fclose(cs); printf("suivi.csv ecrit (tag %d)\n", suivi); }
	printf("%ld lignes rejouees dont %ld relevements, %.0f min de sortie, trajet %d points\n", n, nr, horloge_us / 6e7, g_ntrack);
	for (int i = 0; i < MAX_TAGS; i++) {
		tag_t *t = &g_tags[i]; if (!t->used) continue;
		double la, lo; float e; bool ok = pfr_get(t->id, &la, &lo, &e);
		printf("Tag %02u : %d relevements gardes\n", t->id, t->nlines);
		ligne_tag("relevements croises", t->nest_ok, t->nest_lat, t->nest_lon, t->nest_err_m, vla, vlo);
		if (pfr_frames(t->id)) {
			char nom[40]; snprintf(nom, sizeof nom, "en roulant (%d tr.)%s", pfr_frames(t->id), ok ? "" : " ?");
			ligne_tag(nom, true, la, lo, e, vla, vlo);
		}
		ligne_tag("fusion", t->fus_ok, t->fus_lat, t->fus_lon, t->fus_err, vla, vlo);
		if (t->fus_ok) { char s[96]; fusion_src_text(t, s, sizeof s); printf("  %-22s %s\n", "sources", s); }
	}
	return 0;
}
