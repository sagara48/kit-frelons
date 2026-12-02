/* Alertes sonores. La carte Waveshare 7" n'a pas de buzzer : un buzzer piezo PASSIF se branche sur le connecteur
 * « Sensor AD » (GPIO6 et GND), en option. Sans buzzer, rien ne se passe (les messages restent a l'ecran).
 * - tag entendu pour la 1re fois : 2 bips longs aigus ; tag qui revient : 3 bips courts ;
 * - niveau du tag suivi : clics de compteur Geiger, d'autant plus rapides que le signal est fort (desactivables : g_noclic) ;
 * - approche du nid, aller-retour termine : bips ;
 * - drone : pret au decollage (2 bips), point chaud (2 bips aigus), LiPo <= 15 % (2 graves), <= 5 % (5 bips / 30 s),
 *   liaison perdue en vol (4 graves / 15 s). g_mute coupe tout. */
#include "toit_app.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/ledc.h"
#include "esp_timer.h"

#define GPIO_BUZ 6
bool g_noclic;
typedef struct { uint16_t hz, ms, pause; } note_t;
static QueueHandle_t q;
static volatile int niveau = -128; static volatile int64_t niveau_ms;

static void ton(int hz)
{
	if (hz <= 0) { ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0); ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0); return; }
	ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, hz);
	ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 512);       /* 50 % sur 10 bits */
	ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}
static void tache(void *a)
{
	int64_t clic_suivant = 0;
	for (;;) {
		note_t n;
		if (xQueueReceive(q, &n, pdMS_TO_TICKS(10)) == pdTRUE) {
			if (!g_mute) { ton(n.hz); vTaskDelay(pdMS_TO_TICKS(n.ms)); ton(0); }
			if (n.pause) vTaskDelay(pdMS_TO_TICKS(n.pause));
			continue;
		}
		/* clics : de 1 par 1,5 s (-100 dBm) a 12 par seconde (-50 dBm), pendant 3 s apres la derniere mesure */
		int64_t now = esp_timer_get_time() / 1000;
		if (g_mute || g_noclic || niveau <= -128 || now - niveau_ms > 3000) continue;
		if (now < clic_suivant) continue;
		float x = (niveau + 100) / 50.0f; if (x < 0) x = 0;
		if (x > 1) x = 1;
		int periode = (int)(1500 - x * 1417);
		ton(3200); vTaskDelay(pdMS_TO_TICKS(3)); ton(0);
		clic_suivant = now + periode;
	}
}
void alerts_init(void)
{
	ledc_timer_config_t t = { .speed_mode = LEDC_LOW_SPEED_MODE, .duty_resolution = LEDC_TIMER_10_BIT, .timer_num = LEDC_TIMER_0, .freq_hz = 2700, .clk_cfg = LEDC_AUTO_CLK };
	ledc_channel_config_t c = { .gpio_num = GPIO_BUZ, .speed_mode = LEDC_LOW_SPEED_MODE, .channel = LEDC_CHANNEL_0, .timer_sel = LEDC_TIMER_0, .duty = 0 };
	if (ledc_timer_config(&t) != ESP_OK || ledc_channel_config(&c) != ESP_OK) return;
	q = xQueueCreate(16, sizeof(note_t));
	xTaskCreatePinnedToCore(tache, "alertes", 2560, NULL, 3, NULL, 1);
}
static void jouer(uint16_t hz, uint16_t ms, uint16_t pause) { if (q) { note_t n = { hz, ms, pause }; xQueueSend(q, &n, 0); } }

void alert_beep(int ms) { jouer(2700, ms < 20 ? 20 : ms > 2000 ? 2000 : ms, 60); }
void alert_first_tag(uint8_t id) { jouer(3000, 350, 150); jouer(3000, 350, 150); }   /* 2 bips longs aigus : 1re fois */
void alert_new_tag(uint8_t id) { for (int i = 0; i < 3; i++) jouer(2600, 70, 70); }   /* 3 bips courts : tag qui revient */
void alert_level(int rssi) { niveau = rssi; niveau_ms = esp_timer_get_time() / 1000; }
void alert_arrive(int stage)                                    /* 1 a 200 m, 2 a 50 m, 3 sur place */
{
	for (int i = 0; i < stage && i < 3; i++) jouer(2200 + 400 * stage, 120, 100);
}
void alert_lipo(int lvl)
{
	if (lvl >= 2) for (int i = 0; i < 5; i++) jouer(3500, 200, 120);   /* 5 bips (repetes toutes les 30 s) */
	else if (lvl == 1) { jouer(900, 400, 150); jouer(900, 400, 150); }  /* 2 bips graves */
}
void alert_hot(void) { jouer(3400, 90, 70); jouer(3400, 90, 70); }
void alert_lost(void) { for (int i = 0; i < 4; i++) jouer(700, 250, 120); }
void alert_ready(void) { jouer(2700, 120, 100); jouer(2700, 120, 100); }
