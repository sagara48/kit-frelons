/* Annonces des tags et ordres aux tags (docs/protocoles/radio_et_bus.md, sections 1 et 2). */
#pragma once
#include <stdint.h>
#include <stdbool.h>

#define TAG_CIE 0xFFFF
#define TAG_FORMAT 2

typedef struct {
	uint8_t id, seq, pile, etat, ack, drap;
	uint8_t prec, cours;       /* tag firmware 5 : durees codees (tag_duree_s) ; 0 = inconnue ou tag plus ancien */
} tag_trame_t;

/* Chrono du tag (firmware 5, octets 11 et 12 de la trame) : le tag mesure lui-meme ses periodes dans le noir (au nid) et
 * au jour (dehors), meme hors de portee de tout recepteur.
 *   cours : duree ecoulee dans l'etat actuel (bit 7 de l'etat : au nid ou dehors) ;
 *   prec  : duree de la periode precedente, dans l'autre etat (dehors : dernier sejour au nid ; au nid : derniere sortie).
 * Code : 0 = inconnue ; 1 a 150 = secondes ; 151 a 254 = 150 s + 10 s par pas (jusqu'a 1190 s) ; 255 = davantage. */
static inline uint8_t tag_duree_code(uint32_t s)
{
	if (s < 1) return 1;
	if (s <= 150) return (uint8_t)s;
	uint32_t c = 150 + (s - 150 + 5) / 10;
	return c > 255 ? 255 : (uint8_t)c;
}
static inline int tag_duree_s(uint8_t c) { return c == 0 ? -1 : c <= 150 ? c : 150 + (c - 150) * 10; }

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
/* les trois champs d'un ordre, sans verifier sa signature : pour savoir si le calcul vaut la peine (tag) */
bool ordre_entete(const uint8_t *ad, int len, uint8_t *tag, uint8_t *num, uint8_t *ordre);
bool ordre_lire(const uint8_t *ad, int len, uint8_t *tag, uint8_t *num, uint8_t *ordre, const uint8_t *cle);
