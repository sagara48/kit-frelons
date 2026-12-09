/* Portatif (RX-Frelons) : declarations communes. Protocole : appli/src/proto/portatif.ts (reference), lignes JSON. */
#pragma once
#include <zephyr/kernel.h>
#include <stdint.h>
#include <stdbool.h>
#include "tag.h"
#include "lien.h"

#define PROTO_PORTATIF 1
#define NT 24                        /* tags suivis en memoire */

/* ---------- reglages (gardes en memoire) ---------- */
typedef struct {
	int8_t p1m[256];                 /* niveau a 1 m de chaque tag (dBm), 0 = inconnu */
	float nexp;                      /* exposant du terrain (affaiblissement) */
	float rf_gain[3];                /* correction de chaque voie RF (dB) : preampli, direct, attenuateur */
	bool rf_ok;                      /* rf_gain mesure par « rfcal » (sinon valeurs d'usine) */
	int16_t mag_min[3], mag_max[3];  /* etalonnage de la boussole */
	bool mag_ok;
	uint8_t lna_mode;                /* 0 auto, 1 marche, 2 arret, 3 attenue */
	bool gps_ext, son;
	int16_t tag;                     /* tag suivi, -1 aucun */
	uint8_t cle[32]; bool cle_ok;
	double voit_lat, voit_lon;       /* voiture garee (0 : inconnue) */
	uint32_t voit_utc;               /* heure ou elle a ete notee (s UTC, 0 inconnue) */
	/* 0 : antenne directive d'origine ; 1 : parabole grillagee de 24 dBi (tour.c). Loge dans les octets libres de la
	 * fin de la structure : sa taille ne change pas, les reglages gardes par un firmware plus ancien restent lus. */
	uint8_t antenne;
} cfg_t;
extern cfg_t g_cfg;
void cfg_init(void);
void cfg_save(void);              /* differe de quelques secondes (usure de la memoire) */
void cfg_flush(void);             /* ecrit tout de suite ce qui attend (avant l'extinction) */
/* Points de relevement (tour.c), gardes dans les reglages pour survivre a une extinction, un changement d'accu ou un
 * redemarrage : position du tour, direction du tag, precision de cette direction ; tag suivi et heure du dernier point. */
typedef struct { double lat, lon; float brg, sig; } point_t;
typedef struct { uint8_t n, tag; uint8_t libre[2]; uint32_t utc; point_t p[16]; } points_t;
void points_ecrire(const points_t *p);    /* ecrits peu apres, hors de la boucle principale ; *p doit rester en place */
const points_t *points_gardes(void);      /* ceux qui ont ete relus au demarrage ; NULL s'il n'y en a pas */

/* ---------- GPS (gps.c) ---------- */
typedef struct { bool fix; int sats; double lat, lon; float cap, kmh, hdop; int64_t utc, utc_ms, vu_ms; } gps_t;
extern gps_t g_gps;
void gps_init(void);
void gps_antenne(bool ext);
int64_t gps_utc(void);            /* secondes UTC (GPS, sinon horloge) ; 0 si inconnues */
bool gps_frais(void);

/* ---------- capteurs I2C (capteurs.c) : boussole, horloge, jauge ---------- */
extern float g_cap;               /* cap de l'antenne (deg, nord magnetique corrige), -1 inconnu */
extern uint8_t g_cmp;             /* 0 bonne, 1 perturbee, 2 pas etalonnee */
extern int g_bat;                 /* % */
extern float g_vbat;
extern bool g_charge;
void capteurs_init(void);
void capteurs_tick(void);         /* 20 Hz */
void capteurs_arret(void);        /* avant l'extinction : boussole au repos */
void cmpcal_debut(void);
bool cmpcal_actif(void);
int64_t rtc_utc(void);
void rtc_regler(int64_t utc);

/* ---------- radio (radio.c) : reception des tags, voie RF ---------- */
typedef struct {
	uint8_t id, seq, etat, pile, drap;
	uint8_t prec, cours;          /* chrono du tag (firmware 5), durees codees (tag.h) ; 0 = inconnu */
	int8_t brut;                  /* dernier niveau recu (dBm) */
	float lisse;                  /* niveau corrige de la voie RF, lisse */
	float tendance;               /* dB/s */
	int64_t vu;                   /* ms */
	uint8_t voie;                 /* voie RF de la derniere trame */
	bool chg_annonce;
	/* trame en cours de regroupement : une trame part sur 3 canaux, on garde la meilleure reception (120 ms) */
	bool p_actif; uint8_t p_seq, p_voie; int8_t p_brut; float p_niv; int64_t p_ms; bool p_lp;
	/* filtre de Kalman du niveau : covariance (niveau, tendance) */
	float k00, k01, k11;
} tagv_t;
extern tagv_t g_tags[NT];
extern uint8_t g_voie;            /* voie RF actuelle : 0 preampli, 1 direct, 2 attenuateur */
extern bool g_brut;
void radio_init(void);
void radio_arret(void);           /* avant l'extinction : ecoute et diffusions arretees, preampli coupe */
extern int8_t g_toit_rssi;        /* niveau du toit (annonce TOIT-Frelons) entendu, -128 si pas entendu depuis 3 s */
void radio_tick(void);            /* 10 Hz */
tagv_t *tag_trouver(int id);
float tag_age(const tagv_t *t);   /* s */
void rf_mode(uint8_t m);
void rfcal_debut(void);
int ordre_lancer(uint8_t tag, uint8_t ordre);
void ordre_tick(void);
extern double g_nid_fn_lat, g_nid_fn_lon; extern int g_nid_fn_tag;   /* dernier nid recu du toit (FN) */
void fp_diffuser(uint8_t tag, double lat, double lon, float err);
/* appele par radio.c a chaque trame du tag suivi */
void trame_suivie(const tagv_t *t, float niveau);

/* ---------- tour sur soi-meme et points (tour.c) ---------- */
typedef struct { bool actif, ok; int pct; float brg, ctr; int n; float sig; } tour_t;   /* sig : precision de la direction (deg), -1 inconnue */
extern tour_t g_tour;
void tour_init(void);             /* au demarrage : points de relevement gardes, a reprendre */
void tour_points_tick(void);      /* 1 Hz : les reprend des que l'heure est connue */
void tour_debut(void);
void tour_tick(void);             /* 10 Hz */
void tour_trame(float niveau);
int tour_fixer(void);             /* garde le releve (position + direction) ; -1 si impossible */
void tour_effacer(void);
void antenne_choisir(int a);      /* 0 : antenne directive d'origine ; 1 : parabole grillagee de 24 dBi */
void tour_renvoyer(void);
int tour_nfix(void);
bool tour_nid(double *lat, double *lon, float *err);

/* ---------- estimation en marchant (est.c) ---------- */
typedef struct { bool ok; double lat, lon; float err; int n; float marche; } est_t;
extern est_t g_est;
void est_raz(void);
void est_mesure(double lat, double lon, float niveau, float p1m, uint8_t seq);   /* seq : compteur de la trame */
float est_part(void);             /* trames recues par groupe emis, -1 si inconnu (essais) */
/* trames que le portatif recoit par groupe emis quand le signal est fort : il ecoute un canal a la fois, 60 ms chacun,
 * et radio.c regroupe les receptions d'un meme groupe a moins de 120 ms. Tag au rythme normal, et tag en recherche a
 * cadence double (4 groupes par seconde). essai_portatif.c les recalcule d'apres le plan du tag (tag/src/logique.h). */
#define EST_PAR_GROUPE 1.0f
#define EST_PAR_GROUPE_RAPIDE 0.62f
void est_tick(void);              /* 1 Hz */
void est_pas(void);               /* 10 Hz : reconstruction de la grille, une mesure gardee a la fois */

/* ---------- carte et navigation (carte.c) ---------- */
typedef struct { int32_t lat, lon; uint32_t utc; int8_t rssi; uint8_t tag; bool env; } pas_t;
void pas_ajouter(uint8_t tag, double lat, double lon, float rssi);
int pas_n(void);
const pas_t *pas_get(int i);
void pas_renvoyer(void);
typedef struct { int32_t lat, lon; int8_t rssi; } mini_t;
void mini_ajouter(double lat, double lon, float rssi);
int mini_n(void);
const mini_t *mini_get(int i);
void mini_effacer(void);
extern bool g_cible; extern double g_cible_lat, g_cible_lon; extern char g_cible_nom[20];
void cible_poser(double lat, double lon, const char *nom);
void cible_off(void);
float distance_m(double la1, double lo1, double la2, double lo2);
float cap_vers(double la1, double lo1, double la2, double lo2);

/* ---------- etalonnage d'un tag a 1 m (commandes.c) ---------- */
void etal_trame(uint8_t id, float niveau);

/* ---------- sorties : son, vibreur, voyant, ecran (io.c, ui.c) ---------- */
void io_init(void);
void io_tick(void);               /* 20 Hz : boutons, bips, vibreur, retroeclairage */
void bip(int hz, int ms);
void vibrer(int ms);
extern bool g_poche;
void poche(bool on);
void ui_init(void);
void ui_tick(void);               /* 10 Hz */
void ui_page_suivante(void);
void ui_message(const char *txt, int ms);
extern bool g_menu; extern int g_menu_i; extern const int NMENU;
void led_eclair(void);
enum { PAGE_PISTE, PAGE_TOUR, PAGE_NAV, PAGE_CARTE, NPAGES };
extern int g_page;

/* ---------- commandes, lignes vers l'appli (commandes.c) ---------- */
void commande(const char *ligne);
void ligne_st(void);
void ligne_ver(void);
void annoncer_connexion(void);
void voiture_ici(void);           /* note la voiture a la position actuelle (SW2 tenu 3 s) */
void voiture_auto(void);          /* idem, quand le toit est entendu tout pres (radio.c) */

/* ---------- divers ---------- */
extern uint16_t g_cause_rst;
const char *version_fw(void);
void eteindre(void);              /* demande l'extinction (de n'importe quel fil) : la boucle principale l'execute */
bool extinction_demandee(void);
void extinction(void);            /* boucle principale seulement ; ne revient pas */
void chien(void);                 /* recharge le chien de garde (attentes longues) */
float niveau_dist(float niveau, float p1m);    /* distance estimee (m) ; -1 si p1m inconnu */
static inline float ecart_deg(float a, float b) { float d = a - b; while (d > 180) d -= 360; while (d < -180) d += 360; return d; }
extern struct k_mutex g_verrou;
