/* Portatif RX-Frelons : boucle a 20 Hz (boussole, boutons, sons), 10 Hz (radio, tour, ecran), 1 Hz (lignes vers l'appli,
 * estimation en marchant). Les commandes de l'appli passent par g_verrou pour ne pas croiser la boucle. */
#include "porta.h"
#include <zephyr/drivers/hwinfo.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/dfu/mcuboot.h>
#include <app_version.h>
#include <string.h>

uint16_t g_cause_rst;
K_MUTEX_DEFINE(g_verrou);
const char *version_fw(void) { return APP_VERSION_STRING; }
static const struct device *wdt = DEVICE_DT_GET(DT_NODELABEL(wdt0));
static int canal_wdt = -1;
void chien(void) { if (canal_wdt >= 0) wdt_feed(wdt, canal_wdt); }

static bool cle(uint8_t k[32]) { if (g_cfg.cle_ok) memcpy(k, g_cfg.cle, 32); return g_cfg.cle_ok; }
static void cle_poser(const uint8_t *k)
{
	if (k) memcpy(g_cfg.cle, k, 32); else memset(g_cfg.cle, 0, 32);
	g_cfg.cle_ok = k != NULL; cfg_save();
}
/* Image a l'essai. Une image recue par Bluetooth demarre d'abord a l'essai : tant que le firmware ne l'a pas validee,
 * MCUboot remet l'ancienne au demarrage suivant. Elle n'est validee qu'apres une connexion autorisee de l'appli, et par
 * la boucle principale : une image qui demarre mais a qui on ne peut plus parler, donc qu'on ne pourrait plus remplacer
 * par Bluetooth, ne reste pas (avant : validee des le demarrage). Une image programmee au J-Link n'a rien a valider.
 * Prix : eteint avant d'avoir revu l'appli, le portatif retrouve l'ancienne version ; l'ecran le dit au demarrage. */
static volatile bool connexion_autorisee;
static void autorisee(void) { connexion_autorisee = true; annoncer_connexion(); }
static const lien_ops_t ops = { .commande = commande, .cle = cle, .cle_poser = cle_poser, .autorisee = autorisee };

/* chaque trame du tag suivi */
void trame_suivie(const tagv_t *t, float niveau)
{
	led_eclair();
	tour_trame(niveau);
	/* toujours appelee : sans position, elle ne mesure rien mais compte la trame (trames manquees, est.c) */
	est_mesure(g_gps.lat, g_gps.lon, niveau, g_cfg.p1m[t->id], t->p_seq);
	if (gps_frais()) {
		pas_ajouter(t->id, g_gps.lat, g_gps.lon, t->lisse);
		mini_ajouter(g_gps.lat, g_gps.lon, t->lisse);
	}
}

int main(void)
{
	uint32_t rc = 0;
	if (!hwinfo_get_reset_cause(&rc)) hwinfo_clear_reset_cause();
	g_cause_rst = (uint16_t)(rc & 0x1FF);           /* masque hwinfo tel quel : l'appli le decode (calc/activite.ts) */
	struct wdt_timeout_cfg wc = { .window = { 0, 5000 }, .flags = WDT_FLAG_RESET_SOC };
	if (device_is_ready(wdt) && (canal_wdt = wdt_install_timeout(wdt, &wc)) >= 0) wdt_setup(wdt, WDT_OPT_PAUSE_HALTED_BY_DBG);

	cfg_init();
	tour_init();
	io_init();
	ui_init();
	bool image_gardee = boot_is_img_confirmed();
	if (image_gardee) ui_message("RX-Frelons " APP_VERSION_STRING, 1500);
	else ui_message("Version " APP_VERSION_STRING " a l'essai\nconnecter l'appli\npour la garder", 6000);
	capteurs_init();
	gps_init();
	if (bt_enable(NULL)) return 0;
	radio_init();
	lien_init(&ops);
	bip(2000, 80);

	int64_t t = k_uptime_get();
	for (int tour = 0; ; tour++) {
		t += 50;
		int64_t reste = t - k_uptime_get();
		if (reste > 0) k_msleep(reste); else t = k_uptime_get();

		k_mutex_lock(&g_verrou, K_FOREVER);
		capteurs_tick();
		io_tick();
		if (tour % 2 == 0) { radio_tick(); tour_tick(); ordre_tick(); est_pas(); }
		if (tour % 20 == 0) { ligne_st(); est_tick(); tour_points_tick(); }
		/* accu vide : extinction propre avant la coupure par la protection */
		if (tour % 200 == 100 && g_bat >= 0 && g_bat < 3 && !g_charge && k_uptime_get() > 60000) eteindre();
		k_mutex_unlock(&g_verrou);
		/* image a l'essai : gardee une fois l'appli revue (un essai par seconde si l'ecriture echoue) */
		if (!image_gardee && connexion_autorisee && tour % 20 == 10 && !boot_write_img_confirmed()) {
			image_gardee = true; ui_message("Version " APP_VERSION_STRING " gardee", 2500);
		}
		if (tour % 2 == 1) ui_tick();
		chien();
		if (extinction_demandee()) extinction();              /* ne revient pas */
	}
}
