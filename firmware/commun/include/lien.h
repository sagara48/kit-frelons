/* Liaison Bluetooth commune (toit, portatif) : service UART Nordic, lignes terminees par \n, securite par code du kit. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
	void (*commande)(const char *ligne);        /* commande d'une connexion autorisee (fil de la liaison) */
	bool (*cle)(uint8_t k[32]);                 /* code du kit pose ? (et sa cle) */
	void (*cle_poser)(const uint8_t *k);        /* nouvelle cle a garder ; NULL = retirer */
	void (*autorisee)(void);                    /* une connexion vient d'etre autorisee (facultatif) */
	bool lecture_libre;                         /* lignes envoyees meme sans authentification (dos de l'ecran : l'appli
	                                               lit les trames du drone sans code) ; les commandes restent protegees */
} lien_ops_t;

void lien_init(const lien_ops_t *ops);
void lien_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
bool lien_connecte(void);
bool lien_maj_permise(void);
/* ouvre le service de mise a jour SMP 10 min (commande deja autorisee, ex. « maj » du toit) */
void lien_maj_ouvrir(void);

/* Mode mise a jour annonce sous un autre nom (SOL-MAJ, NACELLE-MAJ) : annonce connectable + service SMP pendant
 * « minutes ». */
int maj_annoncer(const char *nom, int minutes);
bool maj_en_cours(void);
