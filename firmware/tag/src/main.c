/* Tag V4.1 (nRF52820, pile rechargeable) : annonce toutes les 500 ms (docs/protocoles/radio_et_bus.md, section 1),
 * ecoute des ordres 30 ms toutes les 2 s (section 2).
 * Numero du tag et cle du kit dans l'UICR (ecrits a la programmation par programmer.py, jamais dans le depot) :
 *   CUSTOMER[0] = numero (1-250) ; CUSTOMER[1..8] = cle du kit (32 octets) ; tout a 0xFF = pas de cle.
 * Etat : bit 7 = dans le noir (depuis 4 s), bits 0-6 = temperature + 40. Pile : seuils du comparateur
 * d'alimentation (POFCON, pas de convertisseur analogique sur le nRF52820), au pas de 0,1 V jusqu'a 2,8 V. */
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/hwinfo.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/bluetooth/hci_vs.h>
#include <zephyr/sys/poweroff.h>
#include <hal/nrf_gpio.h>
#include <mpsl_temp.h>
#include <string.h>
#include "tag.h"

#define FW 2
static const struct gpio_dt_spec lum = GPIO_DT_SPEC_GET(DT_NODELABEL(lumiere), gpios);
static const struct gpio_dt_spec chg = GPIO_DT_SPEC_GET(DT_NODELABEL(chargeur), gpios);
static const struct device *wdt = DEVICE_DT_GET(DT_NODELABEL(wdt));
static int canal_wdt = -1;

static uint8_t id, cle[32]; static bool cle_ok;
static uint8_t mfr[13] = { 0xFF, 0xFF, 'F', 'R', TAG_FORMAT };
static uint8_t seq, pile = 70, etat, ack, drap;
static int sombre, clair; static bool nuit, rech, sur_chargeur;
static int64_t rech_fin, off_ms;
static struct bt_data ad[] = { BT_DATA(BT_DATA_MANUFACTURER_DATA, mfr, 11) };

static void puissance(int8_t dbm)
{
	struct net_buf *b = bt_hci_cmd_alloc(K_FOREVER);
	if (!b) return;
	struct bt_hci_cp_vs_write_tx_power_level *cp = net_buf_add(b, sizeof(*cp));
	cp->handle_type = BT_HCI_VS_LL_HANDLE_TYPE_ADV; cp->handle = 0; cp->tx_power_level = dbm;
	bt_hci_cmd_send_sync(BT_HCI_OP_VS_WRITE_TX_POWER_LEVEL, b, NULL);
}

static void annoncer(void)
{
	uint16_t iv = rech ? 160 : 800;                           /* 100 ms ou 500 ms (unites de 0,625 ms) */
	struct bt_le_adv_param p = BT_LE_ADV_PARAM_INIT(BT_LE_ADV_OPT_USE_IDENTITY, iv, iv + 16, NULL);
	bt_le_adv_stop();
	bt_le_adv_start(&p, ad, ARRAY_SIZE(ad), NULL, 0);
	puissance(rech ? 8 : 4);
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
	if (sombre >= 2) nuit = true;
	if (clair >= 2) nuit = false;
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
	case ORDRE_OFF: off_ms = k_uptime_get() + 5000; break;      /* l'accuse part encore 5 s, puis extinction */
	default: break;                                           /* ping : l'accuse suffit */
	}
}

static void eteindre(void)
{
	bt_le_adv_stop();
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
	annoncer();
	bool rech_avant = false;
	struct bt_le_scan_param sp = { .type = BT_LE_SCAN_TYPE_PASSIVE, .options = BT_LE_SCAN_OPT_NONE, .interval = 48, .window = 48 };

	for (int t = 0; ; t++) {
		/* trame : numero, compteur, pile, etat, accuse, drapeaux */
		mfr[5] = id; mfr[6] = seq++; mfr[7] = pile; mfr[8] = (nuit ? TAG_ETAT_NUIT : 0) | (etat & 0x7f); mfr[9] = ack;
		drap = (sur_chargeur ? TAG_DRAP_CHARGEUR : 0) | (rech ? TAG_DRAP_RECH : 0) | (FW << 4); mfr[10] = drap;
		bt_le_adv_update_data(ad, ARRAY_SIZE(ad), NULL, 0);

		if (t % 4 == 0) {                                     /* toutes les 2 s : mesures et ecoute des ordres (30 ms) */
			mesurer();
			if (!bt_le_scan_start(&sp, ordre_recu)) { k_msleep(30); bt_le_scan_stop(); }
		}
		if (rech && k_uptime_get() > rech_fin) rech = false;
		if (rech != rech_avant) { rech_avant = rech; annoncer(); }
		if (off_ms && k_uptime_get() > off_ms && !sur_chargeur) eteindre();
		if (off_ms && sur_chargeur) off_ms = 0;               /* sur le chargeur : reste allume */
		if (canal_wdt >= 0) wdt_feed(wdt, canal_wdt);
		k_msleep(rech ? 100 : 500);
	}
}
