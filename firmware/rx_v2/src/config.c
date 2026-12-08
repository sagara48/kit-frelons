/* Reglages du portatif gardes dans la memoire interne (settings / NVS) ; ecriture differee de 5 s. */
#include "porta.h"
#include <zephyr/settings/settings.h>
#include <string.h>

cfg_t g_cfg = { .nexp = 2.5f, .son = true, .tag = -1, .rf_gain = { 14, 0, -20 } };
static struct k_work_delayable w;
static volatile bool a_ecrire;

/* Les reglages ne sont relus que si leur taille est celle de cfg_t : un champ ajoute doit tenir dans les octets libres
 * de la fin, sinon etalonnages et code du kit seraient perdus a la mise a jour. */
BUILD_ASSERT(sizeof(cfg_t) == 352, "taille des reglages gardes changee : ils seraient perdus a la mise a jour");

static int lire(const char *nom, size_t len, settings_read_cb rd, void *arg)
{
	if (!strcmp(nom, "cfg") && len == sizeof g_cfg) { static cfg_t c; if (rd(arg, &c, sizeof c) == sizeof c) g_cfg = c; }
	return 0;
}
SETTINGS_STATIC_HANDLER_DEFINE(porta, "porta", NULL, lire, NULL, NULL);

static void ecrire(struct k_work *x) { a_ecrire = false; settings_save_one("porta/cfg", &g_cfg, sizeof g_cfg); }

void cfg_init(void)
{
	k_work_init_delayable(&w, ecrire);
	settings_subsys_init();
	settings_load_subtree("porta");
	if (!(g_cfg.nexp >= 1.5f && g_cfg.nexp <= 5)) g_cfg.nexp = 2.5f;
	for (int i = 0; i < 3; i++) if (!(g_cfg.rf_gain[i] > -40 && g_cfg.rf_gain[i] < 40)) g_cfg.rf_gain[i] = 0;
	if (g_cfg.lna_mode > 3) g_cfg.lna_mode = 0;
	if (g_cfg.tag < -1 || g_cfg.tag > 255) g_cfg.tag = -1;
	if (g_cfg.antenne > 1) g_cfg.antenne = 0;
	if (g_cfg.ecoute > 1) g_cfg.ecoute = 0;
}
void cfg_save(void) { a_ecrire = true; k_work_reschedule(&w, K_SECONDS(5)); }
/* Avant l'extinction : sans cela, un reglage change dans les 5 dernieres secondes serait perdu. */
void cfg_flush(void)
{
	if (!a_ecrire) return;
	k_work_cancel_delayable(&w);
	ecrire(NULL);
}
