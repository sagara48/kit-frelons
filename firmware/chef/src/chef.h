/* Chef du toit : declarations communes. Protocole des lignes : appli/src/proto/toit.ts (reference). */
#pragma once
#include <zephyr/kernel.h>
#include <stdint.h>
#include <stdbool.h>
#include "tag.h"
#include "lien.h"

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
	/* diagramme mesure de chaque voie (etalonnage), par secteur de 10 deg autour de son axe, en demi-dB ; pat_ok = utilise */
	int8_t pat[NV][36]; bool pat_ok;
} cfg_t;
extern cfg_t g_cfg;
void cfg_init(void);
void cfg_save(void);

/* ---------- liaison Bluetooth (lien.c) ---------- */
void lien_commande(const char *ligne);       /* commandes.c (lien_printf, lien_connecte : commun/lien.h) */

/* ---------- GPS (gps.c) ---------- */
typedef struct { bool fix; int sats; double lat, lon; float cap, kmh; int64_t utc; int64_t utc_ms; int64_t vu_ms; } gps_t;
extern gps_t g_gps;
void gps_init(void);
int64_t gps_utc(void);                       /* secondes UTC courantes (0 si inconnues) */
bool gps_position_a(int64_t t_ms, double *lat, double *lon, float *cap, float *kmh);   /* position a un instant */

/* ---------- cap a l'arret par gyroscope facultatif (imu.c) ---------- */
bool imu_presente(void);
float cap_voiture(int *source);              /* deg, -1 inconnu ; source : 0 GPS, 1 gyroscope, 2 marche arriere */

/* ---------- voies (voies.c) ---------- */
typedef struct { uint8_t tag; int8_t max, moy; uint8_t n, seq, etat, pile; uint8_t prec, cours; /* chrono du tag, entendu par l'omni seulement (le bus des voies ne le porte pas) */ } mes_t;
typedef struct { uint8_t n; mes_t m[12]; } rapport_t;
extern uint8_t g_voies_ok;                   /* masque des voies qui repondent */
extern uint8_t g_voie_fw[NV], g_voie_proto[NV];
extern uint16_t g_voie_rst[NV];             /* cause du dernier redemarrage de chaque voie (masque hwinfo) */
void voies_init(void);
void voies_sync(void);                       /* impulsion SYNC (debut d'une fenetre) */
/* rapports de la fenetre qui vient de se fermer ; ceux de la longue portee ne sont lus qu'avec ECOUTE_CODEE. Relance
 * aussi les 4 voies par RST quand l'une est muette ou que le bus est bloque (secours.h). */
void voies_lire(rapport_t r[NV], rapport_t lp[NV]);
void voies_info(void);
bool voies_a_relire(void);                   /* une voie vient d'apparaitre : appeler voies_info sans attendre */
int voies_maj(void);                         /* commande de mise a jour aux 4 voies ; suspend les relances 15 min */
void voies_reset(void);
/* ecoute de la PHY codee seule (voies de protocole 3 au moins) et canal d'annonce (protocole 4, 0 = les trois) : les
 * voies de protocole 5 les appliquent a l'impulsion SYNC suivante, toutes ensemble */
void voies_ecoute(bool loin);
bool voies_canal(uint8_t canal);
bool voies_ecoute_possible(void);            /* toutes les voies presentes savent changer d'ecoute */

/* ---------- radio du chef : voie omni et ordres aux tags (omni.c) ---------- */
void omni_init(void);
void omni_fenetre(rapport_t *r, rapport_t *lp);       /* bascule de fenetre */
/* ecoute des tags (commun/include/ecoute.h) : canal et format decides ici pour l'omni et les 4 voies ensemble */
#include "ecoute.h"
extern ecoute_t g_ecoute;
void ecoute_chef_tick(void);                          /* a chaque fenetre : annonce aux voies le canal et le format suivants */
void omni_top(void);                                  /* juste apres l'impulsion SYNC : l'omni les prend en meme temps qu'elles */
uint8_t ecoute_canal_fixe(int canal);                 /* essai du canal unique : 37 a 39, 0 = les trois ; autre valeur : rien ne change. Renvoie le canal fixe */
int ordre_lancer(uint8_t tag, uint8_t ordre);         /* 0 : parti, -1 : occupe */
void ordre_tick(void);
void nid_diffuser(double lat, double lon, float err, uint8_t tag);

/* ---------- releves (releve.c) ---------- */
void releve_fenetre(rapport_t r[NV + 1], rapport_t lp[NV + 1]);
float angle_relatif(const float r[NV], float *q);     /* -1 si impossible ; avec les reglages en service */
float angle_relatif_avec(const cfg_t *c, const float r[NV], float *q);   /* avec d'autres reglages (etalonnage) */
float diag(const cfg_t *c, int voie, float e);         /* niveau relatif d'une voie a e deg de son axe (modele ou diagramme mesure) */
float modele_panneau(float e, float beam);
extern bool g_brut;
extern uint32_t g_n_releves_session;

/* ---------- etalonnage (calib.c) ---------- */
void calib_pos(void);
int calib_debut(uint8_t tag);
void calib_mesure(uint8_t tag, const float r[NV], double lat, double lon, float cap);   /* position et route de l'instant de la mesure */
void calib_fin(void);
bool calib_calculer(cfg_t *c, int n, float *err, float *err_diag);   /* le calcul seul, sur la copie c des reglages */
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
extern uint16_t g_cause_rst;
const char *version_fw(void);
extern struct k_mutex g_verrou;              /* boucle des fenetres <-> commandes */
