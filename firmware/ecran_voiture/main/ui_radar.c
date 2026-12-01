/* Onglet Radar : direction du tag suivi autour de la voiture (avant en haut), niveaux des 4 voies, nid estime,
 * changement de tag (fleches ou glisser), validation du nid (maintenir), effacement des releves (maintenir). */
#include "ui.h"
#include <stdio.h>
#include <string.h>

static lv_obj_t *rad, *l_info, *l_tag, *dots, *l_age, *age_pill, *l_deg, *l_card, *l_sig, *nidc, *mini, *l_nid1, *l_nid2;
static uint32_t sig_rad;

/* ---------- choix du tag ---------- */
static int tags_tries(int *idx)
{
	int n = 0;
	for (int i = 0; i < MAX_TAGS; i++) if (g_tags[i].used) idx[n++] = i;
	for (int a = 1; a < n; a++) for (int b = a; b > 0 && g_tags[idx[b]].id < g_tags[idx[b - 1]].id; b--) { int t = idx[b]; idx[b] = idx[b - 1]; idx[b - 1] = t; }
	return n;
}
static void glisse(void *o, int32_t v) { lv_obj_set_style_translate_x(o, (lv_coord_t)v, 0); }
static void changer_tag(int d)
{
	int idx[MAX_TAGS], n = tags_tries(idx), k = -1;
	if (!n) { toast("Aucun tag entendu pour l'instant"); return; }
	for (int i = 0; i < n; i++) if (idx[i] == g_sel) k = i;
	k = k < 0 ? 0 : (k + d + n) % n;
	g_sel = idx[k]; g_dirty = true; sig_rad = 0;
	lv_anim_t a; lv_anim_init(&a); lv_anim_set_var(&a, l_tag);
	lv_anim_set_exec_cb(&a, glisse); lv_anim_set_values(&a, d * 30, 0);
	lv_anim_set_time(&a, 160); lv_anim_set_path_cb(&a, lv_anim_path_ease_out); lv_anim_start(&a);
	radar_tick();
}
static void prec_cb(lv_event_t *e) { changer_tag(-1); }
static void suiv_cb(lv_event_t *e) { changer_tag(1); }
static void geste_cb(lv_event_t *e)
{
	lv_dir_t d = lv_indev_get_gesture_dir(lv_indev_get_act());
	if (d == LV_DIR_LEFT) changer_tag(1); else if (d == LV_DIR_RIGHT) changer_tag(-1);
}

/* ---------- dessin du radar ---------- */
static void pt(lv_point_t *p, int cx, int cy, float deg, float r) { p->x = (lv_coord_t)(cx + r * sinf(deg * D2R)); p->y = (lv_coord_t)(cy - r * cosf(deg * D2R)); }
static void ligne(lv_draw_ctx_t *ctx, lv_point_t a, lv_point_t b, lv_color_t c, int w, lv_opa_t o)
{
	lv_draw_line_dsc_t d; lv_draw_line_dsc_init(&d); d.color = c; d.width = w; d.round_start = d.round_end = 1; d.opa = o;
	lv_draw_line(ctx, &d, &a, &b);
}
static void disque(lv_draw_ctx_t *ctx, int x, int y, int r, lv_color_t fond, lv_color_t bord, int bw, lv_opa_t o)
{
	lv_draw_rect_dsc_t d; lv_draw_rect_dsc_init(&d); d.radius = LV_RADIUS_CIRCLE; d.bg_color = fond; d.bg_opa = o;
	d.border_color = bord; d.border_width = bw; d.border_opa = LV_OPA_COVER;
	lv_area_t a = { x - r, y - r, x + r, y + r }; lv_draw_rect(ctx, &d, &a);
}
static void barre(lv_draw_ctx_t *ctx, int x, int y, int w, int h, lv_color_t c)
{
	lv_draw_rect_dsc_t d; lv_draw_rect_dsc_init(&d); d.radius = 5; d.bg_color = c; d.bg_opa = LV_OPA_COVER;
	lv_area_t a = { x, y, x + w - 1, y + h - 1 }; lv_draw_rect(ctx, &d, &a);
}
static void rad_draw(lv_event_t *e)
{
	lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e); lv_obj_t *o = lv_event_get_target(e);
	lv_area_t c; lv_obj_get_coords(o, &c);
	int cx = c.x1 + 182, cy = c.y1 + 182;
	disque(ctx, cx, cy, 170, P.card, P.line, 2, LV_OPA_COVER);
	disque(ctx, cx, cy, 115, P.card, P.btn, 2, LV_OPA_TRANSP);
	disque(ctx, cx, cy, 60, P.card, P.btn, 2, LV_OPA_TRANSP);
	for (int k = 0; k < 4; k++) { lv_point_t a, b; pt(&a, cx, cy, k * 90, 152); pt(&b, cx, cy, k * 90, 166); ligne(ctx, a, b, P.line, 2, LV_OPA_COVER); }
	/* le nord (cap du toit connu) */
	float hd = g_roof.heading;
	if (hd >= 0) {
		lv_point_t n; pt(&n, cx, cy, -hd, 140);
		lv_draw_label_dsc_t ld; lv_draw_label_dsc_init(&ld); ld.color = P.blue; ld.font = &fr_20;
		lv_area_t a = { n.x - 10, n.y - 12, n.x + 12, n.y + 12 }; lv_draw_label(ctx, &ld, &a, "N", NULL);
	}
	tag_t *t = tag_selected();
	int64_t now = now_ms();
	if (t) {
		/* niveaux des voies : avant, droite, arriere, gauche */
		float f[NV];
		for (int i = 0; i < NV; i++) { f[i] = (t->r[i] + 110) / 60.0f; if (f[i] < 0) f[i] = 0; if (f[i] > 1) f[i] = 1; if (t->r[i] <= -128) f[i] = 0; }
		lv_color_t vc = now - t->last_ms < 10000 ? P.green : P.dgreen;
		barre(ctx, cx - 40, cy - 90, 80, 10, P.line); barre(ctx, cx - 40, cy - 90, (int)(80 * f[0]) + 1, 10, vc);
		barre(ctx, cx + 80, cy - 40, 10, 80, P.line); barre(ctx, cx + 80, cy + 40 - (int)(80 * f[1]) - 1, 10, (int)(80 * f[1]) + 1, vc);
		barre(ctx, cx - 40, cy + 80, 80, 10, P.line); barre(ctx, cx - 40, cy + 80, (int)(80 * f[2]) + 1, 10, vc);
		barre(ctx, cx - 90, cy - 40, 10, 80, P.line); barre(ctx, cx - 90, cy + 40 - (int)(80 * f[3]) - 1, 10, (int)(80 * f[3]) + 1, vc);
		/* direction du tag (dans le repere de la voiture), secteur d'incertitude */
		if (t->last_ms && now - t->last_ms < 60000 && t->rel_deg >= 0) {
			lv_opa_t op = now - t->last_ms < 15000 ? LV_OPA_COVER : LV_OPA_40;
			float l = 12 + (100 - t->q) * 0.35f;
			lv_draw_arc_dsc_t ad; lv_draw_arc_dsc_init(&ad); ad.color = P.acc; ad.opa = op / 5 + 10; ad.width = 168;
			lv_point_t ce = { cx, cy };
			int a0 = (int)(t->rel_deg - l - 90 + 720) % 360, a1 = (int)(t->rel_deg + l - 90 + 720) % 360;
			lv_draw_arc(ctx, &ad, &ce, 170, a0, a1);
			lv_point_t b; pt(&b, cx, cy, t->rel_deg, 150);
			ligne(ctx, ce, b, P.acc, 10, op);
			lv_point_t tr[3]; pt(&tr[0], cx, cy, t->rel_deg, 168); pt(&tr[1], cx, cy, t->rel_deg - 7, 140); pt(&tr[2], cx, cy, t->rel_deg + 7, 140);
			lv_draw_rect_dsc_t rd; lv_draw_rect_dsc_init(&rd); rd.bg_color = P.acc; rd.bg_opa = op;
			lv_draw_polygon(ctx, &rd, tr, 3);
		}
		/* nid estime */
		bool ok = t->fus_ok || t->nest_ok;
		if (ok && g_roof.fix && hd >= 0) {
			double la = t->fus_ok ? t->fus_lat : t->nest_lat, lo = t->fus_ok ? t->fus_lon : t->nest_lon;
			float d = (float)geo_dist_m(g_roof.lat, g_roof.lon, la, lo), b = geo_bearing(g_roof.lat, g_roof.lon, la, lo) - hd;
			float r = 165 * sqrtf((d > 1500 ? 1500 : d) / 1500.0f); if (r < 20) r = 20;
			lv_point_t p; pt(&p, cx, cy, b, r);
			disque(ctx, p.x, p.y, 11, P.red, P.bg, 3, LV_OPA_COVER);
		}
	}
	/* la voiture */
	lv_draw_rect_dsc_t vd; lv_draw_rect_dsc_init(&vd); vd.radius = 10; vd.bg_color = lv_color_hex(0x3D4A5A); vd.border_color = P.txt; vd.border_width = 2;
	lv_area_t va = { cx - 17, cy - 30, cx + 17, cy + 30 }; lv_draw_rect(ctx, &vd, &va);
	lv_draw_rect_dsc_t pb; lv_draw_rect_dsc_init(&pb); pb.radius = 3; pb.bg_color = lv_color_hex(0x1A232D);
	lv_area_t pa = { cx - 11, cy - 22, cx + 11, cy - 10 }; lv_draw_rect(ctx, &pb, &pa);
}

/* mini-carte : releves et nid du tag, ajustes au cadre */
static void mini_draw(lv_event_t *e)
{
	lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e); lv_obj_t *o = lv_event_get_target(e);
	lv_area_t c; lv_obj_get_coords(o, &c);
	tag_t *t = tag_selected(); if (!t || !t->nlines) return;
	double la0 = t->lines[0].lat, lo0 = t->lines[0].lon, kx = kx_of(la0);
	float xmin = 1e9f, xmax = -1e9f, ymin = 1e9f, ymax = -1e9f;
	bool hn = t->fus_ok || t->nest_ok;
	double nla = t->fus_ok ? t->fus_lat : t->nest_lat, nlo = t->fus_ok ? t->fus_lon : t->nest_lon;
	for (int i = -1; i < t->nlines; i++) {
		float x, y;
		if (i < 0) { if (!hn) continue; x = (float)((nlo - lo0) * kx); y = (float)((nla - la0) * KY); }
		else { x = (float)((t->lines[i].lon - lo0) * kx); y = (float)((t->lines[i].lat - la0) * KY); }
		if (x < xmin) xmin = x;
		if (x > xmax) xmax = x;
		if (y < ymin) ymin = y;
		if (y > ymax) ymax = y;
	}
	float W = lv_area_get_width(&c) - 16, H = lv_area_get_height(&c) - 16, s = fminf(W / fmaxf(xmax - xmin, 50), H / fmaxf(ymax - ymin, 50));
	float mx = (xmin + xmax) / 2, my = (ymin + ymax) / 2;
	int ox = c.x1 + lv_area_get_width(&c) / 2, oy = c.y1 + lv_area_get_height(&c) / 2;
	for (int i = 0; i < t->nlines; i++) {
		bline_t *l = &t->lines[i];
		float x = (float)((l->lon - lo0) * kx), y = (float)((l->lat - la0) * KY);
		lv_point_t a = { (lv_coord_t)(ox + (x - mx) * s), (lv_coord_t)(oy - (y - my) * s) };
		lv_point_t b = { (lv_coord_t)(a.x + 300 * sinf(l->abs_deg * D2R)), (lv_coord_t)(a.y - 300 * cosf(l->abs_deg * D2R)) };
		ligne(ctx, a, b, l->out ? P.mut : P.acc, 2, l->out ? LV_OPA_40 : LV_OPA_80);
	}
	if (hn) {
		float x = (float)((nlo - lo0) * kx), y = (float)((nla - la0) * KY);
		disque(ctx, (int)(ox + (x - mx) * s), (int)(oy - (y - my) * s), 4, P.red, P.red, 0, LV_OPA_COVER);
	}
}
static void nidc_cb(lv_event_t *e) { ui_goto(PG_CARTE); }

/* ---------- valider / effacer ---------- */
static void valider(void)
{
	tag_t *t = tag_selected();
	if (!t) { toast("Choisir d'abord le tag"); return; }
	if (ui_roule()) { toast("Arrêtez-vous pour valider le nid"); return; }
	int n = nest_validate(t);
	if (n) { char b[64]; snprintf(b, sizeof b, "Nid N%d validé (tag %02u)", n, t->id); toast(b); alert_beep(300); }
	else toast("Pas encore de nid : il faut des relevés sous plusieurs angles");
}
static void effacer(void)
{
	if (ui_roule()) { toast("Arrêtez-vous pour effacer"); return; }
	tags_clear_lines(); g_ntrack = 0; g_nheat = 0; g_dirty = true; sig_rad = 0;
	journal_event("EFFACER,releves");
	toast("Relevés et trajet effacés");
}

void radar_creer(lv_obj_t *p)
{
	lv_obj_set_style_pad_all(p, 0, 0);
	rad = mk_box(p, 364, 364); lv_obj_set_pos(rad, 16, 0);
	lv_obj_add_flag(rad, LV_OBJ_FLAG_CLICKABLE); lv_obj_clear_flag(rad, LV_OBJ_FLAG_GESTURE_BUBBLE);
	lv_obj_add_event_cb(rad, rad_draw, LV_EVENT_DRAW_MAIN, NULL);
	lv_obj_add_event_cb(rad, geste_cb, LV_EVENT_GESTURE, NULL);
	l_info = mk_label(p, &fr_14, true, ""); lv_obj_set_pos(l_info, 16, 342);

	lv_obj_t *col = mk_box(p, 388, 352); lv_obj_set_pos(col, 396, 6);
	lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN); lv_obj_set_style_pad_row(col, 10, 0);
	/* choix du tag */
	lv_obj_t *row = mk_box(col, 388, 64); lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	mk_btn(row, LV_SYMBOL_LEFT, 56, 52, 0, prec_cb, NULL);
	lv_obj_t *mid = mk_box(row, 240, 64); lv_obj_set_flex_flow(mid, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(mid, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	mk_section(mid, "TAG SUIVI");
	l_tag = mk_label(mid, &fr_b28, false, "Aucun tag");
	dots = mk_label(mid, &fr_20, true, "");
	mk_btn(row, LV_SYMBOL_RIGHT, 56, 52, 0, suiv_cb, NULL);
	/* direction */
	lv_obj_t *dir = mk_card(col, 388, 96);
	lv_obj_t *dl = mk_section(dir, "DIRECTION"); lv_obj_align(dl, LV_ALIGN_TOP_LEFT, 4, 0);
	age_pill = mk_box(dir, LV_SIZE_CONTENT, 22); lv_obj_set_style_radius(age_pill, 11, 0); lv_obj_set_style_bg_opa(age_pill, LV_OPA_COVER, 0);
	lv_obj_set_style_pad_hor(age_pill, 8, 0); lv_obj_align(age_pill, LV_ALIGN_TOP_LEFT, 100, -2);
	l_age = mk_label(age_pill, &fr_14, false, ""); lv_obj_center(l_age);
	l_deg = mk_label(dir, &fr_b48, false, "--"); lv_obj_set_style_text_color(l_deg, P.acc, 0); lv_obj_align(l_deg, LV_ALIGN_BOTTOM_LEFT, 0, 6);
	l_card = mk_label(dir, &fr_24, false, ""); lv_obj_align(l_card, LV_ALIGN_TOP_RIGHT, 0, 14);
	l_sig = mk_label(dir, &fr_14, false, ""); lv_obj_align(l_sig, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
	/* nid estime */
	nidc = mk_card(col, 388, 92); lv_obj_set_style_pad_all(nidc, 8, 0); lv_obj_add_flag(nidc, LV_OBJ_FLAG_CLICKABLE);
	lv_obj_add_event_cb(nidc, nidc_cb, LV_EVENT_CLICKED, NULL); lv_obj_add_style(nidc, &st_press, LV_STATE_PRESSED);
	mini = mk_box(nidc, 112, 76); lv_obj_set_style_bg_opa(mini, LV_OPA_COVER, 0); lv_obj_set_style_bg_color(mini, P.btn, 0);
	lv_obj_set_style_radius(mini, 10, 0); lv_obj_set_style_clip_corner(mini, true, 0); lv_obj_align(mini, LV_ALIGN_LEFT_MID, 0, 0);
	lv_obj_add_event_cb(mini, mini_draw, LV_EVENT_DRAW_MAIN, NULL); lv_obj_clear_flag(mini, LV_OBJ_FLAG_CLICKABLE);
	l_nid1 = mk_label(nidc, &fr_20, false, ""); lv_obj_align(l_nid1, LV_ALIGN_TOP_LEFT, 124, 8);
	l_nid2 = mk_label(nidc, &fr_14, true, ""); lv_obj_align(l_nid2, LV_ALIGN_TOP_LEFT, 124, 40);
	lv_obj_set_width(l_nid2, 250); lv_label_set_long_mode(l_nid2, LV_LABEL_LONG_WRAP);
	/* actions */
	lv_obj_t *act = mk_box(col, 388, 56); lv_obj_set_flex_flow(act, LV_FLEX_FLOW_ROW); lv_obj_set_style_pad_column(act, 8, 0);
	mk_hold(act, "Maintenir pour valider le nid", 316, 56, 1, valider);
	mk_hold(act, LV_SYMBOL_TRASH, 64, 56, 0, effacer);
}

void radar_tick(void)
{
	tag_t *t = tag_selected(); int64_t now = now_ms();
	if (!t) {
		int idx[MAX_TAGS]; if (tags_tries(idx)) { g_sel = idx[0]; t = tag_selected(); }
	}
	int idx[MAX_TAGS], n = tags_tries(idx);
	char d[64] = ""; int o = 0;
	for (int i = 0; i < n && i < 12 && o < 56; i++) o += snprintf(d + o, sizeof d - o, "%s", idx[i] == g_sel ? "• " : "· ");
	set_text(dots, d);
	if (!t) {
		set_text(l_tag, "Aucun tag"); set_text(l_deg, "--"); set_text(l_card, ""); set_text(l_sig, g_roof.connected ? "en attente d'un tag" : "recherche du toit");
		show(age_pill, false); set_text(l_nid1, "Pas encore de nid"); set_text(l_nid2, ""); set_text(l_info, "");
	} else {
		set_textf(l_tag, "Tag %02u", t->id);
		int s = t->last_ms ? (int)((now - t->last_ms) / 1000) : -1;
		show(age_pill, s >= 0);
		if (s >= 0) {
			if (s < 120) set_textf(l_age, "il y a %d s", s); else set_textf(l_age, "il y a %d min", s / 60);
			lv_obj_set_style_bg_color(age_pill, s < 10 ? P.dgreen : P.btn, 0); lv_obj_set_style_text_color(l_age, s < 10 ? P.green : P.mut, 0);
		}
		if (t->abs_deg >= 0 && s >= 0 && s < 120) { set_textf(l_deg, "%03d°", (int)t->abs_deg); set_text(l_card, cardinal(t->abs_deg)); }
		else if (t->rel_deg >= 0 && s >= 0 && s < 120) { set_textf(l_deg, "%03d°", (int)t->rel_deg); set_text(l_card, "/ voiture"); }
		else { set_text(l_deg, "--"); set_text(l_card, ""); }
		int best = -128; for (int i = 0; i <= NV; i++) if (t->r[i] > best) best = t->r[i];
		if (best > -128 && s >= 0 && s < 60) set_textf(l_sig, "%s · %d dBm", signal_txt(best), best); else set_text(l_sig, "pas de direction récente");
		lv_obj_set_style_text_color(l_sig, best > -70 ? P.green : best > -90 ? P.acc : P.mut, 0);
		bool hn = t->fus_ok || t->nest_ok;
		if (hn) {
			double la = t->fus_ok ? t->fus_lat : t->nest_lat, lo = t->fus_ok ? t->fus_lon : t->nest_lon; float er = t->fus_ok ? t->fus_err : t->nest_err_m;
			if (g_roof.fix) { int dm = (int)geo_dist_m(g_roof.lat, g_roof.lon, la, lo); if (dm >= 1000) set_textf(l_nid1, "Nid estimé · %.1f km", dm / 1000.0); else set_textf(l_nid1, "Nid estimé · %d m", dm); }
			else set_text(l_nid1, "Nid estimé");
			int nok = 0; for (int i = 0; i < t->nlines; i++) nok += !t->lines[i].out;
			if (t->fus_ok) set_textf(l_nid2, "± %d m · %s", (int)er, t->fus_src);
			else set_textf(l_nid2, "± %d m · %d relevé%s croisé%s", (int)er, nok, nok > 1 ? "s" : "", nok > 1 ? "s" : "");
		} else {
			set_text(l_nid1, "Pas encore de nid");
			croise_t c;
			if (t->nlines && croiser(t, &c) && c.besoin) set_textf(l_nid2, "Pour croiser : relevé ~%d m au %s", (int)c.dist, cardinal(c.dir));
			else set_text(l_nid2, "il faut des relevés sous plusieurs angles");
		}
		set_textf(l_info, "%d relevé%s · glissez pour changer de tag", t->nlines, t->nlines > 1 ? "s" : "");
	}
	/* redessin seulement si quelque chose a change */
	uint32_t s = g_sel * 7919u ^ (t ? (uint32_t)t->n * 2654435761u ^ (uint32_t)t->nlines * 31u ^ (uint32_t)(t->fus_lat * 1e5) : 0) ^ (uint32_t)(g_roof.heading * 10) ^ (uint32_t)((now - (t ? t->last_ms : 0)) / 5000);
	if (s != sig_rad) { sig_rad = s; lv_obj_invalidate(rad); lv_obj_invalidate(mini); }
}
