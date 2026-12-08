/* Ecoute des tags par un recepteur (toit, portatif, nacelle).
 *
 * Reglage « 1M seul » (par defaut, ecoute_regler) : le recepteur n'ecoute que le format 1M, sans interruption. C'est
 * le reglage des tags qui n'emettent pas en PHY codee (tag d'essai, firmware 6).
 * Sur le toit, le chef impose en plus le canal d'annonce a l'omni et aux 4 voies et en change chaque seconde (37, 38,
 * 39), dans les deux reglages : toutes les antennes mesurent alors la meme copie de chaque trame. Le portatif et la
 * nacelle laissent le controleur changer de canal a chaque intervalle d'ecoute : pour un recepteur seul, imposer le
 * canal n'apporte presque rien (outils/ecoute_recepteurs.py).
 *
 * Reglage « automatique » (tags qui emettent aussi en PHY codee, firmwares 3 a 5) : a deux formats (1M et PHY codee),
 * la radio partage son temps entre les deux et manque environ une trame sur deux, dans chaque format. Quand plus aucun
 * tag n'arrive en 1M, le recepteur n'ecoute plus que la PHY codee (ecoute « loin ») : toutes les trames longue portee
 * sont alors recues, et sur le toit les 4 voies entendent la meme trame, ce qui permet un relevement.
 * Retour a l'ecoute double : une trame codee forte (le tag est assez pres pour le 1M), ou 60 s d'ecoute « loin »
 * (un tag d'avant le firmware 3 n'emet qu'en 1M : il ne doit pas rester invisible). L'ecoute double dure 10 s au moins.
 * Un tag sans PHY codee est donc inaudible jusqu'a 60 s de suite avec ce reglage : il est fait pour les autres.
 *
 * Temps en millisecondes sur 32 bits (ecriture atomique : la reception et la boucle principale sont deux fils). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define ECOUTE_SANS_1M_MS 10000u
#define ECOUTE_LOIN_MAX_MS 60000u
#define ECOUTE_FORT_DBM (-85)

/* format ecoute en ce moment (ecoute_format) ; ce sont aussi les valeurs du reglage garde : 0 = 1M seul, 1 = automatique */
enum { ECOUTE_1M = 0, ECOUTE_DOUBLE = 1, ECOUTE_CODEE = 2 };

typedef struct { volatile bool autom, loin, fort; volatile uint32_t dernier_1m, depuis; } ecoute_t;

/* au demarrage : 1M seul */
static inline void ecoute_init(ecoute_t *e, uint32_t t) { e->autom = false; e->loin = false; e->fort = false; e->dernier_1m = t; e->depuis = t; }
/* choix du reglage (autom : ecoute double et « loin ») ; renvoie true si l'ecoute doit etre relancee */
static inline bool ecoute_regler(ecoute_t *e, bool autom, uint32_t t)
{
	if (e->autom == autom) return false;
	e->autom = autom; e->loin = false; e->fort = false; e->dernier_1m = t; e->depuis = t;
	return true;
}
/* format a ecouter : ECOUTE_1M, ECOUTE_DOUBLE ou ECOUTE_CODEE */
static inline int ecoute_format(const ecoute_t *e) { return !e->autom ? ECOUTE_1M : e->loin ? ECOUTE_CODEE : ECOUTE_DOUBLE; }
/* a chaque trame de tag recue */
static inline void ecoute_trame(ecoute_t *e, bool codee, int rssi, uint32_t t)
{
	if (!codee) e->dernier_1m = t;
	else if (rssi >= ECOUTE_FORT_DBM) e->fort = true;
}
/* regulierement (boucle principale) : renvoie true quand l'ecoute doit changer (ecoute_format dit laquelle).
 * En 1M seul, rien ne change jamais. */
static inline bool ecoute_tick(ecoute_t *e, uint32_t t)
{
	bool veut = e->loin, fort = e->fort;
	e->fort = false;
	if (!e->autom) return false;
	if (!e->loin) { if ((int32_t)(t - e->dernier_1m) >= (int32_t)ECOUTE_SANS_1M_MS && t - e->depuis >= ECOUTE_SANS_1M_MS) veut = true; }   /* ecart signe : une trame recue pendant ce calcul porte une heure plus recente que t */
	else if (fort || t - e->depuis >= ECOUTE_LOIN_MAX_MS) veut = false;
	if (veut == e->loin) return false;
	e->loin = veut; e->depuis = t;
	if (!veut) e->dernier_1m = t;                          /* l'ecoute double a ses 10 s pour entendre du 1M */
	return true;
}

/* ---------- canal d'annonce impose (toit) ---------- */
/* canal suivant : 37, 38, 39, 37... (0 ou une valeur inconnue : 37) */
static inline uint8_t ecoute_canal_suivant(uint8_t canal) { return canal >= 37 && canal < 39 ? (uint8_t)(canal + 1) : 37; }
/* carte des canaux d'ecoute du controleur Nordic (5 octets, un bit par canal) : le canal impose (37 a 39), ou les
 * trois canaux d'annonce a tour de role (0) */
static inline void ecoute_carte_canaux(uint8_t canal, uint8_t carte[5])
{
	carte[0] = carte[1] = carte[2] = carte[3] = 0xFF;
	carte[4] = canal >= 37 && canal <= 39 ? (uint8_t)(0x1F | (1u << (canal - 32))) : 0xFF;
}
