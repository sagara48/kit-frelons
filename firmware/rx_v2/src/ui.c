/* Ecran 240 x 320 (ST7789V, LVGL). Pages : PISTE (niveau du tag suivi), TOUR (tour sur soi-meme), NAV (fleche vers la
 * cible : nid, voiture), CARTE (points du signal, position, nid estime). Polices sans accents : textes en ASCII. */
#include "porta.h"
#include <lvgl.h>
#include <zephyr/drivers/display.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

int g_page;
LV_FONT_DECLARE(chiffres_52);
#define W 240
#define H 320
#define VERT lv_color_hex(0xA2C037)
#define ROUGE lv_color_hex(0xE03A3E)
#define ORANGE lv_color_hex(0xF0A030)
#define GRIS lv_color_hex(0x8A90A0)
#define BLANC lv_color_white()
#define FOND lv_color_hex(0x15171C)

static lv_obj_t *barre_g, *barre_d, *pages[NPAGES], *msg;
static struct k_spinlock msg_lk; static char msg_txt[96]; static int msg_ms; static bool msg_nouveau; static int64_t msg_fin;
/* PISTE */
static lv_obj_t *p_tag, *p_niv, *p_bar, *p_tend, *p_dist, *p_info, *p_est;
/* TOUR */
static lv_obj_t *t_arc, *t_aig, *t_txt, *t_res, *t_aide;
static lv_point_precise_t t_pts[2];
/* NAV */
static lv_obj_t *n_nom, *n_fl, *n_dist, *n_aide;
static lv_point_precise_t n_pts[5];
/* CARTE */
static lv_obj_t *c_zone, *c_ech;
static int demi_m = 50;                     /* demi-largeur de la mini-carte (m), choisie a chaque dessin */
/* MENU (SW3 tenu 3 s) */
static lv_obj_t *menu_l;
bool g_menu; int g_menu_i;
const char *const MENU[] = { "Tag suivi : mode recherche", "Tag suivi : fin de recherche", "Tag suivi : repond-il ?",
			     "Retour a la voiture", "Voiture garee ici", "Mode poche", "Etalonner la boussole",
			     "Etalonner la radio", "Antenne : directive / parabole", "Effacer la mini-carte",
			     "Effacer les points de releve", "Fermer" };
const int NMENU = sizeof MENU / sizeof MENU[0];

void ui_message(const char *txt, int ms)
{
	k_spinlock_key_t k = k_spin_lock(&msg_lk);
	strncpy(msg_txt, txt, sizeof msg_txt - 1); msg_txt[sizeof msg_txt - 1] = 0; msg_ms = ms; msg_nouveau = true;
	k_spin_unlock(&msg_lk, k);
}
void ui_page_suivante(void) { g_page = (g_page + 1) % NPAGES; }

static lv_obj_t *etiquette(lv_obj_t *p, const lv_font_t *f, lv_color_t c, lv_align_t al, int x, int y)
{
	lv_obj_t *l = lv_label_create(p);
	lv_obj_set_style_text_font(l, f, 0); lv_obj_set_style_text_color(l, c, 0);
	lv_obj_align(l, al, x, y); lv_label_set_text(l, "");
	return l;
}
static lv_obj_t *page(void)
{
	lv_obj_t *o = lv_obj_create(lv_screen_active());
	lv_obj_set_size(o, W, H - 24); lv_obj_set_pos(o, 0, 24);
	lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, 0); lv_obj_set_style_border_width(o, 0, 0); lv_obj_set_style_pad_all(o, 0, 0);
	lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
	return o;
}
static void texte(lv_obj_t *l, const char *fmt, ...)
{
	char b[96]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
	if (strcmp(lv_label_get_text(l), b)) lv_label_set_text(l, b);
}
static void montrer(lv_obj_t *o, bool v) { if (v) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN); }
static const char *cardinal(float d) { static const char *c[] = { "N", "NE", "E", "SE", "S", "SO", "O", "NO" }; return c[(int)((d + 22.5f) / 45) % 8]; }

/* ---------- mini-carte : dessin direct, echelle automatique (points, position, nid estime, cible) ---------- */
static void dessiner_carte(lv_event_t *e)
{
	lv_layer_t *layer = lv_event_get_layer(e);
	lv_area_t z; lv_obj_get_coords(c_zone, &z);
	int cx = (z.x1 + z.x2) / 2, cy = (z.y1 + z.y2) / 2, demi = (z.x2 - z.x1) / 2 - 6;
	if (!gps_frais()) return;
	double la0 = g_gps.lat, lo0 = g_gps.lon, kx = 111320.0 * cos(la0 * 0.017453292519943295);
	/* echelle : tout ce qu'il faut montrer, au moins 25 m de chaque cote, arrondie a 25 / 50 / 100 / 200 / 500 / 1000 m */
	double m = 25;
#define VOIR(la, lo) do { double dx = fabs(((lo) - lo0) * kx), dy = fabs(((la) - la0) * 110540.0); if (dx > m) m = dx; if (dy > m) m = dy; } while (0)
	for (int i = 0; i < mini_n(); i++) { const mini_t *p = mini_get(i); VOIR(p->lat * 1e-7, p->lon * 1e-7); }
	if (g_est.n > 5) VOIR(g_est.lat, g_est.lon);
	if (g_cible && distance_m(la0, lo0, g_cible_lat, g_cible_lon) < 2000) VOIR(g_cible_lat, g_cible_lon);
	static const int PALIERS[] = { 25, 50, 100, 200, 500, 1000, 2000 };
	demi_m = 2000; for (int i = 0; i < 7; i++) if (m <= PALIERS[i]) { demi_m = PALIERS[i]; break; }
	float ech = demi / (float)demi_m;
	lv_draw_rect_dsc_t r; lv_draw_rect_dsc_init(&r); r.radius = LV_RADIUS_CIRCLE;
#define PX(lon) (cx + (int)(((lon) - lo0) * kx * (double)ech))
#define PY(lat) (cy - (int)(((lat) - la0) * 110540.0 * (double)ech))
	for (int i = 0; i < mini_n(); i++) {
		const mini_t *p = mini_get(i);
		int x = PX(p->lon * 1e-7), y = PY(p->lat * 1e-7);
		if (x < z.x1 || x > z.x2 || y < z.y1 || y > z.y2) continue;
		float t = fminf(1, fmaxf(0, (p->rssi + 100) / 60.f));
		r.bg_color = lv_color_mix(ROUGE, lv_color_hex(0x3060E0), (uint8_t)(255 * t));
		lv_area_t a = { x - 2, y - 2, x + 2, y + 2 }; lv_draw_rect(layer, &r, &a);
	}
	if (g_est.ok || g_est.n > 5) {
		int x = PX(g_est.lon), y = PY(g_est.lat), rr = (int)fminf(demi, fmaxf(4, g_est.err * ech));
		lv_draw_rect_dsc_t c; lv_draw_rect_dsc_init(&c); c.radius = LV_RADIUS_CIRCLE; c.bg_opa = LV_OPA_TRANSP;
		c.border_color = g_est.ok ? VERT : ORANGE; c.border_width = 2;
		lv_area_t a = { x - rr, y - rr, x + rr, y + rr }; lv_draw_rect(layer, &c, &a);
	}
	if (g_cible) {
		int x = PX(g_cible_lon), y = PY(g_cible_lat);
		if (x >= z.x1 && x <= z.x2 && y >= z.y1 && y <= z.y2) { r.bg_color = ORANGE; lv_area_t a = { x - 5, y - 5, x + 5, y + 5 }; lv_draw_rect(layer, &r, &a); }
	}
	/* position et direction de l'antenne */
	r.bg_color = BLANC; lv_area_t a = { cx - 4, cy - 4, cx + 4, cy + 4 }; lv_draw_rect(layer, &r, &a);
	if (g_cap >= 0) {
		lv_draw_line_dsc_t l; lv_draw_line_dsc_init(&l); l.color = BLANC; l.width = 2;
		l.p1.x = cx; l.p1.y = cy; l.p2.x = cx + 18 * sinf(g_cap * 0.0174533f); l.p2.y = cy - 18 * cosf(g_cap * 0.0174533f);
		lv_draw_line(layer, &l);
	}
}

void ui_init(void)
{
	lv_obj_t *s = lv_screen_active();
	lv_obj_set_style_bg_color(s, FOND, 0);
	lv_obj_remove_flag(s, LV_OBJ_FLAG_SCROLLABLE);
	barre_g = etiquette(s, &lv_font_montserrat_14, BLANC, LV_ALIGN_TOP_LEFT, 4, 4);
	barre_d = etiquette(s, &lv_font_montserrat_14, BLANC, LV_ALIGN_TOP_RIGHT, -4, 4);

	lv_obj_t *p = pages[PAGE_PISTE] = page();
	p_tag = etiquette(p, &lv_font_montserrat_28, BLANC, LV_ALIGN_TOP_MID, 0, 4);
	p_niv = etiquette(p, &chiffres_52, VERT, LV_ALIGN_TOP_MID, 0, 44);
	p_bar = lv_bar_create(p); lv_obj_set_size(p_bar, 210, 18); lv_obj_align(p_bar, LV_ALIGN_TOP_MID, 0, 108);
	lv_bar_set_range(p_bar, -100, -30);
	lv_obj_set_style_bg_color(p_bar, VERT, LV_PART_INDICATOR);
	p_tend = etiquette(p, &lv_font_montserrat_28, BLANC, LV_ALIGN_TOP_MID, 0, 136);
	p_dist = etiquette(p, &lv_font_montserrat_28, BLANC, LV_ALIGN_TOP_MID, 0, 176);
	p_est = etiquette(p, &lv_font_montserrat_14, VERT, LV_ALIGN_TOP_MID, 0, 218);
	p_info = etiquette(p, &lv_font_montserrat_14, GRIS, LV_ALIGN_BOTTOM_MID, 0, -6);

	p = pages[PAGE_TOUR] = page();
	t_arc = lv_arc_create(p); lv_obj_set_size(t_arc, 180, 180); lv_obj_align(t_arc, LV_ALIGN_TOP_MID, 0, 10);
	lv_arc_set_bg_angles(t_arc, 0, 360); lv_arc_set_rotation(t_arc, 270); lv_arc_set_range(t_arc, 0, 94);
	lv_obj_remove_style(t_arc, NULL, LV_PART_KNOB); lv_obj_remove_flag(t_arc, LV_OBJ_FLAG_CLICKABLE);
	lv_obj_set_style_arc_color(t_arc, VERT, LV_PART_INDICATOR);
	t_aig = lv_line_create(p); lv_obj_set_style_line_width(t_aig, 4, 0); lv_obj_set_style_line_color(t_aig, ORANGE, 0);
	lv_obj_set_style_line_rounded(t_aig, true, 0);
	t_txt = etiquette(p, &lv_font_montserrat_28, BLANC, LV_ALIGN_TOP_MID, 0, 84);
	t_res = etiquette(p, &lv_font_montserrat_28, VERT, LV_ALIGN_TOP_MID, 0, 200);
	t_aide = etiquette(p, &lv_font_montserrat_14, GRIS, LV_ALIGN_BOTTOM_MID, 0, -6);
	lv_obj_set_style_text_align(t_aide, LV_TEXT_ALIGN_CENTER, 0);

	p = pages[PAGE_NAV] = page();
	n_nom = etiquette(p, &lv_font_montserrat_28, BLANC, LV_ALIGN_TOP_MID, 0, 4);
	n_fl = lv_line_create(p); lv_obj_set_style_line_width(n_fl, 8, 0); lv_obj_set_style_line_color(n_fl, ORANGE, 0);
	lv_obj_set_style_line_rounded(n_fl, true, 0);
	n_dist = etiquette(p, &chiffres_52, BLANC, LV_ALIGN_TOP_MID, 0, 196);
	n_aide = etiquette(p, &lv_font_montserrat_14, GRIS, LV_ALIGN_BOTTOM_MID, 0, -6);
	lv_obj_set_style_text_align(n_aide, LV_TEXT_ALIGN_CENTER, 0);

	p = pages[PAGE_CARTE] = page();
	c_zone = lv_obj_create(p); lv_obj_set_size(c_zone, 236, 236); lv_obj_align(c_zone, LV_ALIGN_TOP_MID, 0, 2);
	lv_obj_set_style_bg_color(c_zone, lv_color_hex(0x202630), 0); lv_obj_set_style_border_color(c_zone, GRIS, 0);
	lv_obj_set_style_border_width(c_zone, 1, 0); lv_obj_remove_flag(c_zone, LV_OBJ_FLAG_SCROLLABLE);
	lv_obj_add_event_cb(c_zone, dessiner_carte, LV_EVENT_DRAW_MAIN_END, NULL);
	c_ech = etiquette(p, &lv_font_montserrat_14, GRIS, LV_ALIGN_BOTTOM_MID, 0, -6);
	lv_obj_set_style_text_align(c_ech, LV_TEXT_ALIGN_CENTER, 0);

	menu_l = lv_label_create(s);
	lv_obj_set_size(menu_l, 230, LV_SIZE_CONTENT); lv_obj_align(menu_l, LV_ALIGN_TOP_MID, 0, 30);
	lv_obj_set_style_bg_color(menu_l, lv_color_hex(0x3D4250), 0); lv_obj_set_style_bg_opa(menu_l, LV_OPA_COVER, 0);
	lv_obj_set_style_text_color(menu_l, BLANC, 0); lv_obj_set_style_text_font(menu_l, &lv_font_montserrat_14, 0);
	lv_obj_set_style_pad_all(menu_l, 8, 0); lv_obj_set_style_radius(menu_l, 8, 0);
	lv_label_set_recolor(menu_l, true);
	montrer(menu_l, false);

	msg = lv_label_create(s);
	lv_obj_set_style_bg_color(msg, lv_color_hex(0x3D4250), 0); lv_obj_set_style_bg_opa(msg, LV_OPA_COVER, 0);
	lv_obj_set_style_text_color(msg, BLANC, 0); lv_obj_set_style_text_font(msg, &lv_font_montserrat_14, 0);
	lv_obj_set_style_pad_all(msg, 10, 0); lv_obj_set_style_radius(msg, 8, 0);
	lv_obj_set_style_text_align(msg, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_align(msg, LV_ALIGN_CENTER, 0, 40);
	montrer(msg, false);
	lv_timer_handler();
	display_blanking_off(DEVICE_DT_GET(DT_CHOSEN(zephyr_display)));
}

static void maj_barre(void)
{
	char g[40], d[40];
	snprintf(g, sizeof g, "%s %s%s", gps_frais() ? LV_SYMBOL_GPS : "--", lien_connecte() ? LV_SYMBOL_BLUETOOTH " " : "",
		 g_cfg.son ? LV_SYMBOL_VOLUME_MAX : LV_SYMBOL_MUTE);
	const char *pile = g_bat >= 80 ? LV_SYMBOL_BATTERY_FULL : g_bat >= 55 ? LV_SYMBOL_BATTERY_3 : g_bat >= 30 ? LV_SYMBOL_BATTERY_2 :
			   g_bat >= 10 ? LV_SYMBOL_BATTERY_1 : LV_SYMBOL_BATTERY_EMPTY;
	snprintf(d, sizeof d, "%s%d%% %s", g_charge ? LV_SYMBOL_CHARGE " " : "", g_bat < 0 ? 0 : g_bat, pile);
	texte(barre_g, "%s", g); texte(barre_d, "%s", d);
	lv_obj_set_style_text_color(barre_d, g_bat >= 0 && g_bat < 15 ? ROUGE : BLANC, 0);
}

static void maj_piste(void)
{
	tagv_t *t = g_cfg.tag >= 0 ? tag_trouver(g_cfg.tag) : NULL;
	static const char *VOIES[] = { "preampli", "direct", "attenue" };
	if (g_cfg.tag < 0) { texte(p_tag, "Aucun tag"); texte(p_niv, "--"); texte(p_tend, ""); texte(p_dist, ""); texte(p_est, "");
		texte(p_info, "SW3 : choisir un tag"); return; }
	texte(p_tag, "Tag %d", g_cfg.tag);
	float age = tag_age(t);
	if (!t || age > 5) {
		texte(p_niv, "--"); lv_obj_set_style_text_color(p_niv, GRIS, 0);
		lv_bar_set_value(p_bar, -100, LV_ANIM_OFF);
		texte(p_tend, t ? "perdu" : "pas entendu");
		texte(p_dist, t && age < 600 ? "depuis %d s" : "", (int)age);
	} else {
		int v = (int)lrintf(t->lisse);
		texte(p_niv, "%d", v);
		lv_obj_set_style_text_color(p_niv, t->lisse > -60 ? VERT : t->lisse > -80 ? ORANGE : ROUGE, 0);
		lv_bar_set_value(p_bar, v < -100 ? -100 : v > -30 ? -30 : v, LV_ANIM_OFF);
		float tr = t->tendance;
		texte(p_tend, "%s %+.1f dB/s", tr > 0.3f ? LV_SYMBOL_UP : tr < -0.3f ? LV_SYMBOL_DOWN : LV_SYMBOL_MINUS, (double)tr);
		lv_obj_set_style_text_color(p_tend, tr > 0.3f ? VERT : tr < -0.3f ? ROUGE : BLANC, 0);
		float d = niveau_dist(t->lisse, g_cfg.p1m[g_cfg.tag]);
		if (d > 0) texte(p_dist, "env. %d m", d < 10 ? (int)d : (int)(d / 5) * 5); else texte(p_dist, "");
	}
	if (g_est.n > 5 && gps_frais()) {
		float d = distance_m(g_gps.lat, g_gps.lon, g_est.lat, g_est.lon), c = cap_vers(g_gps.lat, g_gps.lon, g_est.lat, g_est.lon);
		texte(p_est, "Nid estime : %d m au %s (+- %d m)%s", (int)d, cardinal(c), (int)g_est.err, g_est.ok ? "" : " ?");
		lv_obj_set_style_text_color(p_est, g_est.ok ? VERT : ORANGE, 0);
	} else texte(p_est, "");
	const char *cmp = g_cmp == 2 ? "boussole a etalonner" : g_cmp == 1 ? "boussole perturbee" : "";
	texte(p_info, "%s  cap %d %s\nSW2 : tour sur place", VOIES[g_voie < 3 ? g_voie : 1], g_cap < 0 ? 0 : (int)g_cap, cmp);
}

static void maj_tour(void)
{
	lv_arc_set_value(t_arc, g_tour.actif ? g_tour.pct : g_tour.ok ? 94 : 0);
	/* aiguille : direction de l'antenne (pendant le tour) ou meilleure direction (apres) */
	float a = g_tour.actif ? g_cap : g_tour.ok && g_cap >= 0 ? g_tour.brg - g_cap : -1000;
	if (a > -999) {
		float r = a * 0.0174533f;
		t_pts[0].x = 120; t_pts[0].y = 100; t_pts[1].x = 120 + 80 * sinf(r); t_pts[1].y = 100 - 80 * cosf(r);
		lv_line_set_points(t_aig, t_pts, 2); montrer(t_aig, true);
	} else montrer(t_aig, false);
	if (g_tour.actif) {
		texte(t_txt, "%d %%", g_tour.pct * 100 / 94 > 100 ? 100 : g_tour.pct * 100 / 94);
		texte(t_res, "");
		texte(t_aide, "Tournez lentement sur vous-meme\nantenne a l'horizontale (20 a 30 s)");
	} else if (g_tour.ok) {
		texte(t_txt, "");
		texte(t_res, "%d %s  (%d dB)", (int)lrintf(g_tour.brg) % 360, cardinal(g_tour.brg), (int)lrintf(g_tour.ctr));
		lv_obj_set_style_text_color(t_res, g_tour.ctr >= 4 ? VERT : ORANGE, 0);
		texte(t_aide, "SW2 : ajouter le point (%d)\nla fleche montre la direction", tour_nfix());
	} else {
		texte(t_txt, ""); texte(t_res, "%d point%s", tour_nfix(), tour_nfix() > 1 ? "s" : "");
		lv_obj_set_style_text_color(t_res, BLANC, 0);
		texte(t_aide, "SW2 : commencer un tour\n2 tours a 30-50 m l'un de l'autre");
	}
}

static void maj_nav(void)
{
	bool c = g_cible;
	double la = g_cible_lat, lo = g_cible_lon; const char *nom = g_cible_nom;
	if (!c && g_est.ok) { c = true; la = g_est.lat; lo = g_est.lon; nom = "Nid estime"; }
	if (!c) { texte(n_nom, "Pas de cible"); montrer(n_fl, false); texte(n_dist, ""); texte(n_aide, "SW2 : retour a la voiture"); return; }
	texte(n_nom, "%s", nom);
	if (!gps_frais()) { montrer(n_fl, false); texte(n_dist, "--"); texte(n_aide, "attente de la position GPS"); return; }
	float d = distance_m(g_gps.lat, g_gps.lon, la, lo), cap = cap_vers(g_gps.lat, g_gps.lon, la, lo);
	float ref = g_cap >= 0 ? g_cap : (g_gps.kmh > 3 && g_gps.cap >= 0 ? g_gps.cap : -1);
	if (ref >= 0) {
		float r = (cap - ref) * 0.0174533f, s = sinf(r), co = cosf(r), cx = 120, cy = 110;
		/* fleche : queue -> pointe, puis les deux barbes */
		float px = cx + 70 * s, py = cy - 70 * co;
		n_pts[0] = (lv_point_precise_t){ cx - 60 * s, cy + 60 * co };
		n_pts[1] = (lv_point_precise_t){ px, py };
		n_pts[2] = (lv_point_precise_t){ px - 35 * sinf(r - 0.5f), py + 35 * cosf(r - 0.5f) };
		n_pts[3] = (lv_point_precise_t){ px, py };
		n_pts[4] = (lv_point_precise_t){ px - 35 * sinf(r + 0.5f), py + 35 * cosf(r + 0.5f) };
		lv_line_set_points(n_fl, n_pts, 5); montrer(n_fl, true);
	} else montrer(n_fl, false);
	if (d < 1000) texte(n_dist, "%d m", (int)d); else texte(n_dist, "%.1f km", (double)(d / 1000));
	texte(n_aide, "cap %d %s\nSW2 : retour a la voiture", (int)cap, cardinal(cap));
}

static void maj_carte(void)
{
	lv_obj_invalidate(c_zone);
	texte(c_ech, "%d points  |  bord : %d m\nSW2 : effacer la mini-carte", mini_n(), demi_m);
}

void ui_tick(void)
{
	if (msg_nouveau) {
		k_spinlock_key_t k = k_spin_lock(&msg_lk);
		lv_label_set_text(msg, msg_txt); msg_fin = k_uptime_get() + msg_ms; msg_nouveau = false;
		k_spin_unlock(&msg_lk, k);
		montrer(msg, true); lv_obj_move_foreground(msg);
	}
	if (msg_fin && k_uptime_get() > msg_fin) { montrer(msg, false); msg_fin = 0; }
	if (g_poche) { lv_timer_handler(); return; }
	if (g_menu) {
		char b[420]; int o = snprintf(b, sizeof b, "MENU  (SW1 suivant, SW2 choisir)\n\n");
		for (int i = 0; i < NMENU && o < (int)sizeof b - 40; i++)
			o += snprintf(b + o, sizeof b - o, i == g_menu_i ? "#A2C037 > %s#\n" : "   %s\n", MENU[i]);
		if (strcmp(lv_label_get_text(menu_l), b)) lv_label_set_text(menu_l, b);
		montrer(menu_l, true); lv_obj_move_foreground(menu_l);
	} else montrer(menu_l, false);
	for (int i = 0; i < NPAGES; i++) montrer(pages[i], i == g_page);
	maj_barre();
	switch (g_page) {
	case PAGE_PISTE: maj_piste(); break;
	case PAGE_TOUR: maj_tour(); break;
	case PAGE_NAV: maj_nav(); break;
	case PAGE_CARTE: maj_carte(); break;
	}
	lv_timer_handler();
}
