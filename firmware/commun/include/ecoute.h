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
	bool veut = e->loin, fort = e->fort;
	e->fort = false;
	if (!e->loin) { if ((int32_t)(t - e->dernier_1m) >= (int32_t)ECOUTE_SANS_1M_MS && t - e->depuis >= ECOUTE_SANS_1M_MS) veut = true; }   /* ecart signe : une trame recue pendant ce calcul porte une heure plus recente que t */
	else if (fort || t - e->depuis >= ECOUTE_LOIN_MAX_MS) veut = false;
	if (veut == e->loin) return false;
	e->loin = veut; e->depuis = t;
	if (!veut) e->dernier_1m = t;                          /* l'ecoute double a ses 10 s pour entendre du 1M */
	return true;
}
