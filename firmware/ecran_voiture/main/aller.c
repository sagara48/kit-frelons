/* Appats : temps d'aller-retour et caps de depart / retour (port de appli/src/calc/appat.ts), directions a l'oeil.
 * - « Lacher ici » ouvre un appat a la position de la voiture (source 0) ; la nacelle posee en mode balise (source 2).
 * - Detection automatique : niveau proche du maximum = a l'appat ; plus de signal fort pendant 20 s = PARTI ;
 *   signal fort a nouveau = REVENU. Distance = v.(T - p)/2 sur le trajet le plus rapide.
 * - Le toit donne le cap de depart (1re minute) et de retour (derniere minute) si la voiture est a moins de 30 m. */
#include "toit_app.h"
#include <stdio.h>
#include <string.h>

bait_t g_baits[MAX_BAITS]; int g_nbaits;
float g_rt_v = RT_V_DEF, g_rt_p = RT_P_DEF;
vis_t g_vis[MAX_VIS]; int g_nvis;
static int next_id = 1;

#define CAP_FENETRE_MS 60000
#define PRES_M 30
#define PARTI_S 20
#define FORT_DB 15
#define HIST 64
typedef struct { int64_t t; float deg; uint8_t q; } rel_t;
static rel_t hist[MAX_BAITS][HIST]; static int nhist[MAX_BAITS];
static const char *SRC[] = { "voiture", "main", "balise" };

/* ---------- directions a l'oeil ---------- */
int vis_add(uint8_t tag, double lat, double lon, float deg)
{
	if (g_nvis == MAX_VIS) { memmove(g_vis, g_vis + 1, sizeof g_vis[0] * (MAX_VIS - 1)); g_nvis--; }
	g_vis[g_nvis++] = (vis_t){ tag, lat, lon, deg, now_ms() };
	journal_event("VIS,%u,%.7f,%.7f,%.0f", tag, lat, lon, deg);
	g_dirty = true;
	int n = 0; for (int i = 0; i < g_nvis; i++) if (g_vis[i].tag == tag) n++;
	return n;
}
void vis_undo(uint8_t tag)
{
	for (int i = g_nvis - 1; i >= 0; i--) if (g_vis[i].tag == tag) {
		memmove(g_vis + i, g_vis + i + 1, sizeof g_vis[0] * (g_nvis - i - 1)); g_nvis--;
		journal_event("VISX,%u", tag); g_dirty = true; return;
	}
}

/* ---------- appats ---------- */
int bait_active(uint8_t tag) { for (int i = g_nbaits - 1; i >= 0; i--) if (g_baits[i].tag == tag) return i; return -1; }

static void add_cap(bait_t *a, float d)
{
	int n = a->ndep + a->nret;
	if (!n) { a->dep_deg = d; return; }
	double sx = cos(a->dep_deg * D2R) * n + cos(d * D2R), sy = sin(a->dep_deg * D2R) * n + sin(d * D2R);
	a->dep_deg = (float)fmod(atan2(sy, sx) / D2R + 360, 360);
}
/* cap moyen des relevements de ]t0, t1], en ecartant ceux a plus de 35 deg de la moyenne ; au moins 2 */
static bool cap_robuste(int b, int64_t t0, int64_t t1, float *out)
{
	double sx = 0, sy = 0; int n = 0;
	for (int i = 0; i < nhist[b]; i++) { rel_t *r = &hist[b][i]; if (r->t > t0 && r->t <= t1) { sx += cos(r->deg * D2R) * r->q; sy += sin(r->deg * D2R) * r->q; n++; } }
	if (n < 2) return false;
	for (int pass = 0; pass < 2; pass++) {
		double m = atan2(sy, sx), ax = 0, ay = 0; int k = 0;
		for (int i = 0; i < nhist[b]; i++) {
			rel_t *r = &hist[b][i]; if (r->t <= t0 || r->t > t1) continue;
			double a = r->deg * D2R; if (cos(a - m) < 0.819) continue;
			ax += cos(a) * r->q; ay += sin(a) * r->q; k++;
		}
		if (k < 2) break;
		sx = ax; sy = ay;
	}
	*out = (float)fmod(atan2(sy, sx) / D2R + 360, 360);
	return true;
}
static void reset_suivi(bait_t *a, int b, int64_t now) { a->etat = 1; a->maxr = -128; a->dernier_fort = now; a->dep_fait = a->dep_ok = false; nhist[b] = 0; }

static int open_bait(uint8_t tag, double lat, double lon, int source)
{
	int64_t now = now_ms(); int k = -1;
	for (int i = 0; i < g_nbaits; i++) if (g_baits[i].tag == tag && geo_dist_m(lat, lon, g_baits[i].lat, g_baits[i].lon) < 30) k = i;
	bait_t a;
	if (k < 0) {
		if (g_nbaits == MAX_BAITS) { memmove(g_baits, g_baits + 1, sizeof g_baits[0] * (MAX_BAITS - 1)); memmove(hist, hist + 1, sizeof hist[0] * (MAX_BAITS - 1)); memmove(nhist, nhist + 1, sizeof nhist[0] * (MAX_BAITS - 1)); g_nbaits--; }
		memset(&a, 0, sizeof a); a.id = next_id++; a.tag = tag; a.lat = lat; a.lon = lon; a.cree_ms = now;
	} else {                                                      /* reprise : il passe en dernier (c'est lui que suivent les boutons) */
		a = g_baits[k];
		memmove(g_baits + k, g_baits + k + 1, sizeof g_baits[0] * (g_nbaits - k - 1)); g_nbaits--;
	}
	a.source = (uint8_t)source;
	int b = g_nbaits; g_baits[g_nbaits++] = a; reset_suivi(&g_baits[b], b, now);
	journal_event("LACHER,%u,%.7f,%.7f", tag, lat, lon);
	g_dirty = true;
	return b;
}
int bait_release(uint8_t tag, double lat, double lon) { return open_bait(tag, lat, lon, 0); }
void bait_balise(uint8_t tag, double lat, double lon)
{
	int b = bait_active(tag);
	if (b >= 0 && g_baits[b].source == 2 && geo_dist_m(lat, lon, g_baits[b].lat, g_baits[b].lon) < 30) return;
	open_bait(tag, lat, lon, 2);
	snprintf(g_roof.cal_msg, sizeof g_roof.cal_msg, "Balise : tag %u a l'appat, chrono automatique", tag);
}

static void add_trip(bait_t *a, int b, int64_t now, bool cap_main, float capm)
{
	int s = (int)((now - a->depart) / 1000);
	if (s >= 40 && s <= 2400) {
		int16_t cd = -1, cr = -1; float c;
		if (!a->dep_fait) { a->dep_ok = cap_robuste(b, a->depart, a->depart + CAP_FENETRE_MS, &a->dep_cap); a->dep_fait = true; }
		if (a->dep_ok) { cd = (int16_t)a->dep_cap; add_cap(a, a->dep_cap); a->ndep++; }
		int64_t de = now - CAP_FENETRE_MS; if (de < a->depart + CAP_FENETRE_MS) de = a->depart + CAP_FENETRE_MS;
		bool ok = cap_main ? (c = capm, true) : cap_robuste(b, de, now, &c);
		if (ok) { cr = (int16_t)c; add_cap(a, c); a->nret++; }
		if (a->ntrip == MAX_TRIPS) {
			memmove(a->trip, a->trip + 1, sizeof a->trip[0] * (MAX_TRIPS - 1)); memmove(a->trip_dep, a->trip_dep + 1, sizeof a->trip_dep[0] * (MAX_TRIPS - 1));
			memmove(a->trip_ret, a->trip_ret + 1, sizeof a->trip_ret[0] * (MAX_TRIPS - 1)); a->ntrip--;
		}
		a->trip[a->ntrip] = (uint16_t)s; a->trip_dep[a->ntrip] = cd; a->trip_ret[a->ntrip] = cr; a->ntrip++;
		rtres_t rt; est_roundtrip(a->trip, a->ntrip, g_rt_v, g_rt_p, &rt);
		snprintf(g_roof.cal_msg, sizeof g_roof.cal_msg, "Tag %u revenu : %d min %02d s -> nid a ~%d m (+-%d)%s", a->tag, s / 60, s % 60,
			(int)rt.r, (int)rt.sig, rt.tmin < 90 ? " : NID TOUT PROCHE" : "");
		alert_beep(rt.tmin < 90 ? 600 : 200);
		g_dirty = true;
	}
	reset_suivi(a, b, now);
}
static void suivre_niveau(bait_t *a, int b, int best, int64_t now)
{
	if (a->etat == 1) {
		if (best > a->maxr) a->maxr = best;
		if (best >= a->maxr - FORT_DB) a->dernier_fort = now;
	} else if (a->etat == 2 && best >= a->maxr - FORT_DB + 3) add_trip(a, b, now, false, 0);
}
void bait_frame(uint8_t tag, int best, float abs_deg, int q)
{
	int b = bait_active(tag); if (b < 0) return;
	bait_t *a = &g_baits[b]; int64_t now = now_ms();
	if (!a->etat || best <= -128) return;
	if (abs_deg >= 0 && q >= 40 && g_roof.fix && geo_dist_m(g_roof.lat, g_roof.lon, a->lat, a->lon) < PRES_M) {
		if (nhist[b] == HIST) { memmove(hist[b], hist[b] + 1, sizeof hist[b][0] * (HIST - 1)); nhist[b]--; }
		hist[b][nhist[b]++] = (rel_t){ now, abs_deg, (uint8_t)q };
	}
	if (a->source == 0) suivre_niveau(a, b, best, now);
}
void bait_level_drone(uint8_t tag, int rssi)                    /* nacelle en balise : niveau du tag a l'appat */
{
	int b = bait_active(tag);
	if (b >= 0 && g_baits[b].source == 2 && g_baits[b].etat && rssi > -128) suivre_niveau(&g_baits[b], b, rssi, now_ms());
}
void bait_tick(void)
{
	int64_t now = now_ms();
	for (int b = 0; b < g_nbaits; b++) {
		bait_t *a = &g_baits[b];
		if (a->etat == 1 && a->source != 1 && a->maxr > -128 && now - a->dernier_fort > PARTI_S * 1000) {
			a->etat = 2; a->depart = a->dernier_fort; a->dep_fait = a->dep_ok = false;
			int k = 0; for (int i = 0; i < nhist[b]; i++) if (hist[b][i].t > a->depart) hist[b][k++] = hist[b][i];
			nhist[b] = k;
		}
		if (a->etat == 2 && !a->dep_fait && now - a->depart > CAP_FENETRE_MS) { a->dep_ok = cap_robuste(b, a->depart, a->depart + CAP_FENETRE_MS, &a->dep_cap); a->dep_fait = true; }
		if (a->etat == 2 && now - a->depart > 2400LL * 1000) reset_suivi(a, b, now);   /* > 40 min : abandonne */
	}
}
void bait_manual(uint8_t tag, int quoi)
{
	int b = bait_active(tag); if (b < 0) return;
	bait_t *a = &g_baits[b]; int64_t now = now_ms();
	journal_event("MAN,%u,%d", tag, quoi);
	if (quoi == 1) { a->etat = 2; a->depart = now; a->dep_fait = a->dep_ok = false; nhist[b] = 0; a->maxr = 0; }   /* seul « Revenu » termine */
	else if (a->etat == 2) add_trip(a, b, now, false, 0);
}

/* ---------- resume, sources de la fusion, appat suivant ---------- */
static bool resume(bait_t *a, rtres_t *rt, float *cap, float *sigcap)
{
	est_roundtrip(a->trip, a->ntrip, g_rt_v, g_rt_p, rt);
	int nc = a->ndep + a->nret;
	if (nc) { *cap = a->dep_deg; *sigcap = 15.0f / sqrtf((float)nc); if (*sigcap < 5) *sigcap = 5; }
	return nc > 0;
}
int bait_sources(uint8_t tag, ering_t *R, int maxr, eline_t *L, int maxl)
{
	int nr = 0, nl = 0;
	for (int b = 0; b < g_nbaits; b++) if (g_baits[b].tag == tag) {
		bait_t *a = &g_baits[b]; rtres_t rt; float cap, sc;
		bool hc = resume(a, &rt, &cap, &sc);
		if (rt.ok && nr < maxr) R[nr++] = (ering_t){ a->lat, a->lon, rt.r, rt.sig, 1 };
		if (hc && nl < maxl) L[nl++] = (eline_t){ a->lat, a->lon, cap, sc, 1 };
	}
	return nr << 8 | nl;
}
int bait_status(uint8_t tag, char *s, int len)
{
	int b = bait_active(tag);
	if (b < 0) return snprintf(s, len, "Pas d'appat : voiture garee a l'appat + \"Lacher ici\", ou nacelle en mode balise posee a l'appat.");
	bait_t *a = &g_baits[b]; int64_t now = now_ms(); char st[48], ar[96];
	if (a->etat == 2) { int d = (int)((now - a->depart) / 1000); snprintf(st, sizeof st, "PARTI depuis %d min %02d s", d / 60, d % 60); }
	else if (a->maxr > -128) snprintf(st, sizeof st, "a l'appat (%d dBm max)", a->maxr);
	else snprintf(st, sizeof st, "en attente du tag");
	rtres_t rt; float cap = 0, sc;
	bool hc = resume(a, &rt, &cap, &sc);
	if (rt.ok) {
		int o = snprintf(ar, sizeof ar, "%d A/R, plus rapide %d min %02d s -> nid a %d m +-%d", a->ntrip, rt.tmin / 60, rt.tmin % 60, (int)rt.r, (int)rt.sig);
		if (hc) snprintf(ar + o, sizeof ar - o, ", cap %03d (%d dep. %d ret.)", (int)cap, a->ndep, a->nret);
	} else snprintf(ar, sizeof ar, "aucun aller-retour");
	return snprintf(s, len, "Appat %d (%s) : %s\n%s", b + 1, SRC[a->source % 3], st, ar);
}
bool bait_next(uint8_t tag, double *lat, double *lon, char *m, int len)
{
	int b = bait_active(tag);
	if (b < 0) { snprintf(m, len, "Appat suivant : il faut d'abord un appat"); return false; }
	bait_t *a = &g_baits[b]; rtres_t rt; float cap = 0, sc;
	bool hc = resume(a, &rt, &cap, &sc);
	tag_t *t = tag_get(tag, false);
	bool hn = t && (t->fus_ok || t->nest_ok);
	double cla = 0, clo = 0;
	if (hn) { cla = t->fus_ok ? t->fus_lat : t->nest_lat; clo = t->fus_ok ? t->fus_lon : t->nest_lon; }
	else if (rt.ok && hc) { cla = a->lat + rt.r * cos(cap * D2R) / KY; clo = a->lon + rt.r * sin(cap * D2R) / kx_of(a->lat); }
	else { snprintf(m, len, "Appat suivant : attendre un aller-retour et un cap (depart ou a l'oeil)"); return false; }
	double d = geo_dist_m(a->lat, a->lon, cla, clo);
	if ((rt.ok && rt.tmin < 90) || d < 100) { snprintf(m, len, "Nid a moins de ~100 m de l'appat : finir au portatif ou au drone"); return false; }
	double cc = geo_bearing(a->lat, a->lon, cla, clo) * D2R; int cote = b % 2 ? -1 : 1;
	double av = 0.55 * d, lat_ = 0.2 * d * cote, kx = kx_of(a->lat);
	double ny = av * cos(cc) - lat_ * sin(cc), nx = av * sin(cc) + lat_ * cos(cc);
	*lat = a->lat + ny / KY; *lon = a->lon + nx / kx;
	snprintf(m, len, "Appat suivant : %d m cap %03d depuis l'appat %d (reste ~%d m)", (int)hypot(nx, ny), (int)geo_bearing(a->lat, a->lon, *lat, *lon), b + 1,
		(int)geo_dist_m(*lat, *lon, cla, clo));
	return true;
}
