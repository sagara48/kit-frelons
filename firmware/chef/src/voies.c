/* Bus des voies (I2C maitre, SYNC, RST) : docs/protocoles/radio_et_bus.md section 3. */
#include "chef.h"
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/gpio.h>
#include <string.h>

static const struct device *bus = DEVICE_DT_GET(DT_NODELABEL(i2c0));
static const struct gpio_dt_spec sync = GPIO_DT_SPEC_GET(DT_NODELABEL(sync), gpios);
static const struct gpio_dt_spec rst = GPIO_DT_SPEC_GET(DT_NODELABEL(rst_voies), gpios);
uint8_t g_voies_ok, g_voie_fw[NV], g_voie_proto[NV];
uint16_t g_voie_rst[NV];
static uint8_t echecs[NV];
static bool info_lue[NV];
static bool a_relire;                                        /* une voie vient d'apparaitre : son protocole est a lire sans attendre */

enum { CMD_INFO = 1, CMD_RAPPORT = 2, CMD_RAPPORT_LP = 3, CMD_MAJ = 0x10, CMD_RAZ = 0x11, CMD_ECOUTE_LOIN = 0x12, CMD_ECOUTE_DOUBLE = 0x13, CMD_CANAL_37 = 0x14, CMD_CANAL_TOUS = 0x17 };
/* protocole du bus a partir duquel une voie n'ecoute que le 1M (sans ECOUTE_CODEE) et change d'ecoute a l'impulsion SYNC */
#define PROTO_1M 5
static const char *const NOM_VOIE[NV] = { "AV", "DR", "AR", "GA" };

void voies_init(void)
{
	gpio_pin_configure_dt(&sync, GPIO_OUTPUT_INACTIVE);
	gpio_pin_configure_dt(&rst, GPIO_OUTPUT_INACTIVE);       /* inactif = haut (actif bas) */
}
void voies_sync(void)
{
	gpio_pin_set_dt(&sync, 1); k_busy_wait(100); gpio_pin_set_dt(&sync, 0);
}
static int lire_rapport(int v, uint8_t cmd, rapport_t *r)
{
	uint8_t c = cmd, b[2 + 12 * 7];
	r->n = 0;
	if (i2c_write_read(bus, 0x30 + v, &c, 1, b, sizeof b)) return -1;
	int n = b[0] > 12 ? 12 : b[0];
	for (int i = 0; i < n; i++) {
		uint8_t *p = b + 2 + i * 7;
		r->m[i] = (mes_t){ p[0], (int8_t)p[1], (int8_t)p[2], p[3], p[4], p[5], p[6] };
	}
	r->n = n;
	return 0;
}
void voies_info(void)
{
	for (int v = 0; v < NV; v++) {
		uint8_t c = CMD_INFO, b[8];
		if (i2c_write_read(bus, 0x30 + v, &c, 1, b, sizeof b)) continue;
		g_voie_fw[v] = b[0]; g_voie_proto[v] = b[1];
		/* octet de cause de la voie : masque hwinfo, blocage du processeur (bit 8) transmis en bit 6 */
		uint16_t rc = b[3] & 0x40 ? (uint16_t)((b[3] & ~0x40) | 0x100) : b[3];
		g_voie_rst[v] = rc;
		uint32_t up; memcpy(&up, b + 4, 4);
		/* redemarrage d'une voie depuis la derniere lecture : elle repart avec un temps de marche court */
		static uint32_t up_avant[NV];
		if (info_lue[v] && up + 5 < up_avant[v])
			lien_printf("E,voie,%d,%u,%s", v, rc, rc & 0x10 ? "chien de garde" : rc & 0x100 ? "blocage" : rc & 0x4 ? "baisse de tension" : "redemarrage");
		up_avant[v] = up; info_lue[v] = true;
		/* voie d'avant le protocole 5 (2.2.0 et plus anciennes) : elle ne sait pas ecouter le 1M seul et reste a deux
		 * formats (elle manque alors une partie des trames 1M, a son rythme). Dit une fois a l'appli. */
		static uint8_t prevenu;
		if (!ECOUTE_CODEE && g_voie_proto[v] < PROTO_1M && !(prevenu & BIT(v)) && lien_connecte()) {
			prevenu |= BIT(v);
			lien_printf("K,ERR,voie %s a mettre a jour : elle ecoute encore deux formats", NOM_VOIE[v]);
		}
	}
}
void voies_lire(rapport_t r[NV], rapport_t lp[NV])
{
	for (int v = 0; v < NV; v++) {
		if (!lire_rapport(v, CMD_RAPPORT, &r[v])) {
			/* rapport des trames en PHY codee : en 1M seul il est toujours vide, la lecture est economisee */
			if (ECOUTE_CODEE) lire_rapport(v, CMD_RAPPORT_LP, &lp[v]); else lp[v].n = 0;
			if (!(g_voies_ok & BIT(v))) { g_voies_ok |= BIT(v); a_relire = true; }
			echecs[v] = 0;
		} else {
			r[v].n = lp[v].n = 0;
			if (++echecs[v] >= 5) { g_voies_ok &= ~BIT(v); g_voie_fw[v] = 0; g_voie_proto[v] = 0; }
		}
	}
}
/* Une voie est apparue depuis le dernier appel : tant que son protocole n'est pas lu (voies_info), le chef ne sait pas
 * si elle suit le canal impose, et toutes les antennes restent sur les trois canaux. */
bool voies_a_relire(void) { bool r = a_relire; a_relire = false; return r; }
int voies_maj(void)
{
	int n = 0;
	for (int v = 0; v < NV; v++) { uint8_t c = CMD_MAJ; if (!i2c_write(bus, &c, 1, 0x30 + v)) n++; }
	return n;
}
bool voies_ecoute_possible(void)
{
	if (!g_voies_ok) return false;
	for (int v = 0; v < NV; v++) if ((g_voies_ok & BIT(v)) && g_voie_proto[v] < 3) return false;
	return true;
}
/* une voie plus ancienne ignore la commande (elle reste en ecoute double). Sans ECOUTE_CODEE, « loin » n'est jamais
 * demande et une voie de protocole 5 n'ecoute que le 1M : la commande ne lui fait rien changer. */
void voies_ecoute(bool loin)
{
	for (int v = 0; v < NV; v++) { uint8_t c = loin ? CMD_ECOUTE_LOIN : CMD_ECOUTE_DOUBLE; if (g_voies_ok & BIT(v)) i2c_write(bus, &c, 1, 0x30 + v); }
}
/* canal d'ecoute des voies (37 a 39, 0 = les trois a tour de role) ; false si une voie presente ne sait pas le faire :
 * elles restent alors toutes sur les trois canaux. Sans aucune voie, l'omni garde son canal impose (true). */
bool voies_canal(uint8_t canal)
{
	bool ok = true;
	for (int v = 0; v < NV; v++) if ((g_voies_ok & BIT(v)) && g_voie_proto[v] < 4) ok = false;
	uint8_t c = ok && canal ? CMD_CANAL_37 + (canal - 37) : CMD_CANAL_TOUS;
	for (int v = 0; v < NV; v++) if ((g_voies_ok & BIT(v)) && g_voie_proto[v] >= 4) i2c_write(bus, &c, 1, 0x30 + v);
	return ok && canal;
}
void voies_reset(void)
{
	gpio_pin_set_dt(&rst, 1); k_msleep(10); gpio_pin_set_dt(&rst, 0);
}
