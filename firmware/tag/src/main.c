/* Tag V4.2 (nRF52820, pile rechargeable ML414H) : annonce toutes les 500 ms (docs/protocoles/radio_et_bus.md, section 1),
 * ecoute des ordres 30 ms toutes les 2 s (section 2).
 * Numero du tag et cle du kit dans l'UICR (ecrits a la programmation par programmer.py, jamais dans le depot) :
 *   CUSTOMER[0] = numero (1-250) ; CUSTOMER[1..8] = cle du kit (32 octets) ; tout a 0xFF = pas de cle.
 * Etat : bit 7 = dans le noir (depuis 4 s), bits 0-6 = temperature + 40. Pile : seuils du comparateur
 * d'alimentation (POFCON, pas de convertisseur analogique sur le nRF52820), au pas de 0,1 V jusqu'a 2,8 V.
 * Economies (firmware 3) :
 *   - puissance selon la pile : +8 dBm (>= 50 %), +4 dBm (>= 16 %), 0 dBm ; annoncee dans les drapeaux, les
 *     recepteurs ramenent le niveau a +8 dBm ;
 *   - pause la nuit : apres 1 h sans interruption dans le noir, une trame toutes les 15 s ;
 *   - fin de vie : sous 2,4 V une trame sur 3, sous 2,1 V une sur 10 ;
 *   - trame longue portee : une sur 10 en PHY codee S8 (environ 4 fois la portee), meme contenu.
 * Firmware 4 : ordre « loin » = trame longue portee une fois sur 2 (une par seconde), pour avoir assez de mesures a
 *   la limite de portee ; coute de la pile (une trame codee = environ 5 trames courtes) ; ordre « pres » pour revenir,
 *   et retour de lui-meme apres 2 h.
 *   Ecoute des ordres aussi en PHY codee, 60 ms toutes les 8 s (toit et portatif 1.7.0 les diffusent dans ce format) :
 *   un ordre porte aussi loin que les trames longue portee.
 * Firmware 5 : chrono du tag (octets 11 et 12, tag.h) : duree dans l'etat actuel (noir ou jour) et duree de la periode
 *   precedente, mesurees par le tag lui-meme, donc aussi hors de portee des recepteurs. */
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/hwinfo.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/bluetooth/hci_vs.h>
#include <zephyr/sys/poweroff.h>
#include <zephyr/sys/byteorder.h>
#include <hal/nrf_gpio.h>
#include <mpsl_temp.h>
#include <string.h>
#include "tag.h"

#define FW 5
static const struct gpio_dt_spec lum = GPIO_DT_SPEC_GET(DT_NODELABEL(lumiere), gpios);
static const struct gpio_dt_spec chg = GPIO_DT_SPEC_GET(DT_NODELABEL(chargeur), gpios);
static const struct device *wdt = DEVICE_DT_GET(DT_NODELABEL(wdt));
static int canal_wdt = -1;

static uint8_t id, cle[32]; static bool cle_ok;
static uint8_t mfr[13] = { 0xFF, 0xFF, 'F', 'R', TAG_FORMAT };
static uint8_t seq, pile = 70, etat, ack;
static int sombre, clair; static bool nuit, rech, sur_chargeur, mode_loin;
static int64_t rech_fin, loin_fin, off_ms, noir_depuis = -1;
static struct bt_data ad[] = { BT_DATA(BT_DATA_MANUFACTURER_DATA, mfr, 13) };
static int64_t chg_ms = -1;                              /* dernier passage noir <-> jour (-1 : pas encore vu) */
static uint8_t prec_code;                                /* duree codee de la periode precedente (0 : inconnue) */
static struct bt_le_ext_adv *court, *loin;               /* 1M (ancien format) et longue portee (PHY codee) */
static uint32_t iv_actuel; static int8_t dbm_actuel = 99; static bool loin_actuel;

static void puissance(struct bt_le_ext_adv *a, int8_t dbm)
{
	struct net_buf *b = bt_hci_cmd_alloc(K_FOREVER);
	if (!b) return;
	struct bt_hci_cp_vs_write_tx_power_level *cp = net_buf_add(b, sizeof(*cp));
	cp->handle_type = BT_HCI_VS_LL_HANDLE_TYPE_ADV; cp->handle = sys_cpu_to_le16(bt_le_ext_adv_get_index(a)); cp->tx_power_level = dbm;
	bt_hci_cmd_send_sync(BT_HCI_OP_VS_WRITE_TX_POWER_LEVEL, b, NULL);
}

/* puissance d'emission : la plus forte en mode recherche, sinon selon la pile */
static int8_t dbm_voulu(void)
{
	int pct = tag_pile_pct(pile);
	return rech || pct >= 50 ? 8 : pct >= 16 ? 4 : 0;
}
/* intervalle entre annonces (ms) */
static uint32_t intervalle(void)
{
	if (rech) return 100;
	uint32_t iv = 500;
	if (nuit && noir_depuis >= 0 && k_uptime_get() - noir_depuis > 3600000) iv = 15000;   /* pause la nuit (au nid) */
	int mv = tag_pile_mv(pile);
	if (pile && mv < 2100) iv *= 10;                          /* fin de vie : tenir plus longtemps */
	else if (pile && mv < 2400) iv *= 3;
	return iv > 30000 ? 30000 : iv;
}

static void regler(void)
{
	uint32_t iv = intervalle(); int8_t dbm = dbm_voulu();
	if (iv == iv_actuel && dbm == dbm_actuel && mode_loin == loin_actuel) return;
	iv_actuel = iv; dbm_actuel = dbm; loin_actuel = mode_loin;
	uint32_t u = iv * 1000 / 625, ul = u * (mode_loin ? 2 : 10);  /* unites de 0,625 ms ; longue portee 10 fois moins souvent (2 en mode loin) */
	if (ul > 0xFFFFFF) ul = 0xFFFFFF;
	struct bt_le_adv_param p = BT_LE_ADV_PARAM_INIT(BT_LE_ADV_OPT_USE_IDENTITY, u, u + 16, NULL);
	struct bt_le_adv_param pl = BT_LE_ADV_PARAM_INIT(BT_LE_ADV_OPT_USE_IDENTITY | BT_LE_ADV_OPT_EXT_ADV | BT_LE_ADV_OPT_CODED, ul, ul + 16, NULL);
	if (court) { bt_le_ext_adv_stop(court); bt_le_ext_adv_update_param(court, &p); }
	else bt_le_ext_adv_create(&p, NULL, &court);
	if (loin) { bt_le_ext_adv_stop(loin); bt_le_ext_adv_update_param(loin, &pl); }
	else bt_le_ext_adv_create(&pl, NULL, &loin);
	if (court) { bt_le_ext_adv_set_data(court, ad, ARRAY_SIZE(ad), NULL, 0); bt_le_ext_adv_start(court, BT_LE_EXT_ADV_START_DEFAULT); puissance(court, dbm); }
	if (loin) { bt_le_ext_adv_set_data(loin, ad, ARRAY_SIZE(ad), NULL, 0); bt_le_ext_adv_start(loin, BT_LE_EXT_ADV_START_DEFAULT); puissance(loin, dbm); }
}

/* ---------- mesures ---------- */
static void mesurer_pile(void)
{
	/* plus haut seuil POFCON (1,7 a 2,8 V) sous lequel VDD ne descend pas */
	int v = 0;
	for (int s = 15; s >= 4; s--) {
		NRF_POWER->EVENTS_POFWARN = 0;
		NRF_POWER->POFCON = (s << POWER_POFCON_THRESHOLD_Pos) | POWER_POFCON_POF_Msk;
		k_busy_wait(30);
		bool sous = NRF_POWER->EVENTS_POFWARN;
		NRF_POWER->POFCON = 0;
		if (!sous) { v = 170 + (s - 4) * 10; break; }    /* VDD au-dessus de ce seuil (en centiemes de V) */
	}
	NRF_POWER->EVENTS_POFWARN = 0;
	if (v >= 280) v = 290;                                    /* au-dessus de 2,8 V : pas de mesure plus fine */
	pile = v ? (uint8_t)(v + 5 - 200 < 0 ? 0 : v + 5 - 200) : 0;
}
static void mesurer(void)
{
	static int n;
	bool l = gpio_pin_get_dt(&lum) == 1;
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
	sur_chargeur = gpio_pin_get_dt(&chg) == 1;
	if (n++ % 30 == 0) {                                      /* toutes les minutes */
		int32_t t = mpsl_temperature_get() / 4;
		int e = t + 40; if (e < 1) e = 1; if (e > 127) e = 127;
		etat = (uint8_t)e;
		mesurer_pile();
	}
}

/* ---------- ordres ---------- */
static void ordre_recu(const bt_addr_le_t *a, int8_t rssi, uint8_t type, struct net_buf_simple *buf)
{
	uint8_t t, num, o;
	if (!ordre_lire(buf->data, buf->len, &t, &num, &o, cle_ok ? cle : NULL) || t != id || num == ack) return;
	ack = num;
	switch (o) {
	case ORDRE_RECH: rech = true; rech_fin = k_uptime_get() + 10 * 60000; break;
	case ORDRE_FIN: rech = false; break;
	case ORDRE_LOIN: mode_loin = true; loin_fin = k_uptime_get() + 2 * 3600000LL; break;   /* 2 h au plus : un ordre « pres » perdu ne vide pas la pile */
	case ORDRE_PRES: mode_loin = false; break;
	case ORDRE_OFF: off_ms = k_uptime_get() + 5000; break;      /* l'accuse part encore 5 s, puis extinction */
	default: break;                                           /* ping : l'accuse suffit */
	}
}

static void eteindre(void)
{
	if (court) bt_le_ext_adv_stop(court);
	if (loin) bt_le_ext_adv_stop(loin);
	/* reveil : pose sur le chargeur (contact tire au 3,0 V) */
	nrf_gpio_cfg_sense_input(1, NRF_GPIO_PIN_PULLDOWN, NRF_GPIO_PIN_SENSE_HIGH);
	sys_poweroff();
}

static void numero_et_cle(void)
{
	uint32_t c0 = NRF_UICR->CUSTOMER[0];
	id = (uint8_t)c0;
	if (!id || id > 250) {                                    /* tag non programme : numero tire de l'identifiant puce */
		uint32_t d = NRF_FICR->DEVICEID[0];
		id = (uint8_t)(d % 250) + 1;
	}
	cle_ok = false;
	for (int i = 0; i < 8; i++) { uint32_t w = NRF_UICR->CUSTOMER[1 + i]; memcpy(cle + 4 * i, &w, 4); if (w != 0xFFFFFFFF) cle_ok = true; }
}

int main(void)
{
	gpio_pin_configure_dt(&lum, GPIO_INPUT);
	gpio_pin_configure_dt(&chg, GPIO_INPUT | GPIO_PULL_DOWN);
	numero_et_cle();
	struct wdt_timeout_cfg wc = { .window = { 0, 10000 }, .flags = WDT_FLAG_RESET_SOC };
	if (device_is_ready(wdt) && (canal_wdt = wdt_install_timeout(wdt, &wc)) >= 0) wdt_setup(wdt, WDT_OPT_PAUSE_HALTED_BY_DBG | WDT_OPT_PAUSE_IN_SLEEP);
	if (bt_enable(NULL)) return 0;
	mesurer();
	struct bt_le_scan_param sp = { .type = BT_LE_SCAN_TYPE_PASSIVE, .options = BT_LE_SCAN_OPT_NONE, .interval = 48, .window = 48 };
	struct bt_le_scan_param sp_lp = { .type = BT_LE_SCAN_TYPE_PASSIVE, .options = BT_LE_SCAN_OPT_CODED | BT_LE_SCAN_OPT_NO_1M, .interval = 96, .window = 96 };
	int64_t ecoute_lp = 0;

	for (int t = 0; ; t++) {
		/* trame : numero, compteur, pile, etat, accuse, drapeaux (chargeur, recherche, puissance, firmware) */
		int8_t dbm = dbm_voulu();
		uint8_t code = dbm >= 8 ? 0 : dbm >= 4 ? 1 : 2;
		mfr[5] = id; mfr[6] = seq++; mfr[7] = pile; mfr[8] = (nuit ? TAG_ETAT_NUIT : 0) | (etat & 0x7f); mfr[9] = ack;
		mfr[11] = prec_code; mfr[12] = chg_ms >= 0 ? tag_duree_code((uint32_t)((k_uptime_get() - chg_ms) / 1000)) : 0;
		mfr[10] = (sur_chargeur ? TAG_DRAP_CHARGEUR : 0) | (rech ? TAG_DRAP_RECH : 0) | (code << TAG_DRAP_PUIS_POS) | (FW << 4);
		regler();
		if (court) bt_le_ext_adv_set_data(court, ad, ARRAY_SIZE(ad), NULL, 0);
		if (loin) bt_le_ext_adv_set_data(loin, ad, ARRAY_SIZE(ad), NULL, 0);

		if (t % 4 == 0) {                                     /* toutes les 2 s : mesures et ecoute des ordres (30 ms) */
			mesurer();
			if (!bt_le_scan_start(&sp, ordre_recu)) { k_msleep(30); bt_le_scan_stop(); }
		}
		if (k_uptime_get() - ecoute_lp >= 8000) {             /* toutes les 8 s : ordres en longue portee (60 ms : annonce etendue, donc deux paquets a suivre) */
			ecoute_lp = k_uptime_get();
			if (!bt_le_scan_start(&sp_lp, ordre_recu)) { k_msleep(60); bt_le_scan_stop(); }
		}
		if (rech && k_uptime_get() > rech_fin) rech = false;
		if (mode_loin && k_uptime_get() > loin_fin) mode_loin = false;
		if (off_ms && k_uptime_get() > off_ms && !sur_chargeur) eteindre();
		if (off_ms && sur_chargeur) off_ms = 0;               /* sur le chargeur : reste allume */
		if (canal_wdt >= 0) wdt_feed(wdt, canal_wdt);
		k_msleep(rech ? 100 : 500);
	}
}
