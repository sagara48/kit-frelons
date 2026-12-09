/* Chef du toit (TOIT-Frelons) : toutes les 200 ms, impulsion SYNC aux 4 voies, lecture de leurs rapports et de la voie
 * omni, calcul des releves ; ligne S chaque seconde ; etat des voies toutes les 10 s. */
#include "chef.h"
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/hwinfo.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/dfu/mcuboot.h>
#include <app_version.h>
#include <string.h>

uint16_t g_cause_rst;
K_MUTEX_DEFINE(g_verrou);
const char *version_fw(void) { return APP_VERSION_STRING; }

static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_NODELABEL(led), gpios);
static const struct gpio_dt_spec bouton = GPIO_DT_SPEC_GET(DT_NODELABEL(bouton), gpios);
static const struct device *wdt = DEVICE_DT_GET(DT_NODELABEL(wdt0));
static int canal_wdt = -1;

static bool cle(uint8_t k[32]) { if (g_cfg.cle_ok) memcpy(k, g_cfg.cle, 32); return g_cfg.cle_ok; }
static void cle_poser(const uint8_t *k)
{
	if (k) memcpy(g_cfg.cle, k, 32); else memset(g_cfg.cle, 0, 32);
	g_cfg.cle_ok = k != NULL; cfg_save();
}
/* Image a l'essai. Une image recue par Bluetooth demarre d'abord a l'essai : tant que le firmware ne l'a pas validee,
 * MCUboot remet l'ancienne au demarrage suivant. Elle n'est validee qu'apres une connexion autorisee de l'appli ou de
 * l'ecran, et par la boucle principale : une image qui demarre mais a qui on ne peut plus parler, donc qu'on ne
 * pourrait plus remplacer par Bluetooth, ne reste pas (avant : validee des le demarrage). Une image programmee au
 * J-Link n'a rien a valider. Prix : eteint avant d'avoir revu l'appli ou l'ecran, le toit retrouve l'ancienne version. */
static volatile bool connexion_autorisee;
static void autorisee(void) { connexion_autorisee = true; }
static const lien_ops_t ops = { .commande = lien_commande, .cle = cle, .cle_poser = cle_poser, .autorisee = autorisee };

static void ligne_s(void)
{
	gps_t *g = &g_gps;
	bool frais = g->fix && k_uptime_get() - g->vu_ms < 3000;
	/* 15e champ (capGyro) : 0 cap GPS, 1 cap tenu par le gyroscope, 2 idem en marche arriere */
	int src; float cap = cap_voiture(&src);
	if (src == 0) cap = frais ? g->cap : -1;
	lien_printf("S,%d,%.2f,%d,%d,%u,%d,%.7f,%.7f,%.0f,%.1f,%u,%lld,%d,%d", g_en.pct, (double)g_en.vbat, g_en.charge, g_en.usb, g_voies_ok,
		    g->sats, frais ? g->lat : 0, frais ? g->lon : 0, (double)cap, (double)(frais ? g->kmh : 0),
		    g_n_releves_session, gps_utc(), calib_n(), src);
}

static void bouton_tick(void)
{
	static int64_t appui = -1;
	if (gpio_pin_get_dt(&bouton) == 1) {
		if (appui < 0) appui = k_uptime_get();
		else if (k_uptime_get() - appui > 3000) {              /* appui long : extinction */
			lien_printf("E,chef,0,%u,extinction (bouton)", g_cause_rst);
			gpio_pin_set_dt(&led, 0);
			while (gpio_pin_get_dt(&bouton) == 1) { if (canal_wdt >= 0) wdt_feed(wdt, canal_wdt); k_msleep(50); }
			k_msleep(100);
			energie_eteindre();
		}
	} else appui = -1;
}

int main(void)
{
	uint32_t rc = 0;
	if (!hwinfo_get_reset_cause(&rc)) hwinfo_clear_reset_cause();
	g_cause_rst = (uint16_t)(rc & 0x1FF);           /* masque hwinfo tel quel : l'appli le decode (calc/activite.ts) */

	gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
	gpio_pin_configure_dt(&bouton, GPIO_INPUT);
	struct wdt_timeout_cfg wc = { .window = { 0, 4000 }, .flags = WDT_FLAG_RESET_SOC };
	if (device_is_ready(wdt) && (canal_wdt = wdt_install_timeout(wdt, &wc)) >= 0) wdt_setup(wdt, WDT_OPT_PAUSE_HALTED_BY_DBG);

	cfg_init();
	energie_init();
	boite_init();
	gps_init();
	voies_init();
	voies_reset();
	if (bt_enable(NULL)) return 0;                          /* le chien de garde relancera */
	omni_init();
	lien_init(&ops);
	bool image_gardee = boot_is_img_confirmed();

	static rapport_t r[NV + 1], lp[NV + 1];
	int64_t t = k_uptime_get();
	for (int tour = 0; ; tour++) {
		t += FENETRE_MS;
		int64_t reste = t - k_uptime_get();
		if (reste > 0) k_msleep(reste); else t = k_uptime_get();   /* retard : on repart sans rattrapage */

		k_mutex_lock(&g_verrou, K_FOREVER);
		voies_sync();                                       /* les voies ferment leur fenetre et en ouvrent une autre */
		memset(r, 0, sizeof r); memset(lp, 0, sizeof lp);
		omni_fenetre(&r[NV], &lp[NV]);                      /* l'omni ferme la sienne au meme instant */
		omni_top();                                         /* ... et prend le canal et le format annonces aux voies */
		voies_lire(r, lp);
		releve_fenetre(r, lp);
		ecoute_chef_tick();
		ordre_tick();
		if (tour % 5 == 0) { energie_tick(); ligne_s(); }
		if (tour % 50 == 7 || voies_a_relire()) voies_info();
		k_mutex_unlock(&g_verrou);
		/* image a l'essai : gardee une fois l'appli ou l'ecran revus (un essai par seconde si l'ecriture echoue) */
		if (!image_gardee && connexion_autorisee && tour % 5 == 0) image_gardee = !boot_write_img_confirmed();

		bouton_tick();
		/* voyant : bref eclat chaque seconde sans liaison, allume avec liaison, eteint pendant une mise a jour possible */
		int ph = tour % 5;
		gpio_pin_set_dt(&led, lien_connecte() ? (lien_maj_permise() && g_cfg.cle_ok ? ph < 2 : 1) : ph == 0);
		if (canal_wdt >= 0) wdt_feed(wdt, canal_wdt);
	}
}
