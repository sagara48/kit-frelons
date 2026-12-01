/* Reglages du toit gardes dans la memoire interne (settings / NVS). */
#include "chef.h"
#include <zephyr/settings/settings.h>
#include <string.h>

cfg_t g_cfg = { .fwd = 0, .beam = 70, .gain = { 0, 0, 0, 0 }, .vmin = 4, .auto_min = 10 };

static int lire(const char *nom, size_t len, settings_read_cb rd, void *arg)
{
	if (!strcmp(nom, "cfg") && len == sizeof g_cfg) { cfg_t c; if (rd(arg, &c, sizeof c) == sizeof c) g_cfg = c; }
	return 0;
}
SETTINGS_STATIC_HANDLER_DEFINE(toit, "toit", NULL, lire, NULL, NULL);

void cfg_init(void)
{
	settings_subsys_init();
	settings_load_subtree("toit");
	if (!(g_cfg.beam >= 30 && g_cfg.beam <= 150)) g_cfg.beam = 70;
	if (!(g_cfg.vmin >= 0 && g_cfg.vmin <= 30)) g_cfg.vmin = 4;
}
void cfg_save(void) { settings_save_one("toit/cfg", &g_cfg, sizeof g_cfg); }
