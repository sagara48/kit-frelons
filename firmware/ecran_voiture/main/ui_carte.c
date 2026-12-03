/* Onglet Carte : fond IGN hors ligne (plan ou photo), trajet, releves du tag, nid estime, nids valides, appats,
 * carte de chaleur ; mode drone (nacelle, mesures, nid 3D, quadrillage, surveillance de la liaison).
 * Le fond est calcule par une tache a part dans un second tampon (lecture SD sans bloquer l'interface), puis echange. */
#include "ui.h"
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"

static lv_obj_t *cv, *ov, *l_haut, *l_bas, *l_manque, *seg_couche, *b_chaleur, *b_drone, *b_suivre;
static lv_obj_t *dp, *d_msg, *d_info, *d_tag, *d_est, *d_grille;
static lv_color_t *buf[2]; static int affiche;           /* tampon affiche */
static int z = 15, couche; static bool suivre = true, chaleur, visible;
static double clat, clon;                               /* centre voulu */
static lv_coord_t drag_x, drag_y;
static TaskHandle_t worker;
typedef struct { int z, couche; long x0, y0; bool nuit; uint32_t gen; } vue_t;
static vue_t demande, montree, en_cours; static volatile bool pret; static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static uint32_t gen, sig_ov;

/* ---------- fond de carte (tache) ---------- */
static void tache(void *a)
{
	for (;;) {
		ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
		vue_t v; portENTER_CRITICAL(&mux); v = demande; portEXIT_CRITICAL(&mux);
		carte_fond(buf[!affiche], v.z, v.x0, v.y0, v.couche);
		portENTER_CRITICAL(&mux); en_cours = v; pret = true; portEXIT_CRITICAL(&mux);
	}
}
static void vue_centre(double lat, double lon, long *x0, long *y0)
{
	double x, y; merc(lat, lon, z, &x, &y);
	*x0 = (long)x - 400; *y0 = (long)y - UI_H / 2;
}
static void demander(void)
{
	if (!buf[0] || !worker) return;
	vue_t v = { z, couche, 0, 0, ui_nuit, ++gen }; vue_centre(clat, clon, &v.x0, &v.y0);
	if (v.z == demande.z && v.couche == demande.couche && v.x0 == demande.x0 && v.y0 == demande.y0 && v.nuit == demande.nuit) return;
	portENTER_CRITICAL(&mux); demande = v; portEXIT_CRITICAL(&mux);
	xTaskNotifyGive(worker);
}

/* ---------- projection ---------- */
static bool proj(double lat, double lon, lv_area_t *c, lv_point_t *p)
{
	double x, y; merc(lat, lon, montree.z, &x, &y);
	double X = x - montree.x0 + c->x1 + drag_x, Y = y - montree.y0 + c->y1 + drag_y;
	if (X < -2000 || X > 2800 || Y < -2000 || Y > 2400) return false;
	p->x = (lv_coord_t)X; p->y = (lv_coord_t)Y;
	return true;
}
static void seg(lv_draw_ctx_t *ctx, lv_point_t a, lv_point_t b, lv_color_t c, int w, lv_opa_t o)
{
	lv_draw_line_dsc_t d; lv_draw_line_dsc_init(&d); d.color = c; d.width = w; d.opa = o; d.round_start = d.round_end = 1;
	lv_draw_line(ctx, &d, &a, &b);
}
static void rond(lv_draw_ctx_t *ctx, lv_point_t p, int r, lv_color_t c, lv_opa_t o, lv_color_t bc, int bw)
{
	lv_draw_rect_dsc_t d; lv_draw_rect_dsc_init(&d); d.radius = LV_RADIUS_CIRCLE; d.bg_color = c; d.bg_opa = o; d.border_color = bc; d.border_width = bw;
	lv_area_t a = { p.x - r, p.y - r, p.x + r, p.y + r }; lv_draw_rect(ctx, &d, &a);
}
static void texte(lv_draw_ctx_t *ctx, lv_point_t p, const char *t, lv_color_t c)
{
	lv_draw_label_dsc_t d; lv_draw_label_dsc_init(&d); d.color = c; d.font = &fr_14;
	lv_area_t a = { p.x + 8, p.y - 8, p.x + 120, p.y + 10 }; lv_draw_label(ctx, &d, &a, t, NULL);
}
static lv_color_t couleur_niveau(int r)
{
	float x = (r + 105) / 55.0f; if (x < 0) x = 0; if (x > 1) x = 1;
	return lv_color_hsv_to_rgb((uint16_t)(220 - 220 * x), 90, 95);       /* bleu (faible) -> rouge (fort) */
}
static void ov_draw(lv_event_t *e)
{
	lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e); lv_area_t c; lv_obj_get_coords(lv_event_get_target(e), &c);
	if (montree.z <= 0) return;
	double mpp = merc_m_per_px(clat, montree.z);
	tag_t *t = tag_selected(); lv_point_t a, b;
	/* carte de chaleur (tag suivi) ou mesures du drone */
	if (g_drone_mode) {
		int tg = drone_target();
		for (int i = 0; i < g_ndpts; i++) {
			dpt_t *d = &g_dpts[i];
			if (!proj(d->lat, d->lon, &c, &a)) continue;
			if (d->id == 0) rond(ctx, a, 2, P.mut, LV_OPA_60, P.mut, 0);
			else if (d->id == tg) rond(ctx, a, 5, couleur_niveau(d->rssi), LV_OPA_80, P.bg, 0);
		}
	} else if (chaleur && t) {
		for (int i = 0; i < g_nheat; i++) if (g_heat[i].id == t->id && proj(g_heat[i].lat, g_heat[i].lon, &c, &a)) rond(ctx, a, 7, couleur_niveau(g_heat[i].rssi), LV_OPA_70, P.bg, 0);
	}
	/* trajet */
	int pas = g_ntrack > 800 ? g_ntrack / 800 : 1; bool prev = false;
	for (int i = 0; i < g_ntrack; i += pas) {
		bool ok = proj(g_track[i][0], g_track[i][1], &c, &b);
		if (ok && prev) seg(ctx, a, b, P.blue, 3, LV_OPA_80);
		a = b; prev = ok;
	}
	/* releves du tag et directions a l'oeil */
	if (t) {
		for (int i = 0; i < t->nlines; i++) {
			bline_t *l = &t->lines[i]; if (!proj(l->lat, l->lon, &c, &a)) continue;
			float L = 1500 / (float)mpp; if (L > 1200) L = 1200;
			b.x = (lv_coord_t)(a.x + L * sinf(l->abs_deg * D2R)); b.y = (lv_coord_t)(a.y - L * cosf(l->abs_deg * D2R));
			seg(ctx, a, b, l->out ? P.mut : P.acc, 2, l->out ? LV_OPA_30 : LV_OPA_70);
		}
		for (int i = 0; i < g_nvis; i++) {
			vis_t *v = &g_vis[i]; if (v->tag != t->id || !proj(v->lat, v->lon, &c, &a)) continue;
			float L = 1500 / (float)mpp; b.x = (lv_coord_t)(a.x + L * sinf(v->deg * D2R)); b.y = (lv_coord_t)(a.y - L * cosf(v->deg * D2R));
			seg(ctx, a, b, P.green, 2, LV_OPA_70);
		}
		bool hn = t->fus_ok || t->nest_ok;
		if (hn && proj(t->fus_ok ? t->fus_lat : t->nest_lat, t->fus_ok ? t->fus_lon : t->nest_lon, &c, &a)) {
			int r = (int)((t->fus_ok ? t->fus_err : t->nest_err_m) / mpp); if (r < 8) r = 8;
			if (r < 600) rond(ctx, a, r, P.red, LV_OPA_20, P.red, 2);
			rond(ctx, a, 6, P.red, LV_OPA_COVER, P.bg, 2);
			/* ou rouler pour croiser (croiser.c) : trait pointille du nid au point, rond vert et « croiser » */
			croise_t cr;
			if (!g_drone_mode && t->nlines && croiser(t, &cr) && cr.besoin && proj(cr.lat, cr.lon, &c, &b)) {
				for (int k = 0; k < 10; k += 2) {
					lv_point_t u = { (lv_coord_t)(a.x + (b.x - a.x) * k / 10), (lv_coord_t)(a.y + (b.y - a.y) * k / 10) };
					lv_point_t v = { (lv_coord_t)(a.x + (b.x - a.x) * (k + 1) / 10), (lv_coord_t)(a.y + (b.y - a.y) * (k + 1) / 10) };
					seg(ctx, u, v, P.green, 2, LV_OPA_70);
				}
				rond(ctx, b, 12, P.green, LV_OPA_30, P.green, 3);
				lv_point_t lt = { (lv_coord_t)(b.x + 6), b.y }; texte(ctx, lt, "croiser", P.green);
			}
		}
	}
	/* appats */
	for (int i = 0; i < g_nbaits; i++) if (proj(g_baits[i].lat, g_baits[i].lon, &c, &a)) { rond(ctx, a, 7, P.blue, LV_OPA_COVER, P.bg, 2); char s[12]; snprintf(s, sizeof s, "A%d", i + 1); texte(ctx, a, s, P.blue); }
	/* nids valides */
	for (int i = 0; i < g_nnests; i++) if (proj(g_nests[i].lat, g_nests[i].lon, &c, &a)) {
		rond(ctx, a, 9, P.red, LV_OPA_COVER, lv_color_white(), 2); char s[12]; snprintf(s, sizeof s, "N%d", i + 1); texte(ctx, a, s, P.red);
	}
	/* drone : quadrillage, nid 3D, nacelle */
	if (g_drone_mode) {
		grid_t *g = &g_grid;
		if (g->on) for (int k = 0; k < g->nl; k++) for (int s = 0; s < g->nseg; s++) {
			double la1, lo1, la2, lo2; grid_point(g, k, (float)s / g->nseg, &la1, &lo1); grid_point(g, k, (float)(s + 1) / g->nseg, &la2, &lo2);
			if (proj(la1, lo1, &c, &a) && proj(la2, lo2, &c, &b)) seg(ctx, a, b, grid_seg_done(g, k, s) ? P.green : P.mut, 2, grid_seg_done(g, k, s) ? LV_OPA_80 : LV_OPA_40);
		}
		int tg = drone_target();
		if (tg > 0 && g_dest[tg].ok && proj(g_dest[tg].lat, g_dest[tg].lon, &c, &a)) {
			int r = (int)(g_dest[tg].err_m / mpp); if (r < 8) r = 8;
			rond(ctx, a, r, P.acc, LV_OPA_20, P.acc, 2); rond(ctx, a, 6, P.acc, LV_OPA_COVER, P.bg, 2);
		}
		if (g_drone.best_rssi > -128 && proj(g_drone.best_lat, g_drone.best_lon, &c, &a)) rond(ctx, a, 6, lv_color_white(), LV_OPA_TRANSP, lv_color_white(), 2);
		/* guidage de l'appli : nid estime (cercle a 95 %), point suivant et trait depuis le drone */
		if (g_guide.ok && now_ms() - g_guide.ms < 10000) {
			if (proj(g_guide.nlat, g_guide.nlon, &c, &a)) {
				int r = (int)(g_guide.ray / mpp); if (r < 6) r = 6;
				rond(ctx, a, r, g_guide.etat == 2 ? P.green : P.red, LV_OPA_20, g_guide.etat == 2 ? P.green : P.red, 2);
			}
			if (g_guide.etat != 2 && proj(g_guide.lat, g_guide.lon, &c, &b)) {
				if (g_drone.fix && proj(g_drone.lat, g_drone.lon, &c, &a)) seg(ctx, a, b, P.green, 3, LV_OPA_80);
				rond(ctx, b, 9, P.green, LV_OPA_COVER, P.bg, 3);
			}
		}
		if (g_drone.fix && proj(g_drone.lat, g_drone.lon, &c, &a)) {
			rond(ctx, a, 10, P.acc, LV_OPA_COVER, P.bg, 3);
			lv_point_t x1 = { a.x - 14, a.y - 14 }, x2 = { a.x + 14, a.y + 14 }, x3 = { a.x - 14, a.y + 14 }, x4 = { a.x + 14, a.y - 14 };
			seg(ctx, x1, x2, P.acc, 3, LV_OPA_COVER); seg(ctx, x3, x4, P.acc, 3, LV_OPA_COVER);
		}
	}
	/* la voiture : fleche dans le sens du cap */
	if (g_roof.fix && proj(g_roof.lat, g_roof.lon, &c, &a)) {
		float h = g_roof.heading >= 0 ? g_roof.heading : 0;
		lv_point_t p[3];
		p[0] = (lv_point_t){ (lv_coord_t)(a.x + 16 * sinf(h * D2R)), (lv_coord_t)(a.y - 16 * cosf(h * D2R)) };
		p[1] = (lv_point_t){ (lv_coord_t)(a.x + 11 * sinf((h + 140) * D2R)), (lv_coord_t)(a.y - 11 * cosf((h + 140) * D2R)) };
		p[2] = (lv_point_t){ (lv_coord_t)(a.x + 11 * sinf((h - 140) * D2R)), (lv_coord_t)(a.y - 11 * cosf((h - 140) * D2R)) };
		rond(ctx, a, 18, P.blue, LV_OPA_20, P.blue, 0);
		lv_draw_rect_dsc_t d; lv_draw_rect_dsc_init(&d); d.bg_color = lv_color_white(); d.bg_opa = LV_OPA_COVER;
		lv_draw_polygon(ctx, &d, p, 3);
	}
}

/* ---------- gestes et boutons ---------- */
static void ov_cb(lv_event_t *e)
{
	lv_event_code_t k = lv_event_get_code(e);
	if (k == LV_EVENT_PRESSING) {
		lv_point_t v; lv_indev_get_vect(lv_indev_get_act(), &v);
		if (v.x || v.y) { drag_x += v.x; drag_y += v.y; suivre = false; lv_obj_set_pos(cv, drag_x, drag_y); lv_obj_invalidate(ov); }
	} else if (k == LV_EVENT_RELEASED && (drag_x || drag_y)) {
		double mpp = merc_m_per_px(clat, z);
		clat += drag_y * mpp / KY; clon -= drag_x * mpp / kx_of(clat);
		demander();
	}
}
static void zoom(int d) { int n = z + d; if (n < 11 || n > 19) return; z = n; demander(); }
static void zp_cb(lv_event_t *e) { zoom(1); }
static void zm_cb(lv_event_t *e) { zoom(-1); }
static void suivre_cb(lv_event_t *e) { suivre = true; }
static void couche_cb(lv_event_t *e) { couche = lv_btnmatrix_get_selected_btn(lv_event_get_target(e)) == 1; demander(); }
static void chaleur_cb(lv_event_t *e) { chaleur = !chaleur; lv_obj_set_style_bg_color(b_chaleur, chaleur ? P.acc : P.btn, 0); lv_obj_set_style_text_color(b_chaleur, chaleur ? P.acc_txt : P.txt, 0); sig_ov = 0; }
static void drone_cb(lv_event_t *e)
{
	g_drone_mode = !g_drone_mode; g_dirty = true; sig_ov = 0;
	show(dp, g_drone_mode); set_text(lv_obj_get_child(b_drone, 0), g_drone_mode ? "Quitter drone" : "Mode drone");
	if (g_drone_mode && !g_sol.connected) toast("Dos de l'écran non connecté : allumer le récepteur SOL-Frelons");
}
static void nid_ici(void)
{
	int n = drone_nest_here();
	char b[64];
	if (n) { snprintf(b, sizeof b, "Nid N%d enregistré (drone)", n); toast(b); }
	else toast("Nid : il faut la position de la nacelle et un tag entendu");
}
static void quadr_cb(lv_event_t *e)
{
	double la = g_drone.fix ? g_drone.lat : g_roof.lat, lo = g_drone.fix ? g_drone.lon : g_roof.lon;
	if (!pos_ok(la, lo)) { toast("Quadrillage : pas de position"); return; }
	tag_t *t = tag_selected(); int tg = drone_target();
	if (tg > 0 && g_dest[tg].ok) { la = g_dest[tg].lat; lo = g_dest[tg].lon; }
	else if (t && (t->fus_ok || t->nest_ok)) { la = t->fus_ok ? t->fus_lat : t->nest_lat; lo = t->fus_ok ? t->fus_lon : t->nest_lon; }
	float taille = 200, pas = 25;
	if (g_grid.on && g_grid.size == 200) { taille = 400; pas = 40; }            /* deuxieme appui : grille plus large */
	grid_start(&g_grid, la, lo, taille, pas); g_dirty = true; sig_ov = 0;
	char b[48]; snprintf(b, sizeof b, "Grille %d m / %d m", (int)taille, (int)pas); toast(b);
}
static void cible_cb(lv_event_t *e)
{
	int c = g_drone.target, best = -1, prem = -1;
	for (int i = 1; i < 256; i++) if (g_drone.rssi_ms[i]) { if (prem < 0) prem = i; if (i > c && best < 0) best = i; }
	g_drone.target = c > 0 && best < 0 ? -1 : best > 0 ? best : prem;
	g_drone.best_rssi = -128; sig_ov = 0;
}
static void effacer_drone(void) { drone_reset(); g_grid.on = false; toast("Mesures du drone effacées"); sig_ov = 0; }

void carte_creer(lv_obj_t *p)
{
	buf[0] = heap_caps_malloc(800 * 480 * sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
	buf[1] = heap_caps_malloc(800 * 480 * sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
	lv_obj_set_style_clip_corner(p, false, 0);
	cv = lv_canvas_create(p);
	if (buf[0] && buf[1]) {
		lv_canvas_set_buffer(cv, buf[0], 800, 480, LV_IMG_CF_TRUE_COLOR);
		memset(buf[0], 0x10, 800 * 480 * 2);
		xTaskCreatePinnedToCore(tache, "carte_fond", 4096, NULL, 2, &worker, 0);
	}
	lv_obj_set_pos(cv, 0, 0);
	ov = mk_box(p, UI_W, UI_H); lv_obj_add_flag(ov, LV_OBJ_FLAG_CLICKABLE);
	lv_obj_add_event_cb(ov, ov_draw, LV_EVENT_DRAW_MAIN, NULL);
	lv_obj_add_event_cb(ov, ov_cb, LV_EVENT_ALL, NULL);

	l_haut = mk_label(p, &fr_16, false, ""); lv_obj_set_pos(l_haut, 12, 10);
	lv_obj_set_style_bg_color(l_haut, P.bar, 0); lv_obj_set_style_bg_opa(l_haut, LV_OPA_80, 0); lv_obj_set_style_pad_all(l_haut, 8, 0); lv_obj_set_style_radius(l_haut, 10, 0);
	l_bas = mk_label(p, &fr_14, false, ""); lv_obj_align(l_bas, LV_ALIGN_BOTTOM_LEFT, 12, -8);
	lv_obj_set_style_bg_color(l_bas, P.bar, 0); lv_obj_set_style_bg_opa(l_bas, LV_OPA_70, 0); lv_obj_set_style_pad_all(l_bas, 4, 0);
	l_manque = mk_label(p, &fr_14, false, ""); lv_obj_align(l_manque, LV_ALIGN_TOP_MID, 0, 56);
	lv_obj_set_style_bg_color(l_manque, P.bar, 0); lv_obj_set_style_bg_opa(l_manque, LV_OPA_80, 0); lv_obj_set_style_pad_all(l_manque, 6, 0);

	lv_obj_t *col = mk_box(p, 150, 340); lv_obj_align(col, LV_ALIGN_TOP_RIGHT, -10, 10);
	lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN); lv_obj_set_style_pad_row(col, 8, 0); lv_obj_set_flex_align(col, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
	lv_obj_t *zr = mk_box(col, 150, 52); lv_obj_set_flex_flow(zr, LV_FLEX_FLOW_ROW); lv_obj_set_style_pad_column(zr, 6, 0);
	mk_btn(zr, LV_SYMBOL_MINUS, 46, 52, 0, zm_cb, NULL); mk_btn(zr, LV_SYMBOL_PLUS, 46, 52, 0, zp_cb, NULL);
	b_suivre = mk_btn(zr, LV_SYMBOL_GPS, 46, 52, 0, suivre_cb, NULL);
	static const char *CM[] = { "Plan", "Photo", "" };
	seg_couche = mk_seg(col, CM, 150, 48, couche_cb); seg_set(seg_couche, 0);
	b_chaleur = mk_btn(col, "Chaleur", 150, 48, 0, chaleur_cb, NULL);
	b_drone = mk_btn(col, "Mode drone", 150, 48, 0, drone_cb, NULL);

	/* panneau du mode drone (gauche) */
	dp = mk_card(p, 300, 300); lv_obj_set_pos(dp, 12, 52); lv_obj_set_style_bg_opa(dp, LV_OPA_90, 0);
	lv_obj_set_flex_flow(dp, LV_FLEX_FLOW_COLUMN); lv_obj_set_style_pad_row(dp, 6, 0);
	d_msg = mk_label(dp, &fr_16, false, ""); lv_obj_set_width(d_msg, 276); lv_label_set_long_mode(d_msg, LV_LABEL_LONG_WRAP);
	d_info = mk_label(dp, &fr_14, true, ""); lv_obj_set_width(d_info, 276); lv_label_set_long_mode(d_info, LV_LABEL_LONG_WRAP);
	d_tag = mk_label(dp, &fr_20, false, "");
	d_est = mk_label(dp, &fr_14, false, ""); lv_obj_set_width(d_est, 276); lv_label_set_long_mode(d_est, LV_LABEL_LONG_WRAP);
	d_grille = mk_label(dp, &fr_14, true, "");
	lv_obj_t *r1 = mk_box(dp, 276, 48); lv_obj_set_flex_flow(r1, LV_FLEX_FLOW_ROW); lv_obj_set_style_pad_column(r1, 6, 0);
	mk_hold(r1, "Nid ici", 135, 48, 1, nid_ici); mk_btn(r1, "Quadrillage", 135, 48, 0, quadr_cb, NULL);
	lv_obj_t *r2 = mk_box(dp, 276, 48); lv_obj_set_flex_flow(r2, LV_FLEX_FLOW_ROW); lv_obj_set_style_pad_column(r2, 6, 0);
	mk_btn(r2, "Tag suivi", 135, 48, 0, cible_cb, NULL); mk_hold(r2, LV_SYMBOL_TRASH " Mesures", 135, 48, 0, effacer_drone);
	show(dp, g_drone_mode);
	if (g_drone_mode) set_text(lv_obj_get_child(b_drone, 0), "Quitter drone");
}

void carte_montrer(bool on) { visible = on; if (on) { sig_ov = 0; demander(); } }

static void drone_tick(void)
{
	drone_t *d = &g_drone; int64_t now = now_ms();
	set_text(d_msg, g_drone_msg[0] ? g_drone_msg : "En vol");
	bool alarme = strstr(g_drone_msg, "PERDUE") || strstr(g_drone_msg, "CRITIQUE");
	lv_obj_set_style_text_color(d_msg, alarme ? P.red : strstr(g_drone_msg, "PRET AU") ? P.green : P.txt, 0);
	if (d->last_ms) {
		float h = d->ground_alt < 1e8f ? d->alt - d->ground_alt : 0; uint32_t tot = d->rx + d->lost;
		set_textf(d_info, "hauteur %d m · GPS %d sat · LoRa %d dBm · %d %% perdu · %u rattr. · piles : nacelle %d %%%s",
			(int)h, d->sats, d->lr_rssi, tot ? (int)(d->lost * 100 / tot) : 0, (unsigned)d->recup, d->batt, g_sol.connected ? "" : " · dos non connecté");
	} else set_text(d_info, g_sol.connected ? "nacelle muette" : "dos non connecté");
	int tg = drone_target();
	if (tg > 0) {
		int r = d->rssi_ms[tg] && now - d->rssi_ms[tg] < 5000 ? d->rssi[tg] : -128;
		if (r > -128) set_textf(d_tag, "TAG %02d%s · %d dBm", tg, d->target > 0 ? "" : " (auto)", r);
		else set_textf(d_tag, "TAG %02d%s · max %d dBm", tg, d->target > 0 ? "" : " (auto)", d->best_rssi);
	} else set_text(d_tag, "aucun tag");
	rest_t *e = tg > 0 ? &g_dest[tg] : NULL;
	if (e && e->ok) {
		if (d->fix) {
			int dm = (int)geo_dist_m(d->lat, d->lon, e->lat, e->lon), cap = (int)geo_bearing(d->lat, d->lon, e->lat, e->lon);
			if (e->inside) set_textf(d_est, "nid à %d m, cap %03d · hauteur %d m · ± %d m (%d mesures)", dm, cap, (int)e->h, (int)e->err_m, e->n);
			else set_textf(d_est, "nid HORS zone : aller cap %03d (%d m)", cap, dm);
		} else set_textf(d_est, "nid ± %d m, hauteur %d m", (int)e->err_m, (int)e->h);
	} else if (d->best_rssi > -128 && d->fix) {
		set_textf(d_est, "meilleur point : %d m, cap %03d · estimation : survoler la zone", (int)geo_dist_m(d->lat, d->lon, d->best_lat, d->best_lon),
			(int)geo_bearing(d->lat, d->lon, d->best_lat, d->best_lon));
	} else set_text(d_est, "estimation : survoler la zone");
	if (g_grid.on) {
		bool up; int k = grid_next(&g_grid, &up);
		if (k < 0) set_text(d_grille, "quadrillage terminé");
		else set_textf(d_grille, "grille %d %% : ligne %d/%d vers le %s", grid_cover_pct(&g_grid), k + 1, g_grid.nl, up ? "nord" : "sud");
	} else set_text(d_grille, "");
}

void carte_tick(void)
{
	/* nouveau fond pret : echange des tampons */
	if (pret) {
		portENTER_CRITICAL(&mux); vue_t v = en_cours; pret = false; portEXIT_CRITICAL(&mux);
		affiche = !affiche; montree = v; lv_canvas_set_buffer(cv, buf[affiche], 800, 480, LV_IMG_CF_TRUE_COLOR);
		drag_x = drag_y = 0; lv_obj_set_pos(cv, 0, 0); sig_ov = 0;
	}
	/* centre : suivi de la voiture (ou de la nacelle en mode drone) */
	if (suivre) {
		double la = 0, lo = 0;
		if (g_drone_mode && g_drone.fix) { la = g_drone.lat; lo = g_drone.lon; }
		else if (g_roof.fix) { la = g_roof.lat; lo = g_roof.lon; }
		if (pos_ok(la, lo)) {
			double x, y, cx, cy; merc(la, lo, z, &x, &y); merc(clat, clon, z, &cx, &cy);
			if (!pos_ok(clat, clon) || fabs(x - cx) > 60 || fabs(y - cy) > 40) { clat = la; clon = lo; }
		}
	}
	if (!pos_ok(clat, clon)) {
		tag_t *t = tag_selected();
		if (g_nnests) { clat = g_nests[g_nnests - 1].lat; clon = g_nests[g_nnests - 1].lon; }
		else if (t && t->nlines) { clat = t->lines[0].lat; clon = t->lines[0].lon; }
	}
	if (pos_ok(clat, clon)) demander();
	if (ui_nuit != demande.nuit) demander();
	lv_obj_set_style_bg_color(b_suivre, suivre ? P.acc : P.btn, 0); lv_obj_set_style_text_color(b_suivre, suivre ? P.acc_txt : P.txt, 0);

	tag_t *t = tag_selected();
	if (!pos_ok(clat, clon)) set_text(l_haut, "Pas encore de position GPS");
	else if (!t) set_text(l_haut, "Aucun tag");
	else if ((t->fus_ok || t->nest_ok) && g_roof.fix) {
		double la = t->fus_ok ? t->fus_lat : t->nest_lat, lo = t->fus_ok ? t->fus_lon : t->nest_lon;
		set_textf(l_haut, "Tag %02u · nid à %d m · ± %d m", t->id, (int)geo_dist_m(g_roof.lat, g_roof.lon, la, lo), (int)(t->fus_ok ? t->fus_err : t->nest_err_m));
	} else set_textf(l_haut, "Tag %02u · %d relevé%s · pas encore de nid", t->id, t->nlines, t->nlines > 1 ? "s" : "");
	if (montree.z > 0) {
		double mpp = merc_m_per_px(clat, montree.z); int m = (int)(mpp * 100);
		set_textf(l_bas, "%s %d m · z%d%s", "100 px =", m, montree.z, couche ? " · photo" : "");
	}
	if (!carte_sd_ok()) set_text(l_manque, "Fond : pas de carte SD");
	else if (carte_manquantes && montree.z) set_text(l_manque, "Tuiles agrandies ici : Réglages > Carte hors ligne");
	else set_text(l_manque, "");
	show(l_manque, lv_label_get_text(l_manque)[0] != 0);
	if (g_drone_mode) drone_tick();
	/* redessin des surcouches si les donnees ont change */
	tag_t *ts = t;
	uint32_t s = (uint32_t)g_ntrack * 31u ^ (uint32_t)g_nheat * 131u ^ (uint32_t)g_nnests * 977u ^ (uint32_t)g_nbaits * 7u ^ (uint32_t)g_nvis * 13u
		^ (ts ? (uint32_t)ts->nlines * 2654435761u ^ (uint32_t)(ts->fus_lat * 1e5) : 0) ^ (uint32_t)(g_roof.lat * 1e5) ^ (uint32_t)(g_roof.heading)
		^ (uint32_t)g_ndpts * 40503u ^ (uint32_t)(g_drone.lat * 1e5) ^ (uint32_t)(g_dest[drone_target() > 0 ? drone_target() : 0].lat * 1e5) ^ (uint32_t)grid_cover_pct(&g_grid)
		^ (uint32_t)(g_guide.lat * 1e5) * 7u ^ (uint32_t)(g_guide.ray * 10) ^ (uint32_t)(g_guide.ms / 5000);
	if (s != sig_ov) { sig_ov = s; lv_obj_invalidate(ov); }
}
