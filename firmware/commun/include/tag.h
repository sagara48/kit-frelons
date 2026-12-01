/* Annonces des tags et ordres aux tags (docs/protocoles/radio_et_bus.md, sections 1 et 2). */
#pragma once
#include <stdint.h>
#include <stdbool.h>

#define TAG_CIE 0xFFFF
#define TAG_FORMAT 2

typedef struct {
	uint8_t id, seq, pile, etat, ack;
} tag_trame_t;

#define TAG_ETAT_NUIT     0x01
#define TAG_ETAT_CHARGEUR 0x02
#define TAG_ETAT_RECH     0x04

/* Cherche une annonce de tag dans des donnees d'annonce BLE (suite de champs longueur/type/valeur). */
bool tag_lire(const uint8_t *ad, int len, tag_trame_t *t);
/* tension de la pile en mV */
static inline int tag_pile_mv(uint8_t p) { return (p + 200) * 10; }

enum { ORDRE_PING = 1, ORDRE_RECH = 2, ORDRE_FIN = 3, ORDRE_OFF = 4 };
/* Prepare les donnees d'annonce d'un ordre (31 octets au plus) ; cle = cle du kit (32 octets) ou NULL. Renvoie la longueur. */
int ordre_annonce(uint8_t *ad, uint8_t tag, uint8_t num, uint8_t ordre, const uint8_t *cle);
bool ordre_lire(const uint8_t *ad, int len, uint8_t *tag, uint8_t *num, uint8_t *ordre, const uint8_t *cle);
