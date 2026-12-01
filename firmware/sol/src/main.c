/* Dos de l'ecran (SOL-Frelons) : recoit les trames LoRa de la nacelle, accuse reception (rattrapage des pertes) et les
 * relaie en Bluetooth a l'appli et a l'ecran de la voiture :
 *   D,seq,lat,lon,alt_m,fix(bit0)|balise(bit1),sats,batt,rssi_lora,snr,n,id:rssi:cnt;...   (d = trame rattrapee)
 *   P,pile_dos_pct,usb(0/1),tension_mV,0                                                  (toutes les 5 s)
 * Les trames sont lisibles sans code du kit (l'appli les lit ainsi) ; les commandes (maj) suivent le code du kit.
 * Alimente l'ecran (survolteur 5 V). Bouton : appui long 3 s = extinction (le bouton ou l'USB rallume). */
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/lora.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/drivers/hwinfo.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/settings/settings.h>
#include <zephyr/sys/poweroff.h>
#include <zephyr/dfu/mcuboot.h>
#include <app_version.h>
#include <hal/nrf_gpio.h>
#include <hal/nrf_power.h>
#include <stdio.h>
#include <string.h>
#include "air.h"
#include "lien.h"

static const struct device *lora = DEVICE_DT_GET(DT_ALIAS(lora0));
static const struct device *wdt = DEVICE_DT_GET(DT_NODELABEL(wdt0));
static const struct gpio_dt_spec boost = GPIO_DT_SPEC_GET(DT_NODELABEL(boost), gpios);
static const struct gpio_dt_spec bouton = GPIO_DT_SPEC_GET(DT_NODELABEL(bouton), gpios);
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_NODELABEL(led), gpios);
static const struct adc_dt_spec ain = ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 0);
static int canal_wdt = -1;
static int64_t dern_trame;

/* ---------- code du kit (garde en memoire) ---------- */
static uint8_t cle_kit[32]; static bool cle_ok;
static int lire(const char *nom, size_t len, settings_read_cb rd, void *arg)
{
	if (!strcmp(nom, "cle") && len == 32 && rd(arg, cle_kit, 32) == 32) cle_ok = true;
	return 0;
}
SETTINGS_STATIC_HANDLER_DEFINE(sol, "sol", NULL, lire, NULL, NULL);
static bool cle(uint8_t k[32]) { if (cle_ok) memcpy(k, cle_kit, 32); return cle_ok; }
static void cle_poser(const uint8_t *k)
{
	if (k) { memcpy(cle_kit, k, 32); cle_ok = true; settings_save_one("sol/cle", cle_kit, 32); }
	else { memset(cle_kit, 0, 32); cle_ok = false; settings_delete("sol/cle"); }
}
static void commande(const char *l)
{
	if (!strcmp(l, "maj")) lien_printf("K,MAJ,%s", maj_annoncer("SOL-MAJ", 10) ? "ERR" : "OK");
	else if (!strcmp(l, "ver")) lien_printf("V,%s,1", APP_VERSION_STRING);
}
static const lien_ops_t ops = { .commande = commande, .cle = cle, .cle_poser = cle_poser, .lecture_libre = true };

/* ---------- accus ---------- */
static float vbat;
static int pct(void)
{
	static const float t[][2] = { { 4.15f, 100 }, { 4.0f, 85 }, { 3.9f, 72 }, { 3.8f, 55 }, { 3.73f, 40 }, { 3.68f, 25 }, { 3.6f, 10 }, { 3.45f, 3 }, { 3.3f, 0 } };
	if (vbat >= t[0][0]) return 100;
	for (int i = 1; i < 9; i++) if (vbat >= t[i][0]) return (int)(t[i][1] + (vbat - t[i][0]) / (t[i - 1][0] - t[i][0]) * (t[i - 1][1] - t[i][1]));
	return 0;
}
static void mesurer(void)
{
	int16_t b; struct adc_sequence s = { .buffer = &b, .buffer_size = sizeof b };
	adc_sequence_init_dt(&ain, &s);
	if (!adc_read_dt(&ain, &s)) { int32_t mv = b; adc_raw_to_millivolts_dt(&ain, &mv); float v = mv * 2 / 1000.f; vbat = vbat ? vbat * 0.8f + v * 0.2f : v; }
}
static bool usb(void) { return nrf_power_usbregstatus_vbusdet_get(NRF_POWER); }

/* ---------- suivi des trames recues ---------- */
#define FEN 1024
static uint8_t recues[FEN / 8];
static bool suivi; static uint8_t sess; static uint16_t cont, dernier;
static bool vue(uint16_t s) { return recues[(s % FEN) / 8] & (1 << (s % 8)); }
static void marquer(uint16_t s, bool v) { if (v) recues[(s % FEN) / 8] |= 1 << (s % 8); else recues[(s % FEN) / 8] &= ~(1 << (s % 8)); }

/* renvoie vrai si la trame est nouvelle */
static bool noter(const air_trame_t *f)
{
	if (!suivi || f->sess != sess) {                          /* nacelle (re)demarree */
		if (f->type == AIR_RATTRAP) return false;
		suivi = true; sess = f->sess; memset(recues, 0, sizeof recues);
		cont = (uint16_t)(f->plus_ancien - 1); dernier = cont;
	}
	uint16_t d = (uint16_t)(f->seq - cont);
	if (d == 0 || d > 0x8000) return false;                   /* deja compte dans le continu */
	if (d >= FEN) {                                           /* trop loin devant : on abandonne les plus anciennes */
		for (uint16_t s = cont + 1; (uint16_t)(f->seq - s) >= FEN - 1; s++) marquer(s, false);
		cont = (uint16_t)(f->seq - (FEN - 1));
	}
	if (vue(f->seq)) return false;
	marquer(f->seq, true);
	if (f->type == AIR_TRAME && (uint16_t)(f->seq - dernier) < 0x8000) {
		/* les trames que la nacelle ne garde plus sont perdues pour de bon */
		while ((uint16_t)(f->plus_ancien - (cont + 1)) < 0x8000 && cont + 1 != f->plus_ancien) { marquer(cont + 1, false); cont++; }
		for (uint16_t s = dernier + 1; s != f->seq; s++) marquer(s, false);
		dernier = f->seq;
	}
	while (cont != dernier && vue((uint16_t)(cont + 1))) { marquer(cont + 1, false); cont++; }
	return true;
}
static void accuser(void)
{
	air_acq_t a = { .sess = sess, .cont = cont, .dernier = dernier };
	for (int i = 0; i < 64; i++) { uint16_t s = cont + 2 + i; if ((uint16_t)(dernier - s) < 0x8000 && vue(s)) a.masque |= 1ULL << i; }
	uint8_t b[16]; int n = air_ecrire_acq(&a, b);
	struct lora_modem_config c = { .frequency = AIR_FREQ, .bandwidth = BW_500_KHZ, .datarate = SF_7, .coding_rate = CR_4_5,
				       .preamble_len = 8, .tx_power = 14, .tx = true, .public_network = false };
	lora_config(lora, &c);
	lora_send(lora, b, n);
}

static void relayer(const air_trame_t *f, int16_t rssi, int8_t snr)
{
	char l[256]; int o = snprintf(l, sizeof l, "%c,%u,%.7f,%.7f,%.1f,%u,%u,%u,%d,%d,%u,", f->type, f->seq, f->lat * 1e-7, f->lon * 1e-7,
				      f->alt_cm / 100.0, f->drap, f->sats, f->batt, rssi, snr, f->n);
	for (int i = 0; i < f->n && o < (int)sizeof l - 16; i++) o += snprintf(l + o, sizeof l - o, "%s%u:%d:%u", i ? ";" : "", f->t[i].id, f->t[i].rssi, f->t[i].cnt);
	lien_printf("%s", l);
}

static void tache_lora(void)
{
	struct lora_modem_config rx = { .frequency = AIR_FREQ, .bandwidth = BW_500_KHZ, .datarate = SF_7, .coding_rate = CR_4_5,
					.preamble_len = 8, .tx_power = 14, .tx = false, .public_network = false };
	if (!device_is_ready(lora)) return;
	for (;;) {
		uint8_t b[64]; int16_t rssi; int8_t snr; air_trame_t f;
		lora_config(lora, &rx);
		int n = lora_recv(lora, b, sizeof b, K_SECONDS(2), &rssi, &snr);
		if (n <= 0 || air_lire(b, n, &f)) continue;
		bool nouvelle = noter(&f);
		if (f.type == AIR_TRAME) accuser();                      /* tout de suite : la nacelle ecoute 90 ms */
		if (nouvelle) { relayer(&f, rssi, snr); dern_trame = k_uptime_get(); }
	}
}
K_THREAD_DEFINE(lora_t, 3072, tache_lora, NULL, NULL, NULL, 5, 0, 500);

static void eteindre(void)
{
	gpio_pin_set_dt(&boost, 0);
	gpio_pin_set_dt(&led, 0);
	while (gpio_pin_get_dt(&bouton) == 1) k_msleep(20);
	k_msleep(100);
	nrf_power_int_enable(NRF_POWER, NRF_POWER_INT_USBDETECTED_MASK);
	nrf_gpio_cfg_sense_input(24, NRF_GPIO_PIN_PULLUP, NRF_GPIO_PIN_SENSE_LOW);
	sys_poweroff();
}

int main(void)
{
	gpio_pin_configure_dt(&boost, GPIO_OUTPUT_ACTIVE);          /* ecran alimente */
	gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
	gpio_pin_configure_dt(&bouton, GPIO_INPUT);
	adc_channel_setup_dt(&ain);
	struct wdt_timeout_cfg wc = { .window = { 0, 5000 }, .flags = WDT_FLAG_RESET_SOC };
	if (device_is_ready(wdt) && (canal_wdt = wdt_install_timeout(wdt, &wc)) >= 0) wdt_setup(wdt, WDT_OPT_PAUSE_HALTED_BY_DBG);
	settings_subsys_init();
	settings_load_subtree("sol");
	if (bt_enable(NULL)) return 0;
	lien_init(&ops);
	boot_write_img_confirmed();
	mesurer();

	int64_t appui = -1;
	for (int t = 0; ; t++) {
		k_msleep(50);
		if (canal_wdt >= 0) wdt_feed(wdt, canal_wdt);
		bool b = gpio_pin_get_dt(&bouton) == 1;
		if (b && appui < 0) appui = k_uptime_get();
		if (b && k_uptime_get() - appui > 3000) eteindre();
		if (!b) appui = -1;
		/* voyant : eclair a chaque trame, sinon battement lent (2 s) ; fixe pendant la mise a jour */
		bool trame = k_uptime_get() - dern_trame < 60;
		gpio_pin_set_dt(&led, maj_en_cours() ? 1 : trame || (t % 40) == 0);
		if (t % 20 == 0) mesurer();
		if (t % 100 == 0) lien_printf("P,%d,%d,%d,0", pct(), usb(), (int)(vbat * 1000));
		if (t % 200 == 100 && !usb() && vbat > 1 && vbat < 3.3f) eteindre();
	}
}
