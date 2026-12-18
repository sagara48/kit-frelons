/* Nacelle du drone : toutes les 500 ms, une trame LoRa (position, hauteur, niveaux des tags entendus) vers le dos de
 * l'ecran (SOL), qui la relaie a l'appli et a l'ecran (lignes D, appli/src/calc/vol.ts). Le SOL accuse reception ;
 * les trames perdues pendant une coupure sont rejouees (lignes d). Format : commun/include/air.h.
 * Bouton : appui court = mode balise (nacelle posee a l'appat) marche/arret ; appui long 3 s = extinction.
 * Bouton maintenu 5 s a l'allumage : mode mise a jour (NACELLE-MAJ, 10 min). */
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/drivers/lora.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/drivers/hwinfo.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/gap.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/random/random.h>
#include <zephyr/dfu/mcuboot.h>
#include <hal/nrf_gpio.h>
#include <stdlib.h>
#include <string.h>
#include "tag.h"
#include "air.h"
#include "ecoute.h"
#include "lien.h"

static const struct device *lora = DEVICE_DT_GET(DT_ALIAS(lora0));
static const struct device *gps = DEVICE_DT_GET(DT_NODELABEL(uart0));
static const struct device *wdt = DEVICE_DT_GET(DT_NODELABEL(wdt0));
static const struct gpio_dt_spec gps_pwr = GPIO_DT_SPEC_GET(DT_NODELABEL(gps_pwr), gpios);
static const struct gpio_dt_spec bouton = GPIO_DT_SPEC_GET(DT_NODELABEL(bouton), gpios);
static const struct gpio_dt_spec chrg = GPIO_DT_SPEC_GET(DT_NODELABEL(chrg), gpios);
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_NODELABEL(led), gpios);
static const struct adc_dt_spec ain = ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 0);
static int canal_wdt = -1;

/* ---------- GPS (NMEA RMC + GGA) ---------- */
static struct { bool fix; int sats; double lat, lon; float alt; int64_t vu; } G;
static char ligne[100]; static int nl;
K_MSGQ_DEFINE(nmea, 100, 6, 1);
static void gps_isr(const struct device *d, void *u)
{
	uint8_t c;
	while (uart_irq_update(d) && uart_irq_rx_ready(d) && uart_fifo_read(d, &c, 1) == 1) {
		if (c == '$') nl = 0;
		if (c == '\n' || c == '\r') { if (nl > 6) { ligne[nl] = 0; k_msgq_put(&nmea, ligne, K_NO_WAIT); } nl = 0; }
		else if (nl < (int)sizeof ligne - 1) ligne[nl++] = c;
	}
}
static double degres(const char *s, const char *h)
{
	if (!*s) return 0;
	double v = atof(s); int d = (int)(v / 100);
	double r = d + (v - d * 100) / 60;
	return (*h == 'S' || *h == 'W') ? -r : r;
}
static void gps_traiter(char *l)
{
	const char *e = strchr(l, '*'); uint8_t x = 0;
	if (!e || l[0] != '$') return;
	for (const char *p = l + 1; p < e; p++) x ^= (uint8_t)*p;
	if (strtol(e + 1, NULL, 16) != x) return;
	char *f[16]; int n = 0;
	for (char *p = l; n < 16; ) { f[n++] = p; p = strchr(p, ','); if (!p) break; *p++ = 0; }
	if (n < 10 || strlen(f[0]) < 6) return;
	if (!strcmp(f[0] + 3, "GGA") && n >= 10) {
		int q = atoi(f[6]);
		G.sats = atoi(f[7]);
		G.fix = q > 0;
		if (q > 0) { G.lat = degres(f[2], f[3]); G.lon = degres(f[4], f[5]); G.alt = (float)atof(f[9]); G.vu = k_uptime_get(); }
	}
}

/* ---------- tags entendus pendant la periode ---------- */
static struct { air_tag_t t[32]; int n; } V;
static struct k_spinlock vl;
/* ecoute « loin » (commun/include/ecoute.h) : PHY codee seule quand plus aucun tag n'arrive en 1M */
static ecoute_t ecoute;
static void recu(const struct bt_le_scan_recv_info *info, struct net_buf_simple *buf)
{
	tag_trame_t t;
	if (!tag_lire(buf->data, buf->len, &t) || !t.id) return;
	int v = tag_niveau_norm(info->rssi, t.drap); if (v > 0) v = 0;   /* ramene a +8 dBm d'emission */
	ecoute_trame(&ecoute, info->primary_phy == BT_GAP_LE_PHY_CODED, v, k_uptime_get_32());
	k_spinlock_key_t k = k_spin_lock(&vl);
	int i = 0; while (i < V.n && V.t[i].id != t.id) i++;
	if (i == V.n && V.n < 32) V.t[V.n++] = (air_tag_t){ t.id, (int8_t)v, 0 };
	if (i < V.n) {
		if (v > V.t[i].rssi) V.t[i].rssi = (int8_t)v;
		uint8_t c = V.t[i].cnt & AIR_CNT_NB; if (c < AIR_CNT_NB) c++;
		/* etat de la derniere trame : au nid (dans le noir) ou dehors ; sert a situer le nid (appli, calc/recherche.ts) */
		V.t[i].cnt = c | (t.etat ? AIR_CNT_ETAT | ((t.etat & TAG_ETAT_NUIT) ? AIR_CNT_NID : 0) : 0);
	}
	k_spin_unlock(&vl, k);
}
static struct bt_le_scan_cb scb = { .recv = recu };
static int par_niveau(const void *a, const void *b) { return ((const air_tag_t *)b)->rssi - ((const air_tag_t *)a)->rssi; }

/* ---------- accu ---------- */
static float vbat;
static int batt_pct(void)
{
	int16_t b; struct adc_sequence s = { .buffer = &b, .buffer_size = sizeof b };
	adc_sequence_init_dt(&ain, &s);
	if (!adc_read_dt(&ain, &s)) { int32_t mv = b; adc_raw_to_millivolts_dt(&ain, &mv); float v = mv * 2 / 1000.f; vbat = vbat ? vbat * 0.8f + v * 0.2f : v; }
	static const float t[][2] = { { 4.15f, 100 }, { 4.0f, 85 }, { 3.9f, 72 }, { 3.8f, 55 }, { 3.73f, 40 }, { 3.68f, 25 }, { 3.6f, 10 }, { 3.45f, 3 }, { 3.3f, 0 } };
	if (vbat >= t[0][0]) return 100;
	for (int i = 1; i < 9; i++) if (vbat >= t[i][0]) return (int)(t[i][1] + (vbat - t[i][0]) / (t[i - 1][0] - t[i][0]) * (t[i - 1][1] - t[i][1]));
	return 0;
}

/* ---------- LoRa ---------- */
/* LoRa adaptatif : SF9 (portee doublee, une trame toutes les 2 s) quand le SOL signale un SNR sous -3 dB ou ne repond
 * plus depuis 6 s ; retour en SF7 au-dessus de +5 dB */
static bool lent; static int64_t dern_acq;
static struct lora_modem_config lc = { .frequency = AIR_FREQ, .bandwidth = BW_500_KHZ, .datarate = SF_7, .coding_rate = CR_4_5,
				       .preamble_len = 8, .tx_power = AIR_DBM, .public_network = false };
static void mode(bool tx) { lc.tx = tx; lc.datarate = lent ? SF_9 : SF_7; lora_config(lora, &lc); }
/* temps d'emission : 10 % au plus dans cette bande ; le compte borne les trames rejouees (commun/include/air.h) */
static air_compte_t compte;
static uint32_t duree_us(const air_trame_t *f) { return air_duree_us(23 + 3 * (f->n > AIR_MAXTAGS ? AIR_MAXTAGS : f->n), lent ? AIR_SF_LENT : AIR_SF_RAPIDE); }

#define NR 1024                                           /* 8,5 min de trames gardees pour les rattrapages */
static air_trame_t R[NR];
static uint16_t seq; static uint8_t sess;
static bool balise;
static air_acq_t acq; static bool acq_ok;

static int64_t rejoue_ms[NR];

static void envoyer(const air_trame_t *f)
{
	uint8_t b[64]; int n = air_ecrire(f, b);
	air_compte_temps(&compte, k_uptime_get());
	air_compte_prendre(&compte, duree_us(f));
	mode(true); lora_send(lora, b, n);
}

/* trames manquantes d'apres le dernier accuse (commun/src/air_suivi.c), encore gardees et pas rejouees depuis 3 s */
static void rattraper(int max, int64_t limite)
{
	if (!acq_ok || acq.sess != sess) return;
	uint16_t m[65]; int n = air_manquantes(&acq, seq, m, 65);
	for (int i = 0; i < n && max > 0 && k_uptime_get() < limite; i++) {
		uint16_t s = m[i];
		if ((uint16_t)(seq - s) > NR - 1) continue;           /* plus gardee */
		air_trame_t *f = &R[s % NR];
		if (f->seq != s || k_uptime_get() - rejoue_ms[s % NR] < 3000) continue;
		air_compte_temps(&compte, k_uptime_get());
		if (!air_compte_couvre(&compte, duree_us(f))) break;      /* temps d'emission epuise : la suite au cycle suivant */
		air_trame_t r = *f; r.type = AIR_RATTRAP;
		envoyer(&r); rejoue_ms[s % NR] = k_uptime_get(); max--;
	}
}

static void cycle(int64_t debut)
{
	air_trame_t f = { .type = AIR_TRAME, .sess = sess, .seq = seq };
	static uint32_t emises;                                    /* sans tour de compteur (le numero, lui, revient a 0) */
	f.plus_ancien = emises >= NR - 1 ? (uint16_t)(seq - (NR - 1)) : 0;
	emises++;
	bool frais = G.fix && k_uptime_get() - G.vu < 3000;
	if (frais) { f.lat = (int32_t)(G.lat * 1e7); f.lon = (int32_t)(G.lon * 1e7); f.alt_cm = (int32_t)(G.alt * 100); }
	f.drap = (frais ? AIR_FIX : 0) | (balise ? AIR_BALISE : 0) | (lent ? AIR_LENT : 0);
	f.sats = (uint8_t)G.sats; f.batt = (uint8_t)batt_pct();
	k_spinlock_key_t k = k_spin_lock(&vl);
	qsort(V.t, V.n, sizeof V.t[0], par_niveau);
	f.n = V.n > AIR_MAXTAGS ? AIR_MAXTAGS : V.n;
	memcpy(f.t, V.t, f.n * sizeof f.t[0]); V.n = 0;
	k_spin_unlock(&vl, k);
	R[seq % NR] = f; rejoue_ms[seq % NR] = 0;

	envoyer(&f);
	gpio_pin_set_dt(&led, 1);
	/* fenetre d'ecoute de l'accuse */
	uint8_t b[32]; int16_t rssi; int8_t snr;
	mode(false);
	int n = lora_recv(lora, b, sizeof b, K_MSEC(lent ? 250 : 90), &rssi, &snr);
	air_acq_t a;
	if (n > 0 && !air_lire_acq(b, n, &a)) {
		acq = a; acq_ok = true; dern_acq = k_uptime_get();
		if (!lent && a.snr < -3) lent = true;
		else if (lent && a.snr > 5) lent = false;
	}
	gpio_pin_set_dt(&led, 0);
	/* rejeux : au plus 2 par trame en SF7, 1 en SF9, et seulement si le compte du temps d'emission les couvre (avec
	 * 8 tags par trame, deux rejeux par cycle feraient 13 % du temps) */
	if (lent) rattraper(1, debut + 1800); else rattraper(2, debut + 420);
	if (k_uptime_get() - dern_acq > 6000 && !lent) lent = true;         /* plus de nouvelles du sol : portee doublee */
	seq += lent ? 4 : 1;                                       /* le numero suit toujours le temps (500 ms par numero) */
}

static void chien(void) { if (canal_wdt >= 0) wdt_feed(wdt, canal_wdt); }

static void eteindre(void)
{
	gpio_pin_set_dt(&gps_pwr, 0);
	gpio_pin_set_dt(&led, 0);
	/* attente du relachement : le chien de garde (5 s) doit etre nourri, sinon il redemarre la nacelle bouton tenu */
	while (gpio_pin_get_dt(&bouton) == 1) { chien(); k_msleep(20); }
	k_msleep(100);
	/* Veille logicielle plutot que System OFF : mesure sur la carte (1.3.0 et 1.3.1), le System OFF n'etait pas
	 * atteint et le chien de garde, qui ne peut pas etre arrete, redemarrait la nacelle 5 s apres (RESETREAS = DOG),
	 * meme sans J-Link. Ici tout est coupe (GPS, Bluetooth, liaison serie ; le module LoRa dort entre deux
	 * echanges) et le processeur dort, reveille toutes les 100 ms pour nourrir le chien et lire SW1. */
	uart_irq_rx_disable(gps);
	bt_le_scan_stop();
	bt_disable();
	for (;;) {
		chien();
		k_msleep(100);
		if (gpio_pin_get_dt(&bouton) == 1) sys_reboot(SYS_REBOOT_COLD);   /* appui : redemarrage, comme un reveil */
	}
}

static void mode_maj(void)
{
	if (bt_enable(NULL) || maj_annoncer("NACELLE-MAJ", 10)) return;
	for (int i = 0; maj_en_cours(); i++) { gpio_pin_set_dt(&led, (i % 10) < 5); chien(); k_msleep(100); }
	sys_reboot(SYS_REBOOT_COLD);                               /* 10 min sans mise a jour : redemarrage normal */
}

int main(void)
{
	gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
	gpio_pin_configure_dt(&bouton, GPIO_INPUT);
	gpio_pin_configure_dt(&chrg, GPIO_INPUT);
	gpio_pin_configure_dt(&gps_pwr, GPIO_OUTPUT_ACTIVE);       /* GPS allume */
	adc_channel_setup_dt(&ain);
	struct wdt_timeout_cfg wc = { .window = { 0, 5000 }, .flags = WDT_FLAG_RESET_SOC };
	if (device_is_ready(wdt) && (canal_wdt = wdt_install_timeout(wdt, &wc)) >= 0) wdt_setup(wdt, WDT_OPT_PAUSE_HALTED_BY_DBG);

	/* bouton tenu 5 s a l'allumage : mise a jour */
	int64_t t0 = k_uptime_get();
	while (gpio_pin_get_dt(&bouton) == 1) {
		gpio_pin_set_dt(&led, (k_uptime_get() / 100) & 1); chien(); k_msleep(20);
		if (k_uptime_get() - t0 > 5000) { mode_maj(); }
	}
	boot_write_img_confirmed();
	sess = (uint8_t)sys_rand32_get();
	air_compte_init(&compte, k_uptime_get());
	uart_irq_callback_set(gps, gps_isr); uart_irq_rx_enable(gps);
	if (!device_is_ready(lora)) { for (;;) { gpio_pin_toggle_dt(&led); chien(); k_msleep(100); } }   /* LoRa absente : clignote vite */
	if (bt_enable(NULL)) return 0;
	bt_le_scan_cb_register(&scb);
	ecoute_init(&ecoute, k_uptime_get_32());
	struct bt_le_scan_param sp = { .type = BT_LE_SCAN_TYPE_PASSIVE, .options = ECOUTE_OPTIONS_DEPART, .interval = 0x0060, .window = ECOUTE_FENETRE };
	if (bt_le_scan_start(&sp, NULL)) { sp.options = BT_LE_SCAN_OPT_NONE; bt_le_scan_start(&sp, NULL); }

	int64_t t = k_uptime_get(), appui = -1;
	for (;;) {
		int periode = lent ? 2000 : 500;
		t += periode;
		cycle(t - periode);
		if (ecoute_tick(&ecoute, k_uptime_get_32())) {
			bt_le_scan_stop();
			sp.options = ecoute_options(ecoute.loin);
			if (bt_le_scan_start(&sp, NULL)) { sp.options = ECOUTE_OPTIONS_DEPART; if (bt_le_scan_start(&sp, NULL)) { sp.options = BT_LE_SCAN_OPT_NONE; bt_le_scan_start(&sp, NULL); } }
		}
		while (k_uptime_get() < t) {
			char l[100];
			while (!k_msgq_get(&nmea, l, K_NO_WAIT)) gps_traiter(l);
			bool b = gpio_pin_get_dt(&bouton) == 1;
			if (b && appui < 0) appui = k_uptime_get();
			if (b && k_uptime_get() - appui > 3000) eteindre();
			if (!b && appui >= 0) { if (k_uptime_get() - appui > 50) { balise = !balise; gpio_pin_set_dt(&led, 1); k_msleep(balise ? 600 : 100); gpio_pin_set_dt(&led, 0); } appui = -1; }
			chien();
			k_msleep(10);
		}
		if (k_uptime_get() > t + 1000) t = k_uptime_get();
		/* accu vide (hors charge) : extinction propre */
		if (vbat > 1 && vbat < 3.3f && gpio_pin_get_dt(&chrg) != 1 && k_uptime_get() > 30000) eteindre();
	}
}
