/* Emetteur d'essai : ce qui ne depend pas du materiel (essaye sur ordinateur par firmware/essais/essai_emetteur.c).
 *
 * L'emetteur se presente comme un tag au firmware 6, pile pleine : ses trames annoncent toujours +8 dBm. Les cavaliers
 * ID0 et ID1 retirent 0, 8, 16 ou 28 dB a ce qu'il emet vraiment, comme si on l'eloignait : les recepteurs, qui
 * ramenent les niveaux a la puissance annoncee, affichent donc un niveau plus bas d'autant. */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "tag.h"

#define EMETTEUR_DBM_ANNONCE 8
/* puissance reellement emise (dBm) selon les cavaliers poses sur ID0 et ID1 */
static inline int emetteur_dbm(bool id0, bool id1) { return id1 ? (id0 ? -20 : -8) : (id0 ? 0 : 8); }
static inline int emetteur_attenuation_db(bool id0, bool id1) { return EMETTEUR_DBM_ANNONCE - emetteur_dbm(id0, id1); }
/* valeur du registre de puissance de la radio (octet signe) */
static inline uint32_t emetteur_txpower(int dbm) { return (uint32_t)(uint8_t)(int8_t)dbm; }

/* Scenario « nid » (cavalier ID2) : 3 min dehors, 1 min au nid, en boucle. Le bit « au nid » et le chrono des trames
 * suivent, comme sur un tag qu'on cache et decouvre ; le rythme reste celui du jour (un vrai tag ne ralentit qu'apres
 * une heure dans le noir). */
#define SCENARIO_DEHORS_S 180u
#define SCENARIO_NID_S 60u
static inline bool scenario_au_nid(uint32_t depuis_s) { return depuis_s % (SCENARIO_DEHORS_S + SCENARIO_NID_S) >= SCENARIO_DEHORS_S; }

/* Etat annonce : au nid ou dehors, et chrono (docs/protocoles/radio_et_bus.md, section 1, octets 11 et 12). */
typedef struct { bool scenario, nid; int64_t depart_ms, chg_ms; uint8_t prec; } etat_emetteur_t;
static inline void etat_depart(etat_emetteur_t *e) { e->scenario = false; e->nid = false; e->depart_ms = 0; e->chg_ms = -1; e->prec = 0; }
/* a appeler regulierement (toutes les 2 s) */
static inline void etat_suivre(etat_emetteur_t *e, bool cavalier, int64_t ms)
{
	if (cavalier && !e->scenario) e->depart_ms = ms;                 /* le scenario commence dehors */
	e->scenario = cavalier;
	bool nid = cavalier && scenario_au_nid((uint32_t)((ms - e->depart_ms) / 1000));
	if (nid == e->nid) return;
	e->prec = e->chg_ms >= 0 ? tag_duree_code((uint32_t)((ms - e->chg_ms) / 1000)) : 0;   /* la periode qui finit */
	e->chg_ms = ms; e->nid = nid;
}
static inline uint8_t etat_cours(const etat_emetteur_t *e, int64_t ms)
{
	return e->chg_ms >= 0 ? tag_duree_code((uint32_t)((ms - e->chg_ms) / 1000)) : 0;
}
