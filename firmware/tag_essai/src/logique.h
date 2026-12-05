/* Tag d'essai : ce qui ne depend pas du materiel (essaye sur ordinateur par firmware/essais/essai_tag_essai.c). */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

/* ---------- trame Bluetooth : paquet d'annonce non connectable (ADV_NONCONN_IND) ----------
 * En memoire pour la radio : en-tete (1 octet), longueur (1 octet), puis adresse du tag (6) et donnees (15). */
#define TRAME_PDU 23
static inline int trame_pdu(uint8_t pdu[TRAME_PDU], const uint8_t adr[6], const uint8_t mfr[13])
{
	pdu[0] = 0x42;                 /* type 2 = annonce non connectable ; bit 6 = adresse aleatoire */
	pdu[1] = 6 + 2 + 13;           /* ce qui suit : adresse + champ « donnees du fabricant » */
	memcpy(pdu + 2, adr, 6);
	pdu[8] = 1 + 13;               /* champ : longueur, type 0xFF, 13 octets (docs/protocoles/radio_et_bus.md, section 1) */
	pdu[9] = 0xFF;
	memcpy(pdu + 10, mfr, 13);
	return TRAME_PDU;
}
/* adresse aleatoire statique tiree de l'identifiant d'usine de la puce (FICR DEVICEADDR), comme le fait Zephyr */
static inline void trame_adresse(uint8_t adr[6], uint32_t bas, uint32_t haut)
{
	adr[0] = (uint8_t)bas; adr[1] = (uint8_t)(bas >> 8); adr[2] = (uint8_t)(bas >> 16); adr[3] = (uint8_t)(bas >> 24);
	adr[4] = (uint8_t)haut; adr[5] = (uint8_t)(haut >> 8) | 0xC0;
}

/* ---------- cycle de 500 ms en 6 pas ----------
 * pas 0 : trame sur le canal 37 ; 1 : rafale de porteuse ; 2 : trame sur le 38 ; 4 : trame sur le 39 ; 3 et 5 : rien.
 * Les trois trames d'un cycle portent le meme compteur : un recepteur les voit comme avant (une trame toutes les
 * 500 ms sur chaque canal), mais le tag n'emet jamais plus d'un paquet a la fois et la pile recharge les
 * condensateurs pendant les 83 ms qui separent deux emissions. */
enum { PAS_RIEN, PAS_TRAME, PAS_RAFALE };
#define PAS_PAR_CYCLE 6
static inline int pas_action(int pas, int *canal)
{
	switch (pas) {
	case 0: *canal = 37; return PAS_TRAME;
	case 1: return PAS_RAFALE;
	case 2: *canal = 38; return PAS_TRAME;
	case 4: *canal = 39; return PAS_TRAME;
	default: return PAS_RIEN;
	}
}
/* instant du pas depuis le debut du cycle, en tics d'horloge : le cycle dure exactement tics_par_cycle */
static inline uint32_t pas_tics(int pas, uint32_t tics_par_cycle) { return (uint32_t)(((uint64_t)tics_par_cycle * (uint32_t)pas) / PAS_PAR_CYCLE); }
/* frequence radio (MHz) d'un canal d'annonce */
static inline int canal_mhz(int canal) { return canal == 37 ? 2402 : canal == 38 ? 2426 : 2480; }
/* frequence de la rafale de porteuse (MHz) : 2476, 2477 ou 2478 selon le numero du tag */
static inline int rafale_mhz(uint8_t id) { return 2476 + id % 3; }

/* ---------- puissance d'emission : niveau 0 = +8 dBm, 1 = +4 dBm, 2 = 0 dBm ----------
 * Le comparateur d'alimentation surveille VDD pendant chaque emission. Un creux sous la garde : on baisse d'un cran
 * tout de suite. Une minute sans creux et une pile assez haute au repos : on remonte d'un cran. */
#define PUIS_CALME 480             /* emissions sans creux avant de remonter (4 par cycle, 2 cycles par seconde : une minute) */
typedef struct { uint8_t niveau; uint16_t calme; bool a_bout; } puis_t;
static inline int puis_dbm(const puis_t *p) { static const int8_t d[3] = { 8, 4, 0 }; return d[p->niveau > 2 ? 2 : p->niveau]; }
static inline void puis_depart(puis_t *p, int repos_mv) { p->niveau = repos_mv >= 2750 ? 0 : repos_mv >= 2580 ? 1 : 2; p->calme = 0; p->a_bout = false; }
static inline void puis_suite(puis_t *p, bool creux, int repos_mv)
{
	if (creux) {
		if (p->niveau < 2) p->niveau++; else p->a_bout = true;   /* a bout : creux meme a 0 dBm, il faut espacer les cycles */
		p->calme = 0;
		return;
	}
	if (p->calme < 0xFFFF) p->calme++;
	if (p->calme < PUIS_CALME) return;
	p->a_bout = false;
	if (p->niveau && repos_mv >= (p->niveau == 1 ? 2750 : 2580)) { p->niveau--; p->calme = 0; }
}

/* ---------- rythme : un cycle emis sur `facteur` ----------
 * 1 en temps normal ; 30 (15 s) apres une heure dans le noir ; x 3 sous 2,4 V ou a bout ; x 10 sous 2,1 V. */
static inline int cycle_facteur(bool pause_nuit, int repos_mv, bool a_bout)
{
	int f = pause_nuit ? 30 : 1;
	if (repos_mv < 2100) f *= 10; else if (repos_mv < 2400 || a_bout) f *= 3;
	return f > 60 ? 60 : f;
}
