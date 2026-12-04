/* Drone : le dos de l'ecran (« SOL-Frelons ») relaie les trames LoRa de la nacelle (format de appli/src/calc/vol.ts).
 *   D,seq,lat,lon,alt_m,fix(bit0)|balise(bit1),sats,batt,rssi_lora,snr,n,id:rssi[:cnt];...   (d = trame rattrapee)
 *   cnt (nacelle 1.2.0) : + 64 = etat du tag connu, + 128 = tag dans le noir (au nid)
 *   P,pile_dos_pct,usb(0/1),tension_mV,reserve                                          (etat du dos, toutes les 5 s)
 * - mesures (position, hauteur, niveau) pour la carte et l'estimation du nid en 3D (port de nid3D, calcul etale) ;
 * - surveillance : pret au decollage, liaison perdue, LiPo ;
 * - quadrillage (aller-retours paralleles) et couverture ;
 * - nacelle posee en balise a l'appat : chrono automatique des allers-retours (aller.c). */
#include "toit_app.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

drone_t g_drone = { .target = -1, .best_rssi = -128, .ground_alt = 1e9f };
static int chaud_tag = -1, chaud_ref = -128;                     /* point chaud (2 bips aigus a chaque +3 dB) */
bool g_drone_mode; char g_drone_msg[96];
guide_t g_guide;
EXT_RAM_BSS_ATTR dpt_t g_dpts[MAX_DPTS]; int g_ndpts;
rest_t g_dest[256];
sol_t g_sol;
grid_t g_grid;

static uint16_t cnt[256], cnt_calc[256];
static bool seq_ok; static uint16_t last_seq;
static double last_tr_lat, last_tr_lon;

static float hauteur(float alt) { return g_drone.ground_alt < 1e8f ? alt - g_drone.ground_alt : 0; }

/* ---------- mesures ---------- */
static void thin(void)
{
	int k = 0;                                                    /* 1) un point de trace sur deux */
	for (int i = 0, j = 0; i < g_ndpts; i++) if (g_dpts[i].id || (j++ & 1)) g_dpts[k++] = g_dpts[i];
	if (k > MAX_DPTS * 9 / 10) {                                  /* 2) sinon un point sur deux */
		int m = 0; for (int i = 0; i < k; i++) if (!(i & 1)) g_dpts[m++] = g_dpts[i];
		k = m;
		memset(cnt, 0, sizeof cnt); for (int i = 0; i < k; i++) cnt[g_dpts[i].id]++;
		memset(cnt_calc, 0, sizeof cnt_calc);
	}
	g_ndpts = k;
}
static void add_pt(double lat, double lon, uint8_t id, int rssi, float h)
{
	if (g_ndpts == MAX_DPTS) thin();
	if (h < 0) h = 0;
	if (h > 255) h = 255;
	g_dpts[g_ndpts++] = (dpt_t){ lat, lon, id, (int8_t)rssi, (uint8_t)(h + 0.5f) };
	cnt[id]++;
}
static void grid_mark(grid_t *g, double lat, double lon)
{
	if (!g->on) return;
	double x = (lon - g->lo0) * kx_of(g->la0), y = (lat - g->la0) * KY;
	int k = (int)floor(x / g->sp + 0.5);
	if (k < 0 || k >= g->nl || fabs(x - k * g->sp) > g->sp / 2 || y < 0 || y > g->size) return;
	int s = (int)(y / g->size * g->nseg); if (s >= g->nseg) s = g->nseg - 1;
	g->done[k][s] = 1;
}

static void ligne_p(char *line)
{
	char *f[6]; int n = split(line, f, 6);
	if (n < 3) return;
	bool usb = atoi(f[2]) != 0;
	if (g_sol.usb && !usb) g_sol.usb_lost_ms = now_ms();
	g_sol.usb = usb; g_sol.pct = atoi(f[1]); g_sol.last_ms = now_ms();
}

void drone_line(char *line)
{
	if (line[0] == 'P') { ligne_p(line); return; }
	if (line[0] == 'G') {                                        /* guidage de l'appli (voir toit_app.h) */
		char *g[10]; if (split(line, g, 10) < 9) return;
		guide_t n = { .ok = true, .tag = atoi(g[1]), .lat = atof(g[2]), .lon = atof(g[3]), .h = (float)atof(g[4]), .ray = (float)atof(g[5]),
			.etat = atoi(g[6]), .nlat = atof(g[7]), .nlon = atof(g[8]), .ms = now_ms() };
		if (pos_ok(n.lat, n.lon)) g_guide = n;
		return;
	}
	if (line[0] != 'D' && line[0] != 'd') return;
	char *f[13]; int n = split(line, f, 13);
	if (n < 11) return;
	bool recup = line[0] == 'd';
	uint16_t seq = (uint16_t)atoi(f[1]);
	double lat = atof(f[2]), lon = atof(f[3]); float alt = (float)atof(f[4]);
	int fx = atoi(f[5]), nt = atoi(f[10]);
	bool fix = (fx & 1) && pos_ok(lat, lon), balise = fx & 2;
	drone_t *d = &g_drone; int64_t now = now_ms();

	if (!recup) {
		if (seq_ok) { uint16_t gap = (uint16_t)(seq - last_seq - 1); if (gap < 2000) d->lost += gap; }
		seq_ok = true; last_seq = seq; d->seq = seq;
		d->fix = fix; d->balise = balise; d->sats = atoi(f[6]); d->batt = atoi(f[7]); d->lr_rssi = atoi(f[8]);
		if (fix) { d->lat = lat; d->lon = lon; d->alt = alt; }
		d->last_ms = now; d->rx++;
	} else { d->recup++; if (d->lost) d->lost--; }
	g_sol.last_ms = now;
	if (fix && !balise && alt < d->ground_alt) d->ground_alt = alt;
	float h = hauteur(alt);

	/* niveaux des tags */
	int best_id = -1, best_r = -128;
	if (n > 11 && nt > 0) {
		char *p = f[11];
		for (int i = 0; i < nt && p && *p; i++) {
			char *q = strchr(p, ';'); if (q) *q = 0;
			int id = -1, r = -128, c = 0;
			if (sscanf(p, "%d:%d:%d", &id, &r, &c) >= 2 && id > 0 && id < 256 && r > -128 && r < 0) {
				bool dehors = (c & 0x40) && !(c & 0x80);              /* nacelle 1.2.0 : tag hors du nid (en plein jour) */
				if (!recup) { d->rssi[id] = (int8_t)r; d->rssi_ms[id] = now; }
				if (fix && !balise && !dehors) add_pt(lat, lon, (uint8_t)id, r, h);   /* un frelon dehors ne situe pas le nid */
				if (r > best_r) { best_r = r; best_id = id; }
				if (fix && !balise && id == drone_target()) {
					if (r > d->best_rssi) { d->best_rssi = r; d->best_lat = lat; d->best_lon = lon; }
					if (id != chaud_tag) { chaud_tag = id; chaud_ref = r; }            /* point chaud : +3 dB sur le dernier */
					else if (r >= chaud_ref + 3) { chaud_ref = r; if (g_drone_mode && h > 5) alert_hot(); }
				}
			}
			p = q ? q + 1 : NULL;
		}
	}
	if (fix && !balise && (!g_ndpts || geo_dist_m(lat, lon, last_tr_lat, last_tr_lon) > 5)) {
		add_pt(lat, lon, 0, -128, h); last_tr_lat = lat; last_tr_lon = lon;
	}
	if (fix && !balise) grid_mark(&g_grid, lat, lon);
	if (recup) return;

	/* nacelle posee a l'appat en mode balise */
	if (balise && fix) {
		tag_t *t = tag_selected();
		int id = t ? t->id : best_id;
		if (id > 0) { bait_balise((uint8_t)id, lat, lon); bait_level_drone((uint8_t)id, d->rssi_ms[id] == now ? d->rssi[id] : -128); }
	}
	if (g_drone_mode && !balise) {
		int tg = drone_target();
		if (tg > 0 && d->rssi_ms[tg] == now) alert_level(d->rssi[tg]);
	}
}

int drone_target(void)
{
	drone_t *d = &g_drone;
	if (d->target > 0) return d->target;
	int64_t now = now_ms(); int b = -1, br = -128;
	for (int i = 1; i < 256; i++) if (d->rssi_ms[i] && now - d->rssi_ms[i] < 10000 && d->rssi[i] > br) { br = d->rssi[i]; b = i; }
	return b;
}

/* ---------- nid en 3D (port de nid3D) : niveau = P0 - 10 n log10(d3D), calcul etale sur plusieurs appels ---------- */
#define NE 200
#define GX 41
#define GZ 5
static EXT_RAM_BSS_ATTR struct {
	int tag, col, n; double c_lat, c_lon, kx;
	float x[NE], y[NE], h[NE], r[NE];
	float sse[GX][GX][GZ];
	float minx, maxx, miny, maxy;
} E;

static float ajuste(float x, float y, float z)
{
	float sl = 0, sr = 0, sll = 0, slr = 0, L[NE]; int N = E.n;
	for (int i = 0; i < N; i++) {
		float dx = E.x[i] - x, dy = E.y[i] - y, dz = E.h[i] - z, d2 = dx * dx + dy * dy + dz * dz;
		L[i] = d2 > 1 ? 0.5f * log10f(d2) : 0;
		sl += L[i]; sr += E.r[i]; sll += L[i] * L[i]; slr += L[i] * E.r[i];
	}
	float det = N * sll - sl * sl, a = det > 1e-6f ? (N * slr - sl * sr) / det : -22;
	if (a < -26) a = -26;
	if (a > -19) a = -19;
	float b = (sr - a * sl) / N, sse = 0;
	for (int i = 0; i < N; i++) { float e = E.r[i] - (b + a * L[i]); sse += e * e; }
	return sse;
}
static bool e_init;
static bool prepare(int tag)
{
	int tot = cnt[tag]; if (tot < 20) return false;
	int pas = (tot + NE - 1) / NE, k = 0, j = 0, bi = -1, br = -128;
	for (int i = 0; i < g_ndpts; i++) if (g_dpts[i].id == tag && g_dpts[i].rssi > br) { br = g_dpts[i].rssi; bi = i; }
	if (bi < 0) return false;
	E.c_lat = g_dpts[bi].lat; E.c_lon = g_dpts[bi].lon; E.kx = kx_of(E.c_lat);
	E.minx = E.miny = 1e9f; E.maxx = E.maxy = -1e9f;
	for (int i = 0; i < g_ndpts && k < NE; i++) {
		dpt_t *p = &g_dpts[i]; if (p->id != tag) continue;
		if (j++ % pas) continue;
		E.x[k] = (float)((p->lon - E.c_lon) * E.kx); E.y[k] = (float)((p->lat - E.c_lat) * KY); E.h[k] = p->h; E.r[k] = p->rssi;
		if (E.x[k] < E.minx) E.minx = E.x[k];
		if (E.x[k] > E.maxx) E.maxx = E.x[k];
		if (E.y[k] < E.miny) E.miny = E.y[k];
		if (E.y[k] > E.maxy) E.maxy = E.y[k];
		k++;
	}
	E.n = k; E.tag = tag; E.col = 0;
	return k >= 20;
}
static void conclure(void)
{
	int bx = 0, by = 0, bz = 0; float bs = 1e30f;
	for (int i = 0; i < GX; i++) for (int j = 0; j < GX; j++) for (int z = 0; z < GZ; z++) if (E.sse[i][j][z] < bs) { bs = E.sse[i][j][z]; bx = i; by = j; bz = z; }
	float x0 = (bx - 20) * 10.0f, y0 = (by - 20) * 10.0f, z0 = bz * 10.0f, best = bs, X = x0, Y = y0, Z = z0;
	for (float x = x0 - 8; x <= x0 + 8; x += 4) for (float y = y0 - 8; y <= y0 + 8; y += 4) for (float z = z0 - 5; z <= z0 + 5; z += 5) {
		if (z < 0) continue;
		float s = ajuste(x, y, z); if (s < best) { best = s; X = x; Y = y; Z = z; }
	}
	float s2 = best / (E.n > 5 ? E.n - 4 : 1), err = 5;
	for (int i = 0; i < GX; i++) for (int j = 0; j < GX; j++) for (int z = 0; z < GZ; z++)
		if ((E.sse[i][j][z] - best) / s2 < 6) { float e = hypotf((i - 20) * 10.0f - X, (j - 20) * 10.0f - Y); if (e > err) err = e; }
	rest_t *r = &g_dest[E.tag];
	r->ok = err < 150; r->lat = E.c_lat + Y / KY; r->lon = E.c_lon + X / E.kx; r->err_m = err; r->h = Z; r->n = E.n;
	r->inside = X > E.minx - 20 && X < E.maxx + 20 && Y > E.miny - 20 && Y < E.maxy + 20;
	if (r->ok) tag_get((uint8_t)E.tag, true);
	cnt_calc[E.tag] = cnt[E.tag]; E.tag = -1;
}
void drone_estimate_tick(void)
{
	if (!e_init) { E.tag = -1; e_init = true; }
	if (E.tag < 0) {                                            /* un tag dont les mesures ont augmente */
		static int rr = 1;
		for (int k = 0; k < 255; k++) {
			int id = 1 + (rr + k - 1) % 255;
			if (cnt[id] >= 20 && cnt[id] >= cnt_calc[id] + 10) { rr = id + 1; if (!prepare(id)) cnt_calc[id] = cnt[id]; break; }
		}
		return;
	}
	float x = (E.col - 20) * 10.0f;                             /* une colonne de la grille (41 x 5 positions) par appel */
	for (int j = 0; j < GX; j++) for (int z = 0; z < GZ; z++) E.sse[E.col][j][z] = ajuste(x, (j - 20) * 10.0f, z * 10.0f);
	if (++E.col == GX) conclure();
}

/* ---------- surveillance ---------- */
void drone_watch(void)
{
	drone_t *d = &g_drone; int64_t now = now_ms();
	char *m = g_drone_msg; int lm = sizeof g_drone_msg;
	static int lipo_niv; static int64_t perdu_bip, lipo_bip, pret_bip; static bool pret;
	if (!g_sol.connected) { snprintf(m, lm, "Dos de l'ecran non connecte"); return; }
	if (!d->last_ms) { snprintf(m, lm, "nacelle muette"); return; }
	int muet = (int)((now - d->last_ms) / 1000);
	float h = hauteur(d->alt);
	bool vol = d->fix && !d->balise && h > 5;
	if (muet > 5) {
		if (vol || muet < 60) {
			if (g_roof.fix && d->fix)
				snprintf(m, lm, "LIAISON PERDUE %d s ! dernier point : %d m cap %03d, %d m de haut", muet,
					(int)geo_dist_m(g_roof.lat, g_roof.lon, d->lat, d->lon), (int)geo_bearing(g_roof.lat, g_roof.lon, d->lat, d->lon), (int)h);
			else if (d->fix) snprintf(m, lm, "LIAISON PERDUE %d s ! dernier point %.5f %.5f", muet, d->lat, d->lon);
			else snprintf(m, lm, "nacelle muette depuis %d s", muet);
			if (vol && (!perdu_bip || now - perdu_bip >= 15000)) { alert_lost(); perdu_bip = now; }   /* 4 graves / 15 s */
		} else snprintf(m, lm, "nacelle muette depuis %d s", muet);
		pret = false; return;
	}
	perdu_bip = 0;
	int niv = !vol ? 0 : d->batt <= 5 ? 2 : d->batt <= 15 ? 1 : 0;
	if (niv > lipo_niv || (niv == 2 && now - lipo_bip >= 30000)) { alert_lipo(niv); lipo_bip = now; }
	lipo_niv = niv;
	if (niv == 2) { pret = false; snprintf(m, lm, "!! LIPO %d %% : POSER LE DRONE !!", d->batt); return; }
	if (niv == 1) { pret = false; snprintf(m, lm, "LiPo nacelle %d %% : rentrer", d->batt); return; }
	if (vol) {
		pret = false; m[0] = 0;
		/* guidage de l'appli (moins de 10 s) : ou aller et a quelle hauteur, ou nid confirme */
		if (g_guide.ok && now - g_guide.ms < 10000 && d->fix) {
			static const char *pts[] = { "N", "NE", "E", "SE", "S", "SO", "O", "NO" };
			if (g_guide.etat == 2) snprintf(m, lm, "NID CONFIRME (+/- %.0f m) : tag %d", g_guide.ray, g_guide.tag);
			else {
				double dist = geo_dist_m(d->lat, d->lon, g_guide.lat, g_guide.lon);
				int k = (int)((geo_bearing(d->lat, d->lon, g_guide.lat, g_guide.lon) + 22.5f) / 45.0f) % 8;
				float dh = g_guide.h - h;
				if (dist < 5 && fabsf(dh) < 3) snprintf(m, lm, "%s : rester sur place (nid +/- %.0f m)", g_guide.etat ? "VERIFICATION" : "ECOUTE", g_guide.ray);
				else {
					char haut[32] = "";
					if (fabsf(dh) >= 3) snprintf(haut, sizeof haut, ", %s a %.0f m", dh > 0 ? "monter" : "descendre", g_guide.h);
					snprintf(m, lm, "ALLER %.0f m au %s%s (nid +/- %.0f m)", dist, pts[k], haut, g_guide.ray);
				}
			}
		}
		return;
	}
	if (d->balise) { snprintf(m, lm, "balise"); return; }
	char why[64]; int o = 0; why[0] = 0;
	if (!d->fix || d->sats < 6) o += snprintf(why + o, sizeof why - o, "GPS (attendre)");
	if (d->lr_rssi < -115) o += snprintf(why + o, sizeof why - o, "%sliaison LoRa faible", o ? ", " : "");
	if (d->batt < 30) snprintf(why + o, sizeof why - o, "%sLiPo faible", o ? ", " : "");
	if (why[0]) { pret = false; snprintf(m, lm, "PAS PRET : %s", why); }
	else {
		if (!pret && g_drone_mode && (!pret_bip || now - pret_bip > 60000)) { alert_ready(); pret_bip = now; }   /* 2 bips, 1 fois / min au plus */
		pret = g_drone_mode; snprintf(m, lm, "PRET AU DECOLLAGE (GPS %d sat, LoRa %d dBm)", d->sats, d->lr_rssi);
	}
}

int drone_nest_here(void)
{
	drone_t *d = &g_drone; int tg = drone_target();
	if (!d->fix || tg <= 0 || now_ms() - d->last_ms > 10000) return 0;
	return nest_add_ext((uint8_t)tg, d->lat, d->lon, 5, "drone");
}
void drone_reset(void)
{
	g_ndpts = 0; memset(g_dest, 0, sizeof g_dest); memset(cnt, 0, sizeof cnt); memset(cnt_calc, 0, sizeof cnt_calc);
	E.tag = -1; e_init = true;
	g_drone.best_rssi = -128; g_drone.ground_alt = 1e9f; g_drone.rx = g_drone.lost = g_drone.recup = 0;
	chaud_tag = -1; chaud_ref = -128;
	memset(g_drone.rssi_ms, 0, sizeof g_drone.rssi_ms);
	journal_event("DRONE,effacer");
	g_dirty = true;
}

/* ---------- quadrillage : lignes nord-sud espacees de sp, parcourues en serpentin ---------- */
void grid_start(grid_t *g, double lat, double lon, float size, float sp)
{
	memset(g, 0, sizeof *g);
	if (sp < 5) sp = 5;
	g->size = size; g->sp = sp; g->nl = (int)(size / sp) + 1; if (g->nl > 64) g->nl = 64;
	g->nseg = 16;
	g->la0 = lat - size / 2 / KY; g->lo0 = lon - size / 2 / kx_of(lat);
	g->on = true;
}
bool grid_seg_done(grid_t *g, int k, int s) { return k >= 0 && k < g->nl && s >= 0 && s < g->nseg && g->done[k][s]; }
int grid_next(grid_t *g, bool *up)
{
	for (int k = 0; k < g->nl; k++) {
		int n = 0; for (int s = 0; s < g->nseg; s++) n += g->done[k][s];
		if (n < g->nseg - 1) { if (up) *up = !(k & 1); return k; }      /* une section manquee toleree */
	}
	return -1;
}
void grid_point(grid_t *g, int k, float u, double *lat, double *lon)
{
	*lat = g->la0 + u * g->size / KY; *lon = g->lo0 + k * g->sp / kx_of(g->la0);
}
int grid_cover_pct(grid_t *g)
{
	if (!g->on || !g->nl) return 0;
	int n = 0; for (int k = 0; k < g->nl; k++) for (int s = 0; s < g->nseg; s++) n += g->done[k][s];
	return n * 100 / (g->nl * g->nseg);
}
