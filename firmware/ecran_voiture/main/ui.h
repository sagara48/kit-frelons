/* Interface de l'ecran (LVGL 8.3, 800 x 480) : declarations communes aux fichiers ui_*.c.
 * Disposition (maquette validee) : barre d'etat 44 px, contenu 364 px, onglets 72 px.
 * Tout est appele sous le verrou LVGL (ui_tick a 4 Hz depuis toit_glue.c). */
#pragma once
#include "toit_app.h"
#include "lvgl.h"

LV_FONT_DECLARE(fr_14); LV_FONT_DECLARE(fr_16); LV_FONT_DECLARE(fr_20); LV_FONT_DECLARE(fr_24);
LV_FONT_DECLARE(fr_b28); LV_FONT_DECLARE(fr_b48);

#define UI_W 800
#define UI_BAR 44
#define UI_TABS 72
#define UI_H (480 - UI_BAR - UI_TABS)

/* palette du theme en cours (nuit = sombre, jour = clair et contraste pour le plein soleil) */
typedef struct { lv_color_t bg, bar, card, btn, line, txt, mut, acc, acc_txt, blue, green, red, dgreen; } pal_t;
extern pal_t P;
extern bool ui_nuit;
/* styles partages (mis a jour au changement de theme) */
extern lv_style_t st_card, st_btn, st_btn_acc, st_btn_red, st_press, st_txt, st_mut;

enum { PG_RADAR, PG_CARTE, PG_NID, PG_APPAT, PG_REGL, PG_N };

/* outils */
lv_obj_t *mk_box(lv_obj_t *p, int w, int h);                         /* conteneur transparent sans defilement */
lv_obj_t *mk_card(lv_obj_t *p, int w, int h);
lv_obj_t *mk_label(lv_obj_t *p, const lv_font_t *f, bool mut, const char *t);
lv_obj_t *mk_btn(lv_obj_t *p, const char *t, int w, int h, int genre, lv_event_cb_t cb, void *ud);   /* genre 0 neutre, 1 accent, 2 rouge */
lv_obj_t *mk_hold(lv_obj_t *p, const char *t, int w, int h, int genre, void (*fait)(void));      /* maintenir ~1 s */
lv_obj_t *mk_seg(lv_obj_t *p, const char **map, int w, int h, lv_event_cb_t cb);                  /* choix exclusif */
void seg_set(lv_obj_t *seg, int i);
lv_obj_t *mk_section(lv_obj_t *p, const char *titre);                                             /* titre en petites capitales */
void set_text(lv_obj_t *l, const char *t);                            /* sans redessin si inchange */
void set_textf(lv_obj_t *l, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
void show(lv_obj_t *o, bool on);
void toast(const char *t);
const char *cardinal(float deg);
const char *signal_txt(int rssi);
bool ui_roule(void);                                                   /* verrouillage des reglages en roulant */
void ui_goto(int page);
int ui_page(void);
void ui_reveil(void);
void ui_appliquer_theme(void);

/* pages */
void radar_creer(lv_obj_t *p); void radar_tick(void);
void carte_creer(lv_obj_t *p); void carte_tick(void); void carte_montrer(bool on);
void nid_creer(lv_obj_t *p); void nid_tick(void);
void appat_creer(lv_obj_t *p); void appat_tick(void);
void regl_creer(lv_obj_t *p); void regl_tick(void);

/* reglages d'ecran gardes en NVS (ui.c) */
extern int g_veille_min;      /* 0 = jamais */
void ui_reglages_sauver(void);
void ui_partager(double lat, double lon, const char *titre);   /* fenetre coordonnees + QR (ui_nid.c) */
