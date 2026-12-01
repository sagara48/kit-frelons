/* Boutons, bips, vibreur, voyant, retroeclairage (capteur de lumiere), mode poche, extinction.
 * SW1 : page suivante (appui long : mode poche) ; SW2 : action de la page (appui long : voiture garee ici) ; SW3 : tag suivant ;
 * SW4 : son marche/arret (appui long 3 s : extinction). En mode poche, une touche le quitte. */
#include "porta.h"
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/led.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/display.h>
#include <zephyr/sys/poweroff.h>
#include <hal/nrf_gpio.h>
#include <math.h>

bool g_poche;
static const struct gpio_dt_spec sw[4] = { GPIO_DT_SPEC_GET(DT_NODELABEL(sw1), gpios), GPIO_DT_SPEC_GET(DT_NODELABEL(sw2), gpios),
					   GPIO_DT_SPEC_GET(DT_NODELABEL(sw3), gpios), GPIO_DT_SPEC_GET(DT_NODELABEL(sw4), gpios) };
static const struct gpio_dt_spec vib = GPIO_DT_SPEC_GET(DT_NODELABEL(vib), gpios);
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_NODELABEL(led), gpios);
static const struct device *ret = DEVICE_DT_GET(DT_NODELABEL(retro));
static const struct device *ecran = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
static const struct pwm_dt_spec buz_pwm = PWM_DT_SPEC_GET(DT_NODELABEL(buz));
static const struct adc_dt_spec lum = ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 1);
static int64_t bip_fin, vib_fin, led_fin, prochain_bip;
static int appui[4];
static float lumiere = -1;

void bip(int hz, int ms)
{
	if (!g_cfg.son || g_poche) return;
	pwm_set_dt(&buz_pwm, PWM_HZ(hz), PWM_HZ(hz) / 2);
	bip_fin = k_uptime_get() + ms;
}
void vibrer(int ms) { gpio_pin_set_dt(&vib, 1); vib_fin = k_uptime_get() + ms; }

void poche(bool on)
{
	g_poche = on;
	if (on) { display_blanking_on(ecran); led_set_brightness(ret, 0, 0); vibrer(300); }
	else { display_blanking_off(ecran); }
}

void eteindre(void)
{
	ui_message("Extinction", 800);
	for (int i = 0; i < 10; i++) { ui_tick(); k_msleep(50); }
	display_blanking_on(ecran);
	led_set_brightness(ret, 0, 0);
	pwm_set_dt(&buz_pwm, 0, 0);
	gpio_pin_set_dt(&vib, 0); gpio_pin_set_dt(&led, 0);
	while (gpio_pin_get_dt(&sw[3]) == 1) k_msleep(20);       /* attendre que la touche soit relachee */
	k_msleep(100);
	nrf_gpio_cfg_sense_input(31, NRF_GPIO_PIN_PULLUP, NRF_GPIO_PIN_SENSE_LOW);   /* SW4 rallume */
	sys_poweroff();
}

static void tag_suivant(void)
{
	/* tags entendus depuis 60 s, par numero croissant, apres le tag actuel */
	int best = -1, premier = -1;
	for (int i = 0; i < NT; i++) {
		tagv_t *t = &g_tags[i];
		if (!t->vu || tag_age(t) > 60) continue;
		if (premier < 0 || t->id < premier) premier = t->id;
		if (t->id > g_cfg.tag && (best < 0 || t->id < best)) best = t->id;
	}
	int n = best >= 0 ? best : premier;
	if (n < 0) { ui_message("Aucun tag entendu", 1500); return; }
	g_cfg.tag = n; cfg_save(); est_raz();
	bip(2000, 40);
}

static void action(void)
{
	switch (g_page) {
	case PAGE_PISTE: tour_debut(); break;
	case PAGE_TOUR: if (g_tour.ok) tour_fixer(); else if (!g_tour.actif) tour_debut(); break;
	case PAGE_NAV:
		if (g_cfg.voit_lat != 0) cible_poser(g_cfg.voit_lat, g_cfg.voit_lon, "VOITURE");
		else ui_message("Voiture inconnue", 1500);
		break;
	case PAGE_CARTE: ui_carte_zoom(); break;
	}
}

static void touche(int k, bool longue)
{
	if (g_poche) { poche(false); return; }
	bip(3000, 15);
	switch (k) {
	case 0: if (longue) poche(true); else ui_page_suivante(); break;
	case 1: if (longue) voiture_ici(); else action(); break;
	case 2: tag_suivant(); break;
	case 3: if (longue) eteindre(); else { g_cfg.son = !g_cfg.son; cfg_save(); ui_message(g_cfg.son ? "Son active" : "Son coupe", 1000); } break;
	}
}

static void lumiere_tick(void)
{
	int16_t b; struct adc_sequence s = { .buffer = &b, .buffer_size = sizeof b };
	adc_sequence_init_dt(&lum, &s);
	if (adc_read_dt(&lum, &s)) return;
	float v = b < 0 ? 0 : b;
	lumiere = lumiere < 0 ? v : lumiere * 0.9f + v * 0.1f;
	if (g_poche) return;
	/* plein soleil : retroeclairage a fond ; ombre / sous-bois : 30 % (economie) */
	int pct = 30 + (int)(70 * fminf(1, lumiere / 1500));
	led_set_brightness(ret, 0, pct);
}

/* rythme des bips (ou du vibreur en poche) selon le niveau du tag suivi */
static void geiger(void)
{
	tagv_t *t = g_cfg.tag >= 0 ? tag_trouver(g_cfg.tag) : NULL;
	if (!t || tag_age(t) > 3 || g_tour.actif) return;
	int64_t now = k_uptime_get();
	if (now < prochain_bip) return;
	float x = fminf(1, fmaxf(0, (t->lisse + 100) / 60));      /* -100 dBm -> 0, -40 dBm -> 1 */
	prochain_bip = now + (int)(1500 - 1350 * x);
	if (g_poche) vibrer(40 + (int)(40 * x));
	else if (g_cfg.son) bip(1500 + (int)(2000 * x), 25);
}

void io_init(void)
{
	for (int i = 0; i < 4; i++) gpio_pin_configure_dt(&sw[i], GPIO_INPUT);
	gpio_pin_configure_dt(&vib, GPIO_OUTPUT_INACTIVE);
	gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);
	adc_channel_setup_dt(&lum);
	led_set_brightness(ret, 0, 80);
}
void led_eclair(void) { gpio_pin_set_dt(&led, 1); led_fin = k_uptime_get() + 20; }

void io_tick(void)
{
	int64_t now = k_uptime_get();
	for (int k = 0; k < 4; k++) {
		bool b = gpio_pin_get_dt(&sw[k]) == 1;
		if (b) { if (++appui[k] == 60) touche(k, true); }    /* 3 s */
		else { if (appui[k] >= 1 && appui[k] < 60) touche(k, false); appui[k] = 0; }
	}
	if (bip_fin && now > bip_fin) { pwm_set_dt(&buz_pwm, 0, 0); bip_fin = 0; }
	if (vib_fin && now > vib_fin) { gpio_pin_set_dt(&vib, 0); vib_fin = 0; }
	if (led_fin && now > led_fin) { gpio_pin_set_dt(&led, 0); led_fin = 0; }
	geiger();
	static int n; if (++n % 10 == 0) lumiere_tick();
}
