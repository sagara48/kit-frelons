/* Ou rouler pour croiser : plus grand trou des directions vues depuis le nid (port de appli/src/calc/croiser.ts). */
#include "toit_app.h"
#include <stdlib.h>

#define TROU_MIN 140
static int cmpf(const void *a, const void *b) { float x = *(const float *)a, y = *(const float *)b; return x < y ? -1 : x > y; }

bool croiser(tag_t *t, croise_t *c)
{
	if (!t || !(t->fus_ok || t->nest_ok)) return false;
	double nla = t->fus_ok ? t->fus_lat : t->nest_lat, nlo = t->fus_ok ? t->fus_lon : t->nest_lon;
	float ph[MAX_LINES], ds[MAX_LINES]; int n = 0;
	for (int i = 0; i < t->nlines; i++) {
		double d = geo_dist_m(nla, nlo, t->lines[i].lat, t->lines[i].lon);
		if (d <= 20) continue;
		ph[n] = geo_bearing(nla, nlo, t->lines[i].lat, t->lines[i].lon); ds[n] = (float)d; n++;
	}
	if (!n) return false;
	qsort(ph, n, sizeof ph[0], cmpf); qsort(ds, n, sizeof ds[0], cmpf);
	float trou = 360 - ph[n - 1] + ph[0], centre = fmodf(ph[n - 1] + trou / 2, 360);
	for (int i = 1; i < n; i++) { float g = ph[i] - ph[i - 1]; if (g > trou) { trou = g; centre = ph[i - 1] + g / 2; } }
	float d = ds[n / 2]; if (d < 150) d = 150; if (d > 800) d = 800;
	c->besoin = trou >= TROU_MIN; c->trou = trou; c->dir = fmodf(centre, 360); c->dist = d;
	c->lat = nla + d * cos(centre * D2R) / KY; c->lon = nlo + d * sin(centre * D2R) / kx_of(nla);
	return true;
}
