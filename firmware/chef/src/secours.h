/* Voies muettes : quand le chef relance les 4 voies par la ligne RST. Logique pure, sans acces au materiel, essayee
 * sur ordinateur (firmware/essais/essai_toit.c) ; voies.c lui donne les faits et execute ce qu'elle decide.
 *
 * Une voie est « muette » quand elle a deja donne un rapport valable depuis le demarrage du chef et qu'elle n'en donne
 * plus depuis SECOURS_SILENCE_MS : elle ne repond plus sur le bus, ou elle repond sans suivre les impulsions SYNC. Le
 * chef n'a qu'un remede, la ligne RST, commune aux 4 voies : il les relance toutes (une seconde sans mesure).
 *
 *   - Une voie jamais vue (non branchee) ne declenche rien : le chef a deja relance les voies a son demarrage.
 *   - Entre deux relances pour une voie muette : SECOURS_ECART_MS. Apres SECOURS_ESSAIS relances sans effet, le chef
 *     le dit une fois et laisse les autres voies travailler ; le compte repart quand la voie repond de nouveau.
 *   - Bus bloque (une voie tient une ligne, plus aucun echange n'aboutit) : relance tout de suite, puis toutes les
 *     SECOURS_ECART_BUS_MS, SECOURS_ESSAIS fois au plus.
 *   - Apres la commande de mise a jour des voies, aucune relance pendant SECOURS_MAJ_MS : une voie qui installe sa
 *     nouvelle image se tait une demi-minute, et une relance couperait l'envoi en cours vers les autres. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define SECOURS_NV 4
#define SECOURS_SILENCE_MS 10000
#define SECOURS_ECART_MS (5 * 60000)
#define SECOURS_ECART_BUS_MS 10000
#define SECOURS_ESSAIS 3
#define SECOURS_MAJ_MS (15 * 60000)
#define SECOURS_BUS 0x80                 /* dans « qui » : le bus entier, et non une voie */

typedef struct {
	uint8_t connues;                     /* voies qui ont donne un rapport valable depuis le demarrage du chef */
	int64_t vue[SECOURS_NV];             /* instant du dernier rapport valable de chacune */
	uint8_t essais[SECOURS_NV];          /* relances faites pour cette voie depuis son dernier rapport */
	uint8_t essais_bus;                  /* relances faites pour le bus depuis le dernier rapport d'une voie */
	uint8_t dit;                         /* abandons deja annonces (bits des voies, SECOURS_BUS) */
	bool relancee;                       /* une relance a deja eu lieu ... */
	int64_t relance;                     /* ... a cet instant */
	int64_t maj_fin;                     /* mise a jour des voies en cours jusque-la */
} secours_t;

typedef enum { SECOURS_RIEN, SECOURS_RELANCER, SECOURS_ABANDON } secours_action_t;

/* la commande de mise a jour vient de partir vers les voies */
static inline void secours_maj(secours_t *s, int64_t ms) { s->maj_fin = ms + SECOURS_MAJ_MS; }

/* A chaque fenetre. repond : voies dont le rapport vient d'etre lu et compte ; bloque : le bus ne rend plus la main.
 * Rend ce qu'il y a a faire ; *qui : les voies en cause (bits 0 a 3), ou SECOURS_BUS. */
static inline secours_action_t secours_tick(secours_t *s, int64_t ms, uint8_t repond, bool bloque, uint8_t *qui)
{
	*qui = 0;
	for (int v = 0; v < SECOURS_NV; v++) {
		if (!(repond & (1u << v))) continue;
		s->connues |= 1u << v; s->vue[v] = ms; s->essais[v] = 0; s->dit &= (uint8_t)~(1u << v);
	}
	if (repond) { s->essais_bus = 0; s->dit &= (uint8_t)~SECOURS_BUS; }   /* un rapport lu : le bus est libre */
	if (ms < s->maj_fin) return SECOURS_RIEN;

	if (bloque) {
		if (s->essais_bus >= SECOURS_ESSAIS) {
			if ((s->dit & SECOURS_BUS) || ms - s->relance < SECOURS_ECART_BUS_MS) return SECOURS_RIEN;
			s->dit |= SECOURS_BUS; *qui = SECOURS_BUS;
			return SECOURS_ABANDON;
		}
		if (s->relancee && ms - s->relance < SECOURS_ECART_BUS_MS) return SECOURS_RIEN;
		s->essais_bus++; s->relancee = true; s->relance = ms; *qui = SECOURS_BUS;
		return SECOURS_RELANCER;
	}

	uint8_t muettes = 0, a_relancer = 0;
	for (int v = 0; v < SECOURS_NV; v++) {
		if (!(s->connues & (1u << v)) || ms - s->vue[v] < SECOURS_SILENCE_MS) continue;
		muettes |= 1u << v;
		if (s->essais[v] < SECOURS_ESSAIS) a_relancer |= 1u << v;
	}
	if (a_relancer) {
		if (s->relancee && ms - s->relance < SECOURS_ECART_MS) return SECOURS_RIEN;
		for (int v = 0; v < SECOURS_NV; v++) if (a_relancer & (1u << v)) s->essais[v]++;
		s->relancee = true; s->relance = ms; *qui = a_relancer;
		return SECOURS_RELANCER;
	}
	/* toutes leurs relances faites, la derniere depuis assez longtemps pour avoir agi, et toujours muettes */
	uint8_t perdues = muettes & (uint8_t)~s->dit;
	if (perdues && ms - s->relance >= SECOURS_SILENCE_MS) { s->dit |= perdues; *qui = perdues; return SECOURS_ABANDON; }
	return SECOURS_RIEN;
}

/* Numero de fenetre d'un rapport (il avance a chaque impulsion SYNC recue par la voie). Vrai s'il n'a pas bouge depuis
 * la lecture precedente : la voie n'a pas vu l'impulsion, et le rapport rendu est celui de la fois d'avant. */
typedef struct { uint8_t connues, num[SECOURS_NV]; } fenetres_t;
static inline bool fenetre_figee(fenetres_t *f, int v, uint8_t num)
{
	bool figee = (f->connues & (1u << v)) && f->num[v] == num;
	f->num[v] = num; f->connues |= 1u << v;
	return figee;
}
