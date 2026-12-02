/* Fusion de toutes les sources d'un tag en une seule estimation du nid (port de appli/src/calc/fusion.ts) :
 * relevements du toit, directions a l'oeil, nids du portatif (et du drone), anneaux et caps des appats. */
#include "toit_app.h"
#include <stdio.h>
#include <string.h>

#define MAX_EXT 32
typedef struct { uint8_t tag; double lat, lon; float err; char src[10]; } ext_t;
static ext_t ext[MAX_EXT]; static int next;
static uint32_t sig_last[MAX_TAGS];

void fusion_add_point(uint8_t tag, double lat, double lon, float err, const char *src)
{
	if (next == MAX_EXT) { memmove(ext, ext + 1, sizeof ext[0] * (MAX_EXT - 1)); next--; }
	ext[next] = (ext_t){ tag, lat, lon, err < 3 ? 3 : err, "" };
	snprintf(ext[next].src, sizeof ext[next].src, "%s", src); next++;
	tag_get(tag, true); g_dirty = true;
	for (int i = 0; i < MAX_TAGS; i++) sig_last[i] = 0;        /* recalcul */
}

static void compute(tag_t *t)
{
	static eline_t L[MAX_LINES + MAX_VIS + MAX_BAITS]; static epoint_t P[MAX_EXT + 2]; ering_t R[8];
	int nl = 0, np = 0, nok = 0, nvis = 0;
	for (int i = 0; i < t->nlines; i++) if (!t->lines[i].out) nok++;
	float wcar = nok > 8 ? 8.0f / nok : 1;                     /* releves voiture correles : poids total plafonne */
	for (int i = 0; i < t->nlines; i++) {
		bline_t *l = &t->lines[i];
		L[nl++] = (eline_t){ l->lat, l->lon, l->abs_deg, 10, wcar * (0.3f + 0.7f * l->q / 100) * (l->out ? 0.3f : 1) };
	}
	for (int i = 0; i < g_nvis; i++) if (g_vis[i].tag == t->id) { L[nl++] = (eline_t){ g_vis[i].lat, g_vis[i].lon, g_vis[i].deg, 15, 1 }; nvis++; }
	int nr = 0, ncap = bait_sources(t->id, R, 8, L + nl, MAX_BAITS); nr = ncap >> 8; ncap &= 0xff; nl += ncap;
	int npt = 0;
	for (int i = 0; i < next; i++) if (ext[i].tag == t->id) { P[np++] = (epoint_t){ ext[i].lat, ext[i].lon, ext[i].err, 1 }; npt++; }
	int ndr = 0; rest_t *d = &g_dest[t->id];
	if (d->ok) { P[np++] = (epoint_t){ d->lat, d->lon, d->err_m < 10 ? 10 : d->err_m, 1 }; ndr = 1; }
	int nrl = 0; double rla, rlo; float rer;                     /* nid estime en roulant (pfroute.c) */
	if (pfr_get(t->id, &rla, &rlo, &rer)) { P[np++] = (epoint_t){ rla, rlo, rer < 15 ? 15 : rer, 1 }; nrl = 1; }
	if (nvis + nr + ncap + npt + ndr + nrl == 0) { t->fus_ok = false; t->fus_src[0] = 0; return; }   /* releves seuls : nest_estimate */
	fres_t f = est_fuse(L, nl, P, np, R, nr);
	t->fus_ok = f.ok;
	if (f.ok) { t->fus_lat = f.lat; t->fus_lon = f.lon; t->fus_err = f.err_m; }
	int o = 0; t->fus_src[0] = 0;
	if (t->nlines) o += snprintf(t->fus_src + o, sizeof t->fus_src - o, "voiture %d", t->nlines);
	if (nrl) o += snprintf(t->fus_src + o, sizeof t->fus_src - o, "%sroulant", o ? " + " : "");
	if (nvis) o += snprintf(t->fus_src + o, sizeof t->fus_src - o, "%sœil %d", o ? " + " : "", nvis);
	if (npt) o += snprintf(t->fus_src + o, sizeof t->fus_src - o, "%sportatif %d", o ? " + " : "", npt);
	if (nr + ncap) o += snprintf(t->fus_src + o, sizeof t->fus_src - o, "%sappât %d", o ? " + " : "", nr + ncap);
	if (ndr && o < (int)sizeof t->fus_src) snprintf(t->fus_src + o, sizeof t->fus_src - o, "%sdrone", o ? " + " : "");
}

/* recalcul quand les sources d'un tag changent (empreinte simple), au plus un tag par appel */
void fusion_tick(void)
{
	static int rr;
	for (int k = 0; k < MAX_TAGS; k++) {
		int i = (rr + k) % MAX_TAGS; tag_t *t = &g_tags[i];
		if (!t->used) continue;
		uint32_t s = (uint32_t)t->nlines * 2654435761u ^ (uint32_t)t->nrej * 40503u ^ (uint32_t)g_nvis * 977u ^ (uint32_t)next * 7919u;
		for (int b = 0; b < g_nbaits; b++) if (g_baits[b].tag == t->id) s ^= (uint32_t)(g_baits[b].ntrip * 131 + g_baits[b].ndep * 17 + g_baits[b].nret + b * 1000003);
		if (g_dest[t->id].ok) s ^= (uint32_t)(g_dest[t->id].lat * 1e6) * 31u ^ (uint32_t)(g_dest[t->id].err_m * 10);
		if (t->nlines) s ^= (uint32_t)(t->lines[t->nlines - 1].abs_deg * 100) ^ (uint32_t)(t->lines[t->nlines - 1].lat * 1e6);
		{ double a, b; float e; if (pfr_get(t->id, &a, &b, &e)) s ^= (uint32_t)(a * 1e5) * 13u ^ (uint32_t)(e * 4) * 101u; }
		if (s == sig_last[i] && s) continue;
		sig_last[i] = s; compute(t); rr = i + 1; return;
	}
}
int fusion_src_text(tag_t *t, char *b, int len) { return snprintf(b, len, "%s", t && t->fus_src[0] ? t->fus_src : "-"); }
