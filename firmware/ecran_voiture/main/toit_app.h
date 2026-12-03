/* Ecran voiture Frelons : declarations communes (reconstruction 3.0, decembre 2026).
 * Donnees : lignes du toit (chef) via Bluetooth, trames de la nacelle via le dos de l'ecran (SOL-Frelons).
 * Toutes les donnees sont modifiees sous le verrou LVGL (toit_lvgl_lock) : une seule tache a la fois. */
#pragma once
#include "esp_attr.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

const char *fw_ecran(void);                                      /* version du programme (version.txt du projet) */

/* ---------- temps, geometrie ---------- */
int64_t now_ms(void);
bool pos_ok(double la, double lo);
int split(char *s, char **f, int max);
double geo_dist_m(double la1, double lo1, double la2, double lo2);
float geo_bearing(double la1, double lo1, double la2, double lo2);
#define D2R 0.017453292519943295
#define KY 110540.0
static inline double kx_of(double lat);
#include <math.h>
static inline double kx_of(double lat) { return 111320.0 * cos(lat * D2R); }

/* ---------- toit ---------- */
#define NV 4                 /* voies directives ; r[4] = antenne omni */
typedef struct {
	bool connected;
	int batt_pct; float vbat; bool charge, usb; uint8_t voies_ok; int sats;
	bool fix; double lat, lon; float heading, speed; int n_bearings;
	int64_t utc; int cal_n; int cap_gyro;
	int64_t last_status_ms;
	float fwd, beam, gain[NV], vmin;      /* ligne C */
	char fw[16]; int proto; int fw_voies[NV];
	char cal_msg[96];                     /* dernier message a afficher (bref) */
} roof_t;
extern roof_t g_roof;

/* ---------- tags et relevements ---------- */
#define MAX_TAGS 16
#define MAX_LINES 64
typedef struct { double lat, lon; float abs_deg; uint8_t q; int64_t t; bool out; } bline_t;
typedef struct {
	bool used; uint8_t id;
	int8_t r[NV + 1]; float rel_deg, abs_deg; uint8_t q, batt, etat; bool lp;
	int64_t last_ms; uint32_t n; int rssi_max;
	bline_t lines[MAX_LINES]; int nlines, nrej;
	bool nest_ok; double nest_lat, nest_lon; float nest_err_m;     /* moindres carres des relevements */
	bool fus_ok; double fus_lat, fus_lon; float fus_err;            /* fusion de toutes les sources */
	char fus_src[48];
} tag_t;
extern tag_t g_tags[MAX_TAGS];
extern int g_sel;
tag_t *tag_selected(void);
tag_t *tag_get(uint8_t id, bool create);
void tags_clear_lines(void);

/* ---------- trajet, carte de chaleur ---------- */
#define MAX_TRACK 2000
extern double g_track[MAX_TRACK][2]; extern int g_ntrack;
#define MAX_HEAT 3000
typedef struct { double lat, lon; uint8_t id; int8_t rssi; } heat_t;
extern heat_t g_heat[MAX_HEAT]; extern int g_nheat;

/* ---------- nids valides ---------- */
#define MAX_NESTS 64
typedef struct { double lat, lon; float err; uint8_t tag; int64_t utc; char src[12]; } nest_t;
extern nest_t g_nests[MAX_NESTS]; extern int g_nnests;
int nest_validate(tag_t *t);                                   /* -> numero du nid (1..), 0 si rien */
int nest_add_ext(uint8_t tag, double lat, double lon, float err, const char *src);

/* ---------- reglages et etat general ---------- */
extern bool g_mute, g_noclic, g_dirty;
extern int g_theme;       /* 0 auto, 1 jour, 2 nuit */
extern int g_ann;         /* annonces : 0 bips + clics, 1 bips, 2 muet */

/* ---------- donnees recues ---------- */
void data_line(char *line);                                    /* une ligne du toit (modifiee sur place) */

/* ---------- estimation (estim.c, port exact de appli/src/calc/estim.ts) ---------- */
typedef struct { double lat, lon; float deg, sig_deg, w; } eline_t;
typedef struct { double lat, lon; float err, w; } epoint_t;
typedef struct { double lat, lon; float r, sig, w; } ering_t;
typedef struct { bool ok; double lat, lon; float err_m; } fres_t;
fres_t est_fuse(const eline_t *L, int nl, const epoint_t *P, int np, const ering_t *R, int nr);
typedef struct { bool ok; float r, sig; int n_used; int tmin; } rtres_t;
#define RT_V_DEF 3.4f
#define RT_P_DEF 55.0f
bool est_roundtrip(const uint16_t *trips_s, int n, float v, float p, rtres_t *out);
void lines_mark_outliers(tag_t *t);
void nest_estimate(tag_t *t);

/* ---------- fusion (fusion.c) ---------- */
void fusion_tick(void);
void fusion_add_point(uint8_t tag, double lat, double lon, float err, const char *src);
int fusion_src_text(tag_t *t, char *b, int len);

/* ---------- nid estime en roulant (pfroute.c) ---------- */
void pfr_frame(uint8_t tag, double lat, double lon, float abs_deg, int q, int rssi);
bool pfr_get(uint8_t tag, double *lat, double *lon, float *err);   /* true = sur (15 trames, 100 m, <= 80 m) */
int pfr_frames(uint8_t tag);
void pfr_reset(void);

/* ---------- ou rouler pour croiser (croiser.c) ---------- */
typedef struct { bool besoin; float trou, dir, dist; double lat, lon; } croise_t;
bool croiser(tag_t *t, croise_t *c);

/* ---------- appats et directions a l'oeil (aller.c, port de appat.ts) ---------- */
#define MAX_BAITS 8
#define MAX_TRIPS 12
typedef struct {
	int id; uint8_t tag; double lat, lon; uint8_t source; int64_t cree_ms;   /* source 0 voiture, 1 main, 2 balise */
	uint16_t trip[MAX_TRIPS]; int16_t trip_dep[MAX_TRIPS], trip_ret[MAX_TRIPS]; int ntrip;
	int ndep, nret; float dep_deg;                                             /* cap moyen (departs + retours) */
	/* suivi (non sauvegarde) */
	uint8_t etat; int maxr; int64_t dernier_fort, depart; bool dep_fait, dep_ok; float dep_cap;
} bait_t;
extern bait_t g_baits[MAX_BAITS]; extern int g_nbaits;
extern float g_rt_v, g_rt_p;
#define MAX_VIS 64
typedef struct { uint8_t tag; double lat, lon; float deg; int64_t t; } vis_t;
extern vis_t g_vis[MAX_VIS]; extern int g_nvis;
int vis_add(uint8_t tag, double lat, double lon, float deg);
void vis_undo(uint8_t tag);
int bait_release(uint8_t tag, double lat, double lon);
void bait_manual(uint8_t tag, int quoi);                       /* 1 parti, 2 revenu */
void bait_frame(uint8_t tag, int best, float abs_deg, int q);  /* trame du tag recue par le toit */
void bait_tick(void);
int bait_active(uint8_t tag);                                  /* indice dans g_baits, -1 si aucun */
int bait_status(uint8_t tag, char *s, int len);
bool bait_next(uint8_t tag, double *lat, double *lon, char *msg, int len);
int bait_sources(uint8_t tag, ering_t *R, int maxr, eline_t *L, int maxl); /* (nr<<8)|nl */
void bait_balise(uint8_t tag, double lat, double lon);         /* nacelle posee en balise a l'appat */
void bait_level_drone(uint8_t tag, int rssi);

/* ---------- drone (drone.c) : nacelle via le dos de l'ecran ---------- */
typedef struct {
	bool fix, balise; double lat, lon; float alt, ground_alt; int sats, batt;
	int64_t last_ms; uint16_t seq;
	int8_t rssi[256]; int64_t rssi_ms[256];
	int best_rssi; double best_lat, best_lon; int target;      /* -1 = le plus fort */
	int lr_rssi; uint32_t rx, lost, recup;
} drone_t;
extern drone_t g_drone; extern bool g_drone_mode; extern char g_drone_msg[96];
/* guidage de la recherche du nid calcule par l'appli (calc/recherche.ts), relaye par le dos de l'ecran :
 *   G,tag,lat,lon,h,rayon,etat,nlat,nlon   (point suivant, hauteur conseillee, rayon du nid a 95 %, etat 0 recherche /
 *   1 verification / 2 nid confirme, nid estime) ; toutes les 3 s environ pendant le guidage */
typedef struct { bool ok; int tag, etat; double lat, lon, nlat, nlon; float h, ray; int64_t ms; } guide_t;
extern guide_t g_guide;
#define MAX_DPTS 4000
typedef struct { double lat, lon; uint8_t id; int8_t rssi; uint8_t h; } dpt_t;   /* id 0 = point de trace sans tag ; h = hauteur (m) */
extern dpt_t g_dpts[MAX_DPTS]; extern int g_ndpts;
typedef struct { bool ok, inside; double lat, lon; float err_m, h; int n; } rest_t;   /* nid d'apres le vol (ajustement du signal en 3D) */
extern rest_t g_dest[256];
typedef struct { bool connected, usb; int pct; int64_t usb_lost_ms, last_ms; } sol_t;
extern sol_t g_sol;
void drone_line(char *line);                                   /* D, d (rattrapee) et P (etat du dos) */
int drone_target(void);
void drone_estimate_tick(void);
void drone_watch(void);
int drone_nest_here(void);
void drone_reset(void);
/* quadrillage */
typedef struct { bool on; double la0, lo0; float size, sp; int nl, nseg; uint8_t done[64][16]; } grid_t;
extern grid_t g_grid;
void grid_start(grid_t *g, double lat, double lon, float size, float sp);
int grid_next(grid_t *g, bool *up);
void grid_point(grid_t *g, int k, float u, double *lat, double *lon);
bool grid_seg_done(grid_t *g, int k, int s);
int grid_cover_pct(grid_t *g);

/* ---------- carte (carte.c) : tuiles IGN sur carte SD ---------- */
void merc(double lat, double lon, int z, double *x, double *y);
double merc_m_per_px(double lat, int z);
#include "lvgl.h"
int carte_fond(lv_color_t *dst, int z, long x0, long y0, int layer);   /* 800 x 480, renvoie le nombre de tuiles trouvees */
void carte_set_night(bool on);
bool carte_sd_ok(void);
extern int carte_manquantes;
void carte_init(void);

/* ---------- carte hors ligne par Wi-Fi (wifi_carte.c) ---------- */
typedef struct { int etat; char msg[160]; } tw_etat_t;      /* etat 0 repos, 1 en cours */
extern tw_etat_t g_tw;
void tw_init(void);
void tw_get_config(char *ssid, int ls, bool *aut, int *r, bool *photo);
void tw_set_options(bool aut, int r, bool photo);
void tw_config(const char *ssid, const char *pass);
bool tw_lancer(double lat, double lon);
void tw_arreter(void);
int tw_estimer(double lat, double lon, int r_km, bool photo);
void tw_auto_tick(double lat, double lon);
bool tw_wifi_on(void);                                             /* partage de connexion du telephone (wifi_carte.c) */
void tw_wifi_off(void);
/* ---------- mise a jour de l'ecran par Wi-Fi (maj_ecran.c) ---------- */
bool maj_ecran_lancer(void);                                       /* false : occupe ou partage non regle (message dans g_tw.msg) */
void maj_ecran_valider(void);                                      /* appele apres 1 min de marche normale : garde la nouvelle version */

/* ---------- sauvegarde (persist.c) ---------- */
int64_t utc_now(void);                                         /* heure UTC (s) d apres le GPS du toit, 0 si inconnue */
void state_save(void);
int diagnostic_ecrire(char *msg, int len);                       /* rapport de diagnostic sur la carte SD */
void state_load(void);
void backup_at_start(void);
void releves_log(const char *line);
void releves_flush(void);
void journal_event(const char *fmt, ...);
int export_gpx_kml(char *msg, int len);
bool sd_ok(void);

/* ---------- alertes sonores (alerts.c) : buzzer sur le connecteur Sensor AD (GPIO6) ---------- */
void alerts_init(void);
void alert_new_tag(uint8_t id);
void alert_level(int rssi);
void alert_beep(int ms);
void alert_arrive(int stage);
void alert_first_tag(uint8_t id);
void alert_lipo(int lvl);                                      /* 1 : <= 15 %, 2 : <= 5 % */
void alert_hot(void);                                          /* drone : nouveau maximum (+3 dB) */
void alert_lost(void);                                         /* drone : liaison perdue en vol */
void alert_ready(void);                                        /* drone : pret au decollage */

/* ---------- Bluetooth (ble_toit.c) ---------- */
void ble_toit_start(void);
int ble_toit_send(const char *cmd);
int ble_sol_send(const char *cmd);
void ble_code_kit(const char *code);
bool ble_code_present(void);
void ble_toit_watch(void);
extern char g_secu_msg[80];

/* ---------- interface et raccord ---------- */
void ui_start(void);
void ui_tick(void);
float sun_elevation(int64_t utc, double lat, double lon);
bool toit_lvgl_lock(int timeout_ms);
void toit_lvgl_unlock(void);
void toit_app_start(void);
void diag_text(char *b, int len);
void ecran_retro(bool on);
