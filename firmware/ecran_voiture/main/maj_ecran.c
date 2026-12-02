/* Mise a jour de l'ecran par Wi-Fi (partage de connexion du telephone, le meme que la carte hors ligne).
 * Le programme est pris dans la derniere version publiee de l'appli (depot public Appli-frelon), ou la compilation
 * de kit-frelons le joint (etiquette ecran-vX.Y.Z) : fichier ecran_mise_a_jour_wifi.bin, telecharge en HTTPS.
 * Deux emplacements (ota_0 / ota_1) : la nouvelle version s'ecrit dans l'autre, l'ecran redemarre dessus ; si elle
 * plante ou se bloque avant 1 minute de marche normale (maj_ecran_valider), le chargeur revient a l'ancienne. */
#include "toit_app.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_https_ota.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_app_desc.h"
#include "esp_system.h"

static const char *TAG = "maj_ecran";
#define URL_MAJ "https://github.com/sagara48/Appli-frelon/releases/latest/download/ecran_mise_a_jour_wifi.bin"

/* "3.1.0" contre "3.0.12" : > 0 si a plus recent que b */
static int comparer(const char *a, const char *b)
{
	for (int i = 0; i < 3; i++) {
		long x = strtol(a, (char **)&a, 10), y = strtol(b, (char **)&b, 10);
		if (x != y) return x > y ? 1 : -1;
		if (*a == '.') a++;
		if (*b == '.') b++;
	}
	return 0;
}

static void tache(void *arg)
{
	snprintf(g_tw.msg, sizeof g_tw.msg, "Mise à jour : connexion au partage du téléphone…");
	if (!tw_wifi_on()) { snprintf(g_tw.msg, sizeof g_tw.msg, "Mise à jour : pas de Wi-Fi (partage de connexion du téléphone allumé ?)"); goto fin_wifi; }
	esp_http_client_config_t hc = { .url = URL_MAJ, .crt_bundle_attach = esp_crt_bundle_attach, .timeout_ms = 20000,
		.buffer_size = 4096, .buffer_size_tx = 2048, .keep_alive_enable = true, .max_redirection_count = 5,
		.user_agent = "frelons-ecran-voiture (mise a jour)" };
	esp_https_ota_config_t oc = { .http_config = &hc };
	esp_https_ota_handle_t h = NULL;
	snprintf(g_tw.msg, sizeof g_tw.msg, "Mise à jour : recherche de la dernière version…");
	if (esp_https_ota_begin(&oc, &h) != ESP_OK) { snprintf(g_tw.msg, sizeof g_tw.msg, "Mise à jour : aucune version publiée trouvée (ou réseau coupé)"); goto fin_wifi; }
	esp_app_desc_t d;
	const esp_app_desc_t *ici = esp_app_get_description();
	if (esp_https_ota_get_img_desc(h, &d) != ESP_OK || strcmp(d.project_name, ici->project_name)) {
		snprintf(g_tw.msg, sizeof g_tw.msg, "Mise à jour : le fichier publié n'est pas un programme de l'écran"); goto abandon;
	}
	if (comparer(d.version, ici->version) <= 0) {
		snprintf(g_tw.msg, sizeof g_tw.msg, "L'écran est à jour (version %s ; publiée : %s)", ici->version, d.version); goto abandon;
	}
	int total = esp_https_ota_get_image_size(h);
	esp_err_t e;
	while ((e = esp_https_ota_perform(h)) == ESP_ERR_HTTPS_OTA_IN_PROGRESS) {
		int lu = esp_https_ota_get_image_len_read(h);
		snprintf(g_tw.msg, sizeof g_tw.msg, "Mise à jour %s → %s : %d %% (ne pas couper le contact)", ici->version, d.version, total > 0 ? (int)(100LL * lu / total) : 0);
	}
	if (e != ESP_OK || !esp_https_ota_is_complete_data_received(h)) { snprintf(g_tw.msg, sizeof g_tw.msg, "Mise à jour interrompue (réseau) : l'écran garde la version %s", ici->version); goto abandon; }
	if (esp_https_ota_finish(h) != ESP_OK) { snprintf(g_tw.msg, sizeof g_tw.msg, "Mise à jour refusée (fichier abîmé) : l'écran garde la version %s", ici->version); h = NULL; goto fin_wifi; }
	tw_wifi_off();
	snprintf(g_tw.msg, sizeof g_tw.msg, "Version %s installée : redémarrage…", d.version);
	journal_event("MAJ,%s,%s", ici->version, d.version);
	if (toit_lvgl_lock(5000)) { state_save(); releves_flush(); toit_lvgl_unlock(); }
	vTaskDelay(pdMS_TO_TICKS(2000));
	esp_restart();
abandon:
	esp_https_ota_abort(h);
fin_wifi:
	tw_wifi_off();
	ESP_LOGI(TAG, "%s", g_tw.msg);
	g_tw.etat = 0;
	vTaskDelete(NULL);
}

bool maj_ecran_lancer(void)
{
	if (g_tw.etat) { snprintf(g_tw.msg, sizeof g_tw.msg, "Wi-Fi occupé (carte en cours de téléchargement)"); return false; }
	char s[40]; bool a, p; int r; tw_get_config(s, sizeof s, &a, &r, &p);
	if (!s[0]) { snprintf(g_tw.msg, sizeof g_tw.msg, "Régler d'abord le partage de connexion (Réglages → Carte hors ligne)"); return false; }
	g_tw.etat = 2;
	if (xTaskCreatePinnedToCore(tache, "maj_ecran", 8192, NULL, 2, NULL, 0) != pdPASS) { g_tw.etat = 0; return false; }
	return true;
}

void maj_ecran_valider(void)
{
	esp_ota_img_states_t st;
	const esp_partition_t *p = esp_ota_get_running_partition();
	if (p && esp_ota_get_state_partition(p, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY) {
		esp_ota_mark_app_valid_cancel_rollback();
		journal_event("MAJ,validee,%s", fw_ecran());
	}
}
