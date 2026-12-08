/* Capteurs du bus I2C : boussole IIS2MDC (0x1E), horloge PCF8563 (0x51), jauge de l'accu MAX17048 (0x36).
 * Boussole : axes du capteur pris alignes sur la carte (X vers la droite, Y vers l'antenne SMA en haut de la carte,
 * Z vers le dessus), portatif tenu a plat. Cap = atan2(-X, Y) + declinaison. */
#include "porta.h"
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/timeutil.h>
#include <math.h>
#include <time.h>
#include <string.h>

#define MAG 0x1E
#define RTC 0x51
#define JAUGE 0x36
#define DECLINAISON 1.5f          /* France, 2026 : environ 1 a 2 degres vers l'est */

float g_cap = -1; uint8_t g_cmp = 2; int g_bat = -1; float g_vbat; bool g_charge;
static const struct device *bus = DEVICE_DT_GET(DT_NODELABEL(i2c0));
static const struct gpio_dt_spec chrg = GPIO_DT_SPEC_GET(DT_NODELABEL(chrg), gpios);
static bool mag_ok, rtc_ok;
static int64_t rtc_base, rtc_base_ms;
static int64_t cal_fin; static int16_t cmin[3], cmax[3];
static float rayon_ref, sx, sy;     /* lissage du vecteur horizontal */

static int ecr(uint8_t a, uint8_t r, uint8_t v) { uint8_t b[2] = { r, v }; return i2c_write(bus, b, 2, a); }
static uint8_t bcd(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
static uint8_t vers_bcd(int v) { return (uint8_t)(((v / 10) << 4) | (v % 10)); }

/* ---------- horloge ---------- */
static void rtc_lire(void)
{
	uint8_t r = 2, b[7];
	if (i2c_write_read(bus, RTC, &r, 1, b, 7)) return;
	rtc_ok = true;
	if (b[0] & 0x80) return;                                  /* VL : heure perdue (pile vide) */
	struct tm t = { .tm_sec = bcd(b[0] & 0x7f), .tm_min = bcd(b[1] & 0x7f), .tm_hour = bcd(b[2] & 0x3f), .tm_mday = bcd(b[3] & 0x3f),
			.tm_mon = bcd(b[5] & 0x1f) - 1, .tm_year = 100 + bcd(b[6]) };
	int64_t u = timeutil_timegm64(&t);
	if (u > 1600000000LL) { rtc_base = u; rtc_base_ms = k_uptime_get(); }
}
int64_t rtc_utc(void) { return rtc_base ? rtc_base + (k_uptime_get() - rtc_base_ms) / 1000 : 0; }
void rtc_regler(int64_t u)
{
	time_t tt = (time_t)u; struct tm t; gmtime_r(&tt, &t);
	uint8_t b[8] = { 2, vers_bcd(t.tm_sec), vers_bcd(t.tm_min), vers_bcd(t.tm_hour), vers_bcd(t.tm_mday), (uint8_t)t.tm_wday,
			 vers_bcd(t.tm_mon + 1), vers_bcd(t.tm_year % 100) };
	if (rtc_ok) i2c_write(bus, b, 8, RTC);
	rtc_base = u; rtc_base_ms = k_uptime_get();
}

/* ---------- boussole ---------- */
void cmpcal_debut(void)
{
	for (int i = 0; i < 3; i++) { cmin[i] = INT16_MAX; cmax[i] = INT16_MIN; }
	cal_fin = k_uptime_get() + 20000;
	ui_message("Boussole : tournez le portatif\ndans tous les sens (20 s)", 3000);
}
bool cmpcal_actif(void) { return cal_fin != 0; }

static void cal_terminer(void)
{
	cal_fin = 0;
	int ex = cmax[0] - cmin[0], ey = cmax[1] - cmin[1], ez = cmax[2] - cmin[2];
	if (ex < 200 || ey < 200 || ez < 100) {                   /* un axe a trop peu varie : pas tourne dans tous les sens */ ui_message("Boussole : etalonnage rate\n(pas assez tourne)", 3000); lien_printf("{\"type\":\"cal\",\"quoi\":\"cmp\",\"ok\":0}"); return; }
	memcpy(g_cfg.mag_min, cmin, sizeof cmin); memcpy(g_cfg.mag_max, cmax, sizeof cmax); g_cfg.mag_ok = true; cfg_save();
	rayon_ref = 0;
	ui_message("Boussole etalonnee", 2000);
	lien_printf("{\"type\":\"cal\",\"quoi\":\"cmp\",\"ok\":1}");
}

static void mag_tick(void)
{
	uint8_t r = 0x68, b[6];
	if (!mag_ok || i2c_write_read(bus, MAG, &r, 1, b, 6)) { g_cap = -1; return; }
	int16_t m[3] = { (int16_t)(b[0] | b[1] << 8), (int16_t)(b[2] | b[3] << 8), (int16_t)(b[4] | b[5] << 8) };
	if (cal_fin) {
		for (int i = 0; i < 3; i++) { if (m[i] < cmin[i]) cmin[i] = m[i]; if (m[i] > cmax[i]) cmax[i] = m[i]; }
		if (k_uptime_get() > cal_fin) cal_terminer();
	}
	if (!g_cfg.mag_ok) { g_cmp = 2; }
	float x = m[0], y = m[1];
	if (g_cfg.mag_ok) {
		/* fer dur (centre) et fer doux simplifie (mise a l'echelle des axes) */
		float cx = (g_cfg.mag_max[0] + g_cfg.mag_min[0]) / 2.f, cy = (g_cfg.mag_max[1] + g_cfg.mag_min[1]) / 2.f;
		float rx = (g_cfg.mag_max[0] - g_cfg.mag_min[0]) / 2.f, ry = (g_cfg.mag_max[1] - g_cfg.mag_min[1]) / 2.f;
		float rm = (rx + ry) / 2;
		x = (x - cx) * rm / rx; y = (y - cy) * rm / ry;
		float n = sqrtf(x * x + y * y);
		if (rayon_ref <= 0) rayon_ref = rm;
		/* intensite du champ comparee a sa moyenne lente : ecart > 15 % = metal ou aimant proche */
		rayon_ref = rayon_ref * 0.999f + n * 0.001f;
		g_cmp = fabsf(n - rayon_ref) > 0.15f * rayon_ref ? 1 : 0;
		static int64_t perturbe_depuis = -1; static bool dit;
		if (g_cmp == 1) {
			if (perturbe_depuis < 0) perturbe_depuis = k_uptime_get();
			else if (!dit && k_uptime_get() - perturbe_depuis > 30000) { dit = true; ui_message("BOUSSOLE PERTURBEE\neloignez le metal\nou refaites le 8", 4000); }
		} else { perturbe_depuis = -1; dit = false; }
	}
	sx = sx * 0.6f + x * 0.4f; sy = sy * 0.6f + y * 0.4f;
	float h = atan2f(-sx, sy) * 57.29578f + DECLINAISON;
	g_cap = fmodf(h + 720, 360);
}

/* ---------- jauge ---------- */
static void jauge_tick(void)
{
	uint8_t r = 2, b[4];
	if (!i2c_write_read(bus, JAUGE, &r, 1, b, 4)) {
		g_vbat = ((b[0] << 8) | b[1]) * 78.125e-6f;
		int p = b[2] + (b[3] >= 128);
		g_bat = p > 100 ? 100 : p;
	}
	g_charge = gpio_pin_get_dt(&chrg) == 1;
}

void capteurs_init(void)
{
	gpio_pin_configure_dt(&chrg, GPIO_INPUT);
	uint8_t r = 0x4F, id = 0;
	if (!i2c_write_read(bus, MAG, &r, 1, &id, 1) && id == 0x40) {
		ecr(MAG, 0x60, 0x88);                                 /* compensation en temperature, 50 Hz, continu */
		ecr(MAG, 0x61, 0x02);                                 /* annulation d'offset (set/reset) */
		ecr(MAG, 0x62, 0x10);                                 /* lecture coherente des octets */
		mag_ok = true;
	}
	rtc_lire();
	jauge_tick();
}
/* Avant l'extinction : la boussole passe de la mesure continue (50 Hz) au repos. Elle reste alimentee, comme le
 * reste de la carte, quand la puce s'eteint. */
void capteurs_arret(void)
{
	if (mag_ok) ecr(MAG, 0x60, 0x03);
}
void capteurs_tick(void)
{
	static int n;
	mag_tick();
	if (++n % 20 == 0) jauge_tick();
}
