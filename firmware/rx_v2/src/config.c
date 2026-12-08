/* Reglages du portatif gardes dans la memoire interne (settings / NVS) ; ecriture differee de 5 s.
 * Les points de relevement y sont gardes aussi, sous une autre cle, ecrits des qu'ils changent. */
#include "porta.h"
#include <zephyr/settings/settings.h>
#include <string.h>

cfg_t g_cfg = { .nexp = 2.5f, .son = true, .tag = -1, .rf_gain = { 14, 0, -20 } };
static struct k_work_delayable w;
static volatile bool a_ecrire;

/* Les reglages ne sont relus que si leur taille est celle de cfg_t : un champ ajoute doit tenir dans les octets libres
 * de la fin, sinon etalonnages et code du kit seraient perdus a la mise a jour. */
BUILD_ASSERT(sizeof(cfg_t) == 352, "taille des reglages gardes changee : ils seraient perdus a la mise a jour");

/* points de relevement : relus au demarrage (tour.c decide s'il les reprend), reecrits a chaque changement */
static points_t pts; static bool pts_lus;
static const points_t *volatile pts_a_ecrire;
static struct k_work_delayable wp;
BUILD_ASSERT(sizeof(points_t) == 392, "taille des points gardes changee : ceux d'un firmware plus ancien ne seraient plus relus");

static int lire(const char *nom, size_t len, settings_read_cb rd, void *arg)
{
	if (!strcmp(nom, "cfg") && len == sizeof g_cfg) { static cfg_t c; if (rd(arg, &c, sizeof c) == sizeof c) g_cfg = c; }
	if (!strcmp(nom, "pts") && len == sizeof pts) pts_lus = rd(arg, &pts, sizeof pts) == sizeof pts;
	return 0;
}
SETTINGS_STATIC_HANDLER_DEFINE(porta, "porta", NULL, lire, NULL, NULL);

static void ecrire(struct k_work *x) { a_ecrire = false; settings_save_one("porta/cfg", &g_cfg, sizeof g_cfg); }
static void ecrire_pts(struct k_work *x)
{
	const points_t *p = pts_a_ecrire;
	pts_a_ecrire = NULL;
	if (p) settings_save_one("porta/pts", p, sizeof *p);
}
/* Un point ajoute ou efface est ecrit dans le quart de seconde : un accu retire juste apres ne le fait pas perdre. */
void points_ecrire(const points_t *p) { pts_a_ecrire = p; k_work_reschedule(&wp, K_MSEC(250)); }
const points_t *points_gardes(void) { return pts_lus ? &pts : NULL; }

void cfg_init(void)
{
	k_work_init_delayable(&w, ecrire);
	k_work_init_delayable(&wp, ecrire_pts);
	settings_subsys_init();
	settings_load_subtree("porta");
	if (!(g_cfg.nexp >= 1.5f && g_cfg.nexp <= 5)) g_cfg.nexp = 2.5f;
	for (int i = 0; i < 3; i++) if (!(g_cfg.rf_gain[i] > -40 && g_cfg.rf_gain[i] < 40)) g_cfg.rf_gain[i] = 0;
	if (g_cfg.lna_mode > 3) g_cfg.lna_mode = 0;
	if (g_cfg.tag < -1 || g_cfg.tag > 255) g_cfg.tag = -1;
	if (g_cfg.antenne > 1) g_cfg.antenne = 0;
}
void cfg_save(void) { a_ecrire = true; k_work_reschedule(&w, K_SECONDS(5)); }
/* Avant l'extinction : sans cela, un reglage change dans les 5 dernieres secondes serait perdu. */
void cfg_flush(void)
{
	if (pts_a_ecrire) { k_work_cancel_delayable(&wp); ecrire_pts(NULL); }
	if (!a_ecrire) return;
	k_work_cancel_delayable(&w);
	ecrire(NULL);
}
