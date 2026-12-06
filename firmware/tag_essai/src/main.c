/* Tag d'essai (nRF52820, carte V4.2) : pour les premiers essais sur pile et pour l'essai d'ecoute a bande etroite
 * (docs/ETUDE_RADIO_TAG.md, docs/ESSAI_BANDE_ETROITE.md). NON ESSAYE SUR CARTE.
 *
 * Difference avec firmware/tag (5.0.1) : la radio est pilotee directement, sans pile Bluetooth, pour ne jamais demander
 * a la pile ML414H (600 ohms) plus que ce que les condensateurs peuvent fournir.
 *   - Une emission = un seul paquet sur un seul canal. Cycle de 500 ms en 6 pas de 83 ms (logique.h) : trame sur le
 *     canal 37, rafale de porteuse, trame sur le 38, rien, trame sur le 39, rien. Les trois trames d'un cycle portent
 *     le meme compteur : toit, portatif et appli voient la meme chose qu'avec le firmware 5.
 *   - Rafale de porteuse pure de 0,25 ms une fois par cycle, sur 2476 a 2478 MHz selon le numero du tag : c'est elle
 *     que cherche l'ecoute a bande etroite (outils/bande_etroite).
 *   - Puissance reglee sur le creux de tension : le comparateur d'alimentation surveille VDD pendant chaque emission.
 *   - Pas d'ecoute (aucun ordre : ni recherche, ni « loin », ni extinction par radio), pas de PHY codee.
 *   - Au reveil, si la tension est basse, la puce se rendort deux secondes (chien de garde) le temps que la pile
 *     recharge les condensateurs ; cinq fois de suite au plus.
 *   - Sous 2,0 V au repos deux minutes de suite, le tag s'eteint ; le poser sur le chargeur le rallume.
 * Meme trame que le firmware 5 (format 2, chrono compris) ; le numero de firmware annonce est 6.
 * Numero du tag dans l'UICR (programmer.py), comme le firmware 5. */
#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/drivers/clock_control.h>
#include <zephyr/drivers/clock_control/nrf_clock_control.h>
#include <zephyr/sys/onoff.h>
#include <zephyr/sys/poweroff.h>
#include <hal/nrf_gpio.h>
#include <nrfx.h>
#include <soc/nrfx_coredep.h>
#include "tag.h"
#include "logique.h"

#define FW 6
#define RAFALE_US 250
#define SEUIL_REVEIL 10            /* comparateur d'alimentation : 2,3 V (code 4 = 1,7 V, pas de 0,1 V) */
#define SEUIL_GARDE 6              /* 1,9 V : VDD ne doit pas passer dessous pendant une emission */
#define CYCLE_TICS (CONFIG_SYS_CLOCK_TICKS_PER_SEC / 2)

static const struct gpio_dt_spec lum = GPIO_DT_SPEC_GET(DT_NODELABEL(lumiere), gpios);
static const struct gpio_dt_spec chg = GPIO_DT_SPEC_GET(DT_NODELABEL(chargeur), gpios);
static const struct device *wdt = DEVICE_DT_GET(DT_NODELABEL(wdt));
static int canal_wdt = -1;

static uint8_t id, adr[6], pdu[TRAME_PDU];
static uint8_t mfr[13] = { 0xFF, 0xFF, 'F', 'R', TAG_FORMAT };
static uint8_t seq, pile = 70, etat;
static bool a_plat;                                      /* VDD au repos sous 2,0 V : la pile est vide */
static int sombre, clair; static bool nuit, sur_chargeur;
static int64_t noir_depuis = -1;
static int64_t chg_ms = -1;                              /* dernier passage noir <-> jour (-1 : pas encore vu) */
static uint8_t prec_code;                                /* duree codee de la periode precedente (0 : inconnue) */
static puis_t puis;

/* ---------- tension ---------- */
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

/* Tout debut du demarrage, avant le noyau : si VDD est sous 2,3 V (condensateurs pas encore recharges apres une
 * coupure, pile faible), on arme le chien de garde a 2 s et on dort. La puce redemarre alors, condensateurs recharges
 * par la pile. Cinq attentes de suite au plus (compteur dans GPREGRET, garde d'un redemarrage a l'autre) : une pile
 * entre 2,0 et 2,3 V demarre quand meme, a puissance et rythme reduits, et un comparateur qui se tromperait ne
 * bloque pas le tag. */
#define ATTENTES_MAX 5
static int attendre_la_tension(void)
{
	uint32_t n = NRF_POWER->GPREGRET & 0xFF;
	if (n >= ATTENTES_MAX || !vdd_sous(SEUIL_REVEIL)) { NRF_POWER->GPREGRET = 0; return 0; }
	NRF_POWER->GPREGRET = n + 1;
	NRF_WDT->CONFIG = WDT_CONFIG_SLEEP_Run << WDT_CONFIG_SLEEP_Pos;
	NRF_WDT->CRV = 2 * 32768 - 1;
	NRF_WDT->RREN = WDT_RREN_RR0_Msk;
	NRF_WDT->TASKS_START = 1;
	for (;;) __WFE();
	return 0;
}
SYS_INIT(attendre_la_tension, PRE_KERNEL_1, 0);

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

/* ---------- quartz 32 MHz : en marche le temps d'une emission ---------- */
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
	NRF_RADIO->CRCCNF = (RADIO_CRCCNF_LEN_Three << RADIO_CRCCNF_LEN_Pos) | (RADIO_CRCCNF_SKIPADDR_Skip << RADIO_CRCCNF_SKIPADDR_Pos);
	NRF_RADIO->CRCPOLY = 0x00065BUL;
	NRF_RADIO->CRCINIT = 0x555555UL;
}
static bool attendre(volatile uint32_t *evenement)        /* 4 ms au plus */
{
	for (int i = 0; i < 400 && !*evenement; i++) k_busy_wait(10);
	return *evenement != 0;
}
/* Une emission. action : PAS_TRAME (canal 37 a 39) ou PAS_RAFALE (frequence en MHz). */
static void emettre(int action, int ou)
{
	if (!quartz_marche()) return;
	NRF_RADIO->TXPOWER = (uint32_t)(uint8_t)puis_dbm(&puis);
	NRF_RADIO->EVENTS_READY = 0; NRF_RADIO->EVENTS_DISABLED = 0;
	NRF_POWER->EVENTS_POFWARN = 0;                            /* garde : creux de tension pendant l'emission */
	NRF_POWER->POFCON = (SEUIL_GARDE << POWER_POFCON_THRESHOLD_Pos) | POWER_POFCON_POF_Msk;
	if (action == PAS_TRAME) {
		NRF_RADIO->FREQUENCY = (uint32_t)(canal_mhz(ou) - 2400);
		NRF_RADIO->DATAWHITEIV = (uint32_t)ou;                /* blanchiment : numero du canal */
		NRF_RADIO->PACKETPTR = (uint32_t)pdu;
		NRF_RADIO->SHORTS = RADIO_SHORTS_READY_START_Msk | RADIO_SHORTS_END_DISABLE_Msk;
		NRF_RADIO->TASKS_TXEN = 1;
		attendre(&NRF_RADIO->EVENTS_DISABLED);
	} else {
		NRF_RADIO->FREQUENCY = (uint32_t)(ou - 2400);
		NRF_RADIO->SHORTS = 0;                                /* pas de paquet : la radio reste sur sa porteuse */
		NRF_RADIO->TASKS_TXEN = 1;
		attendre(&NRF_RADIO->EVENTS_READY);
		k_busy_wait(RAFALE_US);
		NRF_RADIO->TASKS_DISABLE = 1;
		attendre(&NRF_RADIO->EVENTS_DISABLED);
	}
	if (!NRF_RADIO->EVENTS_DISABLED) { NRF_RADIO->SHORTS = 0; NRF_RADIO->TASKS_DISABLE = 1; attendre(&NRF_RADIO->EVENTS_DISABLED); }
	bool creux = NRF_POWER->EVENTS_POFWARN != 0;
	NRF_POWER->POFCON = 0;
	NRF_POWER->EVENTS_POFWARN = 0;
	quartz_arret();
	puis_suite(&puis, creux, tag_pile_mv(pile));
}

/* ---------- mesures ---------- */
static int temperature(void)
{
	NRF_TEMP->EVENTS_DATARDY = 0;
	NRF_TEMP->TASKS_START = 1;
	attendre(&NRF_TEMP->EVENTS_DATARDY);
	int t = (int32_t)NRF_TEMP->TEMP / 4;
	NRF_TEMP->TASKS_STOP = 1;
	return t;
}
static void mesurer(void)                                    /* toutes les 2 s */
{
	static int n;
	bool l = gpio_pin_get_dt(&lum) == 1;
	if (l) { clair++; sombre = 0; } else { sombre++; clair = 0; }
	bool avant = nuit;
	if (sombre >= 2 && !nuit) { nuit = true; noir_depuis = k_uptime_get(); }
	if (clair >= 2) { nuit = false; noir_depuis = -1; }
	if (nuit != avant) {                                      /* chrono du tag : la periode qui se termine devient la precedente */
		int64_t now = k_uptime_get();
		prec_code = chg_ms >= 0 ? tag_duree_code((uint32_t)((now - chg_ms) / 1000)) : 0;
		chg_ms = now;
	}
	sur_chargeur = gpio_pin_get_dt(&chg) == 1;
	if (n++ % 30 == 0) {                                      /* toutes les minutes */
		int e = temperature() + 40; if (e < 1) e = 1; if (e > 127) e = 127;
		etat = (uint8_t)e;
		mesurer_pile();
	}
}

static void eteindre(void)
{
	/* reveil : pose sur le chargeur (contact tire au 3,0 V) */
	nrf_gpio_cfg_sense_input(1, NRF_GPIO_PIN_PULLDOWN, NRF_GPIO_PIN_SENSE_HIGH);
	sys_poweroff();
}

static void numero(void)
{
	uint32_t c0 = NRF_UICR->CUSTOMER[0];
	id = (uint8_t)c0;
	if (!id || id > 250) id = (uint8_t)(NRF_FICR->DEVICEID[0] % 250) + 1;   /* tag non programme : numero tire de la puce */
	trame_adresse(adr, NRF_FICR->DEVICEADDR[0], NRF_FICR->DEVICEADDR[1]);
}

int main(void)
{
	gpio_pin_configure_dt(&lum, GPIO_INPUT);
	gpio_pin_configure_dt(&chg, GPIO_INPUT | GPIO_PULL_DOWN);
	numero();
	hf = z_nrf_clock_control_get_onoff(CLOCK_CONTROL_NRF_SUBSYS_HF);
	radio_regler();
	struct wdt_timeout_cfg wc = { .window = { 0, 10000 }, .flags = WDT_FLAG_RESET_SOC };
	if (device_is_ready(wdt) && (canal_wdt = wdt_install_timeout(wdt, &wc)) >= 0) wdt_setup(wdt, WDT_OPT_PAUSE_HALTED_BY_DBG | WDT_OPT_PAUSE_IN_SLEEP);
	mesurer();
	puis_depart(&puis, tag_pile_mv(pile));

	int64_t debut = k_uptime_ticks() + CYCLE_TICS / PAS_PAR_CYCLE;
	for (uint32_t n = 0; ; n++, debut += CYCLE_TICS) {
		bool pause = nuit && noir_depuis >= 0 && k_uptime_get() - noir_depuis > 3600000;   /* au nid depuis une heure */
		int mv = tag_pile_mv(pile);
		if (n % (uint32_t)cycle_facteur(pause, mv, puis.a_bout) == 0) {
			/* trame : numero, compteur, pile, etat, accuse (aucun ordre), drapeaux (chargeur, puissance, firmware), chrono */
			int dbm = puis_dbm(&puis);
			uint8_t code = dbm >= 8 ? 0 : dbm >= 4 ? 1 : 2;
			mfr[5] = id; mfr[6] = seq++; mfr[7] = pile; mfr[8] = (nuit ? TAG_ETAT_NUIT : 0) | (etat & 0x7f); mfr[9] = 0;
			mfr[10] = (sur_chargeur ? TAG_DRAP_CHARGEUR : 0) | (uint8_t)(code << TAG_DRAP_PUIS_POS) | (FW << 4);
			mfr[11] = prec_code; mfr[12] = chg_ms >= 0 ? tag_duree_code((uint32_t)((k_uptime_get() - chg_ms) / 1000)) : 0;
			trame_pdu(pdu, adr, mfr);
			for (int pas = 0; pas < PAS_PAR_CYCLE; pas++) {
				int ou = 0, action = pas_action(pas, &ou);
				if (action == PAS_RIEN) continue;
				k_sleep(K_TIMEOUT_ABS_TICKS(debut + pas_tics(pas, CYCLE_TICS)));
				emettre(action, action == PAS_RAFALE ? rafale_mhz(id) : ou);
			}
		}
		k_sleep(K_TIMEOUT_ABS_TICKS(debut + pas_tics(5, CYCLE_TICS)));    /* mesures au repos, loin de la derniere emission */
		if (n % 4 == 0) mesurer();
		if (canal_wdt >= 0) wdt_feed(wdt, canal_wdt);
		if (a_plat && !sur_chargeur) eteindre();              /* sous 2,0 V au repos : ne pas vider la pile davantage */
	}
	return 0;
}
