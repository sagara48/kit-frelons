/* Onglet Appat : chrono des allers-retours (automatique avec le toit ou la nacelle en balise, ou manuel),
 * caps de vol vus a l'oeil, appat suivant (port de appat.ts dans aller.c). */
#include "ui.h"
#include <stdio.h>

static lv_obj_t *l_etat, *l_titre, *l_cap, *l_card, *l_chrono;
static int cap = -1;

static tag_t *tag_ou_msg(void) { tag_t *t = tag_selected(); if (!t) toast("Choisir d'abord le tag (onglet Radar)"); return t; }
static void pas_cb(lv_event_t *e)
{
	int d = (int)(intptr_t)lv_event_get_user_data(e);
	if (cap < 0) { tag_t *t = tag_selected(); cap = t && t->abs_deg >= 0 ? (int)t->abs_deg : 0; }
	cap = (cap + d + 360) % 360; appat_tick();
}
static void ajouter_cb(lv_event_t *e)
{
	tag_t *t = tag_ou_msg(); if (!t) return;
	if (!g_roof.fix) { toast("Pas de position GPS"); return; }
	if (cap < 0) { toast("Régler d'abord le cap avec les boutons"); return; }
	int n = vis_add(t->id, g_roof.lat, g_roof.lon, (float)cap);
	char b[64]; snprintf(b, sizeof b, "Cap %03d ajouté (tag %02u : %d caps)", cap, t->id, n); toast(b);
}
static void annuler_cb(lv_event_t *e) { tag_t *t = tag_ou_msg(); if (!t) return; vis_undo(t->id); toast("Dernier cap annulé"); }
static void lacher_cb(lv_event_t *e)
{
	tag_t *t = tag_ou_msg(); if (!t) return;
	if (!g_roof.fix) { toast("Pas de GPS au toit"); return; }
	int b = bait_release(t->id, g_roof.lat, g_roof.lon);
	char m[80]; snprintf(m, sizeof m, "Appât %d : tag %02u lâché, chrono automatique", b + 1, t->id); toast(m);
}
static void parti_cb(lv_event_t *e) { tag_t *t = tag_ou_msg(); if (!t) return; if (bait_active(t->id) < 0) { toast("Pas d'appât : « Lâcher ici » d'abord"); return; } bait_manual(t->id, 1); toast("Départ noté"); }
static void revenu_cb(lv_event_t *e) { tag_t *t = tag_ou_msg(); if (!t) return; if (bait_active(t->id) < 0) { toast("Pas d'appât : « Lâcher ici » d'abord"); return; } bait_manual(t->id, 2); toast("Retour noté"); }
static void suivant_cb(lv_event_t *e)
{
	tag_t *t = tag_ou_msg(); if (!t) return;
	double la, lo; char m[128];
	if (bait_next(t->id, &la, &lo, m, sizeof m)) ui_partager(la, lo, "Appât suivant");
	toast(m);
}

void appat_creer(lv_obj_t *p)
{
	lv_obj_t *col = mk_box(p, 768, 352); lv_obj_set_pos(col, 16, 6);
	lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN); lv_obj_set_style_pad_row(col, 10, 0);
	l_etat = mk_label(col, &fr_16, false, ""); lv_obj_set_width(l_etat, 768); lv_label_set_long_mode(l_etat, LV_LABEL_LONG_WRAP);
	lv_obj_t *c = mk_card(col, 768, 150);
	l_titre = mk_section(c, ""); lv_obj_set_pos(l_titre, 0, 0);
	l_cap = mk_label(c, &fr_b48, false, "---°"); lv_obj_set_pos(l_cap, 0, 26); lv_obj_set_style_text_color(l_cap, P.acc, 0);
	l_card = mk_label(c, &fr_24, false, ""); lv_obj_set_pos(l_card, 150, 44);
	lv_obj_t *r = mk_box(c, 470, 56); lv_obj_set_pos(r, 270, 0); lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW); lv_obj_set_style_pad_column(r, 8, 0);
	static const int P4[] = { -10, -1, 1, 10 }; static const char *T4[] = { "−10", "−1", "+1", "+10" };
	for (int i = 0; i < 4; i++) mk_btn(r, T4[i], 110, 56, 0, pas_cb, (void *)(intptr_t)P4[i]);
	lv_obj_t *r2 = mk_box(c, 470, 56); lv_obj_set_pos(r2, 270, 66); lv_obj_set_flex_flow(r2, LV_FLEX_FLOW_ROW); lv_obj_set_style_pad_column(r2, 8, 0);
	mk_btn(r2, "Ajouter le cap", 280, 56, 1, ajouter_cb, NULL); mk_btn(r2, "Annuler le dernier", 180, 56, 0, annuler_cb, NULL);
	l_chrono = mk_section(col, "CHRONO DE L'APPÂT");
	lv_obj_t *r3 = mk_box(col, 768, 64); lv_obj_set_flex_flow(r3, LV_FLEX_FLOW_ROW); lv_obj_set_style_pad_column(r3, 8, 0);
	mk_btn(r3, "Lâcher ici", 220, 64, 1, lacher_cb, NULL); mk_btn(r3, "Parti", 160, 64, 0, parti_cb, NULL);
	mk_btn(r3, "Revenu", 160, 64, 0, revenu_cb, NULL); mk_btn(r3, "Appât suivant " LV_SYMBOL_RIGHT, 212, 64, 0, suivant_cb, NULL);
}

void appat_tick(void)
{
	tag_t *t = tag_selected();
	if (!t) { set_text(l_etat, "Choisir d'abord le tag (onglet Radar)"); set_text(l_titre, "CAP DE VOL VU À L'ŒIL"); return; }
	char s[256]; bait_status(t->id, s, sizeof s); set_text(l_etat, s);
	int b = bait_active(t->id), nv = 0;
	for (int i = 0; i < g_nvis; i++) nv += g_vis[i].tag == t->id;
	if (b >= 0) set_textf(l_titre, "CAP DE VOL VU À L'ŒIL · APPÂT %d · TAG %02u · %d cap%s", b + 1, t->id, nv, nv > 1 ? "s" : "");
	else set_textf(l_titre, "CAP DE VOL VU À L'ŒIL · TAG %02u · %d cap%s", t->id, nv, nv > 1 ? "s" : "");
	if (cap >= 0) { set_textf(l_cap, "%03d°", cap); set_text(l_card, cardinal((float)cap)); } else { set_text(l_cap, "---°"); set_text(l_card, ""); }
	if (b >= 0 && g_baits[b].etat == 2) { int d = (int)((now_ms() - g_baits[b].depart) / 1000); set_textf(l_chrono, "CHRONO DE L'APPÂT · %02d:%02d", d / 60, d % 60); }
	else set_text(l_chrono, "CHRONO DE L'APPÂT");
}
