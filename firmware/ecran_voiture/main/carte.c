/* Carte : carte SD (SPI, CS tenu bas par le CH422G) et fond IGN hors ligne.
 * Tuiles Web Mercator de 256 px deja converties en RGB565 brut (131 072 octets) : /sd/tuiles/<plan|photo>/<z>/<x>/<y>.565
 * (ecrites par wifi_carte.c). Une tuile absente est remplacee par l'agrandissement d'un niveau plus large (jusqu'a 3 niveaux). */
#include "toit_app.h"
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/sdspi_host.h"
#include "driver/spi_common.h"

static const char *TAG = "carte";
static const char *COUCHE[] = { "plan", "photo" };
static bool sd_monte, nuit;
int carte_manquantes;
static uint16_t *tbuf;                 /* une tuile */
static int tb_z = -1, tb_l = -1; static long tb_x, tb_y; static bool tb_ok;

bool carte_sd_ok(void) { return sd_monte; }
void carte_set_night(bool on) { nuit = on; }

void merc(double lat, double lon, int z, double *x, double *y)
{
	double n = 256.0 * (1 << z), s = sin(lat * D2R);
	if (s > 0.9999) s = 0.9999;
	if (s < -0.9999) s = -0.9999;
	*x = (lon + 180.0) / 360.0 * n;
	*y = (0.5 - log((1 + s) / (1 - s)) / (4 * M_PI)) * n;
}
double merc_m_per_px(double lat, int z) { return 156543.03392 * cos(lat * D2R) / (1 << z); }

void carte_init(void)
{
	tbuf = heap_caps_malloc(256 * 256 * 2, MALLOC_CAP_SPIRAM);
	spi_bus_config_t bus = { .mosi_io_num = 11, .miso_io_num = 13, .sclk_io_num = 12, .quadwp_io_num = -1, .quadhd_io_num = -1, .max_transfer_sz = 16384 };
	if (spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK) { ESP_LOGW(TAG, "bus SPI"); return; }
	sdmmc_host_t host = SDSPI_HOST_DEFAULT(); host.slot = SPI2_HOST; host.max_freq_khz = 20000;
	sdspi_device_config_t dev = SDSPI_DEVICE_CONFIG_DEFAULT(); dev.host_id = SPI2_HOST; dev.gpio_cs = GPIO_NUM_NC;   /* CS = EXIO4 du CH422G, tenu bas */
	esp_vfs_fat_mount_config_t mc = { .format_if_mount_failed = false, .max_files = 6, .allocation_unit_size = 16 * 1024 };
	sdmmc_card_t *card;
	esp_err_t e = esp_vfs_fat_sdspi_mount("/sd", &host, &dev, &mc, &card);
	if (e != ESP_OK) { host.max_freq_khz = 10000; e = esp_vfs_fat_sdspi_mount("/sd", &host, &dev, &mc, &card); }
	sd_monte = e == ESP_OK;
	ESP_LOGI(TAG, "carte SD %s", sd_monte ? "montee" : "absente");
	if (!sd_monte) return;
	DIR *d = opendir("/sd/tuiles");                              /* pour le diagnostic : couches presentes */
	if (d) { struct dirent *de; while ((de = readdir(d))) ESP_LOGI(TAG, "tuiles : %s", de->d_name); closedir(d); }
}

static bool lire_tuile(int layer, int z, long x, long y)
{
	if (!tbuf) return false;
	if (tb_z == z && tb_l == layer && tb_x == x && tb_y == y) return tb_ok;
	tb_z = z; tb_l = layer; tb_x = x; tb_y = y; tb_ok = false;
	if (!sd_monte || z < 0 || x < 0 || y < 0 || x >= (1L << z) || y >= (1L << z)) return false;
	char p[64]; snprintf(p, sizeof p, "/sd/tuiles/%s/%d/%ld/%ld.565", COUCHE[layer & 1], z, x, y);
	FILE *f = fopen(p, "rb"); if (!f) return false;
	tb_ok = fread(tbuf, 1, 256 * 256 * 2, f) == 256 * 256 * 2;
	fclose(f);
	return tb_ok;
}
static inline uint16_t sombre(uint16_t c) { return nuit ? (c >> 1) & 0x7BEF : c; }

/* fond de 800 x 480 dont le coin haut-gauche est le pixel global (x0, y0) au niveau z */
int carte_fond(lv_color_t *dst, int z, long x0, long y0, int layer)
{
	uint16_t *o = (uint16_t *)dst; int trouvees = 0; carte_manquantes = 0;
	const uint16_t vide = nuit ? 0x1082 : 0x4208;
	for (long ty = y0 >> 8; ty <= (y0 + 479) >> 8; ty++) for (long tx = x0 >> 8; tx <= (x0 + 799) >> 8; tx++) {
		int sc = 0; long sx = tx, sy = ty;                       /* niveau de remplacement : 0 = la tuile elle-meme */
		while (sc <= 3 && !lire_tuile(layer, z - sc, sx, sy)) { sc++; sx = tx >> sc; sy = ty >> sc; }
		bool ok = sc <= 3; if (ok && !sc) trouvees++; else carte_manquantes++;
		int px0 = (int)(tx * 256 - x0), py0 = (int)(ty * 256 - y0);
		int a = px0 < 0 ? 0 : px0, b = px0 + 256 > 800 ? 800 : px0 + 256;
		int c = py0 < 0 ? 0 : py0, d = py0 + 256 > 480 ? 480 : py0 + 256;
		for (int Y = c; Y < d; Y++) {
			uint16_t *row = o + Y * 800;
			if (!ok) { for (int X = a; X < b; X++) row[X] = vide; continue; }
			int iy = Y - py0;
			if (!sc) { const uint16_t *s = tbuf + iy * 256 + (a - px0); if (!nuit) memcpy(row + a, s, (b - a) * 2); else for (int X = a; X < b; X++) row[X] = sombre(*s++); continue; }
			/* agrandissement : partie (tx, ty) de la tuile (sx, sy) */
			int ox = (int)(tx - (sx << sc)) * (256 >> sc), oy = (int)(ty - (sy << sc)) * (256 >> sc);
			const uint16_t *s = tbuf + (oy + (iy >> sc)) * 256 + ox;
			for (int X = a; X < b; X++) row[X] = sombre(s[(X - px0) >> sc]);
		}
	}
	return trouvees;
}

/* hauteur du soleil (degres) pour le theme automatique : formule approchee (NOAA simplifiee, ~1 deg) */
float sun_elevation(int64_t utc, double lat, double lon)
{
	double jd = utc / 86400.0 + 2440587.5, n = jd - 2451545.0;
	double L = fmod(280.46 + 0.9856474 * n, 360), g = fmod(357.528 + 0.9856003 * n, 360) * D2R;
	double lam = (L + 1.915 * sin(g) + 0.020 * sin(2 * g)) * D2R, eps = (23.439 - 0.0000004 * n) * D2R;
	double dec = asin(sin(eps) * sin(lam)), ra = atan2(cos(eps) * sin(lam), cos(lam));
	double gmst = fmod(280.46061837 + 360.98564736629 * n, 360), ha = (gmst + lon) * D2R - ra;
	double el = asin(sin(lat * D2R) * sin(dec) + cos(lat * D2R) * cos(dec) * cos(ha));
	return (float)(el / D2R);
}
