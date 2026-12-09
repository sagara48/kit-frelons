/* Ecoute des tags par un recepteur : a deux formats (1M et PHY codee), la radio partage son temps et manque environ une
 * trame longue portee sur deux. Quand plus aucun tag n'arrive en 1M, le recepteur n'ecoute plus que la PHY codee
 * (ecoute « loin ») : toutes les trames longue portee sont alors recues, et sur le toit les 4 voies entendent la meme
 * trame, ce qui permet un relevement.
 * Retour a l'ecoute double : une trame codee forte (le tag est assez pres pour le 1M), ou 60 s d'ecoute « loin »
 * (un tag d'avant le firmware 3 n'emet qu'en 1M : il ne doit pas rester invisible). L'ecoute double dure 10 s au moins.
 * Temps en millisecondes sur 32 bits (ecriture atomique : la reception et la boucle principale sont deux fils). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* PHY codee : le tag V4.2 ne peut pas l'emettre sur sa pile (docs/ETUDE_RADIO_TAG.md, section 1) et son firmware 6
 * n'en envoie plus. Par defaut les recepteurs n'ecoutent donc que le 1M, en continu : ils ne passent plus la moitie de
 * leur temps, ni des minutes entieres, sur un format que personne n'emet. Avec ECOUTE_CODEE a 1 on retrouve l'ecoute a
 * deux formats et l'ecoute « loin » decrites ci-dessus (tags des firmwares 3 a 5 sur alimentation, futur tag). */
#ifndef ECOUTE_CODEE
#define ECOUTE_CODEE 0
#endif

#define ECOUTE_SANS_1M_MS 10000u
#define ECOUTE_LOIN_MAX_MS 60000u
#define ECOUTE_FORT_DBM (-85)

typedef struct { volatile bool loin, fort; volatile uint32_t dernier_1m, depuis; } ecoute_t;

static inline void ecoute_init(ecoute_t *e, uint32_t t) { e->loin = false; e->fort = false; e->dernier_1m = t; e->depuis = t; }
/* a chaque trame de tag recue */
static inline void ecoute_trame(ecoute_t *e, bool codee, int rssi, uint32_t t)
{
	if (!codee) e->dernier_1m = t;
	else if (rssi >= ECOUTE_FORT_DBM) e->fort = true;
}
/* regulierement (boucle principale) : renvoie true quand l'ecoute doit changer (e->loin dit laquelle) */
static inline bool ecoute_tick(ecoute_t *e, uint32_t t)
{
	if (!ECOUTE_CODEE) return false;                        /* 1M seul : l'ecoute ne change jamais */
	bool veut = e->loin, fort = e->fort;
	e->fort = false;
	if (!e->loin) { if ((int32_t)(t - e->dernier_1m) >= (int32_t)ECOUTE_SANS_1M_MS && t - e->depuis >= ECOUTE_SANS_1M_MS) veut = true; }   /* ecart signe : une trame recue pendant ce calcul porte une heure plus recente que t */
	else if (fort || t - e->depuis >= ECOUTE_LOIN_MAX_MS) veut = false;
	if (veut == e->loin) return false;
	e->loin = veut; e->depuis = t;
	if (!veut) e->dernier_1m = t;                          /* l'ecoute double a ses 10 s pour entendre du 1M */
	return true;
}

/* ---------- canal d'annonce impose (toit : l'omni et les 4 voies sur le meme canal, change chaque seconde) ---------- */
/* canal suivant : 37, 38, 39, 37... (0 ou une valeur inconnue : 37) */
static inline uint8_t ecoute_canal_suivant(uint8_t canal) { return canal >= 37 && canal < 39 ? (uint8_t)(canal + 1) : 37; }
/* canal de la seconde suivante : le canal fixe s'il y en a un (essai du canal unique, 37 a 39), sinon le suivant */
static inline uint8_t ecoute_canal_a_prendre(uint8_t fixe, uint8_t actuel) { return fixe >= 37 && fixe <= 39 ? fixe : ecoute_canal_suivant(actuel); }
/* carte des canaux d'ecoute du controleur Nordic (5 octets, un bit par canal) : le canal impose (37 a 39), ou les
 * trois canaux d'annonce a tour de role (0) */
static inline void ecoute_carte_canaux(uint8_t canal, uint8_t carte[5])
{
	carte[0] = carte[1] = carte[2] = carte[3] = 0xFF;
	carte[4] = canal >= 37 && canal <= 39 ? (uint8_t)(0x1F | (1u << (canal - 32))) : 0xFF;
}

#ifdef CONFIG_BT
/* firmwares : reglages de bt_le_scan_start() pour l'ecoute voulue. En 1M seul, la fenetre occupe tout l'intervalle. */
#include <zephyr/bluetooth/bluetooth.h>
#define ECOUTE_OPTIONS_DEPART (ECOUTE_CODEE ? BT_LE_SCAN_OPT_CODED : BT_LE_SCAN_OPT_NONE)
#define ECOUTE_FENETRE (ECOUTE_CODEE ? 0x0050 : 0x0060)
static inline uint32_t ecoute_options(bool loin)
{
	return ECOUTE_CODEE ? (BT_LE_SCAN_OPT_CODED | (loin ? BT_LE_SCAN_OPT_NO_1M : 0)) : BT_LE_SCAN_OPT_NONE;
}
#endif
