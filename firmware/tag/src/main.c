/* Tag V4.2 (nRF52820, pile rechargeable ML414H de 600 ohms), firmware 6. NON ESSAYE SUR CARTE.
 *
 * Le firmware 5 passait par la pile Bluetooth de Zephyr : trois canaux a la suite, trame en PHY codee, ecoutes de 30 et
 * 60 ms. La pile du tag ne peut pas fournir ces rafales (docs/ETUDE_RADIO_TAG.md, section 1). Ici la radio est pilotee
 * directement, pour ne jamais lui demander plus que ce que les condensateurs rendent :
 *   - une emission = un seul paquet sur un seul canal ; cycle de 500 ms en 6 pas de 83 ms (logique.h) ;
 *   - les trois trames d'un cycle (canaux 37, 38, 39) portent le meme compteur : meme format qu'avant (section 1 de
 *     docs/protocoles/radio_et_bus.md), les recepteurs ne changent pas ;
 *   - la puissance suit le creux de tension : le comparateur d'alimentation surveille VDD pendant chaque emission
 *     (il ne fonctionne que si l'horloge rapide tourne : processeur eveille, ou quartz en marche) ;
 *   - le processeur dort pendant que la radio emet ou ecoute (interruption de la radio) ;
 *   - ordres (ping, recherche, fin, extinction) : une fenetre d'ecoute toutes les 2 s, qui part de 0,5 ms et
 *     s'allonge jusqu'a 1,5 ms tant que la tension tient ; signature par la cle du kit comme avant ;
 *     « loin » et « pres » n'ont plus d'effet (plus de PHY codee) ;
 *   - mode recherche : 4 trames par seconde sur chaque canal pendant 10 min (le firmware 5 en annoncait 10, que la
 *     pile ne peut pas payer) ;
 *   - sur le chargeur : un cycle toutes les 5 s a 0 dBm, pour que la pile se remplisse ;
 *   - l'horloge lente est calibree a un moment choisi du cycle, loin des emissions (logique.h), et non par Zephyr ;
 *   - au reveil, si la tension est basse, la puce se rendort deux secondes (chien de garde), une fois ;
 *   - apres une coupure d'alimentation, le tag repart au plus bas : 0 dBm, pas d'ecoute ni de calibrage la premiere
 *     minute, puis il remonte tant que la tension tient ; si la pile est vide (sous 2,0 V), il s'eteint aussitot ;
 *   - sous 2,0 V au repos deux minutes de suite, le tag s'eteint ; le chargeur le rallume ;
 *   - l'entree du capteur de lumiere n'est branchee que le temps de sa lecture (niveau analogique : lumiere()) ;
 *   - l'erratum 246 de la puce (courant de veille en trop, par moments) est contourne au demarrage.
 * Variante d'essai (rafale.conf, CONFIG_TAG_RAFALE) : une rafale de porteuse pure de 0,25 ms par cycle, pour l'ecoute
 * a bande etroite (docs/ESSAI_BANDE_ETROITE.md).
 * Numero du tag et cle du kit dans l'UICR (programmer.py, jamais dans le depot) :
 *   CUSTOMER[0] = numero (1-250) ; CUSTOMER[1..8] = cle du kit (32 octets) ; tout a 0xFF = pas de cle. */
#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/irq.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/drivers/clock_control.h>
#include <zephyr/drivers/clock_control/nrf_clock_control.h>
#include <zephyr/sys/onoff.h>
#include <zephyr/sys/poweroff.h>
#include <hal/nrf_gpio.h>
#include <nrfx.h>
#include <nrf_erratas.h>
#include <soc/nrfx_coredep.h>
#include "tag.h"
#include "logique.h"

#define FW 6
#define RAFALE_US 250
#define SEUIL_REVEIL 10            /* comparateur d'alimentation : 2,3 V (code 4 = 1,7 V, pas de 0,1 V) */
#define SEUIL_GARDE 6              /* 1,9 V : VDD ne doit pas passer dessous pendant une emission */
#define SEUIL_ECOUTE 8             /* 2,1 V : alerte pendant une ecoute (evenement plus long, marge plus large) */
#define SEUIL_CALIBRAGE 10         /* 2,3 V : alerte pendant un calibrage de l'horloge (15 ms : marge plus large encore) */

/* Le calibrage de l'horloge lente et la mesure de temperature sont faits ici, a un moment choisi : les pilotes de
 * Zephyr qui les feraient de leur cote (un calibrage toutes les 4 s, n'importe quand) ne doivent pas etre compiles. */
BUILD_ASSERT(!IS_ENABLED(CONFIG_CLOCK_CONTROL_NRF_K32SRC_RC_CALIBRATION), "prj.conf : CONFIG_CLOCK_CONTROL_NRF_K32SRC_RC_CALIBRATION=n");
BUILD_ASSERT(!IS_ENABLED(CONFIG_TEMP_NRF5), "le capteur de temperature est lu directement : pas de pilote Zephyr");
BUILD_ASSERT(CONFIG_TAG_CANAL == 0 || (CONFIG_TAG_CANAL >= 37 && CONFIG_TAG_CANAL <= 39), "TAG_CANAL : 0, 37, 38 ou 39");

static const struct gpio_dt_spec lum = GPIO_DT_SPEC_GET(DT_NODELABEL(lumiere), gpios);
static const struct gpio_dt_spec chg = GPIO_DT_SPEC_GET(DT_NODELABEL(chargeur), gpios);
static const struct device *wdt = DEVICE_DT_GET(DT_NODELABEL(wdt));
static int canal_wdt = -1;

static uint8_t id, adr[6], pdu[TRAME_PDU], mfr[13], cle[32]; static bool cle_ok;
static uint8_t seq, pile = 70, temp40;
static bool a_plat;                                      /* VDD au repos sous 2,0 V : la pile est vide */
static int sombre, clair; static bool nuit, sur_chargeur;
static int64_t noir_depuis = -1;
static int64_t chg_ms = -1;                              /* dernier passage noir <-> jour (-1 : pas encore vu) */
static uint8_t prec_code;                                /* duree codee de la periode precedente (0 : inconnue) */
static puis_t puis;
static ecoute_tag_t ec;
static cal_t calib;
static ordres_t od;
static uint32_t raison;                                  /* causes du redemarrage (RESETREAS), lues au tout debut */

static int repos_mv(void) { return pile ? tag_pile_mv(pile) : 2000; }
/* sur le chargeur la puissance est tenue au plus bas (la pile doit se remplir), sauf en mode recherche */
static bool au_ralenti(void) { return sur_chargeur && !od.rech; }
static int dbm_emis(void) { return au_ralenti() ? 0 : puis_dbm(&puis); }

/* ---------- tension ----------
 * Le comparateur d'alimentation ne fonctionne que si l'horloge rapide tourne : processeur eveille (les mesures
 * ci-dessous) ou quartz en marche (les gardes : le quartz est demande avant, rendu apres). */
/* VDD est-il sous le seuil s du comparateur d'alimentation ? (4 = 1,7 V ... 15 = 2,8 V) */
static bool vdd_sous(uint32_t s)
{
	NRF_POWER->EVENTS_POFWARN = 0;
	NRF_POWER->POFCON = (s << POWER_POFCON_THRESHOLD_Pos) | POWER_POFCON_POF_Msk;
	nrfx_coredep_delay_us(30);                                /* boucle calibree : marche aussi avant le noyau */
	bool sous = NRF_POWER->EVENTS_POFWARN != 0;
	NRF_POWER->POFCON = 0;
	NRF_POWER->EVENTS_POFWARN = 0;
	return sous;
}
/* garde pendant un evenement radio : VDD est-il passe sous le seuil ? */
static void garde_armer(uint32_t seuil)
{
	NRF_POWER->EVENTS_POFWARN = 0;
	NRF_POWER->POFCON = (seuil << POWER_POFCON_THRESHOLD_Pos) | POWER_POFCON_POF_Msk;
}
static bool garde_lire(void)
{
	bool creux = NRF_POWER->EVENTS_POFWARN != 0;
	NRF_POWER->POFCON = 0;
	NRF_POWER->EVENTS_POFWARN = 0;
	return creux;
}

/* Tout debut du demarrage, avant le noyau : si VDD est sous 2,3 V (condensateurs pas encore recharges apres une
 * coupure, pile faible), on arme le chien de garde a 2 s et on dort. La puce redemarre alors, condensateurs recharges
 * par la pile. Une seule attente : apres un redemarrage par le chien de garde, on demarre quoi qu'il arrive. Une pile
 * entre 2,0 et 2,3 V demarre donc quand meme, a puissance et rythme reduits, et un comparateur qui se tromperait ne
 * bloque pas le tag. Le temoin est RESETREAS, que ce redemarrage conserve (GPREGRET, lui, est remis a zero par le
 * chien de garde : un compteur d'attentes n'y survivrait pas). */
static int attendre_la_tension(void)
{
	/* Erratum 246 de la puce, « consommation supplementaire intermittente a l'endormissement » : environ 350 uA en
	 * veille, par moments, jusqu'a l'acces memoire suivant de la radio (ce tag en consomme 85 de jour et 9 la nuit).
	 * Contournement donne par Nordic, a appliquer apres chaque redemarrage ; ni le demarrage de la puce ni Zephyr ne
	 * le font (docs/AMELIORATIONS.md, section 10). Cout annonce : 40 uA au plus, seulement horloge rapide en marche. */
	BUILD_ASSERT(NRF52_ERRATA_246_PRESENT, "erratum 246 : puce non reconnue par l'en-tete de Nordic, le contournement serait retire");
	if (nrf52_errata_246()) *(volatile uint32_t *)0x4007AC84ul = 0x00000002ul;
	raison = NRF_POWER->RESETREAS;
	NRF_POWER->RESETREAS = raison;                            /* ecrire 1 efface : le temoin ne vaut que pour ce demarrage */
	if ((raison & POWER_RESETREAS_DOG_Msk) || !vdd_sous(SEUIL_REVEIL)) return 0;
	NRF_WDT->CONFIG = WDT_CONFIG_SLEEP_Run << WDT_CONFIG_SLEEP_Pos;
	NRF_WDT->CRV = 2 * 32768 - 1;
	NRF_WDT->RREN = WDT_RREN_RR0_Msk;
	NRF_WDT->TASKS_START = 1;
	for (;;) __WFE();
	return 0;
}
SYS_INIT(attendre_la_tension, PRE_KERNEL_1, 0);
/* Redemarrage sans cause connue de la puce (ni J-Link, ni reveil par le chargeur) : c'est une mise sous tension ou
 * une coupure pour tension trop basse, ou le chien de garde. On repart alors au plus bas (main). */
static bool depart_prudent(void)
{
	return !(raison & (POWER_RESETREAS_RESETPIN_Msk | POWER_RESETREAS_SREQ_Msk | POWER_RESETREAS_OFF_Msk | POWER_RESETREAS_DIF_Msk));
}

static void mesurer_pile(void)
{
	/* plus haut seuil du comparateur (1,7 a 2,8 V) sous lequel VDD ne descend pas, au repos */
	int v = 0;
	for (int s = 15; s >= 4; s--) if (!vdd_sous(s)) { v = 170 + (s - 4) * 10; break; }   /* en centiemes de V */
	/* pile vide : deux mesures de suite entre 1,7 et 2,0 V (aucun seuil franchi = mesure impossible, pas une pile vide) */
	static uint8_t bas;
	bas = (v > 0 && v < 200) ? (uint8_t)(bas + 1) : 0;
	a_plat = bas >= 2;
	if (v >= 280) v = 290;                                    /* au-dessus de 2,8 V : pas de mesure plus fine */
	pile = v ? (uint8_t)(v + 5 - 200 < 0 ? 0 : v + 5 - 200) : 0;
}

/* ---------- quartz 32 MHz : en marche le temps d'un evenement radio ---------- */
static struct onoff_manager *hf;
static struct onoff_client hf_client;
static K_SEM_DEFINE(hf_pret, 0, 1);
static void hf_demarre(struct onoff_manager *m, struct onoff_client *c, uint32_t e, int res)
{
	ARG_UNUSED(m); ARG_UNUSED(c); ARG_UNUSED(e); ARG_UNUSED(res);
	k_sem_give(&hf_pret);
}
static bool quartz_marche(void)
{
	k_sem_reset(&hf_pret);
	sys_notify_init_callback(&hf_client.notify, hf_demarre);
	if (onoff_request(hf, &hf_client) < 0) return false;
	if (k_sem_take(&hf_pret, K_MSEC(20)) != 0) { onoff_cancel_or_release(hf, &hf_client); return false; }
	return true;                                              /* le processeur a dormi pendant le demarrage du quartz */
}
static void quartz_arret(void) { onoff_release(hf); }

/* ---------- radio ---------- */
#define NRX 2                                             /* paquets gardes par fenetre d'ecoute */
static uint8_t rxbuf[40], recu[NRX][40];
static volatile uint8_t n_recu;
static K_SEM_DEFINE(radio_fin, 0, 1);

static void radio_isr(const void *arg)
{
	ARG_UNUSED(arg);
	if (NRF_RADIO->EVENTS_END && (NRF_RADIO->INTENSET & RADIO_INTENSET_END_Msk)) {             /* ecoute : un paquet vient d'arriver */
		NRF_RADIO->EVENTS_END = 0; (void)NRF_RADIO->EVENTS_END;
		/* on ne garde qu'un ordre pour ce tag, pas encore accuse : sa signature sera verifiee apres l'ecoute */
		if ((NRF_RADIO->CRCSTATUS & 1) && n_recu < NRX && pdu_a_verifier(rxbuf, id, od.ack)) { memcpy(recu[n_recu], rxbuf, sizeof rxbuf); n_recu++; }
		NRF_RADIO->TASKS_START = 1;                                                       /* et on continue d'ecouter */
	}
	if (NRF_RADIO->EVENTS_DISABLED && (NRF_RADIO->INTENSET & RADIO_INTENSET_DISABLED_Msk)) {   /* emission terminee */
		NRF_RADIO->INTENCLR = RADIO_INTENCLR_DISABLED_Msk; (void)NRF_RADIO->INTENSET;
		k_sem_give(&radio_fin);
	}
}

static void radio_regler(void)
{
	NRF_RADIO->MODE = RADIO_MODE_MODE_Ble_1Mbit << RADIO_MODE_MODE_Pos;
	/* montee rapide ; entre la fin de la montee et le debut du paquet, la radio emet la frequence centrale :
	 * c'est cette porteuse non modulee qui sert de rafale */
	NRF_RADIO->MODECNF0 = (RADIO_MODECNF0_RU_Fast << RADIO_MODECNF0_RU_Pos) | (RADIO_MODECNF0_DTX_Center << RADIO_MODECNF0_DTX_Pos);
	NRF_RADIO->PCNF0 = (8UL << RADIO_PCNF0_LFLEN_Pos) | (1UL << RADIO_PCNF0_S0LEN_Pos) | (0UL << RADIO_PCNF0_S1LEN_Pos);
	NRF_RADIO->PCNF1 = (37UL << RADIO_PCNF1_MAXLEN_Pos) | (0UL << RADIO_PCNF1_STATLEN_Pos) | (3UL << RADIO_PCNF1_BALEN_Pos)
			 | (RADIO_PCNF1_ENDIAN_Little << RADIO_PCNF1_ENDIAN_Pos) | (RADIO_PCNF1_WHITEEN_Enabled << RADIO_PCNF1_WHITEEN_Pos);
	NRF_RADIO->BASE0 = 0x89BED600UL;                          /* adresse d'acces des annonces Bluetooth : 0x8E89BED6 */
	NRF_RADIO->PREFIX0 = 0x8EUL;
	NRF_RADIO->TXADDRESS = 0;
	NRF_RADIO->RXADDRESSES = 1;
	NRF_RADIO->CRCCNF = (RADIO_CRCCNF_LEN_Three << RADIO_CRCCNF_LEN_Pos) | (RADIO_CRCCNF_SKIPADDR_Skip << RADIO_CRCCNF_SKIPADDR_Pos);
	NRF_RADIO->CRCPOLY = 0x00065BUL;
	NRF_RADIO->CRCINIT = 0x555555UL;
	IRQ_CONNECT(RADIO_IRQn, 1, radio_isr, NULL, 0);
	irq_enable(RADIO_IRQn);
}
/* attente active, bornee au plus juste : le processeur eveille tire 4 mA, que la pile ne fournit pas longtemps */
static bool attendre(volatile uint32_t *evenement, int us_max)
{
	for (int us = 0; us < us_max && !*evenement; us += 10) nrfx_coredep_delay_us(10);
	return *evenement != 0;
}
/* arret de la radio, quoi qu'il se soit passe */
static void radio_couper(void)
{
	NRF_RADIO->INTENCLR = RADIO_INTENCLR_END_Msk | RADIO_INTENCLR_DISABLED_Msk;
	NRF_RADIO->SHORTS = 0;
	if (!NRF_RADIO->EVENTS_DISABLED) { NRF_RADIO->TASKS_DISABLE = 1; attendre(&NRF_RADIO->EVENTS_DISABLED, 200); }
}

/* Une trame sur un canal d'annonce (37 a 39). Le processeur dort pendant l'emission. */
static void emettre_trame(int canal)
{
	/* la trame est refaite a chaque emission : un accuse d'ordre part des la trame suivante */
	trame_remplir(mfr, id, seq, pile, nuit, temp40, od.ack, sur_chargeur, od.rech, dbm_emis(), FW, prec_code,
		      chg_ms >= 0 ? tag_duree_code((uint32_t)((k_uptime_get() - chg_ms) / 1000)) : 0);
	trame_pdu(pdu, adr, mfr);
	if (!quartz_marche()) return;
	garde_armer(SEUIL_GARDE);
	NRF_RADIO->TXPOWER = (uint32_t)(uint8_t)dbm_emis();
	NRF_RADIO->FREQUENCY = (uint32_t)(canal_mhz(canal) - 2400);
	NRF_RADIO->DATAWHITEIV = (uint32_t)canal;                 /* blanchiment : numero du canal */
	NRF_RADIO->PACKETPTR = (uint32_t)pdu;
	NRF_RADIO->SHORTS = RADIO_SHORTS_READY_START_Msk | RADIO_SHORTS_END_DISABLE_Msk;
	k_sem_reset(&radio_fin);
	NRF_RADIO->EVENTS_DISABLED = 0;
	NRF_RADIO->INTENSET = RADIO_INTENSET_DISABLED_Msk;
	NRF_RADIO->TASKS_TXEN = 1;
	k_sem_take(&radio_fin, K_MSEC(5));                        /* 0,3 ms en pratique */
	radio_couper();
	bool creux = garde_lire();
	quartz_arret();
	if (!au_ralenti()) puis_suite(&puis, creux, repos_mv());
}

/* Variante d'essai : rafale de porteuse pure (frequence en MHz) pour l'ecoute a bande etroite. */
static void emettre_rafale(int mhz)
{
	if (!quartz_marche()) return;
	garde_armer(SEUIL_GARDE);
	NRF_RADIO->TXPOWER = (uint32_t)(uint8_t)dbm_emis();
	NRF_RADIO->FREQUENCY = (uint32_t)(mhz - 2400);
	NRF_RADIO->SHORTS = 0;                                    /* pas de paquet : la radio reste sur sa porteuse */
	NRF_RADIO->EVENTS_READY = 0; NRF_RADIO->EVENTS_DISABLED = 0;
	NRF_RADIO->TASKS_TXEN = 1;
	attendre(&NRF_RADIO->EVENTS_READY, 300);
	nrfx_coredep_delay_us(RAFALE_US);
	NRF_RADIO->TASKS_DISABLE = 1;
	attendre(&NRF_RADIO->EVENTS_DISABLED, 200);
	radio_couper();
	bool creux = garde_lire();
	quartz_arret();
	if (!au_ralenti()) puis_suite(&puis, creux, repos_mv());
}

/* Ecoute des ordres : une fenetre de 0,5 a 1,5 ms sur un canal d'annonce (logique.h). Le processeur dort ;
 * l'interruption garde les ordres adresses a ce tag. La signature est verifiee apres, radio coupee. */
static void ecouter(int canal)
{
	if (!quartz_marche()) return;
	garde_armer(SEUIL_ECOUTE);
	n_recu = 0;
	NRF_RADIO->FREQUENCY = (uint32_t)(canal_mhz(canal) - 2400);
	NRF_RADIO->DATAWHITEIV = (uint32_t)canal;
	NRF_RADIO->PACKETPTR = (uint32_t)rxbuf;
	NRF_RADIO->SHORTS = RADIO_SHORTS_READY_START_Msk;
	NRF_RADIO->EVENTS_END = 0; NRF_RADIO->EVENTS_DISABLED = 0;
	NRF_RADIO->INTENSET = RADIO_INTENSET_END_Msk;
	NRF_RADIO->TASKS_RXEN = 1;
	k_sleep(K_USEC(ecoute_us(&ec) + 40));                     /* 40 us : montee du recepteur */
	radio_couper();
	bool alerte = garde_lire();
	quartz_arret();
	ecoute_suite(&ec, alerte, repos_mv());
	if (!n_recu) return;
	/* Verifier une signature, c'est une demi-milliseconde de calcul : elle attend 40 ms, que la pile ait recharge les
	 * condensateurs (le pas suivant du cycle est a 83 ms de l'ecoute). */
	k_sleep(K_MSEC(40));
	for (int i = 0; i < n_recu; i++) {
		uint8_t t, num, o;
		if (!pdu_ordre(recu[i], cle_ok ? cle : NULL, &t, &num, &o)) continue;
		if (ordre_appliquer(&od, id, t, num, o, k_uptime_get()) == EFFET_RECH) puis_depart(&puis, repos_mv());   /* recherche : la puissance que la pile permet */
	}
}

/* ---------- horloge lente ----------
 * Calibrage de l'oscillateur a 32 kHz sur le quartz (logique.h) : une quinzaine de millisecondes, processeur endormi.
 * Renvoie true si VDD est passe sous 2,3 V pendant ce temps (ou si le quartz n'a pas demarre). */
static bool calibrer_horloge(void)
{
	if (!quartz_marche()) return true;
	garde_armer(SEUIL_CALIBRAGE);
	NRF_CLOCK->EVENTS_DONE = 0;
	NRF_CLOCK->TASKS_CAL = 1;
	k_sleep(K_MSEC(6));                                       /* le processeur dort ; le quartz reste en marche */
	for (int i = 0; i < 20 && !NRF_CLOCK->EVENTS_DONE; i++) k_sleep(K_MSEC(1));   /* fini des que la puce le dit ; 26 ms au plus */
	NRF_CLOCK->EVENTS_DONE = 0;
	bool alerte = garde_lire();
	quartz_arret();
	return alerte;
}

/* ---------- mesures ---------- */
/* Capteur de lumiere : un phototransistor et 10 Mohm, donc un niveau qui varie lentement et peut rester longtemps entre
 * les seuils bas et haut de l'entree (penombre). Une entree numerique laissee branchee sur un tel niveau consomme : les
 * fiches Nordic demandent de l'eviter. Le tampon d'entree n'est donc branche que le temps de la lecture, toutes les
 * 2 s ; il reste debranche le reste du temps, et tag eteint (la configuration des broches est conservee a l'arret). */
static bool lumiere(void)
{
	nrf_gpio_cfg_input(lum.pin, NRF_GPIO_PIN_NOPULL);
	nrfx_coredep_delay_us(20);
	bool l = nrf_gpio_pin_read(lum.pin) != 0;
	nrf_gpio_cfg_default(lum.pin);
	return l;
}
static int temperature(void)
{
	NRF_TEMP->EVENTS_DATARDY = 0;
	NRF_TEMP->TASKS_START = 1;
	attendre(&NRF_TEMP->EVENTS_DATARDY, 200);                 /* 36 us */
	int t = (int32_t)NRF_TEMP->TEMP / 4;
	NRF_TEMP->TASKS_STOP = 1;
	return t;
}
/* Toutes les 2 s, 83 ms apres la derniere emission. Renvoie true quand la pile vient d'etre mesuree (une fois par
 * minute) : pres d'une demi-milliseconde de processeur, apres laquelle il ne faut pas emettre tout de suite. */
static bool mesurer(void)
{
	static int n;
	bool l = lumiere();
	if (l) { clair++; sombre = 0; } else { sombre++; clair = 0; }
	/* 2 mesures de suite (4 s) : l'appli compte elle-meme les sorties (calc/activite.ts) et la recette des cartes
	 * demande de cacher le tag dans la main quelques secondes */
	bool avant = nuit;
	if (sombre >= 2 && !nuit) { nuit = true; noir_depuis = k_uptime_get(); }
	if (clair >= 2) { nuit = false; noir_depuis = -1; }
	if (nuit != avant) {                                      /* chrono du tag : la periode qui se termine devient la precedente */
		int64_t now = k_uptime_get();
		prec_code = chg_ms >= 0 ? tag_duree_code((uint32_t)((now - chg_ms) / 1000)) : 0;
		chg_ms = now;
	}
	bool pose = gpio_pin_get_dt(&chg) == 1;
	if (sur_chargeur && !pose) { puis_depart(&puis, repos_mv()); ecoute_depart(&ec); }   /* retire du chargeur : pile fraiche */
	sur_chargeur = pose;
	if (n++ % 30) return false;
	int e = temperature() + 40; if (e < 1) e = 1; if (e > 127) e = 127;      /* toutes les minutes */
	temp40 = (uint8_t)e;
	mesurer_pile();
	return true;
}

static void eteindre(void)
{
	radio_couper();
	/* reveil : pose sur le chargeur (contact tire au 3,0 V) */
	nrf_gpio_cfg_sense_input(1, NRF_GPIO_PIN_PULLDOWN, NRF_GPIO_PIN_SENSE_HIGH);
	sys_poweroff();
}

static void numero_et_cle(void)
{
	uint32_t c0 = NRF_UICR->CUSTOMER[0];
	id = (uint8_t)c0;
	if (!id || id > 250) id = (uint8_t)(NRF_FICR->DEVICEID[0] % 250) + 1;   /* tag non programme : numero tire de la puce */
	trame_adresse(adr, NRF_FICR->DEVICEADDR[0], NRF_FICR->DEVICEADDR[1]);
	cle_ok = false;
	for (int i = 0; i < 8; i++) { uint32_t w = NRF_UICR->CUSTOMER[1 + i]; memcpy(cle + 4 * i, &w, 4); if (w != 0xFFFFFFFF) cle_ok = true; }
}

int main(void)
{
	nrf_gpio_cfg_default(lum.pin);                            /* capteur de lumiere : entree branchee a la lecture seulement */
	gpio_pin_configure_dt(&chg, GPIO_INPUT | GPIO_PULL_DOWN);
	numero_et_cle();
	hf = z_nrf_clock_control_get_onoff(CLOCK_CONTROL_NRF_SUBSYS_HF);
	radio_regler();
	/* chien de garde de 10 s, nourri toutes les 2 s ; il compte aussi pendant le sommeil (le tag dort presque tout le temps) */
	struct wdt_timeout_cfg wc = { .window = { 0, 10000 }, .flags = WDT_FLAG_RESET_SOC };
	if (device_is_ready(wdt) && (canal_wdt = wdt_install_timeout(wdt, &wc)) >= 0) wdt_setup(wdt, WDT_OPT_PAUSE_HALTED_BY_DBG);
	/* le demarrage a tire sur les condensateurs : la pile les recharge avant la premiere mesure, faite au repos */
	k_sleep(K_MSEC(200));
	mesurer();
	if (depart_prudent()) {
		/* Apres une coupure : une seconde de plus sans radio, et une seconde mesure. Deux mesures sous 2,0 V : la pile
		 * est vide, le tag s'eteint (le chargeur le rallume) au lieu d'enchainer les coupures jusqu'a la vider tout a fait. */
		k_sleep(K_SECONDS(1));
		mesurer_pile();
		if (a_plat && !sur_chargeur) eteindre();
		puis_prudent(&puis); ecoute_suspendre(&ec); calib.pause = CAL_PAUSE_DEPART;
	} else { puis_depart(&puis, repos_mv()); ecoute_depart(&ec); }

	const uint32_t cycle = cycle_tics(id, CONFIG_SYS_CLOCK_TICKS_PER_SEC);   /* 500 a 515 ms selon le numero du tag */
	int64_t debut = k_uptime_ticks() + cycle / PAS_PAR_CYCLE;
	for (uint32_t n = 0; ; n++, debut += cycle) {
		situation_t s = {
			.rech = od.rech, .chargeur = sur_chargeur, .a_bout = puis.a_bout, .rafale = IS_ENABLED(CONFIG_TAG_RAFALE),
			.canal = CONFIG_TAG_CANAL,
			.pause_nuit = nuit && noir_depuis >= 0 && k_uptime_get() - noir_depuis > 3600000,   /* au nid depuis une heure */
			.repos_mv = repos_mv(), .cran_ecoute = ec.cran,
		};
		plan_t plan;
		plan_faire(&plan, &s);
		for (int pas = 0; pas < PAS_PAR_CYCLE; pas++) {
			int canal = 0, action = plan_pas(&plan, n, pas, &canal);
			bool mesures = mesures_prevues(n, pas);
			bool calibrage = plan_calibrage(&plan, n, pas, action) && cal_permis(&calib, repos_mv());
			if (action == PAS_RIEN && !mesures && !calibrage) continue;
			k_sleep(K_TIMEOUT_ABS_TICKS(debut + pas_tics(pas, cycle)));
			if (mesures) {                                    /* au repos, avant l'emission eventuelle de ce pas */
				if (mesurer()) action = PAS_RIEN;             /* pile mesuree : la trame de ce pas (mode recherche) saute */
				if (ec.cran == ECOUTE_SUSPENDUE) ecoute_sautee(&ec);
				if (canal_wdt >= 0) wdt_feed(wdt, canal_wdt);
			}
			if (plan_nouvelle(&plan, n, pas)) seq++;
			if (action == PAS_TRAME) emettre_trame(canal);
			else if (action == PAS_RAFALE) emettre_rafale(rafale_mhz(id));
			else if (action == PAS_ECOUTE) ecouter(canal);
			if (calibrage) cal_suite(&calib, calibrer_horloge());
		}
		if (ordres_temps(&od, sur_chargeur, k_uptime_get())) eteindre();      /* ordre d'extinction, 5 s apres son accuse */
		if (a_plat && !sur_chargeur) eteindre();                              /* sous 2,0 V au repos : ne pas vider la pile davantage */
	}
	return 0;
}
