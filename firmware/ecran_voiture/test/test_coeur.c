/* Test sur PC : lignes aleatoires ou tronquees (aucun plantage), scenario de releves croises (nid trouve),
 * cle du kit et reponse au defi (comparees a Python). Compilation : voir test.sh */
#include "toit_app.h"
#include "sha256.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void aleatoire(char *b, int n)
{
	static const char *deb[] = { "S,", "R,", "C,", "K,", "N,", "V,", "E,", "D,", "d,", "P,", "A,", "" };
	int o = sprintf(b, "%s", deb[rand() % 12]);
	while (o < n - 1) {
		int k = rand() % 10;
		if (k < 5) o += snprintf(b + o, n - o, "%d", rand() % 2000 - 1000);
		else if (k < 7) o += snprintf(b + o, n - o, "%.6f", 45 + (rand() % 1000) / 1e4);
		else if (k < 9) b[o++] = ",;:"[rand() % 3];
		else b[o++] = (char)(rand() % 255 + 1);
		if (rand() % 25 == 0) break;
	}
	b[o < n ? o : n - 1] = 0;
}
int main(void)
{
	/* 1) cle du kit */
	uint8_t k[32], m[32]; const char *s = "frelons-kit:ABCD1234EFGH5678";
	fr_sha256((const uint8_t *)s, strlen(s), k);
	uint8_t defi[16]; for (int i = 0; i < 16; i++) defi[i] = (uint8_t)(i * 17);
	fr_hmac_sha256(k, 32, defi, 16, m);
	printf("cle "); for (int i = 0; i < 32; i++) printf("%02x", k[i]); printf("\nrep "); for (int i = 0; i < 16; i++) printf("%02x", m[i]); printf("\n");
	/* 2) scenario : voiture qui tourne autour d'un nid, le toit envoie des releves */
	double nla = 45.0483716, nlo = 3.8839642; char l[256];
	for (int i = 0; i < 120; i++) {
		double a = i * 3.0 * D2R, la = nla + 400 * cos(a) / KY, lo = nlo + 400 * sin(a) / kx_of(nla);
		float b = geo_bearing(la, lo, nla, nlo) + (rand() % 11 - 5);
		snprintf(l, sizeof l, "S,1700000000,80,4.0,0,15,9,%.7f,%.7f,%.1f,20,%d,1700000000,0", la, lo, fmod(i * 3.0 + 90, 360), i); data_line(l);
		snprintf(l, sizeof l, "R,1700000000,7,%d,-70,-80,-90,-85,-75,0,%.1f,80,%.7f,%.7f,0,20,90", i, b < 0 ? b + 360 : b, la, lo); data_line(l);
	}
	for (int k2 = 0; k2 < 40; k2++) fusion_tick();
	tag_t *t = tag_get(7, false);
	if (!t) { printf("ECHEC : tag 7 absent\n"); return 1; }
	printf("tag 7 : %d releves, nid %s a %.0f m du vrai (+-%.0f m)\n", t->nlines, t->nest_ok ? "trouve" : "ABSENT",
		t->nest_ok ? geo_dist_m(t->nest_lat, t->nest_lon, nla, nlo) : -1.0, t->nest_err_m);
	if (!t->nest_ok || geo_dist_m(t->nest_lat, t->nest_lon, nla, nlo) > 60) { printf("ECHEC estimation\n"); return 1; }
	/* 3) drone : un vol au-dessus du nid */
	for (int i = 0; i < 300; i++) {
		double a = i / 300.0 * 4 * M_PI, r = 150 * (1 - i / 400.0), la = nla + r * cos(a) / KY, lo = nlo + r * sin(a) / kx_of(nla);
		double d = hypot(r, 25); int rs = (int)(-50 - 22 * log10(d / 10)) + rand() % 5 - 2;
		snprintf(l, sizeof l, "D,%d,%.7f,%.7f,%.1f,1,12,80,-90,5,1,7:%d", i, la, lo, 600.0 + (i > 10 ? 30 : i * 3), rs); drone_line(l);
	}
	for (int i = 0; i < 200; i++) drone_estimate_tick();
	printf("drone : nid 3D %s a %.0f m du vrai (+-%.0f m, hauteur %.0f m)\n", g_dest[7].ok ? "trouve" : "ABSENT",
		g_dest[7].ok ? geo_dist_m(g_dest[7].lat, g_dest[7].lon, nla, nlo) : -1.0, g_dest[7].err_m, g_dest[7].h);
	/* 4) lignes aleatoires */
	srand(1);
	for (int i = 0; i < 300000; i++) {
		aleatoire(l, 1 + rand() % 250);
		if (l[0] == 'D' || l[0] == 'd' || l[0] == 'P') drone_line(l); else data_line(l);
		if (i % 1000 == 0) { fusion_tick(); bait_tick(); drone_estimate_tick(); drone_watch(); char st[256]; bait_status(7, st, sizeof st); }
	}
	printf("300 000 lignes aleatoires : OK\n");
	return 0;
}
