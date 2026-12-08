/* Boutons, bips, vibreur, voyant, retroeclairage (capteur de lumiere), mode poche, extinction.
 * SW1 : page suivante (appui long : mode poche) ; SW2 : action de la page (appui long : voiture garee ici) ; SW3 : tag suivant ;
 * SW4 : son marche/arret (appui long 3 s : extinction). SW3 tenu 3 s : menu (ordres au tag suivi, voiture, etalonnages).
 * En mode poche, une touche le quitte. */
#include "porta.h"
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/led.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/display.h>
#include <zephyr/pm/device.h>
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

/* L'extinction est demandee ici (touche, commande de l'appli, accu vide) et executee par la boucle principale : elle
 * seule dessine a l'ecran, et une commande « off » arrivee pendant un dessin se serait croisee avec lui. */
static volatile bool arret;
void eteindre(void) { arret = true; }
bool extinction_demandee(void) { return arret; }

/* Boucle principale seulement. Tout ce qui reste alimente quand la puce s'eteint est mis au repos d'abord. */
void extinction(void)
{
	k_mutex_lock(&g_verrou, K_FOREVER);                      /* plus aucune commande de l'appli */
	ui_message("Extinction", 800);
	for (int i = 0; i < 10; i++) { ui_tick(); chien(); k_msleep(50); }
	cfg_flush();                                             /* reglages changes depuis moins de 5 s */
	radio_arret();                                           /* preampli coupe */
	capteurs_arret();                                        /* boussole au repos */
	display_blanking_on(ecran);
	pm_device_action_run(ecran, PM_DEVICE_ACTION_SUSPEND);   /* ecran en sommeil (commande « sleep in ») */
	led_set_brightness(ret, 0, 0);
	pwm_set_dt(&buz_pwm, 0, 0);
	gpio_pin_set_dt(&vib, 0); gpio_pin_set_dt(&led, 0);
	while (gpio_pin_get_dt(&sw[3]) == 1) { chien(); k_msleep(20); }   /* attendre que la touche soit relachee */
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
	g_cfg.tag = n; cfg_save(); est_raz(); mini_effacer();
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
	case PAGE_CARTE: {                                        /* effacer la mini-carte : 2 appuis en moins de 3 s */
		static int64_t demande;
		if (k_uptime_get() - demande < 3000) { mini_effacer(); ui_message("Mini-carte effacee", 1200); demande = 0; }
		else { demande = k_uptime_get(); ui_message("Effacer la mini-carte ?\nSW2 encore une fois", 2500); }
		break;
	}
	}
}

static void menu_choisir(int i)
{
	g_menu = false;
	int tg = g_cfg.tag;
	switch (i) {
	case 0: case 1: case 2:
		if (tg < 0) { ui_message("Choisir d'abord un tag (SW3)", 2000); break; }
		if (ordre_lancer((uint8_t)tg, i == 0 ? ORDRE_RECH : i == 1 ? ORDRE_FIN : ORDRE_PING)) ui_message("Un ordre est deja en cours", 2000);
		else ui_message(i == 2 ? "Question envoyee au tag\n(reponse en 60 s au plus)" : "Ordre envoye au tag", 2000);
		break;
	case 3:
		if (g_cfg.voit_lat == 0) ui_message("Voiture inconnue", 1500);
		else { cible_poser(g_cfg.voit_lat, g_cfg.voit_lon, "VOITURE"); g_page = PAGE_NAV; }
		break;
	case 4: voiture_ici(); break;
	case 5: poche(true); break;
	case 6: cmpcal_debut(); break;
	case 7: rfcal_debut(); break;
	case 8: antenne_choisir(!g_cfg.antenne); break;
	case 9: mini_effacer(); ui_message("Mini-carte effacee", 1200); break;
	case 10: tour_effacer(); ui_message("Points de releve effaces", 1200); break;
	default: break;
	}
}

static void touche(int k, bool longue)
{
	if (g_poche) { poche(false); return; }
	bip(3000, 15);
	if (g_menu) {
		if (k == 0) g_menu_i = (g_menu_i + 1) % NMENU;
		else if (k == 1) menu_choisir(g_menu_i);
		else g_menu = false;
		return;
	}
	switch (k) {
	case 0: if (longue) poche(true); else ui_page_suivante(); break;
	case 1: if (longue) voiture_ici(); else action(); break;
	case 2: if (longue) { g_menu = true; g_menu_i = 0; } else tag_suivant(); break;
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
