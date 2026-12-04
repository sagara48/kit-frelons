/* Annonces des tags et ordres aux tags (docs/protocoles/radio_et_bus.md, sections 1 et 2). */
#pragma once
#include <stdint.h>
#include <stdbool.h>

#define TAG_CIE 0xFFFF
#define TAG_FORMAT 2

typedef struct {
	uint8_t id, seq, pile, etat, ack, drap;
} tag_trame_t;

#define TAG_ETAT_NUIT     0x80     /* etat : bit 7 = au nid, bits 0-6 = temperature + 40 (0 = inconnue) */
#define TAG_DRAP_CHARGEUR 0x01
#define TAG_DRAP_RECH     0x02
#define TAG_DRAP_PUIS     0x0C     /* bits 2-3 : puissance d'emission du tag, 0 = +8 dBm, 1 = +4 dBm, 2 = 0 dBm */
#define TAG_DRAP_PUIS_POS 2
/* puissance d'emission annoncee par le tag (dBm) */
static inline int tag_puissance(uint8_t drap) { static const int8_t p[4] = { 8, 4, 0, 0 }; return p[(drap & TAG_DRAP_PUIS) >> TAG_DRAP_PUIS_POS]; }
/* niveau recu ramene a +8 dBm d'emission : distances et estimations independantes de la pile du tag */
static inline int tag_niveau_norm(int rssi, uint8_t drap) { return rssi + 8 - tag_puissance(drap); }
/* pile du tag en % (pile ML414H : 2,5 V vide, 3,0 V pleine) */
static inline int tag_pile_pct(uint8_t p) { int mv = (p + 200) * 10, v = (mv - 2500) / 5; return v < 0 ? 0 : v > 100 ? 100 : v; }

/* Cherche une annonce de tag dans des donnees d'annonce BLE (suite de champs longueur/type/valeur). */
bool tag_lire(const uint8_t *ad, int len, tag_trame_t *t);
/* tension de la pile en mV */
static inline int tag_pile_mv(uint8_t p) { return (p + 200) * 10; }

/* loin / pres (tag firmware 4) : trame longue portee une fois sur 2 au lieu d'une sur 10, jusqu'a « pres » ou a l'extinction */
enum { ORDRE_PING = 1, ORDRE_RECH = 2, ORDRE_FIN = 3, ORDRE_OFF = 4, ORDRE_LOIN = 5, ORDRE_PRES = 6 };
/* Prepare les donnees d'annonce d'un ordre (31 octets au plus) ; cle = cle du kit (32 octets) ou NULL. Renvoie la longueur. */
int ordre_annonce(uint8_t *ad, uint8_t tag, uint8_t num, uint8_t ordre, const uint8_t *cle);
bool ordre_lire(const uint8_t *ad, int len, uint8_t *tag, uint8_t *num, uint8_t *ordre, const uint8_t *cle);
