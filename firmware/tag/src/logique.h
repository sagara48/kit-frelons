/* Tag (firmware 6) : tout ce qui ne depend pas du materiel. Essaye sur ordinateur par firmware/essais/essai_tag.c,
 * y compris avec une pile simulee (600 ohms, condensateurs) qui suit le plan d'emission ci-dessous. */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "tag.h"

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
/* les 13 octets de donnees (section 1 du protocole). dbm : puissance reellement emise ; fw : numero de firmware (4 bits) */
static inline void trame_remplir(uint8_t mfr[13], uint8_t id, uint8_t seq, uint8_t pile, bool nuit, uint8_t temp40, uint8_t ack,
				 bool chargeur, bool rech, int dbm, uint8_t fw, uint8_t prec, uint8_t cours)
{
	mfr[0] = 0xFF; mfr[1] = 0xFF; mfr[2] = 'F'; mfr[3] = 'R'; mfr[4] = TAG_FORMAT;
	mfr[5] = id; mfr[6] = seq; mfr[7] = pile; mfr[8] = (uint8_t)((nuit ? TAG_ETAT_NUIT : 0) | (temp40 & 0x7f)); mfr[9] = ack;
	uint8_t code = dbm >= 8 ? 0 : dbm >= 4 ? 1 : 2;
	mfr[10] = (uint8_t)((chargeur ? TAG_DRAP_CHARGEUR : 0) | (rech ? TAG_DRAP_RECH : 0) | (code << TAG_DRAP_PUIS_POS) | (fw << 4));
	mfr[11] = prec; mfr[12] = cours;
}

/* frequence radio (MHz) d'un canal d'annonce */
static inline int canal_mhz(int canal) { return canal == 37 ? 2402 : canal == 38 ? 2426 : 2480; }
/* frequence de la rafale de porteuse (MHz) : 2476, 2477 ou 2478 selon le numero du tag (variante d'essai) */
static inline int rafale_mhz(uint8_t id) { return 2476 + id % 3; }

/* ---------- puissance d'emission : niveau 0 = +8 dBm, 1 = +4 dBm, 2 = 0 dBm ----------
 * Le comparateur d'alimentation surveille VDD pendant chaque emission. Un creux sous la garde : on baisse d'un cran
 * tout de suite. Une minute sans creux et une pile assez haute au repos : on remonte d'un cran. */
#define PUIS_CALME 360             /* emissions sans creux avant de remonter (3 par cycle, 2 cycles par seconde : une minute) */
typedef struct { uint8_t niveau; uint16_t calme; bool a_bout; } puis_t;
static inline int puis_dbm(const puis_t *p) { static const int8_t d[3] = { 8, 4, 0 }; return d[p->niveau > 2 ? 2 : p->niveau]; }
static inline void puis_depart(puis_t *p, int repos_mv) { p->niveau = repos_mv >= 2750 ? 0 : repos_mv >= 2580 ? 1 : 2; p->calme = 0; p->a_bout = false; }
/* apres une coupure d'alimentation : on repart du plus bas, et il faut une minute sans creux par cran pour remonter */
static inline void puis_prudent(puis_t *p) { p->niveau = 2; p->calme = 0; p->a_bout = false; }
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

/* ---------- ecoute des ordres : fenetres courtes ----------
 * La pile ne paie qu'une ou deux millisecondes de reception a la fois (9,8 mA). Le tag ouvre donc une fenetre de
 * 1,5 ms au plus sur un canal d'annonce, et l'emetteur de l'ordre diffuse assez serre pour qu'un de ses paquets y
 * tombe (section 2 du protocole).
 * La capacite reelle des condensateurs sous 3 V n'est pas connue. La fenetre part donc de 0,5 ms (une « sonde », trop
 * courte pour bien recevoir, qui verifie que la tension tient) et s'allonge par pas de 0,25 ms tant que VDD reste
 * au-dessus de l'alerte (2,1 V, soit 0,4 V avant la coupure ; un pas en coute 0,2 au pire). Une alerte : un pas en
 * arriere, et il faut ensuite une minute de calme pour retenter. Alerte a la sonde : ecoute suspendue une minute. */
#define ECOUTE_MIN_US 500
#define ECOUTE_PAS_US 250
#define ECOUTE_CRANS 5             /* 0,5 - 0,75 - 1,0 - 1,25 - 1,5 ms */
#define ECOUTE_SUSPENDUE 255
#define ECOUTE_MONTEE 3            /* ecoutes sans alerte avant d'allonger d'un pas */
#define ECOUTE_CALME 30            /* les memes, apres une alerte ; et essais sautes avant de reprendre */
typedef struct { uint8_t cran, calme; bool prudent; } ecoute_tag_t;
static inline int ecoute_us(const ecoute_tag_t *e) { return ECOUTE_MIN_US + ECOUTE_PAS_US * (e->cran < ECOUTE_CRANS ? e->cran : 0); }
/* fenetre la plus longue permise : 1,5 ms pile haute, 1,0 ms sinon */
static inline int ecoute_plafond(int repos_mv) { return repos_mv >= 2750 ? ECOUTE_CRANS - 1 : 2; }
static inline void ecoute_depart(ecoute_tag_t *e) { e->cran = 0; e->calme = 0; e->prudent = false; }
/* une minute sans ecoute, puis reprise a la sonde et montee lente (aussi au demarrage qui suit une coupure d'alimentation) */
static inline void ecoute_suspendre(ecoute_tag_t *e) { e->cran = ECOUTE_SUSPENDUE; e->calme = 0; e->prudent = true; }
static inline void ecoute_suite(ecoute_tag_t *e, bool alerte, int repos_mv)
{
	if (e->cran == ECOUTE_SUSPENDUE) return;
	if (alerte && !e->cran) { ecoute_suspendre(e); return; }
	if (alerte) { e->cran--; e->calme = 0; e->prudent = true; return; }
	int plafond = ecoute_plafond(repos_mv);
	if (e->cran > plafond) { e->cran = (uint8_t)plafond; e->calme = 0; return; }               /* la pile a baisse */
	if (e->calme < 255) e->calme++;
	if (e->cran < plafond && e->calme >= (e->prudent ? ECOUTE_CALME : ECOUTE_MONTEE)) { e->cran++; e->calme = 0; }
}
/* ecoute suspendue : a appeler toutes les 2 s ; au bout d'une minute, nouvel essai, a la sonde */
static inline void ecoute_sautee(ecoute_tag_t *e)
{
	if (e->cran == ECOUTE_SUSPENDUE && ++e->calme >= ECOUTE_CALME) { e->cran = 0; e->calme = 0; }
}

/* ---------- rythme : un cycle emis sur `facteur` ----------
 * 1 en temps normal ; 30 (15 s) apres une heure dans le noir ; x 3 sous 2,4 V ou a bout ; x 10 sous 2,1 V. */
static inline int cycle_facteur(bool pause_nuit, int repos_mv, bool a_bout)
{
	int f = pause_nuit ? 30 : 1;
	if (repos_mv < 2100) f *= 10; else if (repos_mv < 2400 || a_bout) f *= 3;
	return f > 60 ? 60 : f;
}

/* ---------- horloge lente : calibrage ----------
 * Le tag n'a pas de quartz d'horloge : son oscillateur a 32 kHz s'ecarte de quelques pour cent avec la temperature. Un
 * calibrage sur le quartz de la radio le ramene a 0,05 % (fiche de la puce : a refaire au moins toutes les 8 s). Il
 * tient le quartz en marche une quinzaine de millisecondes : pour la pile, c'est un evenement comme une emission (de
 * l'ordre de 0,6 mA ; la fiche ne donne pas ce courant). Le pilote de Zephyr le lancerait a un moment quelconque, donc
 * regulierement sur une emission. Ici il a sa place dans le cycle : toutes les 4 s, au pas 5 d'un cycle impair, quand
 * ce pas ne porte pas de trame. Pas de calibrage au nid la nuit ni sur le chargeur (le rythme exact n'y sert a rien),
 * ni en recherche a cadence double (le pas 5 porte une trame).
 * VDD est surveille pendant le calibrage (alerte a 2,3 V). Tant qu'aucun calibrage n'est passe sans alerte, il faut
 * une pile haute (2,7 V au repos) ; ensuite 2,5 V suffisent. Une alerte : cinq minutes de pause. Sans calibrage, le
 * rythme du tag est moins exact (quelques pour cent) : seule l'ecoute a bande etroite en souffre. */
#define CAL_CYCLES 8               /* un calibrage toutes les 4 s */
#define CAL_PAUSE 75               /* apres une alerte : 75 calibrages sautes (5 min) */
#define CAL_PAUSE_DEPART 15        /* au demarrage qui suit une coupure d'alimentation : une minute */
typedef struct { uint8_t pause; bool sur; } cal_t;
/* cycle impair : pas d'ecoute des ordres dans ce cycle (elles sont aux cycles pairs), ni de mesures (mesures_prevues) */
static inline bool cal_prevu(uint32_t cycle, int pas) { return pas == 5 && cycle % CAL_CYCLES == 1; }
/* a appeler une fois par calibrage prevu : a-t-il lieu ? */
static inline bool cal_permis(cal_t *c, int repos_mv)
{
	if (c->pause) { c->pause--; return false; }
	return repos_mv >= (c->sur ? 2500 : 2750);
}
static inline void cal_suite(cal_t *c, bool alerte) { c->sur = !alerte; if (alerte) c->pause = CAL_PAUSE; }

/* ---------- duree du cycle : propre a chaque tag ----------
 * Avec le meme cycle pour tous, deux tags dont les trames se rattrapent emettent ensemble pendant des secondes : leurs
 * horloges ne s'ecartent que d'une fraction de milliseconde par cycle, et une trame dure 0,25 ms. Chaque tag a donc
 * son cycle : une demi-seconde, plus 1/1024 s (0,98 ms) par unite de son numero modulo 16, soit 500 a 514,6 ms.
 * Deux tags de numeros differents modulo 16 se decalent d'au moins 0,98 ms par cycle (0,48 ms si leurs deux horloges,
 * justes a 0,05 % pres, s'ecartent au pire dans l'autre sens) : une rencontre coute une trame, deux au pire, sur un
 * seul canal, puisque les trois trames du cycle sont aux tiers d'un cycle qui n'a pas la meme duree.
 * Les recepteurs n'ont rien a savoir (ils comptent les trames par leur compteur) ; l'ecoute a bande etroite, qui
 * cumule les rafales d'un tag d'apres leur periode, la calcule de la meme facon (outils/bande_etroite/detecteur.py).
 * Des tags suivis ensemble doivent avoir des numeros differents modulo 16. */
#define CYCLE_NUMEROS 16
static inline uint32_t cycle_tics(uint8_t id, uint32_t tics_par_seconde)
{
	return tics_par_seconde / 2 + (uint32_t)(id % CYCLE_NUMEROS) * (tics_par_seconde / 1024);
}

/* ---------- plan d'un cycle (500 a 515 ms) en 6 pas (83 a 86 ms) ----------
 * Jamais plus d'un paquet a la fois, et 83 ms entre deux evenements radio : la pile (600 ohms) recharge les
 * condensateurs entre deux (constante de temps 31 ms).
 * Le cycle dure 500 a 515 ms selon le numero du tag (ci-dessus) : les durees ci-dessous sont celles d'un cycle de 500 ms.
 *   normal    : pas 0 trame sur le canal 37 ; pas 2 canal 38 ; pas 4 canal 39 ; meme compteur pour les trois.
 *               pas 1 : rafale de porteuse (variante d'essai seulement) ; pas 3 : ecoute des ordres, toutes les 2 s
 *               (4 s apres une heure au nid, chaque seconde en recherche, jamais sous 2,5 V) ;
 *               pas 5 : mesures, toutes les 2 s ; calibrage de l'horloge, toutes les 4 s (aux cycles impairs, les
 *               ecoutes etant aux cycles pairs).
 *   recherche : six trames par cycle (37, 38, 39 deux fois, deux compteurs), soit 4 par seconde sur chaque canal ;
 *               une ecoute par seconde remplace une trame, et la mesure de la pile en remplace une par minute.
 *               Cadence simple si la pile est basse ou « a bout ».
 *   chargeur  : un cycle toutes les 5 s, a 0 dBm, pour que la pile se remplisse (le chargeur donne 3,0 V par 2,2 kohms). */
enum { PAS_RIEN, PAS_TRAME, PAS_RAFALE, PAS_ECOUTE };
#define PAS_PAR_CYCLE 6
typedef struct {
	bool rech, chargeur, pause_nuit, a_bout, rafale; int repos_mv; uint8_t cran_ecoute;
	uint8_t canal;      /* variante d'essai « canal unique » : 37 a 39, toutes les trames sur ce canal ; 0 : les trois */
} situation_t;
typedef struct {
	bool rech;          /* mode recherche */
	uint8_t canal;      /* canal unique (37 a 39), ou 0 */
	bool rapide;        /* recherche a cadence double */
	bool rafale;        /* rafale de porteuse au pas 1 */
	uint8_t facteur;    /* hors recherche : un cycle emis sur `facteur` */
	uint8_t ecoute;     /* une ecoute tous les `ecoute` cycles (0 : aucune) */
	bool calibrage;     /* l'horloge est calibree (ni la nuit au nid, ni au ralenti sur le chargeur) */
} plan_t;
static inline void plan_faire(plan_t *p, const situation_t *s)
{
	p->rech = s->rech; p->rafale = s->rafale;
	p->canal = (uint8_t)(s->canal >= 37 && s->canal <= 39 ? s->canal : 0);
	p->rapide = s->rech && !s->a_bout && s->repos_mv >= 2400;
	p->facteur = (uint8_t)(s->rech ? 1 : s->chargeur ? 10 : cycle_facteur(s->pause_nuit, s->repos_mv, s->a_bout));
	/* sous 2,5 V au repos (pile vide a l'echelle du kit) : plus d'ecoute, la tension ne tiendrait pas meme une sonde */
	p->ecoute = (uint8_t)(s->cran_ecoute == ECOUTE_SUSPENDUE || s->repos_mv < 2500 ? 0 : s->rech ? 2 : s->pause_nuit ? 8 : 4);
	p->calibrage = s->rech || (!s->pause_nuit && !s->chargeur);
}
static inline bool plan_actif(const plan_t *p, uint32_t cycle) { return p->rech || cycle % p->facteur == 0; }
/* que faire au pas `pas` du cycle `cycle` ; *canal : canal de la trame ou de l'ecoute */
static inline int plan_pas(const plan_t *p, uint32_t cycle, int pas, int *canal)
{
	static const uint8_t C[3] = { 37, 38, 39 };
	if (pas == 3 && p->ecoute && cycle % p->ecoute == 0) { *canal = C[(cycle / p->ecoute) % 3]; return PAS_ECOUTE; }
	/* canal unique : memes trames aux memes instants, toutes sur le canal choisi (l'ecoute des ordres, elle, continue
	 * de tourner sur les trois : les recepteurs diffusent leurs ordres partout) */
	if (p->rech && p->rapide) { *canal = p->canal ? p->canal : C[pas % 3]; return PAS_TRAME; }
	if (!plan_actif(p, cycle)) return PAS_RIEN;
	switch (pas) {
	case 0: *canal = p->canal ? p->canal : 37; return PAS_TRAME;
	case 1: return p->rafale ? PAS_RAFALE : PAS_RIEN;
	case 2: *canal = p->canal ? p->canal : 38; return PAS_TRAME;
	case 4: *canal = p->canal ? p->canal : 39; return PAS_TRAME;
	default: return PAS_RIEN;
	}
}
/* Le calibrage de l'horloge a-t-il sa place a ce pas, dont l'action est `action` ? Reste a demander cal_permis(). */
static inline bool plan_calibrage(const plan_t *p, uint32_t cycle, int pas, int action)
{
	return p->calibrage && cal_prevu(cycle, pas) && action == PAS_RIEN;
}
/* mesures (lumiere, chargeur ; pile et temperature une fois par minute) : toutes les 2 s, au pas 5 d'un cycle impair,
 * donc sans ecoute, 83 ms apres la derniere trame */
static inline bool mesures_prevues(uint32_t cycle, int pas) { return pas == 5 && cycle % 4 == 3; }
/* le compteur de trames avance-t-il a ce pas ? (une fois par groupe de trois canaux) */
static inline bool plan_nouvelle(const plan_t *p, uint32_t cycle, int pas)
{
	if (p->rech && p->rapide) return pas == 0 || pas == 3;
	return pas == 0 && plan_actif(p, cycle);
}
/* instant du pas depuis le debut du cycle, en tics d'horloge : le cycle dure exactement tics_par_cycle */
static inline uint32_t pas_tics(int pas, uint32_t tics_par_cycle) { return (uint32_t)(((uint64_t)tics_par_cycle * (uint32_t)pas) / PAS_PAR_CYCLE); }

/* ---------- ordres (section 2 du protocole) ---------- */
/* Tri rapide d'un paquet recu : annonce d'un type courant portant la marque « FO » d'un ordre du kit.
 * pdu : en-tete, longueur, adresse (6), donnees. */
static inline bool pdu_candidat(const uint8_t *pdu)
{
	uint8_t type = pdu[0] & 0x0F, len = pdu[1];
	if ((type != 0 && type != 2 && type != 6) || len < 6 + 13 || len > 37) return false;
	for (int i = 8; i + 3 < 2 + len; i++) if (pdu[i] == 0xFF && pdu[i + 1] == 0xFF && pdu[i + 2] == 'F' && pdu[i + 3] == 'O') return true;
	return false;
}
/* Avant de verifier la signature (une demi-milliseconde de calcul, que la pile paie) : l'ordre est-il pour ce tag, et
 * nouveau ? Les ordres des autres tags et les rediffusions d'un ordre deja accuse sont ecartes sans calcul. */
static inline bool pdu_a_verifier(const uint8_t *pdu, uint8_t id, uint8_t ack)
{
	uint8_t t, n, o;
	return pdu_candidat(pdu) && ordre_entete(pdu + 8, pdu[1] - 6, &t, &n, &o) && t == id && n && n != ack;
}
/* lecture complete, signature comprise (cle du kit, ou NULL pour un kit sans code) */
static inline bool pdu_ordre(const uint8_t *pdu, const uint8_t *cle, uint8_t *tag, uint8_t *num, uint8_t *ordre)
{
	return pdu_candidat(pdu) && ordre_lire(pdu + 8, pdu[1] - 6, tag, num, ordre, cle);
}

typedef struct { uint8_t ack; bool rech; int64_t rech_fin_ms, off_ms; } ordres_t;
enum { EFFET_AUCUN, EFFET_PING, EFFET_RECH, EFFET_FIN, EFFET_OFF };
/* Un ordre signe vient d'etre lu. Renvoie ce qu'il change. L'accuse (numero de l'ordre) part dans les trames suivantes.
 * « loin » et « pres » ne sont pas accuses : ce tag n'emet pas en PHY codee, l'emetteur conclut a l'echec. */
static inline int ordre_appliquer(ordres_t *o, uint8_t id, uint8_t tag, uint8_t num, uint8_t ordre, int64_t ms)
{
	if (tag != id || !num || num == o->ack) return EFFET_AUCUN;
	switch (ordre) {
	case ORDRE_PING: o->ack = num; return EFFET_PING;
	case ORDRE_RECH: o->ack = num; o->rech = true; o->rech_fin_ms = ms + 10 * 60000; return EFFET_RECH;
	case ORDRE_FIN: o->ack = num; o->rech = false; return EFFET_FIN;
	case ORDRE_OFF: o->ack = num; o->off_ms = ms + 5000; return EFFET_OFF;   /* l'accuse part encore 5 s, puis extinction */
	default: return EFFET_AUCUN;
	}
}
/* a chaque cycle : fin du mode recherche au bout de 10 min ; renvoie true s'il faut s'eteindre maintenant */
static inline bool ordres_temps(ordres_t *o, bool chargeur, int64_t ms)
{
	if (o->rech && ms > o->rech_fin_ms) o->rech = false;
	if (o->off_ms && chargeur) o->off_ms = 0;                 /* sur le chargeur : reste allume */
	return o->off_ms && ms > o->off_ms;
}
