/* Carte hors ligne par le partage de connexion du telephone : tuiles IGN (Geoplateforme, WMTS) autour de la voiture,
 * zooms 12 a 17, plan (PNG) et photo (JPEG) converties en RGB565 brut sur la carte SD. Les tuiles deja presentes sont sautees.
 * Auto : a l'arrivee dans un nouveau secteur (> 2 km du dernier telechargement), l'ecran complete la zone de 2 km tout seul
 * si le partage est allume. Le nom et le mot de passe du partage restent dans la NVS de l'ecran. */
#include "toit_app.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "nvs.h"
#include "src/extra/libs/png/lodepng.h"
#include "src/extra/libs/sjpg/tjpgd.h"

static const char *TAG = "wifi_carte";
tw_etat_t g_tw;
static char ssid[33], pass[65];
static bool aut = true, photo; static int rayon = 2;
static volatile bool stop;
static double auto_lat, auto_lon; static int64_t auto_essai_ms;
static EventGroupHandle_t ev;
#define CONNECTE BIT0
#define ECHEC BIT1
#define ZMIN 12
#define ZMAX 17
#define TMAX (256 * 1024)

static const char *LAYER[] = { "GEOGRAPHICALGRIDSYSTEMS.PLANIGNV2", "ORTHOIMAGERY.ORTHOPHOTOS" };
static const char *FMT[] = { "image/png", "image/jpeg" };
static const char *DIRN[] = { "plan", "photo" };

/* ---------- reglages ---------- */
void tw_init(void)
{
	nvs_handle_t h;
	if (nvs_open("carte", NVS_READONLY, &h) != ESP_OK) return;
	size_t l = sizeof ssid; nvs_get_str(h, "ssid", ssid, &l);
	l = sizeof pass; nvs_get_str(h, "pass", pass, &l);
	uint8_t u; if (nvs_get_u8(h, "auto", &u) == ESP_OK) aut = u;
	if (nvs_get_u8(h, "photo", &u) == ESP_OK) photo = u;
	if (nvs_get_u8(h, "rayon", &u) == ESP_OK && u >= 1 && u <= 10) rayon = u;
	nvs_close(h);
}
static void sauver(void)
{
	nvs_handle_t h;
	if (nvs_open("carte", NVS_READWRITE, &h) != ESP_OK) return;
	nvs_set_str(h, "ssid", ssid); nvs_set_str(h, "pass", pass);
	nvs_set_u8(h, "auto", aut); nvs_set_u8(h, "photo", photo); nvs_set_u8(h, "rayon", (uint8_t)rayon);
	nvs_commit(h); nvs_close(h);
}
void tw_get_config(char *s, int ls, bool *a, int *r, bool *p) { snprintf(s, ls, "%s", ssid); *a = aut; *r = rayon; *p = photo; }
void tw_set_options(bool a, int r, bool p) { aut = a; rayon = r < 1 ? 1 : r > 10 ? 10 : r; photo = p; sauver(); }
void tw_config(const char *s, const char *p)
{
	snprintf(ssid, sizeof ssid, "%s", s); snprintf(pass, sizeof pass, "%s", p); sauver();
	snprintf(g_tw.msg, sizeof g_tw.msg, "Partage de connexion \"%s\" enregistre", ssid);
}

/* ---------- zone ---------- */
static void bornes(double lat, double lon, double r_m, int z, long *x1, long *y1, long *x2, long *y2)
{
	double dla = r_m / KY, dlo = r_m / kx_of(lat), a, b;
	merc(lat + dla, lon - dlo, z, &a, &b); *x1 = (long)(a / 256); *y1 = (long)(b / 256);
	merc(lat - dla, lon + dlo, z, &a, &b); *x2 = (long)(a / 256); *y2 = (long)(b / 256);
}
int tw_estimer(double lat, double lon, int r_km, bool ph)
{
	int n = 0;
	for (int z = ZMIN; z <= ZMAX; z++) { long x1, y1, x2, y2; bornes(lat, lon, r_km * 1000.0, z, &x1, &y1, &x2, &y2); n += (x2 - x1 + 1) * (y2 - y1 + 1); }
	return n * (ph ? 2 : 1);
}

/* ---------- decodage vers RGB565 ---------- */
static inline uint16_t c565(uint8_t r, uint8_t g, uint8_t b) { return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)); }
typedef struct { const uint8_t *d; size_t n, o; uint16_t *out; } jsrc_t;
static size_t j_in(JDEC *jd, uint8_t *buf, size_t n)
{
	jsrc_t *s = jd->device; if (n > s->n - s->o) n = s->n - s->o;
	if (buf) memcpy(buf, s->d + s->o, n);
	s->o += n; return n;
}
static int j_out(JDEC *jd, void *bm, JRECT *r)
{
	jsrc_t *s = jd->device; const uint8_t *p = bm;
	for (int y = r->top; y <= r->bottom; y++) for (int x = r->left; x <= r->right; x++, p += 3)
		if (x < 256 && y < 256) s->out[y * 256 + x] = c565(p[0], p[1], p[2]);
	return 1;
}
static bool decoder(const uint8_t *d, size_t n, uint16_t *out)
{
	if (n > 8 && d[0] == 0x89 && d[1] == 'P') {
		unsigned char *img = NULL; unsigned w, h;
		if (lodepng_decode24(&img, &w, &h, d, n) || w != 256 || h != 256) { if (img) lv_mem_free(img); return false; }
		for (int i = 0; i < 256 * 256; i++) out[i] = c565(img[i * 3], img[i * 3 + 1], img[i * 3 + 2]);
		lv_mem_free(img); return true;
	}
	if (n > 4 && d[0] == 0xFF && d[1] == 0xD8) {
		static uint8_t pool[4096]; JDEC jd; jsrc_t s = { d, n, 0, out };
		if (jd_prepare(&jd, j_in, pool, sizeof pool, &s) != JDR_OK || jd.width != 256 || jd.height != 256) return false;
		return jd_decomp(&jd, j_out, 0) == JDR_OK;
	}
	return false;
}

/* ---------- Wi-Fi ---------- */
static void on_wifi(void *a, esp_event_base_t base, int32_t id, void *data)
{
	if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) xEventGroupSetBits(ev, ECHEC);
	if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) xEventGroupSetBits(ev, CONNECTE);
}
static bool wifi_on(void)
{
	static bool init;
	if (!init) {
		ev = xEventGroupCreate();
		if (esp_netif_init() != ESP_OK) return false;
		esp_err_t e = esp_event_loop_create_default(); if (e != ESP_OK && e != ESP_ERR_INVALID_STATE) return false;
		esp_netif_create_default_wifi_sta();
		esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_wifi, NULL);
		esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_wifi, NULL);
		init = true;
	}
	wifi_init_config_t ic = WIFI_INIT_CONFIG_DEFAULT();
	if (esp_wifi_init(&ic) != ESP_OK) return false;
	esp_wifi_set_storage(WIFI_STORAGE_RAM); esp_wifi_set_mode(WIFI_MODE_STA);
	wifi_config_t wc = { 0 };
	snprintf((char *)wc.sta.ssid, sizeof wc.sta.ssid, "%s", ssid); snprintf((char *)wc.sta.password, sizeof wc.sta.password, "%s", pass);
	wc.sta.threshold.authmode = pass[0] ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_OPEN;
	esp_wifi_set_config(WIFI_IF_STA, &wc);
	xEventGroupClearBits(ev, CONNECTE | ECHEC);
	if (esp_wifi_start() != ESP_OK) return false;
	for (int essai = 0; essai < 3 && !stop; essai++) {
		xEventGroupClearBits(ev, CONNECTE | ECHEC); esp_wifi_connect();
		EventBits_t b = xEventGroupWaitBits(ev, CONNECTE | ECHEC, pdFALSE, pdFALSE, pdMS_TO_TICKS(15000));
		if (b & CONNECTE) return true;
		vTaskDelay(pdMS_TO_TICKS(1000));
	}
	return false;
}
static void wifi_off(void) { esp_wifi_disconnect(); esp_wifi_stop(); esp_wifi_deinit(); }
bool tw_wifi_on(void) { stop = false; return ssid[0] && wifi_on(); }
void tw_wifi_off(void) { wifi_off(); }

/* ---------- telechargement ---------- */
static void mkdirs(int l, int z, long x)
{
	char p[48];
	mkdir("/sd/tuiles", 0777);
	snprintf(p, sizeof p, "/sd/tuiles/%s", DIRN[l]); mkdir(p, 0777);
	snprintf(p, sizeof p, "/sd/tuiles/%s/%d", DIRN[l], z); mkdir(p, 0777);
	snprintf(p, sizeof p, "/sd/tuiles/%s/%d/%ld", DIRN[l], z, x); mkdir(p, 0777);
}
static int telecharger(esp_http_client_handle_t c, const char *url, uint8_t *buf)
{
	esp_http_client_set_url(c, url);
	if (esp_http_client_open(c, 0) != ESP_OK) return -1;
	esp_http_client_fetch_headers(c);
	int st = esp_http_client_get_status_code(c), n = 0, r;
	while (n < TMAX && (r = esp_http_client_read(c, (char *)buf + n, TMAX - n)) > 0) n += r;
	esp_http_client_close(c);
	return st == 200 ? n : -st;
}

typedef struct { double lat, lon; int r; bool photo, silencieux; } job_t;
static void tache(void *arg)
{
	job_t j = *(job_t *)arg; free(arg);
	uint8_t *buf = heap_caps_malloc(TMAX, MALLOC_CAP_SPIRAM); uint16_t *img = heap_caps_malloc(256 * 256 * 2, MALLOC_CAP_SPIRAM);
	esp_http_client_handle_t c = NULL;
	int total = tw_estimer(j.lat, j.lon, j.r, j.photo), fait = 0, deja = 0, ajout = 0, err = 0;
	const char *fin = "";
	if (!buf || !img) { snprintf(g_tw.msg, sizeof g_tw.msg, "Wi-Fi : erreur d'initialisation"); goto sortie; }
	snprintf(g_tw.msg, sizeof g_tw.msg, "Connexion a \"%s\"...", ssid);
	if (!wifi_on()) {
		if (!j.silencieux) snprintf(g_tw.msg, sizeof g_tw.msg, "Pas de Wi-Fi \"%s\" : partage de connexion du telephone allume ?", ssid);
		else g_tw.msg[0] = 0;
		wifi_off(); goto sortie;
	}
	esp_http_client_config_t hc = { .url = "https://data.geopf.fr/wmts", .user_agent = "frelons-ecran-voiture (carte hors ligne)",
		.crt_bundle_attach = esp_crt_bundle_attach, .timeout_ms = 15000, .keep_alive_enable = true, .buffer_size = 4096 };
	c = esp_http_client_init(&hc);
	for (int l = 0; l <= (j.photo ? 1 : 0) && !stop; l++)
		for (int z = ZMIN; z <= ZMAX && !stop; z++) {
			long x1, y1, x2, y2; bornes(j.lat, j.lon, j.r * 1000.0, z, &x1, &y1, &x2, &y2);
			for (long x = x1; x <= x2 && !stop; x++) {
				mkdirs(l, z, x);
				for (long y = y1; y <= y2 && !stop; y++) {
					char p[64], t[64], url[320]; struct stat st;
					snprintf(p, sizeof p, "/sd/tuiles/%s/%d/%ld/%ld.565", DIRN[l], z, x, y);
					fait++;
					if (stat(p, &st) == 0 && st.st_size == 256 * 256 * 2) { deja++; continue; }
					snprintf(url, sizeof url, "https://data.geopf.fr/wmts?SERVICE=WMTS&REQUEST=GetTile&VERSION=1.0.0&LAYER=%s&STYLE=normal&TILEMATRIXSET=PM&TILEMATRIX=%d&TILEROW=%ld&TILECOL=%ld&FORMAT=%s",
						LAYER[l], z, y, x, FMT[l]);
					int n = telecharger(c, url, buf);
					if (n <= 0) { ESP_LOGW(TAG, "z%d %ld %ld : HTTP %d (%d o)", z, x, y, -n, n); err++; }
					else if (!decoder(buf, n, img)) { ESP_LOGW(TAG, "z%d %ld %ld : image illisible", z, x, y); err++; }
					else {
						snprintf(t, sizeof t, "/sd/tuiles/%s/%d/%ld/%ld.tmp", DIRN[l], z, x, y);
						FILE *f = fopen(t, "wb");
						bool ok = f && fwrite(img, 1, 256 * 256 * 2, f) == 256 * 256 * 2;
						if (f) fclose(f);
						if (ok) { unlink(p); rename(t, p); ajout++; } else { unlink(t); err++; }
					}
					if (err > 30 && err > ajout) { fin = "Trop d'erreurs : reseau ou serveur IGN indisponible"; stop = true; }
					if ((fait & 7) == 0 || err) snprintf(g_tw.msg, sizeof g_tw.msg, "Carte : %d / %d tuiles (%d deja la, %d erreurs)", fait, total, deja, err);
				}
			}
		}
	esp_http_client_cleanup(c);
	wifi_off();
	if (!fin[0] && stop) fin = "Arrete";
	snprintf(g_tw.msg, sizeof g_tw.msg, "%s : %d tuiles ajoutees, %d deja la%s%s", fin[0] ? fin : "Carte prete", ajout, deja, err ? ", erreurs : " : "", err ? "voir le reseau" : "");
	journal_event("CARTE,%d,%d,%d", ajout, deja, err);
	if (!stop || ajout) { auto_lat = j.lat; auto_lon = j.lon; }
sortie:
	free(buf); free(img);
	g_tw.etat = 0;
	vTaskDelete(NULL);
}

static bool demarrer(double lat, double lon, int r, bool ph, bool silencieux)
{
	if (g_tw.etat) return false;
	if (!ssid[0]) { snprintf(g_tw.msg, sizeof g_tw.msg, "Entrer d'abord le nom du partage de connexion"); return false; }
	if (!sd_ok()) { snprintf(g_tw.msg, sizeof g_tw.msg, "Pas de carte SD dans l'ecran"); return false; }
	if (!pos_ok(lat, lon)) { snprintf(g_tw.msg, sizeof g_tw.msg, "Pas encore de position GPS"); return false; }
	job_t *j = malloc(sizeof *j); if (!j) return false;
	*j = (job_t){ lat, lon, r, ph, silencieux };
	stop = false; g_tw.etat = 1; snprintf(g_tw.msg, sizeof g_tw.msg, "Preparation...");
	if (xTaskCreatePinnedToCore(tache, "carte_wifi", 8192, j, 2, NULL, 0) != pdPASS) { free(j); g_tw.etat = 0; return false; }
	return true;
}
bool tw_lancer(double lat, double lon) { return demarrer(lat, lon, rayon, photo, false); }
void tw_arreter(void) { stop = true; }
void tw_auto_tick(double lat, double lon)
{
	if (!aut || !ssid[0] || g_tw.etat || !sd_ok()) return;
	int64_t now = now_ms();
	if (auto_essai_ms && now - auto_essai_ms < 10 * 60000) return;      /* une tentative toutes les 10 min au plus */
	if (auto_lat && geo_dist_m(lat, lon, auto_lat, auto_lon) < 2000) return;
	if (g_roof.speed > 3) return;                                        /* a l'arret seulement */
	auto_essai_ms = now;
	demarrer(lat, lon, 2, photo, true);
}
