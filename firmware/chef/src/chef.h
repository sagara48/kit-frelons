/* Chef du toit : declarations communes. Protocole des lignes : appli/src/proto/toit.ts (reference). */
#pragma once
#include <zephyr/kernel.h>
#include <stdint.h>
#include <stdbool.h>
#include "tag.h"

#define PROTO_TOIT 1
#define NV 4                     /* voies directives AV, DR, AR, GA ; indice 4 = omni (le chef) */
#define FENETRE_MS 200
#define MAX_TAGS 16

/* ---------- reglages (gardes en memoire) ---------- */
typedef struct {
	float fwd;                   /* orientation de la voie AV par rapport a l'avant de la voiture (deg) */
	float beam;                  /* ouverture a -3 dB des panneaux (deg) */
	float gain[NV];              /* correction de chaque voie (dB) */
	float vmin;                  /* vitesse mini pour faire confiance au cap GPS (km/h) */
	int auto_min;                /* extinction apres coupure du contact (min), 0 = jamais */
	uint8_t cle[32]; bool cle_ok;
	uint32_t n_releves;
} cfg_t;
extern cfg_t g_cfg;
void cfg_init(void);
void cfg_save(void);

/* ---------- liaison Bluetooth (lien.c) ---------- */
void lien_init(void);
void lien_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));   /* une ligne vers l'appli/l'ecran */
bool lien_connecte(void);
void lien_commande(const char *ligne);       /* commandes.c */

/* ---------- GPS (gps.c) ---------- */
typedef struct { bool fix; int sats; double lat, lon; float cap, kmh; int64_t utc; int64_t utc_ms; int64_t vu_ms; } gps_t;
extern gps_t g_gps;
void gps_init(void);
int64_t gps_utc(void);                       /* secondes UTC courantes (0 si inconnues) */

/* ---------- voies (voies.c) ---------- */
typedef struct { uint8_t tag; int8_t max, moy; uint8_t n, seq, etat, pile; } mes_t;
typedef struct { uint8_t n; mes_t m[12]; } rapport_t;
extern uint8_t g_voies_ok;                   /* masque des voies qui repondent */
extern uint8_t g_voie_fw[NV], g_voie_rst[NV];
void voies_init(void);
void voies_sync(void);                       /* impulsion SYNC (debut d'une fenetre) */
void voies_lire(rapport_t r[NV], rapport_t lp[NV]);   /* rapports de la fenetre qui vient de se fermer */
void voies_info(void);
int voies_maj(void);
void voies_reset(void);

/* ---------- radio du chef : voie omni et ordres aux tags (omni.c) ---------- */
void omni_init(void);
void omni_fenetre(rapport_t *r, rapport_t *lp);       /* bascule de fenetre */
int ordre_lancer(uint8_t tag, uint8_t ordre);         /* 0 : parti, -1 : occupe */
void ordre_tick(void);
void nid_diffuser(double lat, double lon, float err, uint8_t tag);

/* ---------- releves (releve.c) ---------- */
void releve_fenetre(rapport_t r[NV + 1], rapport_t lp[NV + 1]);
float angle_relatif(const float r[NV], float *q);     /* -1 si impossible */
extern bool g_brut;
extern uint32_t g_n_releves_session;

/* ---------- etalonnage (calib.c) ---------- */
void calib_pos(void);
int calib_debut(uint8_t tag);
void calib_mesure(uint8_t tag, const float r[NV]);
void calib_fin(void);
int calib_n(void);                           /* -1 si pas en cours */

/* ---------- energie (energie.c) ---------- */
typedef struct { float vbat; int pct; bool charge, usb; } energie_t;
extern energie_t g_en;
void energie_init(void);
void energie_tick(void);
void energie_eteindre(void);

/* ---------- boite noire (boite.c) ---------- */
void boite_init(void);
void boite_ecrire(const char *ligne, int64_t utc);
void boite_relire(int64_t depuis);

/* ---------- divers ---------- */
extern uint8_t g_cause_rst;
extern bool g_maj_permise;
const char *version_fw(void);
extern struct k_mutex g_verrou;              /* boucle des fenetres <-> commandes */
