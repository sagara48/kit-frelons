/* Envoi d'une file d'octets, par paquets, a plusieurs connexions (liaison Bluetooth, commun/src/lien.c).
 * Sans Zephyr, pour etre essaye sur ordinateur (firmware/essais/essai_commun.c).
 *
 * Regle : un paquet n'est donne qu'une fois a chaque connexion. Quand l'envoi echoue sur l'une faute de tampon, seule
 * celle-la est reessayee ; les autres ont deja le paquet. Avant, le paquet entier etait renvoye a toutes : la connexion
 * deja servie recevait le meme morceau deux fois, et un morceau ne commence ni ne finit sur une ligne.
 *
 * Les destinataires et la longueur d'un paquet sont figes a son premier essai :
 *   - une connexion arrivee entre deux essais commence au paquet suivant (sa taille de paquet peut etre plus petite) ;
 *   - des octets ajoutes a la file pendant les essais partent dans le paquet suivant ;
 *   - une connexion partie entre deux essais n'est plus attendue.
 * Une connexion qui refuse longtemps retient les autres, comme avant : rien n'est saute, pour que personne ne recoive
 * une ligne tronquee. L'attente est bornee par la liaison elle-meme, qui coupe une connexion muette. */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <errno.h>

#define ENVOI_MINI 20                                        /* plus petit paquet (liaison sans negociation de taille) */

typedef struct {
	int nc;                                                  /* connexions possibles (8 au plus) */
	bool (*recoit)(int i, void *u);                          /* la connexion i recoit-elle les lignes ? */
	int (*taille)(int i, void *u);                           /* octets utiles d'un paquet pour elle */
	int (*envoyer)(int i, const uint8_t *b, int n, void *u); /* 0 ; -ENOMEM ou -EAGAIN : tampons pleins, a reessayer ; autre : abandon */
	int (*regarder)(uint8_t *b, int max, void *u);           /* copie le debut de la file sans le retirer ; nombre d'octets */
	void (*retirer)(int n, void *u);                         /* retire le debut de la file */
} envoi_ops_t;

/* paquet en cours : destinataires, connexions deja servies (un bit par connexion), longueur */
typedef struct { bool en_cours; uint8_t dest, servies; int n; } envoi_t;

enum { ENVOI_VIDE, ENVOI_FAIT, ENVOI_ATTENDRE };

/* connexions qui n'ont pas encore recu le paquet en cours */
static inline uint8_t envoi_en_attente(const envoi_t *e) { return e->en_cours ? (uint8_t)(e->dest & ~e->servies) : 0; }

/* Fait avancer l'envoi d'un paquet ; `b` (taille_b octets) sert de tampon.
 *   ENVOI_VIDE     : la file est vide ;
 *   ENVOI_FAIT     : un paquet est parti a tous ses destinataires et il est retire de la file (rappeler tout de suite) ;
 *   ENVOI_ATTENDRE : tampons pleins pour certaines connexions (envoi_en_attente) : rappeler apres une courte pause. */
static inline int envoi_avancer(envoi_t *e, const envoi_ops_t *o, uint8_t *b, int taille_b, void *u)
{
	if (!e->en_cours) {
		int max = taille_b; uint8_t dest = 0;
		for (int i = 0; i < o->nc; i++) {
			if (!o->recoit(i, u)) continue;
			int t = o->taille(i, u);
			if (t < max) max = t;
			dest |= (uint8_t)(1u << i);
		}
		if (max < ENVOI_MINI) max = ENVOI_MINI;
		int n = o->regarder(b, max, u);
		if (n <= 0) return ENVOI_VIDE;
		e->en_cours = true; e->dest = dest; e->servies = 0; e->n = n;
	} else if (o->regarder(b, e->n, u) != e->n) {            /* la file a ete videe par ailleurs : on repart de zero */
		e->en_cours = false;
		return ENVOI_FAIT;
	}
	for (int i = 0; i < o->nc; i++) {
		uint8_t bit = (uint8_t)(1u << i);
		if (!(e->dest & bit) || (e->servies & bit)) continue;
		if (!o->recoit(i, u)) { e->servies |= bit; continue; }   /* partie entre deux essais */
		int err = o->envoyer(i, b, e->n, u);
		if (err != -ENOMEM && err != -EAGAIN) e->servies |= bit; /* servie, ou erreur sans remede pour ce paquet */
	}
	if (e->dest & ~e->servies) return ENVOI_ATTENDRE;
	o->retirer(e->n, u);
	e->en_cours = false;
	return ENVOI_FAIT;
}
