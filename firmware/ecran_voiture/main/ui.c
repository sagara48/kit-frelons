/* Interface : theme, outils communs, barre d'etat, onglets, messages, veille.
 * Transitions : changement d'onglet par glissement court (180 ms) + fondu ; la veille par fondu.
 * Stabilite : aucun objet cree ou detruit dans ui_tick (tout est cree une fois au demarrage), textes mis a jour
 * seulement s'ils changent, calcul lourd (fond de carte) dans une tache a part. */
#include "ui.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include "nvs.h"

pal_t P; bool ui_nuit = true;
lv_style_t st_card, st_btn, st_btn_acc, st_btn_red, st_press, st_txt, st_mut;
int g_veille_min = 15;

static lv_obj_t *scr, *bar, *tabs, *contenu, *pages[PG_N], *tabbtn[PG_N];
static lv_obj_t *b_toit, *b_toit_dot, *b_gps, *b_voies, *b_ann, *b_sol, *b_pile, *b_heure;
static lv_obj_t *t_msg, *veille, *v_heure, *v_date, *v_toit, *v_tag, *v_nids;
static int page = PG_RADAR;
static int64_t toast_ms, dernier_toucher;
static bool en_veille, retro_off;
static uint32_t dernier_n;

/* ---------- theme ---------- */
static void palette(bool nuit)
{
	if (nuit) P = (pal_t){ lv_color_hex(0x0E1318), lv_color_hex(0x121A21), lv_color_hex(0x151D25), lv_color_hex(0x1C2630), lv_color_hex(0x233040),
		lv_color_hex(0xEEF2F5), lv_color_hex(0x8C99A6), lv_color_hex(0xF2B53A), lv_color_hex(0x14100A), lv_color_hex(0x5AB4F0),
		lv_color_hex(0x5BB974), lv_color_hex(0xE5484D), lv_color_hex(0x16301F) };
	else P = (pal_t){ lv_color_hex(0xE9EDF1), lv_color_hex(0xFFFFFF), lv_color_hex(0xFFFFFF), lv_color_hex(0xD5DCE3), lv_color_hex(0xB9C3CD),
		lv_color_hex(0x0B1015), lv_color_hex(0x46525E), lv_color_hex(0xC98A0B), lv_color_hex(0xFFFFFF), lv_color_hex(0x0E6FB8),
		lv_color_hex(0x1F8A3E), lv_color_hex(0xC4262B), lv_color_hex(0xD8F0DF) };
}
static void styles(void)
{
	static bool init;
	if (!init) {
		lv_style_init(&st_card); lv_style_init(&st_btn); lv_style_init(&st_btn_acc); lv_style_init(&st_btn_red);
		lv_style_init(&st_press); lv_style_init(&st_txt); lv_style_init(&st_mut); init = true;
	}
	lv_style_set_bg_color(&st_card, P.card); lv_style_set_bg_opa(&st_card, LV_OPA_COVER); lv_style_set_radius(&st_card, 14);
	lv_style_set_border_width(&st_card, 0); lv_style_set_pad_all(&st_card, 12); lv_style_set_text_color(&st_card, P.txt);
	lv_style_set_bg_color(&st_btn, P.btn); lv_style_set_bg_opa(&st_btn, LV_OPA_COVER); lv_style_set_radius(&st_btn, 12);
	lv_style_set_text_color(&st_btn, P.txt); lv_style_set_text_font(&st_btn, &fr_16); lv_style_set_shadow_width(&st_btn, 0);
	lv_style_set_border_width(&st_btn, 0);
	lv_style_set_bg_color(&st_btn_acc, P.acc); lv_style_set_text_color(&st_btn_acc, P.acc_txt);
	lv_style_set_bg_color(&st_btn_red, P.red); lv_style_set_text_color(&st_btn_red, lv_color_white());
	lv_style_set_transform_width(&st_press, -2); lv_style_set_transform_height(&st_press, -2); lv_style_set_bg_opa(&st_press, LV_OPA_80);
	lv_style_set_text_color(&st_txt, P.txt);
	lv_style_set_text_color(&st_mut, P.mut);
}
void ui_appliquer_theme(void)
{
	bool nuit = g_theme == 2 ? true : g_theme == 1 ? false : true;
	if (g_theme == 0) {                                               /* auto : nuit quand le soleil est sous l'horizon */
		int64_t u = utc_now();
		if (u && g_roof.fix) nuit = sun_elevation(u, g_roof.lat, g_roof.lon) < 3;
		else nuit = true;
	}
	if (nuit == ui_nuit && scr) return;
	ui_nuit = nuit; palette(nuit); styles();
	carte_set_night(nuit);
	if (!scr) return;
	lv_obj_set_style_bg_color(scr, P.bg, 0); lv_obj_set_style_bg_color(bar, P.bar, 0); lv_obj_set_style_bg_color(tabs, P.bar, 0);
	lv_obj_set_style_text_color(scr, P.txt, 0);
	for (int i = 0; i < PG_N; i++) lv_obj_set_style_text_color(tabbtn[i], i == page ? P.acc : P.mut, 0);
	lv_obj_report_style_change(NULL);
	lv_obj_invalidate(scr);
}

/* ---------- outils ---------- */
lv_obj_t *mk_box(lv_obj_t *p, int w, int h)
{
	lv_obj_t *o = lv_obj_create(p);
	lv_obj_remove_style_all(o); lv_obj_set_size(o, w, h); lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
	return o;
}
lv_obj_t *mk_card(lv_obj_t *p, int w, int h)
{
	lv_obj_t *o = mk_box(p, w, h); lv_obj_add_style(o, &st_card, 0);
	return o;
}
lv_obj_t *mk_label(lv_obj_t *p, const lv_font_t *f, bool mut, const char *t)
{
	lv_obj_t *l = lv_label_create(p);
	lv_obj_set_style_text_font(l, f, 0); lv_obj_add_style(l, mut ? &st_mut : &st_txt, 0);
	lv_label_set_text(l, t ? t : "");
	return l;
}
lv_obj_t *mk_btn(lv_obj_t *p, const char *t, int w, int h, int genre, lv_event_cb_t cb, void *ud)
{
	lv_obj_t *b = lv_btn_create(p);
	lv_obj_remove_style_all(b); lv_obj_add_style(b, &st_btn, 0); lv_obj_add_style(b, &st_press, LV_STATE_PRESSED);
	if (genre == 1) lv_obj_add_style(b, &st_btn_acc, 0);
	if (genre == 2) lv_obj_add_style(b, &st_btn_red, 0);
	lv_obj_set_style_bg_opa(b, LV_OPA_40, LV_STATE_DISABLED);
	lv_obj_set_size(b, w, h);
	if (t) { lv_obj_t *l = lv_label_create(b); lv_label_set_text(l, t); lv_obj_center(l); lv_label_set_long_mode(l, LV_LABEL_LONG_DOT); lv_obj_set_style_max_width(l, w - 12, 0); }
	if (cb) lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, ud);
	return b;
}
/* bouton a maintenir : barre de progression en bas, action au bout de 1 s */
typedef struct { void (*fait)(void); int64_t t0; bool tire; lv_obj_t *barre; } hold_t;
static void hold_cb(lv_event_t *e)
{
	hold_t *h = lv_event_get_user_data(e); lv_event_code_t c = lv_event_get_code(e);
	lv_obj_t *b = lv_event_get_target(e); int w = lv_obj_get_width(b);
	if (c == LV_EVENT_PRESSED) { h->t0 = now_ms(); h->tire = false; }
	else if (c == LV_EVENT_PRESSING && !h->tire) {
		int64_t d = now_ms() - h->t0; int x = (int)(d * w / 1000); if (x > w) x = w;
		lv_obj_set_width(h->barre, x);
		if (d >= 1000) { h->tire = true; lv_obj_set_width(h->barre, 0); alert_beep(60); h->fait(); }
	} else if (c == LV_EVENT_RELEASED || c == LV_EVENT_PRESS_LOST) {
		if (!h->tire && now_ms() - h->t0 < 600) toast("Maintenez le bouton environ 1 s pour valider");
		lv_obj_set_width(h->barre, 0);
	}
}
lv_obj_t *mk_hold(lv_obj_t *p, const char *t, int w, int h, int genre, void (*fait)(void))
{
	lv_obj_t *b = mk_btn(p, t, w, h, genre, NULL, NULL);
	hold_t *hd = calloc(1, sizeof *hd); hd->fait = fait;
	hd->barre = mk_box(b, 0, 6); lv_obj_add_flag(hd->barre, LV_OBJ_FLAG_IGNORE_LAYOUT | LV_OBJ_FLAG_FLOATING);
	lv_obj_align(hd->barre, LV_ALIGN_BOTTOM_LEFT, 0, 0);
	lv_obj_set_style_bg_color(hd->barre, lv_color_black(), 0); lv_obj_set_style_bg_opa(hd->barre, LV_OPA_50, 0);
	lv_obj_set_style_clip_corner(b, true, 0);
	lv_obj_add_event_cb(b, hold_cb, LV_EVENT_ALL, hd);
	return b;
}
lv_obj_t *mk_seg(lv_obj_t *p, const char **map, int w, int h, lv_event_cb_t cb)
{
	lv_obj_t *m = lv_btnmatrix_create(p);
	lv_btnmatrix_set_map(m, map); lv_obj_set_size(m, w, h);
	lv_btnmatrix_set_btn_ctrl_all(m, LV_BTNMATRIX_CTRL_CHECKABLE); lv_btnmatrix_set_one_checked(m, true);
	lv_obj_set_style_bg_opa(m, LV_OPA_TRANSP, 0); lv_obj_set_style_border_width(m, 0, 0); lv_obj_set_style_pad_all(m, 0, 0);
	lv_obj_set_style_pad_column(m, 6, 0);
	lv_obj_add_style(m, &st_btn, LV_PART_ITEMS);
	lv_obj_set_style_bg_color(m, P.acc, LV_PART_ITEMS | LV_STATE_CHECKED);
	lv_obj_set_style_text_color(m, P.acc_txt, LV_PART_ITEMS | LV_STATE_CHECKED);
	lv_obj_set_style_text_font(m, &fr_16, LV_PART_ITEMS);
	if (cb) lv_obj_add_event_cb(m, cb, LV_EVENT_VALUE_CHANGED, NULL);
	return m;
}
void seg_set(lv_obj_t *m, int i)
{
	if (i < 0) { lv_btnmatrix_clear_btn_ctrl_all(m, LV_BTNMATRIX_CTRL_CHECKED); return; }
	if (!lv_btnmatrix_has_btn_ctrl(m, i, LV_BTNMATRIX_CTRL_CHECKED)) lv_btnmatrix_set_btn_ctrl(m, i, LV_BTNMATRIX_CTRL_CHECKED);
}
lv_obj_t *mk_section(lv_obj_t *p, const char *t)
{
	lv_obj_t *l = mk_label(p, &fr_14, true, t);
	lv_obj_set_style_text_letter_space(l, 1, 0);
	return l;
}
void set_text(lv_obj_t *l, const char *t)
{
	const char *o = lv_label_get_text(l);
	if (!o || strcmp(o, t)) lv_label_set_text(l, t);
}
void set_textf(lv_obj_t *l, const char *fmt, ...)
{
	char b[256]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
	set_text(l, b);
}
void show(lv_obj_t *o, bool on)
{
	if (on == !lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return;
	if (on) lv_obj_clear_flag(o, LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}
const char *cardinal(float d)
{
	static const char *c[] = { "N", "NE", "E", "SE", "S", "SO", "O", "NO" };
	if (d < 0) return "?";
	return c[(int)((d + 22.5f) / 45) % 8];
}
const char *signal_txt(int r) { return r <= -128 ? "pas de signal" : r > -70 ? "Signal fort" : r > -90 ? "Signal moyen" : "Signal faible"; }
bool ui_roule(void) { return g_roof.fix && g_roof.speed > 6; }

/* ---------- messages (toast) ---------- */
void toast(const char *t)
{
	if (!t || !t[0]) return;
	set_text(t_msg, t); show(t_msg, true);
	lv_obj_set_style_opa(t_msg, LV_OPA_COVER, 0);
	toast_ms = now_ms();
}
static void toast_tick(void)
{
	static char vu_roof[96], vu_secu[80], vu_tw[160];
	if (strcmp(vu_roof, g_roof.cal_msg)) { snprintf(vu_roof, sizeof vu_roof, "%s", g_roof.cal_msg); toast(vu_roof); }
	if (strcmp(vu_secu, g_secu_msg)) { snprintf(vu_secu, sizeof vu_secu, "%s", g_secu_msg); toast(vu_secu); }
	if (strcmp(vu_tw, g_tw.msg)) { snprintf(vu_tw, sizeof vu_tw, "%s", g_tw.msg); if (page == PG_REGL || !g_tw.etat) toast(vu_tw); }
	int64_t d = now_ms() - toast_ms;
	if (toast_ms && d > 4500) { show(t_msg, false); toast_ms = 0; }
	else if (toast_ms && d > 4000) lv_obj_set_style_opa(t_msg, (lv_opa_t)(255 - (d - 4000) * 255 / 500), 0);
}

/* ---------- onglets ---------- */
int ui_page(void) { return page; }
static void anim_x(void *o, int32_t v) { lv_obj_set_x(o, v); }
static void anim_opa(void *o, int32_t v) { lv_obj_set_style_opa(o, (lv_opa_t)v, 0); }
void ui_goto(int p)
{
	if (p == page || p < 0 || p >= PG_N) return;
	int dir = p > page ? 1 : -1;
	show(pages[page], false);
	lv_obj_set_style_text_color(tabbtn[page], P.mut, 0); lv_obj_set_style_border_side(tabbtn[page], LV_BORDER_SIDE_NONE, 0);
	lv_obj_set_style_bg_opa(tabbtn[page], LV_OPA_TRANSP, 0);
	page = p; show(pages[p], true);
	lv_obj_set_style_text_color(tabbtn[p], P.acc, 0); lv_obj_set_style_border_side(tabbtn[p], LV_BORDER_SIDE_TOP, 0);
	lv_obj_set_style_bg_opa(tabbtn[p], LV_OPA_COVER, 0);
	carte_montrer(p == PG_CARTE);
	lv_anim_t a; lv_anim_init(&a); lv_anim_set_var(&a, pages[p]); lv_anim_set_exec_cb(&a, anim_x);
	lv_anim_set_values(&a, dir * 48, 0); lv_anim_set_time(&a, 180); lv_anim_set_path_cb(&a, lv_anim_path_ease_out); lv_anim_start(&a);
	lv_anim_t b; lv_anim_init(&b); lv_anim_set_var(&b, pages[p]); lv_anim_set_exec_cb(&b, anim_opa);
	lv_anim_set_values(&b, 80, 255); lv_anim_set_time(&b, 180); lv_anim_start(&b);
}
static void tab_cb(lv_event_t *e) { ui_goto((int)(intptr_t)lv_event_get_user_data(e)); }

/* ---------- veille ---------- */
void ui_reveil(void)
{
	dernier_toucher = now_ms();
	if (retro_off) { ecran_retro(true); retro_off = false; }
	if (!en_veille) return;
	en_veille = false;
	lv_anim_t a; lv_anim_init(&a); lv_anim_set_var(&a, veille); lv_anim_set_exec_cb(&a, anim_opa);
	lv_anim_set_values(&a, 255, 0); lv_anim_set_time(&a, 250); lv_anim_set_ready_cb(&a, NULL); lv_anim_start(&a);
	lv_obj_add_flag(veille, LV_OBJ_FLAG_HIDDEN);
}
static void veille_cb(lv_event_t *e) { ui_reveil(); }
static void entrer_veille(void)
{
	en_veille = true; show(veille, true);
	lv_anim_t a; lv_anim_init(&a); lv_anim_set_var(&a, veille); lv_anim_set_exec_cb(&a, anim_opa);
	lv_anim_set_values(&a, 0, 255); lv_anim_set_time(&a, 400); lv_anim_start(&a);
}
static void veille_tick(void)
{
	int64_t now = now_ms(), inact = lv_disp_get_inactive_time(NULL);
	if (!en_veille && now - dernier_toucher > inact) dernier_toucher = now - inact;      /* tout toucher, sous-pages comprises */
	uint32_t n = 0; for (int i = 0; i < MAX_TAGS; i++) n += g_tags[i].n;
	if (n != dernier_n) { dernier_n = n; if (en_veille || retro_off) ui_reveil(); else dernier_toucher = now; }
	if (!en_veille && g_veille_min && now - dernier_toucher > g_veille_min * 60000LL && g_drone_mode == false) entrer_veille();
	if (en_veille && !retro_off && now - dernier_toucher > (g_veille_min + 30) * 60000LL) { ecran_retro(false); retro_off = true; }
	if (!en_veille) return;
	time_t u = (time_t)utc_now(); struct tm tm;
	static const char *J[] = { "Dimanche", "Lundi", "Mardi", "Mercredi", "Jeudi", "Vendredi", "Samedi" };
	static const char *M[] = { "janvier", "février", "mars", "avril", "mai", "juin", "juillet", "août", "septembre", "octobre", "novembre", "décembre" };
	if (u) { localtime_r(&u, &tm); set_textf(v_heure, "%02d:%02d", tm.tm_hour, tm.tm_min); set_textf(v_date, "%s %d %s", J[tm.tm_wday], tm.tm_mday, M[tm.tm_mon]); }
	else { set_text(v_heure, "--:--"); set_text(v_date, "heure GPS inconnue"); }
	set_text(v_toit, g_roof.connected ? "Toit à l'écoute" : "Recherche du toit");
	tag_t *t = tag_selected();
	if (t && t->last_ms) {
		int s = (int)((now - t->last_ms) / 1000);
		if (s < 60) set_textf(v_tag, "Tag %02u · vu à l'instant", t->id);
		else if (s < 3600) set_textf(v_tag, "Tag %02u · vu il y a %d min", t->id, s / 60);
		else set_textf(v_tag, "Tag %02u · vu il y a %d h", t->id, s / 3600);
	} else set_text(v_tag, "aucun tag choisi");
	set_textf(v_nids, "%d nid%s validé%s", g_nnests, g_nnests > 1 ? "s" : "", g_nnests > 1 ? "s" : "");
}

/* ---------- barre d'etat ---------- */
static void bar_tick(void)
{
	bool prot = ble_code_present();
	if (!g_roof.connected) { set_text(b_toit, "Recherche du toit"); lv_obj_set_style_bg_color(b_toit_dot, P.mut, 0); }
	else { set_text(b_toit, prot ? "Toit · protégé" : "Toit · sans code"); lv_obj_set_style_bg_color(b_toit_dot, prot ? P.green : P.acc, 0); }
	if (g_roof.connected && g_roof.fix) set_textf(b_gps, LV_SYMBOL_GPS " GPS %d", g_roof.sats); else set_text(b_gps, LV_SYMBOL_GPS " GPS ?");
	int nv = 0; for (int i = 0; i < NV; i++) nv += (g_roof.voies_ok >> i) & 1;
	set_textf(b_voies, LV_SYMBOL_WIFI " Voies %d/%d", g_roof.connected ? nv : 0, NV);
	set_text(b_ann, g_mute ? LV_SYMBOL_MUTE " Muet" : g_noclic ? LV_SYMBOL_BELL " Bips" : LV_SYMBOL_VOLUME_MAX " Bips + clics");
	if (g_sol.connected) set_textf(b_sol, LV_SYMBOL_UPLOAD " Nacelle %d %%", g_drone.batt); else set_text(b_sol, "");
	if (g_roof.connected) set_textf(b_pile, "Toit %d %%%s", g_roof.batt_pct, g_roof.usb ? " " LV_SYMBOL_CHARGE : ""); else set_text(b_pile, "");
	time_t u = (time_t)utc_now(); struct tm tm;
	if (u) { localtime_r(&u, &tm); set_textf(b_heure, "%02d:%02d", tm.tm_hour, tm.tm_min); } else set_text(b_heure, "");
}
static lv_obj_t *chip(lv_obj_t *p)
{
	lv_obj_t *l = mk_label(p, &fr_14, false, "");
	return l;
}
static void ann_cb(lv_event_t *e)                                     /* toucher la puce : bips+clics -> bips -> muet */
{
	if (g_mute) { g_mute = false; g_noclic = false; }
	else if (g_noclic) g_mute = true;
	else g_noclic = true;
	g_dirty = true; bar_tick();
}

/* ---------- reglages d'ecran (NVS) ---------- */
static void charger(void)
{
	nvs_handle_t h; uint8_t v;
	if (nvs_open("ecran", NVS_READONLY, &h) != ESP_OK) return;
	if (nvs_get_u8(h, "veille", &v) == ESP_OK) g_veille_min = v;
	nvs_close(h);
}
void ui_reglages_sauver(void)
{
	nvs_handle_t h;
	if (nvs_open("ecran", NVS_READWRITE, &h) != ESP_OK) return;
	nvs_set_u8(h, "veille", (uint8_t)g_veille_min); nvs_commit(h); nvs_close(h);
}

/* ---------- creation ---------- */
static void toucher_cb(lv_event_t *e) { dernier_toucher = now_ms(); }
void ui_start(void)
{
	setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); tzset();
	charger();
	ui_nuit = !(g_theme == 1); palette(ui_nuit); styles(); carte_set_night(ui_nuit);
	lv_disp_set_bg_color(NULL, lv_color_black());
	scr = lv_obj_create(NULL);
	lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
	lv_obj_set_style_bg_color(scr, P.bg, 0); lv_obj_set_style_text_color(scr, P.txt, 0); lv_obj_set_style_text_font(scr, &fr_16, 0);
	lv_obj_add_event_cb(scr, toucher_cb, LV_EVENT_PRESSED, NULL);

	bar = mk_box(scr, UI_W, UI_BAR); lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0); lv_obj_set_style_bg_color(bar, P.bar, 0);
	lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW); lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_pad_hor(bar, 16, 0); lv_obj_set_style_pad_column(bar, 20, 0);
	lv_obj_t *tw = mk_box(bar, LV_SIZE_CONTENT, LV_SIZE_CONTENT); lv_obj_set_flex_flow(tw, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(tw, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER); lv_obj_set_style_pad_column(tw, 6, 0);
	b_toit_dot = mk_box(tw, 10, 10); lv_obj_set_style_radius(b_toit_dot, 5, 0); lv_obj_set_style_bg_opa(b_toit_dot, LV_OPA_COVER, 0);
	b_toit = chip(tw); b_gps = chip(bar); b_voies = chip(bar);
	b_ann = chip(bar); lv_obj_add_flag(b_ann, LV_OBJ_FLAG_CLICKABLE); lv_obj_set_ext_click_area(b_ann, 12);
	lv_obj_add_event_cb(b_ann, ann_cb, LV_EVENT_CLICKED, NULL); lv_obj_set_style_text_color(b_ann, P.acc, 0);
	lv_obj_t *esp = mk_box(bar, 1, 1); lv_obj_set_flex_grow(esp, 1);
	b_sol = chip(bar); b_pile = chip(bar); b_heure = chip(bar); lv_obj_set_style_text_font(b_heure, &fr_16, 0);

	contenu = mk_box(scr, UI_W, UI_H); lv_obj_set_y(contenu, UI_BAR);
	for (int i = 0; i < PG_N; i++) { pages[i] = mk_box(contenu, UI_W, UI_H); if (i != page) show(pages[i], false); }
	radar_creer(pages[PG_RADAR]); carte_creer(pages[PG_CARTE]); nid_creer(pages[PG_NID]);
	appat_creer(pages[PG_APPAT]); regl_creer(pages[PG_REGL]);

	tabs = mk_box(scr, UI_W, UI_TABS); lv_obj_set_y(tabs, 480 - UI_TABS);
	lv_obj_set_style_bg_opa(tabs, LV_OPA_COVER, 0); lv_obj_set_style_bg_color(tabs, P.bar, 0);
	lv_obj_set_flex_flow(tabs, LV_FLEX_FLOW_ROW);
	static const char *NOMS[] = { LV_SYMBOL_EYE_OPEN "\nRadar", LV_SYMBOL_IMAGE "\nCarte", LV_SYMBOL_GPS "\nAller au nid", LV_SYMBOL_LOOP "\nAppât", LV_SYMBOL_SETTINGS "\nRéglages" };
	for (int i = 0; i < PG_N; i++) {
		lv_obj_t *b = lv_btn_create(tabs); lv_obj_remove_style_all(b); tabbtn[i] = b;
		lv_obj_set_flex_grow(b, 1); lv_obj_set_height(b, UI_TABS);
		lv_obj_set_style_border_color(b, P.acc, 0); lv_obj_set_style_border_width(b, 3, 0);
		lv_obj_set_style_border_side(b, i == page ? LV_BORDER_SIDE_TOP : LV_BORDER_SIDE_NONE, 0);
		lv_obj_set_style_bg_color(b, P.card, 0); lv_obj_set_style_bg_opa(b, i == page ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
		lv_obj_set_style_text_color(b, i == page ? P.acc : P.mut, 0);
		lv_obj_t *l = lv_label_create(b); lv_label_set_text(l, NOMS[i]); lv_obj_set_style_text_font(l, &fr_14, 0);
		lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0); lv_obj_center(l);
		lv_obj_add_event_cb(b, tab_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
	}

	t_msg = lv_label_create(scr); lv_obj_set_width(t_msg, 640); lv_label_set_long_mode(t_msg, LV_LABEL_LONG_WRAP);
	lv_obj_set_style_bg_color(t_msg, lv_color_hex(0x000000), 0); lv_obj_set_style_bg_opa(t_msg, LV_OPA_80, 0);
	lv_obj_set_style_text_color(t_msg, lv_color_white(), 0); lv_obj_set_style_radius(t_msg, 12, 0);
	lv_obj_set_style_pad_all(t_msg, 12, 0); lv_obj_set_style_text_align(t_msg, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_align(t_msg, LV_ALIGN_BOTTOM_MID, 0, -UI_TABS - 10); show(t_msg, false);
	lv_obj_clear_flag(t_msg, LV_OBJ_FLAG_CLICKABLE);

	veille = mk_box(lv_layer_top(), 800, 480); lv_obj_set_style_bg_color(veille, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(veille, LV_OPA_COVER, 0); lv_obj_add_flag(veille, LV_OBJ_FLAG_CLICKABLE);
	lv_obj_add_event_cb(veille, veille_cb, LV_EVENT_PRESSED, NULL);
	v_heure = mk_label(veille, &fr_b48, false, ""); lv_obj_set_style_text_color(v_heure, lv_color_hex(0x9AA6B2), 0); lv_obj_align(v_heure, LV_ALIGN_CENTER, 0, -110);
	v_date = mk_label(veille, &fr_20, false, ""); lv_obj_set_style_text_color(v_date, lv_color_hex(0x6C7884), 0); lv_obj_align(v_date, LV_ALIGN_CENTER, 0, -60);
	v_toit = mk_label(veille, &fr_16, false, ""); lv_obj_set_style_text_color(v_toit, lv_color_hex(0x6C7884), 0); lv_obj_align(v_toit, LV_ALIGN_CENTER, 0, 0);
	v_tag = mk_label(veille, &fr_16, false, ""); lv_obj_set_style_text_color(v_tag, lv_color_hex(0x6C7884), 0); lv_obj_align(v_tag, LV_ALIGN_CENTER, 0, 30);
	v_nids = mk_label(veille, &fr_16, false, ""); lv_obj_set_style_text_color(v_nids, lv_color_hex(0x6C7884), 0); lv_obj_align(v_nids, LV_ALIGN_CENTER, 0, 60);
	lv_obj_t *vb = mk_label(veille, &fr_14, false, "Écran en veille · se rallume au prochain relevé ou au toucher");
	lv_obj_set_style_text_color(vb, lv_color_hex(0x4A5560), 0); lv_obj_align(vb, LV_ALIGN_BOTTOM_MID, 0, -24);
	show(veille, false);

	lv_scr_load(scr);
	dernier_toucher = now_ms();
	bar_tick();
}

void ui_tick(void)
{
	static int n;
	n++;
	fusion_tick(); bait_tick(); drone_estimate_tick();
	if (n % 4 == 0) drone_watch();
	if (n % 8 == 0) ble_toit_watch();
	if (n % 240 == 0) ui_appliquer_theme();
	if (n % 2 == 0) bar_tick();
	toast_tick(); veille_tick();
	if (en_veille) return;
	switch (page) {
	case PG_RADAR: radar_tick(); break;
	case PG_CARTE: carte_tick(); break;
	case PG_NID: nid_tick(); break;
	case PG_APPAT: appat_tick(); break;
	case PG_REGL: regl_tick(); break;
	}
}
