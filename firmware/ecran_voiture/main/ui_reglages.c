/* Onglet Reglages : reglages du toit (verrouilles en roulant), carte hors ligne, code du kit, etalonnage,
 * mises a jour Bluetooth, export ; annonces, veille et theme (toujours accessibles). */
#include "ui.h"
#include <stdio.h>
#include <string.h>

static lv_obj_t *pg, *verrou, *s_fwd, *s_beam, *s_vmin, *s_auto, *l_gain[NV], *s_ann, *s_veille, *s_theme, *l_carte, *l_code, *l_diag;
static lv_obj_t *toit_objs[16]; static int ntoit;
static lv_obj_t *sp_carte, *sp_code, *sp_cal, *kb, *l_majw;
static lv_obj_t *ta_ssid, *ta_pass, *s_ray, *s_photo, *s_autoc, *l_est, *l_tw, *b_tw, *ta_code, *l_secu, *l_cal, *l_calcfg;
static bool cfg_vu;

/* ---------- outils ---------- */
static lv_obj_t *rangee(lv_obj_t *p, int h)
{
	lv_obj_t *r = mk_box(p, 760, h); lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER); lv_obj_set_style_pad_column(r, 8, 0);
	return r;
}
static lv_obj_t *toit(lv_obj_t *o) { if (ntoit < 16) toit_objs[ntoit++] = o; return o; }
static bool envoyer(const char *c)
{
	if (ui_roule()) { toast("Verrouillé en roulant : arrêtez-vous pour modifier les réglages"); return false; }
	if (ble_toit_send(c)) { toast("Toit non connecté"); return false; }
	return true;
}
static lv_obj_t *sous_page(const char *titre, lv_obj_t **corps);

/* ---------- reglages du toit ---------- */
static void fwd_cb(lv_event_t *e) { char c[16]; snprintf(c, sizeof c, "fwd %d", lv_btnmatrix_get_selected_btn(lv_event_get_target(e)) * 90); if (envoyer(c)) envoyer("cfg"); }
static void beam_cb(lv_event_t *e) { char c[16]; snprintf(c, sizeof c, "beam %d", 60 + 10 * lv_btnmatrix_get_selected_btn(lv_event_get_target(e))); if (envoyer(c)) envoyer("cfg"); }
static void vmin_cb(lv_event_t *e) { static const int V[] = { 2, 4, 6 }; char c[16]; snprintf(c, sizeof c, "vmin %d", V[lv_btnmatrix_get_selected_btn(lv_event_get_target(e)) % 3]); if (envoyer(c)) envoyer("cfg"); }
static void auto_cb(lv_event_t *e) { envoyer(lv_btnmatrix_get_selected_btn(lv_event_get_target(e)) == 0 ? "auto 10" : "auto 0"); }
static void gain_cb(lv_event_t *e)
{
	int k = (int)(intptr_t)lv_event_get_user_data(e), v = k & 3; float d = k & 4 ? 0.5f : -0.5f;
	float g = g_roof.gain[v] + d; if (g > 12) g = 12; if (g < -12) g = -12;
	char c[24]; snprintf(c, sizeof c, "gain %d %.1f", v, g);
	if (envoyer(c)) { g_roof.gain[v] = g; envoyer("cfg"); }
}

/* ---------- ecran ---------- */
static void ann_cb(lv_event_t *e) { int i = lv_btnmatrix_get_selected_btn(lv_event_get_target(e)); g_mute = i == 2; g_noclic = i >= 1; g_dirty = true; if (i < 2) alert_beep(80); }
static void veille_cb(lv_event_t *e) { static const int V[] = { 5, 15, 0 }; g_veille_min = V[lv_btnmatrix_get_selected_btn(lv_event_get_target(e)) % 3]; ui_reglages_sauver(); }
static void theme_cb(lv_event_t *e) { g_theme = lv_btnmatrix_get_selected_btn(lv_event_get_target(e)); g_dirty = true; ui_appliquer_theme(); }

/* ---------- sous-pages ---------- */
static void retour_cb(lv_event_t *e) { show(lv_event_get_user_data(e), false); lv_keyboard_set_textarea(kb, NULL); show(kb, false); }
static lv_obj_t *sous_page(const char *titre, lv_obj_t **corps)
{
	lv_obj_t *s = mk_box(lv_layer_top(), 800, 480); lv_obj_set_style_bg_color(s, P.bg, 0); lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
	lv_obj_add_flag(s, LV_OBJ_FLAG_CLICKABLE);
	lv_obj_t *h = mk_box(s, 800, 60); lv_obj_set_style_bg_color(h, P.bar, 0); lv_obj_set_style_bg_opa(h, LV_OPA_COVER, 0);
	lv_obj_t *b = mk_btn(h, LV_SYMBOL_LEFT "  Retour", 150, 48, 0, retour_cb, s); lv_obj_align(b, LV_ALIGN_LEFT_MID, 8, 0);
	lv_obj_t *t = mk_label(h, &fr_20, false, titre); lv_obj_align(t, LV_ALIGN_LEFT_MID, 180, 0);
	*corps = lv_obj_create(s); lv_obj_remove_style_all(*corps); lv_obj_set_size(*corps, 800, 420); lv_obj_set_y(*corps, 60);
	lv_obj_set_flex_flow(*corps, LV_FLEX_FLOW_COLUMN); lv_obj_set_style_pad_all(*corps, 16, 0); lv_obj_set_style_pad_row(*corps, 10, 0);
	lv_obj_set_scroll_dir(*corps, LV_DIR_VER);
	show(s, false);
	return s;
}
static void ta_cb(lv_event_t *e)
{
	lv_obj_t *ta = lv_event_get_target(e);
	if (lv_event_get_code(e) == LV_EVENT_FOCUSED || lv_event_get_code(e) == LV_EVENT_CLICKED) {
		lv_obj_set_parent(kb, lv_obj_get_parent(lv_obj_get_parent(ta)));
		lv_keyboard_set_textarea(kb, ta); show(kb, true); lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
		lv_obj_scroll_to_view_recursive(ta, LV_ANIM_ON);
	}
}
static void kb_cb(lv_event_t *e) { lv_event_code_t c = lv_event_get_code(e); if (c == LV_EVENT_READY || c == LV_EVENT_CANCEL) show(kb, false); }
static lv_obj_t *champ(lv_obj_t *p, const char *place, bool mdp)
{
	lv_obj_t *t = lv_textarea_create(p); lv_textarea_set_one_line(t, true); lv_textarea_set_placeholder_text(t, place);
	lv_textarea_set_password_mode(t, mdp); lv_obj_set_width(t, 500); lv_obj_set_style_text_font(t, &fr_20, 0);
	lv_obj_set_style_bg_color(t, P.card, 0); lv_obj_set_style_text_color(t, P.txt, 0); lv_obj_set_style_border_color(t, P.line, 0);
	lv_obj_add_event_cb(t, ta_cb, LV_EVENT_ALL, NULL);
	return t;
}
/* carte hors ligne */
static void tw_opts(void) { static const int R[] = { 1, 2, 5, 10 }; tw_set_options(lv_btnmatrix_get_selected_btn(s_autoc) == 0, R[lv_btnmatrix_get_selected_btn(s_ray) % 4], lv_btnmatrix_get_selected_btn(s_photo) == 1); }
static void opt_cb(lv_event_t *e) { tw_opts(); }
static void tw_save_cb(lv_event_t *e) { tw_config(lv_textarea_get_text(ta_ssid), lv_textarea_get_text(ta_pass)); lv_textarea_set_text(ta_pass, ""); show(kb, false); }
static void tw_go_cb(lv_event_t *e)
{
	if (g_tw.etat) { tw_arreter(); return; }
	tw_opts();
	if (!tw_lancer(g_roof.lat, g_roof.lon)) toast(g_tw.msg);
}
static void ouvrir_carte(lv_event_t *e)
{
	char s[40]; bool a, ph; int r; tw_get_config(s, sizeof s, &a, &r, &ph);
	lv_textarea_set_text(ta_ssid, s); lv_textarea_set_text(ta_pass, "");
	seg_set(s_autoc, a ? 0 : 1); seg_set(s_photo, ph ? 1 : 0); seg_set(s_ray, r <= 1 ? 0 : r <= 2 ? 1 : r <= 5 ? 2 : 3);
	show(sp_carte, true);
}
/* code du kit */
static void code_save_cb(lv_event_t *e) { ble_code_kit(lv_textarea_get_text(ta_code)); lv_textarea_set_text(ta_code, ""); show(kb, false); toast(g_secu_msg); }
static void code_raz_cb(lv_event_t *e) { ble_code_kit(""); toast(g_secu_msg); }
static void ouvrir_code(lv_event_t *e) { show(sp_code, true); }
/* etalonnage, mises a jour, export */
static void calpos_cb(lv_event_t *e)
{
	tag_t *t = tag_selected(); char c[16];
	if (!t) { toast("Choisir d'abord le tag d'étalonnage (onglet Radar)"); return; }
	if (ble_toit_send("calpos")) { toast("Toit non connecté"); return; }
	snprintf(c, sizeof c, "cal %u", t->id); ble_toit_send(c);
}
static void calfin_cb(lv_event_t *e) { if (ble_toit_send("calfin")) toast("Toit non connecté"); }
static void maj_toit_cb(lv_event_t *e) { toast(ble_toit_send("maj") == 0 ? "Mise à jour : ouvrir nRF Connect Device Manager (10 min). Toit : TOIT-Frelons + voies VOIE-xx-MAJ" : "Toit non connecté"); }
static void maj_sol_cb(lv_event_t *e) { toast(ble_sol_send("maj") == 0 ? "Dos de l'écran : SOL-MAJ visible 10 min" : "Dos de l'écran non connecté"); }
static void maj_wifi_cb(lv_event_t *e) { if (!maj_ecran_lancer()) toast(g_tw.msg); }
static void export_cb(lv_event_t *e) { char m[96]; export_gpx_kml(m, sizeof m); toast(m); }
static void diag_cb(lv_event_t *e) { char m[96]; diagnostic_ecrire(m, sizeof m); toast(m); }
static void ouvrir_cal(lv_event_t *e) { show(sp_cal, true); }

void regl_creer(lv_obj_t *p)
{
	pg = lv_obj_create(p); lv_obj_remove_style_all(pg); lv_obj_set_size(pg, 800, UI_H);
	lv_obj_set_flex_flow(pg, LV_FLEX_FLOW_COLUMN); lv_obj_set_style_pad_all(pg, 16, 0); lv_obj_set_style_pad_row(pg, 8, 0);
	lv_obj_set_scroll_dir(pg, LV_DIR_VER);
	verrou = mk_card(pg, 768, LV_SIZE_CONTENT); lv_obj_set_style_bg_color(verrou, P.acc, 0);
	lv_obj_t *vl = mk_label(verrou, &fr_16, false, ""); lv_obj_set_style_text_color(vl, P.acc_txt, 0);

	mk_section(pg, "TOIT · FACE AVANT TOURNÉE VERS");
	static const char *FWD[] = { "Avant", "Droite", "Arrière", "Gauche", "" }; s_fwd = toit(mk_seg(pg, FWD, 768, 52, fwd_cb));
	mk_section(pg, "OUVERTURE DES PANNEAUX");
	static const char *BM[] = { "60°", "70°", "80°", "90°", "" }; s_beam = toit(mk_seg(pg, BM, 768, 52, beam_cb));
	mk_section(pg, "VITESSE MINI DU CAP GPS");
	static const char *VM[] = { "2 km/h", "4 km/h", "6 km/h", "" }; s_vmin = toit(mk_seg(pg, VM, 768, 52, vmin_cb));
	mk_section(pg, "GAIN DES VOIES");
	static const char *VN[] = { "Voie avant", "Voie droite", "Voie arrière", "Voie gauche" };
	for (int v = 0; v < NV; v++) {
		lv_obj_t *r = rangee(pg, 52);
		lv_obj_t *n = mk_label(r, &fr_16, false, VN[v]); lv_obj_set_width(n, 200);
		toit(mk_btn(r, "−", 64, 48, 0, gain_cb, (void *)(intptr_t)v));
		l_gain[v] = mk_label(r, &fr_20, false, "--"); lv_obj_set_width(l_gain[v], 110); lv_obj_set_style_text_align(l_gain[v], LV_TEXT_ALIGN_CENTER, 0);
		toit(mk_btn(r, "+", 64, 48, 0, gain_cb, (void *)(intptr_t)(v | 4)));
	}
	mk_section(pg, "EXTINCTION DU TOIT (CONTACT COUPÉ)");
	static const char *AU[] = { "Après 10 min", "Jamais (station fixe)", "" }; s_auto = toit(mk_seg(pg, AU, 768, 52, auto_cb));

	lv_obj_t *b1 = mk_btn(pg, NULL, 768, 64, 0, ouvrir_carte, NULL);
	lv_obj_t *t1 = mk_label(b1, &fr_16, false, "Carte hors ligne"); lv_obj_align(t1, LV_ALIGN_TOP_LEFT, 16, 8);
	l_carte = mk_label(b1, &fr_14, true, ""); lv_obj_align(l_carte, LV_ALIGN_BOTTOM_LEFT, 16, -8);
	lv_obj_t *b2 = mk_btn(pg, NULL, 768, 64, 0, ouvrir_code, NULL);
	lv_obj_t *t2 = mk_label(b2, &fr_16, false, "Code du kit"); lv_obj_align(t2, LV_ALIGN_TOP_LEFT, 16, 8);
	l_code = mk_label(b2, &fr_14, true, ""); lv_obj_align(l_code, LV_ALIGN_BOTTOM_LEFT, 16, -8);
	lv_obj_t *b3 = mk_btn(pg, NULL, 768, 64, 0, ouvrir_cal, NULL);
	lv_obj_t *t3 = mk_label(b3, &fr_16, false, "Étalonnage, mise à jour, export"); lv_obj_align(t3, LV_ALIGN_TOP_LEFT, 16, 8);
	lv_obj_t *t3b = mk_label(b3, &fr_14, true, "Étalonner les voies · MAJ Bluetooth · GPX / KML"); lv_obj_align(t3b, LV_ALIGN_BOTTOM_LEFT, 16, -8);

	mk_section(pg, "ANNONCES");
	static const char *AN[] = { "Bips + clics", "Bips seuls", "Muet", "" }; s_ann = mk_seg(pg, AN, 768, 52, ann_cb);
	mk_section(pg, "VEILLE DE L'ÉCRAN");
	static const char *VE[] = { "5 min", "15 min", "Jamais", "" }; s_veille = mk_seg(pg, VE, 768, 52, veille_cb);
	mk_section(pg, "THÈME");
	static const char *TH[] = { "Auto (soleil)", "Jour", "Nuit", "" }; s_theme = mk_seg(pg, TH, 768, 52, theme_cb);
	l_diag = mk_label(pg, &fr_14, true, ""); lv_obj_set_width(l_diag, 768); lv_label_set_long_mode(l_diag, LV_LABEL_LONG_WRAP);
	seg_set(s_veille, g_veille_min == 5 ? 0 : g_veille_min == 15 ? 1 : 2);

	/* clavier partage */
	kb = lv_keyboard_create(lv_layer_top()); lv_obj_set_size(kb, 800, 220); show(kb, false);
	lv_obj_add_event_cb(kb, kb_cb, LV_EVENT_ALL, NULL); lv_obj_set_style_text_font(kb, &fr_20, 0);

	lv_obj_t *c;
	sp_carte = sous_page("Carte hors ligne", &c);
	lv_obj_t *ex = mk_label(c, &fr_14, true, "Allumer le partage de connexion du téléphone, entrer son nom et son mot de passe une fois. « Télécharger ici » range les tuiles IGN autour de la voiture sur la carte SD (zooms 12 à 17). Auto : l'écran complète seul la zone (2 km) quand il arrive dans un nouveau secteur et que le partage est allumé.");
	lv_obj_set_width(ex, 760); lv_label_set_long_mode(ex, LV_LABEL_LONG_WRAP);
	ta_ssid = champ(c, "Nom du partage", false); ta_pass = champ(c, "Mot de passe", true);
	mk_btn(c, "Enregistrer", 240, 52, 1, tw_save_cb, NULL);
	static const char *PH[] = { "Plan seul", "Plan + photo", "" }; s_photo = mk_seg(c, PH, 760, 52, opt_cb);
	static const char *RY[] = { "Rayon 1 km", "2 km", "5 km", "10 km", "" }; s_ray = mk_seg(c, RY, 760, 52, opt_cb);
	static const char *AC[] = { "Auto : oui", "Auto : non", "" }; s_autoc = mk_seg(c, AC, 760, 52, opt_cb);
	l_est = mk_label(c, &fr_14, true, ""); lv_obj_set_width(l_est, 760); lv_label_set_long_mode(l_est, LV_LABEL_LONG_WRAP);
	b_tw = mk_btn(c, "Télécharger ici", 300, 56, 1, tw_go_cb, NULL);
	l_tw = mk_label(c, &fr_16, false, ""); lv_obj_set_width(l_tw, 760); lv_label_set_long_mode(l_tw, LV_LABEL_LONG_WRAP);

	sp_code = sous_page("Code du kit", &c);
	lv_obj_t *cx = mk_label(c, &fr_14, true, "Le même code que l'appli (Paramètres → Sécurité des appareils). L'écran n'en garde que la clé ; les tirets et les espaces sont ignorés.");
	lv_obj_set_width(cx, 760); lv_label_set_long_mode(cx, LV_LABEL_LONG_WRAP);
	ta_code = champ(c, "Code", false);
	lv_obj_t *rc = rangee(c, 56); mk_btn(rc, "Enregistrer", 240, 52, 1, code_save_cb, NULL); mk_btn(rc, "Effacer le code", 240, 52, 0, code_raz_cb, NULL);
	l_secu = mk_label(c, &fr_16, false, "");

	sp_cal = sous_page("Étalonnage, mise à jour, export", &c);
	mk_section(c, "ÉTALONNER LES VOIES");
	lv_obj_t *ce = mk_label(c, &fr_14, false, "1. Poser le tag choisi au sol, garer la voiture à côté et appuyer sur « Tag ici + départ ».\n2. Faire 1 ou 2 tours complets autour du tag à 30-60 m (parking, champ), au-dessus de 5 km/h.\n3. Appuyer sur « Terminer » : orientation, ouverture et gains sont calculés et enregistrés.");
	lv_obj_set_width(ce, 760); lv_label_set_long_mode(ce, LV_LABEL_LONG_WRAP);
	lv_obj_t *rk = rangee(c, 56); mk_btn(rk, "Tag ici + départ", 260, 52, 1, calpos_cb, NULL); mk_btn(rk, "Terminer", 200, 52, 0, calfin_cb, NULL);
	l_cal = mk_label(c, &fr_16, false, ""); l_calcfg = mk_label(c, &fr_14, true, "");
	mk_section(c, "MISE À JOUR BLUETOOTH");
	lv_obj_t *rm = rangee(c, 56); mk_btn(rm, "Toit et voies", 240, 52, 0, maj_toit_cb, NULL); mk_btn(rm, "Dos de l'écran", 240, 52, 0, maj_sol_cb, NULL);
	mk_section(c, "MISE À JOUR DE L'ÉCRAN (WI-FI)");
	lv_obj_t *cw = mk_label(c, &fr_14, true, "Partage de connexion du téléphone allumé (le même que pour la carte hors ligne), voiture à l'arrêt, contact mis. L'écran prend la dernière version publiée, l'installe et redémarre (2 à 3 min). Si elle ne démarre pas bien, l'ancienne revient toute seule.");
	lv_obj_set_width(cw, 760); lv_label_set_long_mode(cw, LV_LABEL_LONG_WRAP);
	mk_btn(c, "Chercher et installer", 300, 52, 1, maj_wifi_cb, NULL);
	l_majw = mk_label(c, &fr_16, false, ""); lv_obj_set_width(l_majw, 760); lv_label_set_long_mode(l_majw, LV_LABEL_LONG_WRAP);
	mk_section(c, "EXPORT");
	lv_obj_t *rx = rangee(c, 56); mk_btn(rx, "Exporter GPX / KML", 300, 52, 0, export_cb, NULL); mk_btn(rx, "Rapport de diagnostic", 300, 52, 0, diag_cb, NULL);
}

void regl_tick(void)
{
	bool r = ui_roule();
	show(verrou, r);
	if (r) set_textf(lv_obj_get_child(verrou, 0), "Verrouillé en roulant (%d km/h) — arrêtez-vous pour modifier. Annonces, veille, thème : accessibles", (int)g_roof.speed);
	for (int i = 0; i < ntoit; i++) { if (r || !g_roof.connected) lv_obj_add_state(toit_objs[i], LV_STATE_DISABLED); else lv_obj_clear_state(toit_objs[i], LV_STATE_DISABLED); }
	if (g_roof.connected && g_roof.beam > 0) {
		int f = (int)((fmodf(g_roof.fwd + 360, 360) + 45) / 90) % 4; seg_set(s_fwd, f);
		int b = (int)((g_roof.beam - 55) / 10); if (b < 0) b = 0; if (b > 3) b = 3; seg_set(s_beam, b);
		seg_set(s_vmin, g_roof.vmin < 3 ? 0 : g_roof.vmin < 5 ? 1 : 2);
		for (int v = 0; v < NV; v++) set_textf(l_gain[v], "%+.1f dB", g_roof.gain[v]);
		cfg_vu = true;
	} else if (!cfg_vu) for (int v = 0; v < NV; v++) set_text(l_gain[v], "--");
	seg_set(s_ann, g_mute ? 2 : g_noclic ? 1 : 0); seg_set(s_theme, g_theme);
	char s[40]; bool a, ph; int rk; tw_get_config(s, sizeof s, &a, &rk, &ph);
	if (!s[0]) set_text(l_carte, "Wi-Fi du téléphone · à régler");
	else set_textf(l_carte, "Partage « %s » · rayon %d km · auto %s%s", s, rk, a ? "oui" : "non", carte_sd_ok() ? "" : " · pas de carte SD");
	set_text(l_code, ble_code_present() ? (g_secu_msg[0] ? g_secu_msg : "Code enregistré") : "Aucun code saisi");
	static int n; if (n++ % 8 == 0) { char d[256]; diag_text(d, sizeof d); set_text(l_diag, d); }
	if (!lv_obj_has_flag(sp_carte, LV_OBJ_FLAG_HIDDEN)) {
		static const int R[] = { 1, 2, 5, 10 }; int rr = R[lv_btnmatrix_get_selected_btn(s_ray) % 4]; bool p2 = lv_btnmatrix_get_selected_btn(s_photo) == 1;
		if (g_roof.fix) { int nt = tw_estimer(g_roof.lat, g_roof.lon, rr, p2); set_textf(l_est, "Zone : ~%d tuiles au plus, ~%d Mo de données mobiles (les tuiles déjà là sont sautées)", nt, nt * (p2 ? 23 : 18) / 1000); }
		else set_text(l_est, "Pas encore de position GPS");
		set_text(lv_obj_get_child(b_tw, 0), g_tw.etat ? "Arrêter" : "Télécharger ici");
		set_text(l_tw, g_tw.msg);
	}
	if (!lv_obj_has_flag(sp_code, LV_OBJ_FLAG_HIDDEN)) set_text(l_secu, g_secu_msg);
	if (!lv_obj_has_flag(sp_cal, LV_OBJ_FLAG_HIDDEN)) {
		if (g_roof.cal_n >= 0) set_textf(l_cal, "Étalonnage : %d trames collectées (40 minimum)", g_roof.cal_n); else set_text(l_cal, g_roof.cal_msg);
		if (g_tw.etat == 2 || !strncmp(g_tw.msg, "Mise", 4) || !strncmp(g_tw.msg, "L'écran", 8) || !strncmp(g_tw.msg, "Version", 7)) set_text(l_majw, g_tw.msg);
		else set_textf(l_majw, "Version installée : %s", fw_ecran());
		if (g_roof.beam > 0) set_textf(l_calcfg, "Réglages actuels : avant %.0f°, ouverture %.0f°, vitesse mini %.0f km/h", g_roof.fwd, g_roof.beam, g_roof.vmin);
	}
}
