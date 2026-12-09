/* Emetteur d'essai du kit : une carte voie (la cinquieme, nRF52840) qui emet les trames d'un tag au firmware 6, a une
 * puissance connue, sur une alimentation ordinaire. NON ESSAYE SUR CARTE.
 *
 * A quoi il sert : essayer le toit, le portatif et l'appli sans dependre des tags ni de leur pile ; mesurer la portee
 * et les antennes ; essayer les ordres (ping, recherche, fin, extinction) de bout en bout.
 *
 * Ce qu'il fait comme un tag au firmware 6 (firmware/tag) : memes paquets, construits par le meme code (logique.h du
 * tag) ; meme cycle (500 a 515 ms selon le numero), un canal par emission (37 au debut, 38 au tiers du cycle, 39 aux
 * deux tiers) ; meme ecoute des ordres, une fenetre de 1,5 ms toutes les 2 s, signature verifiee par la cle du kit ;
 * meme mode recherche.
 * Ce qu'il ne fait pas : regler sa puissance et son rythme sur une pile (il n'en a pas), dormir entre deux trames.
 *
 * Reglages par les cavaliers de J5, relus toutes les 2 s (src/reglages.h) :
 *   ID0, ID1 : puissance emise, +8 dBm (aucun), 0 dBm (ID0), -8 dBm (ID1), -20 dBm (les deux). La trame annonce
 *              toujours +8 dBm : les niveaux affiches baissent de 8, 16 ou 28 dB, comme si le tag s'eloignait ;
 *   ID2      : scenario « nid », 3 min dehors puis 1 min au nid, en boucle.
 * Numero et cle du kit dans l'UICR, par firmware/tag/programmer.py comme pour un tag ; sans numero : 250.
 * LED : un eclat par cycle (deux en mode recherche).
 *
 * ANTENNE : l'emetteur sort par la prise du module. Le cable qui relie d'ordinaire cette prise au preampli de la carte
 * doit etre retire et l'antenne branchee sur le module : le preampli ne marche que dans le sens de la reception.
 * Variantes : rafale.conf (CONFIG_EMETTEUR_RAFALE), la rafale de porteuse de l'ecoute a bande etroite, en plus ;
 * canal.conf (CONFIG_EMETTEUR_CANAL), toutes les trames sur un seul canal d'annonce, comme la variante du tag. */
#include <zephyr/kernel.h>
#include <zephyr/irq.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/drivers/clock_control.h>
#include <zephyr/drivers/clock_control/nrf_clock_control.h>
#include <zephyr/sys/onoff.h>
#include <zephyr/sys/poweroff.h>
#include <nrfx.h>
#include <soc/nrfx_coredep.h>
#include <string.h>
#include "tag.h"
#include "logique.h"
#include "reglages.h"

#define FW 6                                               /* numero de firmware annonce : celui du tag imite */
#define PILE_ANNONCEE 95                                   /* 2,95 V : ce qu'annonce un tag dont la pile depasse 2,8 V */
#define RAFALE_US 250
#define ECOUTE_US 1500                                     /* fenetre d'un tag a pile pleine */
BUILD_ASSERT(CONFIG_SYS_CLOCK_TICKS_PER_SEC >= 10000, "horloge trop grossiere pour un cycle en 6 pas de 83 ms");
BUILD_ASSERT(CONFIG_EMETTEUR_CANAL == 0 || (CONFIG_EMETTEUR_CANAL >= 37 && CONFIG_EMETTEUR_CANAL <= 39), "EMETTEUR_CANAL : 0, 37, 38 ou 39");

static const struct gpio_dt_spec cav[3] = { GPIO_DT_SPEC_GET(DT_NODELABEL(id0), gpios), GPIO_DT_SPEC_GET(DT_NODELABEL(id1), gpios),
					    GPIO_DT_SPEC_GET(DT_NODELABEL(id2), gpios) };
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_NODELABEL(led), gpios);
static const struct device *wdt = DEVICE_DT_GET(DT_NODELABEL(wdt0));
static int canal_wdt = -1;

static uint8_t id, adr[6], pdu[TRAME_PDU], mfr[13], cle[32]; static bool cle_ok;
static uint8_t seq;
static int dbm = EMETTEUR_DBM_ANNONCE;                     /* puissance reellement emise (cavaliers) */
static etat_emetteur_t etat;
static ordres_t od;

/* ---------- radio : memes reglages que le tag (firmware/tag/src/main.c) ---------- */
#define NRX 2
static uint8_t rxbuf[40], recu[NRX][40];
static volatile uint8_t n_recu;
static K_SEM_DEFINE(radio_fin, 0, 1);

static void radio_isr(const void *arg)
{
	ARG_UNUSED(arg);
	if (NRF_RADIO->EVENTS_END && (NRF_RADIO->INTENSET & RADIO_INTENSET_END_Msk)) {             /* ecoute : un paquet vient d'arriver */
		NRF_RADIO->EVENTS_END = 0; (void)NRF_RADIO->EVENTS_END;
		if ((NRF_RADIO->CRCSTATUS & 1) && n_recu < NRX && pdu_a_verifier(rxbuf, id, od.ack)) { memcpy(recu[n_recu], rxbuf, sizeof rxbuf); n_recu++; }
		NRF_RADIO->TASKS_START = 1;
	}
	if (NRF_RADIO->EVENTS_DISABLED && (NRF_RADIO->INTENSET & RADIO_INTENSET_DISABLED_Msk)) {   /* emission terminee */
		NRF_RADIO->INTENCLR = RADIO_INTENCLR_DISABLED_Msk; (void)NRF_RADIO->INTENSET;
		k_sem_give(&radio_fin);
	}
}
static void radio_regler(void)
{
	NRF_RADIO->MODE = RADIO_MODE_MODE_Ble_1Mbit << RADIO_MODE_MODE_Pos;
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
static bool attendre(volatile uint32_t *evenement, int us_max)
{
	for (int us = 0; us < us_max && !*evenement; us += 10) nrfx_coredep_delay_us(10);
	return *evenement != 0;
}
static void radio_couper(void)
{
	NRF_RADIO->INTENCLR = RADIO_INTENCLR_END_Msk | RADIO_INTENCLR_DISABLED_Msk;
	NRF_RADIO->SHORTS = 0;
	if (!NRF_RADIO->EVENTS_DISABLED) { NRF_RADIO->TASKS_DISABLE = 1; attendre(&NRF_RADIO->EVENTS_DISABLED, 200); }
}
/* une trame sur un canal d'annonce (37 a 39) */
static void emettre_trame(int canal)
{
	int64_t ms = k_uptime_get();
	/* temperature : 0 = inconnue (le capteur de la puce sert au calibrage de l'horloge, fait ici par Zephyr) */
	trame_remplir(mfr, id, seq, PILE_ANNONCEE, etat.nid, 0, od.ack, false, od.rech, EMETTEUR_DBM_ANNONCE, FW, etat.prec, etat_cours(&etat, ms));
	trame_pdu(pdu, adr, mfr);
	NRF_RADIO->TXPOWER = emetteur_txpower(dbm);
	NRF_RADIO->FREQUENCY = (uint32_t)(canal_mhz(canal) - 2400);
	NRF_RADIO->DATAWHITEIV = (uint32_t)canal;
	NRF_RADIO->PACKETPTR = (uint32_t)pdu;
	NRF_RADIO->SHORTS = RADIO_SHORTS_READY_START_Msk | RADIO_SHORTS_END_DISABLE_Msk;
	k_sem_reset(&radio_fin);
	NRF_RADIO->EVENTS_DISABLED = 0;
	NRF_RADIO->INTENSET = RADIO_INTENSET_DISABLED_Msk;
	NRF_RADIO->TASKS_TXEN = 1;
	k_sem_take(&radio_fin, K_MSEC(5));
	radio_couper();
}
/* variante : rafale de porteuse pure (frequence en MHz) pour l'ecoute a bande etroite */
static void emettre_rafale(int mhz)
{
	NRF_RADIO->TXPOWER = emetteur_txpower(dbm);
	NRF_RADIO->FREQUENCY = (uint32_t)(mhz - 2400);
	NRF_RADIO->SHORTS = 0;
	NRF_RADIO->EVENTS_READY = 0; NRF_RADIO->EVENTS_DISABLED = 0;
	NRF_RADIO->TASKS_TXEN = 1;
	attendre(&NRF_RADIO->EVENTS_READY, 300);
	nrfx_coredep_delay_us(RAFALE_US);
	NRF_RADIO->TASKS_DISABLE = 1;
	attendre(&NRF_RADIO->EVENTS_DISABLED, 200);
	radio_couper();
}
/* ecoute des ordres : une fenetre sur un canal d'annonce, comme le tag ; signature verifiee ensuite, radio coupee */
static void ecouter(int canal)
{
	n_recu = 0;
	NRF_RADIO->FREQUENCY = (uint32_t)(canal_mhz(canal) - 2400);
	NRF_RADIO->DATAWHITEIV = (uint32_t)canal;
	NRF_RADIO->PACKETPTR = (uint32_t)rxbuf;
	NRF_RADIO->SHORTS = RADIO_SHORTS_READY_START_Msk;
	NRF_RADIO->EVENTS_END = 0; NRF_RADIO->EVENTS_DISABLED = 0;
	NRF_RADIO->INTENSET = RADIO_INTENSET_END_Msk;
	NRF_RADIO->TASKS_RXEN = 1;
	k_sleep(K_USEC(ECOUTE_US + 40));                          /* 40 us : montee du recepteur */
	radio_couper();
	for (int i = 0; i < n_recu; i++) {
		uint8_t t, num, o;
		if (pdu_ordre(recu[i], cle_ok ? cle : NULL, &t, &num, &o)) ordre_appliquer(&od, id, t, num, o, k_uptime_get());
	}
}

/* ---------- reglages, relus toutes les 2 s ---------- */
static void regler(void)
{
	bool c0 = gpio_pin_get_dt(&cav[0]) == 1, c1 = gpio_pin_get_dt(&cav[1]) == 1, c2 = gpio_pin_get_dt(&cav[2]) == 1;
	dbm = emetteur_dbm(c0, c1);
	etat_suivre(&etat, c2, k_uptime_get());
}

/* quartz de la radio : mis en marche une fois pour toutes (pas de pile a menager) */
static bool quartz_marche(void)
{
	static struct onoff_client c;
	int res = 0;
	sys_notify_init_spinwait(&c.notify);
	if (onoff_request(z_nrf_clock_control_get_onoff(CLOCK_CONTROL_NRF_SUBSYS_HF), &c) < 0) return false;
	for (int i = 0; i < 100; i++) {
		if (sys_notify_fetch_result(&c.notify, &res) == 0) return res >= 0;
		k_sleep(K_MSEC(1));
	}
	return false;
}

/* ordre d'extinction : comme le tag, qui ne se rallume que sur son chargeur. Ici : couper puis remettre l'alimentation. */
static void eteindre(void)
{
	radio_couper();
	gpio_pin_set_dt(&led, 0);
	sys_poweroff();
}

static void numero_et_cle(void)
{
	uint32_t c0 = NRF_UICR->CUSTOMER[0];
	id = (uint8_t)c0;
	if (c0 > 250 || !id) id = CONFIG_EMETTEUR_NUMERO;         /* carte programmee sans numero */
	trame_adresse(adr, NRF_FICR->DEVICEADDR[0], NRF_FICR->DEVICEADDR[1]);
	cle_ok = false;
	for (int i = 0; i < 8; i++) { uint32_t w = NRF_UICR->CUSTOMER[1 + i]; memcpy(cle + 4 * i, &w, 4); if (w != 0xFFFFFFFF) cle_ok = true; }
}

int main(void)
{
	gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);
	for (int i = 0; i < 3; i++) gpio_pin_configure_dt(&cav[i], GPIO_INPUT);
	numero_et_cle();
	etat_depart(&etat);
	struct wdt_timeout_cfg wc = { .window = { 0, 10000 }, .flags = WDT_FLAG_RESET_SOC };
	if (device_is_ready(wdt) && (canal_wdt = wdt_install_timeout(wdt, &wc)) >= 0) wdt_setup(wdt, WDT_OPT_PAUSE_HALTED_BY_DBG);
	/* sans quartz, la radio n'est pas a sa frequence : LED qui clignote vite, puis le chien de garde relance la carte */
	if (!quartz_marche()) for (;;) { gpio_pin_toggle_dt(&led); k_sleep(K_MSEC(60)); }
	radio_regler();
	regler();

	const uint32_t cycle = cycle_tics(id, CONFIG_SYS_CLOCK_TICKS_PER_SEC);   /* le cycle du tag de ce numero : 500 a 515 ms */
	int64_t debut = k_uptime_ticks() + cycle / PAS_PAR_CYCLE;
	for (uint32_t n = 0; ; n++, debut += cycle) {
		/* le plan d'un tag de jour, pile pleine : trois trames par cycle, une ecoute toutes les 2 s (logique.h du tag) */
		situation_t s = { .rech = od.rech, .rafale = IS_ENABLED(CONFIG_EMETTEUR_RAFALE), .repos_mv = 2950, .cran_ecoute = ECOUTE_CRANS - 1,
				  .canal = CONFIG_EMETTEUR_CANAL };
		plan_t plan;
		plan_faire(&plan, &s);
		for (int pas = 0; pas < PAS_PAR_CYCLE; pas++) {
			int canal = 0, action = plan_pas(&plan, n, pas, &canal);
			bool mesures = mesures_prevues(n, pas);
			if (action == PAS_RIEN && !mesures) continue;
			k_sleep(K_TIMEOUT_ABS_TICKS(debut + pas_tics(pas, cycle)));
			if (mesures) {
				regler();
				if (canal_wdt >= 0) wdt_feed(wdt, canal_wdt);
			}
			bool nouvelle = plan_nouvelle(&plan, n, pas);
			if (nouvelle) seq++;
			gpio_pin_set_dt(&led, nouvelle ? 1 : 0);          /* un eclat par compteur : jusqu'a l'evenement suivant */
			if (action == PAS_TRAME) emettre_trame(canal);
			else if (action == PAS_RAFALE) emettre_rafale(rafale_mhz(id));
			else if (action == PAS_ECOUTE) ecouter(canal);
		}
		if (ordres_temps(&od, false, k_uptime_get())) eteindre();      /* ordre d'extinction, 5 s apres son accuse */
	}
	return 0;
}
