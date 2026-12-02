/* Nid estime en roulant : filtre a particules par tag (4 tags a la fois, en PSRAM), nourri par chaque ligne R
 * du toit (position de la voiture, relevement absolu, qualite, niveau ramene a +8 dBm).
 * Etat d'une particule : position du nid (x, y en metres autour du premier point) et niveau a 1 m (p, inconnu
 * pour le toit : appris avec la position). Modele : relevement ~ cap vers le nid (ecart type selon la qualite,
 * plancher pour les reflets) ; niveau ~ p - 25.log10(d), bruit 8 dB.
 * Sur : 15 trames, 100 m parcourus depuis la premiere, incertitude <= 80 m. Entre alors dans la fusion. */
#include "toit_app.h"
#include "esp_attr.h"
#include <math.h>
#include <string.h>
#include <stddef.h>

#define NP 512
#define NSLOT 4
#define DEG2RAD 0.017453292f
#define MPD 111320.0                                             /* metres par degre de latitude */

typedef struct { float x, y, p, lw; } part_t;
typedef struct {
	bool used; uint8_t tag; int nfr; uint32_t age;
	double la0, lo0; float base;                                 /* origine, plus grande distance a l'origine */
	float ex, ey, err;
	part_t P[NP];
} slot_t;
static EXT_RAM_BSS_ATTR slot_t S[NSLOT];
static uint32_t horloge, rng = 0x9e3779b9u;

static float urand(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (rng >> 8) * (1.0f / 16777216.0f); }
static float nrand(void) { float u = urand() + 1e-7f, v = urand(); return sqrtf(-2 * logf(u)) * cosf(6.2831853f * v); }

static void enu(const slot_t *s, double lat, double lon, float *x, float *y)
{
	*x = (float)((lon - s->lo0) * MPD * cos(s->la0 * 0.017453292519943295));
	*y = (float)((lat - s->la0) * MPD);
}
static slot_t *trouver(uint8_t tag, bool creer)
{
	slot_t *libre = NULL, *vieux = NULL;
	for (int i = 0; i < NSLOT; i++) {
		if (S[i].used && S[i].tag == tag) return &S[i];
		if (!S[i].used && !libre) libre = &S[i];
		if (S[i].used && (!vieux || S[i].age < vieux->age)) vieux = &S[i];
	}
	if (!creer) return NULL;
	slot_t *s = libre ? libre : vieux;                            /* le tag le moins recemment entendu laisse sa place */
	memset(s, 0, offsetof(slot_t, P)); s->tag = tag;
	return s;
}
static part_t au_hasard(float cx, float cy)                     /* n'importe ou a moins de 1,5 km */
{
	float d = 1500 * sqrtf(urand()), a = 6.2831853f * urand();
	return (part_t){ cx + d * sinf(a), cy + d * cosf(a), -55 + 25 * urand(), 0 };
}
static void estimer(slot_t *s)
{
	double sw = 0, mx = 0, my = 0, vx = 0, vy = 0;
	float m = -1e30f; for (int i = 0; i < NP; i++) if (s->P[i].lw > m) m = s->P[i].lw;
	for (int i = 0; i < NP; i++) { double w = expf(s->P[i].lw - m); sw += w; mx += w * s->P[i].x; my += w * s->P[i].y; }
	mx /= sw; my /= sw;
	for (int i = 0; i < NP; i++) { double w = expf(s->P[i].lw - m), dx = s->P[i].x - mx, dy = s->P[i].y - my; vx += w * dx * dx; vy += w * dy * dy; }
	s->ex = (float)mx; s->ey = (float)my; s->err = (float)sqrt((vx + vy) / sw);
}
static void reechantillonner(slot_t *s, float cx, float cy)
{
	static part_t Q[NP];
	float m = -1e30f; for (int i = 0; i < NP; i++) if (s->P[i].lw > m) m = s->P[i].lw;
	static double c[NP]; double t = 0, t2 = 0;
	for (int i = 0; i < NP; i++) { double w = expf(s->P[i].lw - m); t += w; t2 += w * w; c[i] = t; }
	if (t * t / t2 > NP / 2) return;                              /* assez de particules utiles */
	double pas = t / NP, u = urand() * pas; int j = 0;
	for (int i = 0; i < NP; i++, u += pas) {
		while (j < NP - 1 && c[j] < u) j++;
		Q[i] = s->P[j];
		float d = hypotf(Q[i].x, Q[i].y), sj = 4 + 0.02f * d;     /* bruit proportionnel a la distance a l'origine */
		Q[i].x += sj * nrand(); Q[i].y += sj * nrand(); Q[i].p += 0.5f * nrand(); Q[i].lw = 0;
		if (i % 64 == 63) Q[i] = au_hasard(cx, cy);                /* 1,5 % neuves : rattrape un mauvais depart */
	}
	memcpy(s->P, Q, sizeof Q);
}

void pfr_frame(uint8_t tag, double lat, double lon, float abs_deg, int q, int rssi)
{
	if (abs_deg < 0 || lat == 0 || q <= 0) return;
	slot_t *s = trouver(tag, true);
	s->age = ++horloge;
	float sig = (8 + 0.25f * (100 - (q > 100 ? 100 : q))) * DEG2RAD;
	if (!s->used) {                                               /* premiere trame : 70 % sur la demi-droite, */
		s->used = true; s->la0 = lat; s->lo0 = lon;                 /* 30 % partout (premiere trame reflechie) */
		for (int i = 0; i < NP; i++) {
			if (i % 10 < 3) { s->P[i] = au_hasard(0, 0); continue; }
			float d = 30 * powf(50.0f, urand()), a = abs_deg * DEG2RAD + sig * nrand();   /* 30 m a 1,5 km */
			s->P[i] = (part_t){ d * sinf(a), d * cosf(a), -55 + 25 * urand(), 0 };
		}
		s->nfr = 1; estimer(s); return;
	}
	float cx, cy; enu(s, lat, lon, &cx, &cy);
	float b = hypotf(cx, cy); if (b > s->base) s->base = b;
	float a0 = abs_deg * DEG2RAD;
	for (int i = 0; i < NP; i++) {
		part_t *p = &s->P[i];
		float dx = p->x - cx, dy = p->y - cy, d = hypotf(dx, dy); if (d < 5) d = 5;
		float e = atan2f(dx, dy) - a0; e = remainderf(e, 6.2831853f);
		float lb = logf(0.12f + expf(-0.5f * (e / sig) * (e / sig)));   /* plancher : reflets */
		float lr = 0;
		if (rssi > -128) { float r = (rssi - (p->p - 25 * log10f(d))) / 8; lr = logf(0.05f + expf(-0.5f * r * r)); }
		p->lw += lb + lr;
	}
	s->nfr++;
	estimer(s);
	reechantillonner(s, cx, cy);
}

bool pfr_get(uint8_t tag, double *lat, double *lon, float *err)
{
	slot_t *s = trouver(tag, false);
	if (!s || !s->used) return false;
	*lat = s->la0 + s->ey / MPD; *lon = s->lo0 + s->ex / (MPD * cos(s->la0 * 0.017453292519943295)); *err = s->err;
	return s->nfr >= 15 && s->base >= 100 && s->err <= 80;
}
int pfr_frames(uint8_t tag) { slot_t *s = trouver(tag, false); return s && s->used ? s->nfr : 0; }
void pfr_reset(void) { for (int i = 0; i < NSLOT; i++) S[i].used = false; }
