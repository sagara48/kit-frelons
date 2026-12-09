/* Dos de l'ecran (SOL-Frelons) : recoit les trames LoRa de la nacelle, accuse reception (rattrapage des pertes) et les
 * relaie en Bluetooth a l'appli et a l'ecran de la voiture :
 *   D,seq,lat,lon,alt_m,fix(bit0)|balise(bit1),sats,batt,rssi_lora,snr,n,id:rssi:cnt;...   (d = trame rattrapee)
 *   cnt : nombre de trames (bits 0-5), + 64 si l'etat du tag est connu, + 128 si le tag est dans le noir (au nid)
 *   P,pile_dos_pct,usb(0/1),tension_mV,0                                                  (toutes les 5 s)
 * Relaie aussi a toutes les connexions les lignes de guidage envoyees par l'appli (connexion authentifiee) :
 *   G,tag,lat,lon,h,rayon,etat,nlat,nlon   (recherche du nid par le drone, calc/recherche.ts ; lues par l'ecran)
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
static int64_t dern_trame, dern_relais;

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
	else if (!strncmp(l, "G,", 2) && strlen(l) < 120) lien_printf("%s", l);   /* guidage de l'appli -> ecran */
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

/* ---------- suivi des trames recues (commun/src/air_suivi.c) ---------- */
static air_suivi_t suivi;

/* Accuse dans le meme facteur d'etalement que la trame, avec son SNR (la nacelle passe en SF9 sous -3 dB), et a la
 * meme puissance qu'elle : a 14 dBm, la nacelle perdait les accuses 8 dB avant que le SOL ne perde ses trames, et
 * passait en SF9 (une position toutes les 2 s) alors qu'il la recevait encore. 13 ms toutes les 500 ms : 2,6 % du temps. */
static void accuser(enum lora_datarate sf, int8_t snr)
{
	air_acq_t a; air_suivi_acq(&suivi, &a); a.snr = snr;
	uint8_t b[16]; int n = air_ecrire_acq(&a, b);
	struct lora_modem_config c = { .frequency = AIR_FREQ, .bandwidth = BW_500_KHZ, .datarate = sf, .coding_rate = CR_4_5,
				       .preamble_len = 8, .tx_power = AIR_DBM, .tx = true, .public_network = false };
	lora_config(lora, &c);
	lora_send(lora, b, n);
}

static void relayer(const air_trame_t *f, int16_t rssi, int8_t snr)
{
	char l[256]; int o = snprintf(l, sizeof l, "%c,%u,%.7f,%.7f,%.1f,%u,%u,%u,%d,%d,%u,", f->type, f->seq, f->lat * 1e-7, f->lon * 1e-7,
				      f->alt_cm / 100.0, f->drap & (AIR_FIX | AIR_BALISE), f->sats, f->batt, rssi, snr, f->n);
	for (int i = 0; i < f->n && o < (int)sizeof l - 16; i++) o += snprintf(l + o, sizeof l - o, "%s%u:%d:%u", i ? ";" : "", f->t[i].id, f->t[i].rssi, f->t[i].cnt);
	lien_printf("%s", l);
}

/* Arret de la reception avant l'extinction. Le module LoRa ne dort qu'entre deux receptions (le pilote l'y remet apres
 * chacune), et ce fil en relance une aussitot : sans cet arret, le module resterait en reception, antenne commutee,
 * une fois la puce eteinte. */
static volatile bool lora_tourne, lora_arret;
static K_SEM_DEFINE(lora_arrete, 0, 1);

static void tache_lora(void)
{
	struct lora_modem_config rx = { .frequency = AIR_FREQ, .bandwidth = BW_500_KHZ, .datarate = SF_7, .coding_rate = CR_4_5,
					.preamble_len = 8, .tx_power = AIR_DBM, .tx = false, .public_network = false };
	if (!device_is_ready(lora)) return;
	lora_tourne = true;
	enum lora_datarate sf = SF_7;
	for (;;) {
		uint8_t b[64]; int16_t rssi; int8_t snr; air_trame_t f;
		if (lora_arret) { k_sem_give(&lora_arrete); k_sleep(K_FOREVER); }   /* entre deux receptions : module en sommeil */
		/* sans trame depuis 3 s : ecoute SF7 et SF9 a tour de role (la nacelle a pu changer de mode) */
		if (k_uptime_get() - dern_trame > 3000) sf = sf == SF_7 ? SF_9 : SF_7;
		rx.datarate = sf;
		lora_config(lora, &rx);
		int n = lora_recv(lora, b, sizeof b, K_MSEC(sf == SF_9 ? 2300 : 1100), &rssi, &snr);
		if (n <= 0 || air_lire(b, n, &f)) continue;
		bool nouvelle = air_suivi_noter(&suivi, &f);
		dern_trame = k_uptime_get();
		if (f.type == AIR_TRAME) accuser(sf, snr);               /* tout de suite : la nacelle ecoute 90 ms (250 en SF9) */
		if (nouvelle) { relayer(&f, rssi, snr); dern_relais = k_uptime_get(); }
	}
}
K_THREAD_DEFINE(lora_t, 3072, tache_lora, NULL, NULL, NULL, 5, 0, 500);

static void chien(void) { if (canal_wdt >= 0) wdt_feed(wdt, canal_wdt); }

static void eteindre(void)
{
	gpio_pin_set_dt(&boost, 0);
	gpio_pin_set_dt(&led, 0);
	/* fin de la reception en cours (2,3 s au plus), puis plus aucune : le module LoRa reste en sommeil */
	lora_arret = true;
	for (int i = 0; lora_tourne && i < 60 && k_sem_take(&lora_arrete, K_MSEC(50)); i++) chien();
	while (gpio_pin_get_dt(&bouton) == 1) { chien(); k_msleep(20); }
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
	/* 2 min apres la mise sous tension, le dos de l'ecran est visible en « SOL-MAJ » : l'appli peut le mettre a jour
	 * sans passer par l'ecran (Parametres -> Mises a jour). L'image doit de toute facon etre signee pour demarrer. */
	maj_annoncer("SOL-MAJ", 2);
	mesurer();

	int64_t appui = -1;
	for (int t = 0; ; t++) {
		k_msleep(50);
		chien();
		bool b = gpio_pin_get_dt(&bouton) == 1;
		if (b && appui < 0) appui = k_uptime_get();
		if (b && k_uptime_get() - appui > 3000) eteindre();
		if (!b) appui = -1;
		/* voyant : eclair a chaque trame, sinon battement lent (2 s) ; fixe pendant la mise a jour */
		bool trame = k_uptime_get() - dern_relais < 60;
		gpio_pin_set_dt(&led, maj_en_cours() ? 1 : trame || (t % 40) == 0);
		if (t % 20 == 0) mesurer();
		if (t % 100 == 0) lien_printf("P,%d,%d,%d,0", pct(), usb(), (int)(vbat * 1000));
		if (t % 200 == 100 && !usb() && vbat > 1 && vbat < 3.3f) eteindre();
	}
}
