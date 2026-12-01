/* Onglet Aller au nid : distance et direction du nid choisi (valide, ou estimation du tag suivi), en heures
 * d'horloge par rapport a l'avant de la voiture ; partage (coordonnees, QR Google Maps), envoi au portatif,
 * tag en mode recherche. Bips d'approche a 200 m, 50 m et sur place. */
#include "ui.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static lv_obj_t *l_titre, *l_dist, *l_heure, *l_conseil, *fleche;
static lv_obj_t *modal, *m_titre, *m_coord, *m_qr;
static int choix = -2;                                       /* -2 auto, -1 estimation du tag suivi, >= 0 nid valide */
static int etape; static int choix_vu = -3;
static float rel = -1;

static bool cible(double *la, double *lo, float *err, int *tag, char *titre, int lt)
{
	if (choix == -2) choix = g_nnests ? g_nnests - 1 : -1;
	if (choix >= g_nnests) choix = g_nnests - 1;
	if (choix >= 0) {
		nest_t *n = &g_nests[choix]; *la = n->lat; *lo = n->lon; *err = n->err; *tag = n->tag;
		char h[16] = ""; if (n->utc) { time_t u = (time_t)n->utc; struct tm tm; localtime_r(&u, &tm); snprintf(h, sizeof h, " À %02d:%02d", tm.tm_hour, tm.tm_min); }
		snprintf(titre, lt, "NID %d · TAG %02u · VALIDÉ%s", choix + 1, n->tag, h);
		return true;
	}
	tag_t *t = tag_selected();
	if (t && (t->fus_ok || t->nest_ok)) {
		*la = t->fus_ok ? t->fus_lat : t->nest_lat; *lo = t->fus_ok ? t->fus_lon : t->nest_lon; *err = t->fus_ok ? t->fus_err : t->nest_err_m; *tag = t->id;
		snprintf(titre, lt, "NID ESTIMÉ · TAG %02u%s", t->id, t->fus_ok ? " (FUSION)" : "");
		return true;
	}
	return false;
}

static void fl_draw(lv_event_t *e)
{
	if (rel < 0) return;
	lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e); lv_area_t c; lv_obj_get_coords(lv_event_get_target(e), &c);
	int cx = (c.x1 + c.x2) / 2, cy = (c.y1 + c.y2) / 2, R = lv_area_get_width(&c) / 2 - 6;
	lv_draw_rect_dsc_t d; lv_draw_rect_dsc_init(&d); d.radius = LV_RADIUS_CIRCLE; d.bg_color = P.card; d.border_color = P.line; d.border_width = 3;
	lv_area_t a = { cx - R, cy - R, cx + R, cy + R }; lv_draw_rect(ctx, &d, &a);
	float s = sinf(rel * D2R), co = cosf(rel * D2R);
	#define PT(r, ang) (lv_point_t){ (lv_coord_t)(cx + (r) * sinf((rel + (ang)) * D2R)), (lv_coord_t)(cy - (r) * cosf((rel + (ang)) * D2R)) }
	lv_point_t p[4] = { PT(R - 10, 0), PT(R * 0.6f, 150), PT(R * 0.25f, 180), PT(R * 0.6f, -150) };
	(void)s; (void)co;
	lv_draw_rect_dsc_t f; lv_draw_rect_dsc_init(&f); f.bg_color = P.acc; f.bg_opa = LV_OPA_COVER;
	lv_draw_polygon(ctx, &f, p, 4);
	#undef PT
}

/* ---------- fenetre de partage ---------- */
static void fermer_cb(lv_event_t *e) { show(modal, false); }
static void dms(double v, bool lat, char *o, int l)
{
	char h = lat ? (v >= 0 ? 'N' : 'S') : (v >= 0 ? 'E' : 'O'); v = fabs(v);
	int d = (int)v; double m = (v - d) * 60; int mi = (int)m; double s = (m - mi) * 60;
	snprintf(o, l, "%d°%02d'%04.1f\" %c", d, mi, s, h);
}
void ui_partager(double la, double lo, const char *titre)
{
	char a[24], b[24], url[80];
	dms(la, true, a, sizeof a); dms(lo, false, b, sizeof b);
	set_text(m_titre, titre);
	set_textf(m_coord, "%.6f, %.6f\n%s  %s\n\nDécimaux (GPS, Géoportail) puis degrés-minutes-secondes.\n\nScannez avec l'appareil photo du téléphone : la position s'ouvre dans Google Maps, prête à envoyer par SMS ou WhatsApp (mairie, désinsectiseur…).", la, lo, a, b);
	snprintf(url, sizeof url, "https://www.google.com/maps?q=%.6f,%.6f", la, lo);
	lv_qrcode_update(m_qr, url, strlen(url));
	show(modal, true);
}

/* ---------- boutons ---------- */
static void suivant_cb(lv_event_t *e)
{
	tag_t *t = tag_selected(); bool est = t && (t->fus_ok || t->nest_ok);
	int n = g_nnests + (est ? 1 : 0);
	if (!n) { toast("Aucun nid estimé ou validé"); return; }
	if (choix == -2) choix = g_nnests ? g_nnests - 1 : -1;
	choix = choix + 1 >= g_nnests ? (est && choix != -1 ? -1 : 0) : choix + 1;
	if (!g_nnests) choix = -1;
	nid_tick();
}
static void partager_cb(lv_event_t *e)
{
	double la, lo; float er; int tag; char t[64];
	if (!cible(&la, &lo, &er, &tag, t, sizeof t)) { toast("Aucun nid estimé ou validé"); return; }
	ui_partager(la, lo, "Partager la position");
}
static void portatif_cb(lv_event_t *e)
{
	double la, lo; float er; int tag; char t[64], c[96];
	if (!cible(&la, &lo, &er, &tag, t, sizeof t)) { toast("Aucun nid à envoyer"); return; }
	snprintf(c, sizeof c, "nid %.7f %.7f %.0f %u", la, lo, er, tag);
	toast(ble_toit_send(c) == 0 ? "Nid envoyé au portatif (diffusé 15 min)" : "Toit non connecté");
}
static void biper_cb(lv_event_t *e)
{
	double la, lo; float er; int tag; char t[64], c[32];
	tag_t *ts = tag_selected();
	if (!cible(&la, &lo, &er, &tag, t, sizeof t)) { if (!ts) { toast("Choisir d'abord le tag (onglet Radar)"); return; } tag = ts->id; }
	snprintf(c, sizeof c, "ordre %u rech", tag);
	if (ble_toit_send(c) == 0) { snprintf(t, sizeof t, "Tag %02u : mode recherche demandé (10 min)", tag); toast(t); }
	else toast("Toit non connecté");
}

void nid_creer(lv_obj_t *p)
{
	lv_obj_t *g = mk_box(p, 420, 352); lv_obj_set_pos(g, 16, 6);
	l_titre = mk_section(g, ""); lv_obj_set_pos(l_titre, 0, 0);
	l_dist = mk_label(g, &fr_b48, false, "--"); lv_obj_set_pos(l_dist, 0, 26); lv_obj_set_style_text_color(l_dist, P.acc, 0);
	l_heure = mk_label(g, &fr_24, false, ""); lv_obj_set_pos(l_heure, 0, 86);
	fleche = mk_box(g, 190, 190); lv_obj_set_pos(fleche, 224, 20);
	lv_obj_add_event_cb(fleche, fl_draw, LV_EVENT_DRAW_MAIN, NULL);
	l_conseil = mk_label(g, &fr_16, false, ""); lv_obj_set_pos(l_conseil, 0, 230); lv_obj_set_width(l_conseil, 410);
	lv_label_set_long_mode(l_conseil, LV_LABEL_LONG_WRAP);

	lv_obj_t *col = mk_box(p, 330, 352); lv_obj_set_pos(col, 454, 6);
	lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN); lv_obj_set_style_pad_row(col, 10, 0);
	mk_btn(col, "Nid suivant " LV_SYMBOL_RIGHT, 330, 60, 1, suivant_cb, NULL);
	mk_btn(col, "Coordonnées · QR", 330, 60, 0, partager_cb, NULL);
	mk_btn(col, "Envoyer au portatif", 330, 60, 0, portatif_cb, NULL);
	mk_btn(col, "Partager la position", 330, 60, 0, partager_cb, NULL);
	mk_btn(col, "Faire biper le tag", 330, 60, 0, biper_cb, NULL);

	modal = mk_box(lv_layer_top(), 800, 480); lv_obj_set_style_bg_color(modal, lv_color_black(), 0); lv_obj_set_style_bg_opa(modal, LV_OPA_70, 0);
	lv_obj_add_flag(modal, LV_OBJ_FLAG_CLICKABLE);
	lv_obj_t *c = mk_card(modal, 720, 420); lv_obj_center(c);
	m_titre = mk_label(c, &fr_24, false, ""); lv_obj_set_pos(m_titre, 8, 4);
	m_coord = mk_label(c, &fr_16, false, ""); lv_obj_set_pos(m_coord, 8, 50); lv_obj_set_width(m_coord, 430); lv_label_set_long_mode(m_coord, LV_LABEL_LONG_WRAP);
	m_qr = lv_qrcode_create(c, 230, lv_color_black(), lv_color_white()); lv_obj_set_pos(m_qr, 460, 40);
	lv_obj_set_style_border_color(m_qr, lv_color_white(), 0); lv_obj_set_style_border_width(m_qr, 8, 0);
	lv_obj_t *f = mk_btn(c, "Fermer", 200, 52, 1, fermer_cb, NULL); lv_obj_align(f, LV_ALIGN_BOTTOM_RIGHT, -10, -6);
	show(modal, false);
}

void nid_tick(void)
{
	double la, lo; float er; int tag; char titre[64];
	if (!cible(&la, &lo, &er, &tag, titre, sizeof titre)) {
		set_text(l_titre, "AUCUN NID"); set_text(l_dist, "--"); set_text(l_heure, "");
		set_text(l_conseil, "Validez un nid sur le radar, ou attendez une estimation."); rel = -1; lv_obj_invalidate(fleche); return;
	}
	set_text(l_titre, titre);
	if (!g_roof.fix) { set_text(l_dist, "--"); set_text(l_heure, ""); set_text(l_conseil, "En attente du GPS du toit."); rel = -1; lv_obj_invalidate(fleche); return; }
	int d = (int)geo_dist_m(g_roof.lat, g_roof.lon, la, lo); float cap = geo_bearing(g_roof.lat, g_roof.lon, la, lo);
	if (d >= 10000) set_textf(l_dist, "%d km", d / 1000); else if (d >= 1000) set_textf(l_dist, "%.1f km", d / 1000.0); else set_textf(l_dist, "%d m", d);
	float r = -1;
	if (g_roof.heading >= 0) { r = fmodf(cap - g_roof.heading + 720, 360); int h = (int)((r + 15) / 30) % 12; set_textf(l_heure, "à %d h · ± %d m", h ? h : 12, (int)er); }
	else set_textf(l_heure, "cap %03d · ± %d m", (int)cap, (int)er);
	if (d < 80) set_text(l_conseil, "Tout proche : garez-vous et finissez au portatif.");
	else if (g_roof.heading >= 0) set_textf(l_conseil, "Cap %03d · nid %s du véhicule.", (int)cap, r < 30 || r > 330 ? "devant" : r < 150 ? "à droite" : r < 210 ? "derrière" : "à gauche");
	else set_textf(l_conseil, "Cap %03d · roulez pour orienter la flèche du toit.", (int)cap);
	if (fabsf(r - rel) > 2 || (r < 0) != (rel < 0)) { rel = r; lv_obj_invalidate(fleche); }
	/* bips d'approche */
	if (choix != choix_vu) { choix_vu = choix; etape = d < 15 ? 3 : d < 50 ? 2 : d < 200 ? 1 : 0; }
	int e = d < 15 ? 3 : d < 50 ? 2 : d < 200 ? 1 : 0;
	if (e > etape) alert_arrive(e);
	if (e < etape && d > 260) etape = 0; else if (e > etape) etape = e;
}
