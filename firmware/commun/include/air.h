/* Liaison LoRa nacelle -> dos de l'ecran (SOL) : E22-900M22S (SX1262), 869,525 MHz, SF7, 500 kHz, CR 4/5, CRC.
 * Bande g3 (869,4-869,65 MHz) : 500 mW et 10 % du temps permis. Une trame de 15 a 23 ms toutes les 500 ms (3 a 5 %) ;
 * avec les trames rejouees apres une coupure, la nacelle tient le compte de son temps d'emission (air_compte_t).
 * Detail : docs/protocoles/radio_et_bus.md, section 5. */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define AIR_FREQ 869525000
#define AIR_DBM 22          /* puissance d'emission : trames de la nacelle et accuses du SOL (22 dBm, le maximum du module) */
#define AIR_MAGIC 0xF7
#define AIR_TRAME 'D'       /* trame courante */
#define AIR_RATTRAP 'd'     /* trame rejouee apres une coupure */
#define AIR_ACQ 'A'         /* accuse du SOL */
#define AIR_MAXTAGS 8
#define AIR_FIX 1
#define AIR_BALISE 2
#define AIR_LENT 4          /* trame en mode longue portee (SF9, une trame toutes les 2 s) : les 3 numeros d'avant n'existent pas */
#define AIR_SF_RAPIDE 7
#define AIR_SF_LENT 9

/* cnt : bits 0-5 = nombre de trames du tag entendues dans la periode (63 au plus) ; depuis la nacelle 1.2.0,
 * bit 6 = octet d'etat du tag connu, bit 7 = tag dans le noir (au nid) a sa derniere trame. Avant : toujours < 64. */
#define AIR_CNT_NB 0x3F
#define AIR_CNT_ETAT 0x40
#define AIR_CNT_NID 0x80
typedef struct { uint8_t id; int8_t rssi; uint8_t cnt; } air_tag_t;
typedef struct {
	uint8_t type, sess;     /* sess : tire au demarrage de la nacelle (redemarrage = nouvelle numerotation) */
	uint16_t seq, plus_ancien;   /* plus ancienne trame que la nacelle peut encore rejouer */
	int32_t lat, lon;       /* 1e-7 deg */
	int32_t alt_cm;
	uint8_t drap, sats, batt, n;
	air_tag_t t[AIR_MAXTAGS];
} air_trame_t;
/* accuse : tout est recu jusqu'a « cont » ; bit i de « masque » = trame cont+2+i deja recue ; cont+1 manque toujours ;
 * snr = rapport signal/bruit de la derniere trame (dB) : la nacelle choisit SF7 ou SF9 */
typedef struct { uint8_t sess; uint16_t cont, dernier; uint64_t masque; int8_t snr; } air_acq_t;

static inline int air_ecrire(const air_trame_t *f, uint8_t *b)
{
	int i = 0, n = f->n > AIR_MAXTAGS ? AIR_MAXTAGS : f->n;
	b[i++] = AIR_MAGIC; b[i++] = f->type; b[i++] = f->sess;
	memcpy(b + i, &f->seq, 2); i += 2; memcpy(b + i, &f->plus_ancien, 2); i += 2;
	memcpy(b + i, &f->lat, 4); i += 4; memcpy(b + i, &f->lon, 4); i += 4; memcpy(b + i, &f->alt_cm, 4); i += 4;
	b[i++] = f->drap; b[i++] = f->sats; b[i++] = f->batt; b[i++] = (uint8_t)n;
	for (int k = 0; k < n; k++) { b[i++] = f->t[k].id; b[i++] = (uint8_t)f->t[k].rssi; b[i++] = f->t[k].cnt; }
	return i;
}
static inline int air_lire(const uint8_t *b, int len, air_trame_t *f)
{
	if (len < 23 || b[0] != AIR_MAGIC || (b[1] != AIR_TRAME && b[1] != AIR_RATTRAP)) return -1;
	int i = 1;
	f->type = b[i++]; f->sess = b[i++];
	memcpy(&f->seq, b + i, 2); i += 2; memcpy(&f->plus_ancien, b + i, 2); i += 2;
	memcpy(&f->lat, b + i, 4); i += 4; memcpy(&f->lon, b + i, 4); i += 4; memcpy(&f->alt_cm, b + i, 4); i += 4;
	f->drap = b[i++]; f->sats = b[i++]; f->batt = b[i++]; f->n = b[i++];
	if (f->n > AIR_MAXTAGS || len < i + 3 * f->n) return -1;
	for (int k = 0; k < f->n; k++) { f->t[k].id = b[i++]; f->t[k].rssi = (int8_t)b[i++]; f->t[k].cnt = b[i++]; }
	return 0;
}
static inline int air_ecrire_acq(const air_acq_t *a, uint8_t *b)
{
	b[0] = AIR_MAGIC; b[1] = AIR_ACQ; b[2] = a->sess;
	memcpy(b + 3, &a->cont, 2); memcpy(b + 5, &a->dernier, 2); memcpy(b + 7, &a->masque, 8); b[15] = (uint8_t)a->snr;
	return 16;
}
static inline int air_lire_acq(const uint8_t *b, int len, air_acq_t *a)
{
	if ((len != 15 && len != 16) || b[0] != AIR_MAGIC || b[1] != AIR_ACQ) return -1;
	a->sess = b[2]; memcpy(&a->cont, b + 3, 2); memcpy(&a->dernier, b + 5, 2); memcpy(&a->masque, b + 7, 8);
	a->snr = len == 16 ? (int8_t)b[15] : 0;
	return 0;
}

/* ---------- temps d'emission ----------
 * Duree d'une trame LoRa de `octets` octets, en microsecondes, avec les reglages de la liaison : 500 kHz (2 us par
 * element, donc 2^SF x 2 us par symbole), CR 4/5, preambule de 8 symboles, en-tete explicite, CRC. Formule de la fiche
 * du SX1262 : preambule + 4,25 + 8 + 5 x plafond((8 x octets - 4 x SF + 44) / (4 x SF)) symboles. */
static inline uint32_t air_duree_us(int octets, int sf)
{
	uint32_t ts = (1u << sf) * 2;
	int num = 8 * octets - 4 * sf + 44, charge = num > 0 ? (num + 4 * sf - 1) / (4 * sf) * 5 : 0;
	return ts * (uint32_t)(8 + 8 + charge) + ts * 17 / 4;
}
/* Compte du temps d'emission de la nacelle : la bande permet 10 % du temps, mesure sur une heure. Le compte se remplit
 * de 9,5 % du temps qui passe (95 us par ms), jusqu'a un quart de seconde d'emission d'avance, et chaque trame emise y
 * prend sa duree. La trame courante part toujours : seule, elle prend 5 % au plus. Une trame rejouee apres une coupure
 * ne part que si le compte la couvre. Sur toute duree, le temps d'emission ne depasse donc pas 9,5 % plus un quart de
 * seconde : 9,9 % sur une minute, 9,5 % sur une heure. */
#define AIR_COMPTE_MAX_US 250000
#define AIR_COMPTE_US_PAR_MS 95
typedef struct { int32_t us; int64_t ms; } air_compte_t;
static inline void air_compte_init(air_compte_t *c, int64_t ms) { c->us = AIR_COMPTE_MAX_US; c->ms = ms; }
/* a appeler avant chaque emission : le temps passe depuis le dernier appel remplit le compte */
static inline void air_compte_temps(air_compte_t *c, int64_t ms)
{
	int64_t d = ms - c->ms;
	if (d <= 0) return;
	c->ms = ms;
	int64_t v = c->us + (d > 3600000 ? 3600000 : d) * AIR_COMPTE_US_PAR_MS;
	c->us = (int32_t)(v > AIR_COMPTE_MAX_US ? AIR_COMPTE_MAX_US : v);
}
static inline bool air_compte_couvre(const air_compte_t *c, uint32_t us) { return c->us >= 0 && (uint32_t)c->us >= us; }
static inline void air_compte_prendre(air_compte_t *c, uint32_t us)
{
	int64_t v = (int64_t)c->us - us;
	c->us = (int32_t)(v < -AIR_COMPTE_MAX_US ? -AIR_COMPTE_MAX_US : v);
}

/* ---------- suivi des trames (commun/src/air_suivi.c) ---------- */
#define AIR_FEN 1024
typedef struct { bool suivi; uint8_t sess; uint16_t cont, dernier; uint8_t recues[AIR_FEN / 8]; } air_suivi_t;
/* SOL : note une trame recue ; vrai si elle est nouvelle (a relayer) */
bool air_suivi_noter(air_suivi_t *s, const air_trame_t *f);
/* SOL : accuse a envoyer */
void air_suivi_acq(const air_suivi_t *s, air_acq_t *a);
/* nacelle : numeros manquants d'apres l'accuse, du plus ancien au plus recent (hors trame courante et futures) */
int air_manquantes(const air_acq_t *a, uint16_t seq_courant, uint16_t *out, int max);
