/* Raccord : verrou LVGL, tache de l'interface (4 Hz), demarrage de l'application.
 * Stabilite : chien de garde des taches (15 s), cause du dernier redemarrage affichee et journalisee, diagnostic memoire. */
#include "toit_app.h"
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_heap_caps.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "esp_app_desc.h"

extern bool example_lvgl_lock(int timeout_ms);
extern void example_lvgl_unlock(void);
bool toit_lvgl_lock(int timeout_ms) { return example_lvgl_lock(timeout_ms); }
void toit_lvgl_unlock(void) { example_lvgl_unlock(); }

const char *fw_ecran(void) { return esp_app_get_description()->version; }
static TaskHandle_t ui_h;
static esp_reset_reason_t boot_rr;
static const char *rr_txt(esp_reset_reason_t r)
{
	switch (r) {
	case ESP_RST_POWERON: return "mise sous tension";
	case ESP_RST_SW: return "redémarrage normal";
	case ESP_RST_PANIC: return "plantage du programme";
	case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "chien de garde (blocage)";
	case ESP_RST_BROWNOUT: return "baisse de tension";
	case ESP_RST_EXT: return "bouton RESET";
	default: return "autre";
	}
}
void diag_text(char *b, int len)
{
	int64_t s = esp_timer_get_time() / 1000000;
	snprintf(b, len, "Diagnostic : version %s · allumé depuis %d h %02d · mémoire interne %u Ko (min %u) · PSRAM %u Ko · pile interface %u o libres · démarrage : %s",
		fw_ecran(), (int)(s / 3600), (int)(s / 60 % 60), (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
		(unsigned)(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) / 1024), (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024),
		ui_h ? (unsigned)uxTaskGetStackHighWaterMark(ui_h) : 0, rr_txt(boot_rr));
}

static void ui_task(void *p)
{
	esp_task_wdt_add(NULL);
	int n = 0;
	while (1) {
		esp_task_wdt_reset();
		if (toit_lvgl_lock(200)) {
			ui_tick();
			/* sauvegarde de l'etat toutes les 30 s si quelque chose a change : une coupure du contact ne perd presque rien */
			if (++n % 120 == 0) { if (g_dirty) state_save(); releves_flush(); }
			if (n == 240) maj_ecran_valider();            /* 1 min sans plantage : la version installee par Wi-Fi est gardee */
			toit_lvgl_unlock();
		}
		vTaskDelay(pdMS_TO_TICKS(250));
	}
}

void toit_app_start(void)
{
	/* chien de garde des taches : 15 s (une ecriture sur carte SD lente ne doit pas provoquer de redemarrage) */
	esp_task_wdt_config_t wc = { .timeout_ms = 15000, .idle_core_mask = (1 << portNUM_PROCESSORS) - 1, .trigger_panic = true };
	esp_task_wdt_reconfigure(&wc);
	boot_rr = esp_reset_reason();
	carte_init();          /* carte SD (tuiles, sauvegarde) */
	tw_init();             /* carte hors ligne par Wi-Fi (reglages en NVS) */
	backup_at_start();     /* copie de l'etat de la sortie precedente avant toute modification */
	state_load();          /* trajet, releves et nids de la sortie en cours (redemarrage apres coupure du contact) */
	alerts_init();
	if (boot_rr == ESP_RST_PANIC || boot_rr == ESP_RST_INT_WDT || boot_rr == ESP_RST_TASK_WDT || boot_rr == ESP_RST_WDT || boot_rr == ESP_RST_BROWNOUT) {
		snprintf(g_roof.cal_msg, sizeof g_roof.cal_msg, "Redémarré après : %s. Relevés et nids restaurés.", rr_txt(boot_rr));
		journal_event("E,redemarrage,%d", (int)boot_rr);
	}
	if (toit_lvgl_lock(-1)) { ui_start(); toit_lvgl_unlock(); }
	ble_toit_start();
	xTaskCreate(ui_task, "toit_ui", 12288, NULL, 3, &ui_h);
}
