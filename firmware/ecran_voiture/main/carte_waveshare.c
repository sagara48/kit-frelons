/* Carte Waveshare ESP32-S3-Touch-LCD-7 (Rev1.2) : dalle RGB 800 x 480, tactile GT911, extenseur CH422G, LVGL 8.3.
 * Fournit example_lvgl_lock()/example_lvgl_unlock() utilises par toit_glue.c, puis lance l'application (toit_app_start).
 * CH422G (I2C 0x24 mode, 0x38 sorties) : EXIO1 reset tactile, EXIO2 retroeclairage, EXIO3 reset LCD, EXIO4 CS carte SD,
 * EXIO5 choix USB/CAN. */
#include "toit_app.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "driver/gpio.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_touch_gt911.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_task_wdt.h"
#include "lvgl.h"

static const char *TAG = "carte";
#define H_RES 800
#define V_RES 480
#define I2C_PORT I2C_NUM_0

static SemaphoreHandle_t sem_vsync_end, sem_gui_ready, lvgl_mux;
static esp_lcd_touch_handle_t tp;

static esp_err_t ch422g(uint8_t v)
{
	uint8_t mode = 0x01;                                  /* IO0-7 en sorties */
	esp_err_t e = i2c_master_write_to_device(I2C_PORT, 0x24, &mode, 1, pdMS_TO_TICKS(100));
	if (e == ESP_OK) e = i2c_master_write_to_device(I2C_PORT, 0x38, &v, 1, pdMS_TO_TICKS(100));
	return e;
}
/* retroeclairage tout ou rien (EXIO2) : coupe apres 30 min de veille (ui.c) */
void ecran_retro(bool on) { ch422g(on ? 0x0E : 0x0A); }

bool example_lvgl_lock(int timeout_ms)
{
	return xSemaphoreTakeRecursive(lvgl_mux, timeout_ms < 0 ? portMAX_DELAY : pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}
void example_lvgl_unlock(void) { xSemaphoreGiveRecursive(lvgl_mux); }

static bool on_vsync(esp_lcd_panel_handle_t panel, const esp_lcd_rgb_panel_event_data_t *ev, void *ud)
{
	BaseType_t woken = pdFALSE;
	if (xSemaphoreTakeFromISR(sem_gui_ready, &woken) == pdTRUE) xSemaphoreGiveFromISR(sem_vsync_end, &woken);
	return woken == pdTRUE;
}

static void flush_cb(lv_disp_drv_t *drv, const lv_area_t *a, lv_color_t *map)
{
	xSemaphoreGive(sem_gui_ready);
	xSemaphoreTake(sem_vsync_end, portMAX_DELAY);
	esp_lcd_panel_draw_bitmap((esp_lcd_panel_handle_t)drv->user_data, a->x1, a->y1, a->x2 + 1, a->y2 + 1, map);
	lv_disp_flush_ready(drv);
}

static void touch_cb(lv_indev_drv_t *drv, lv_indev_data_t *d)
{
	uint16_t x[1], y[1], s[1]; uint8_t n = 0;
	esp_lcd_touch_read_data(tp);
	if (esp_lcd_touch_get_coordinates(tp, x, y, s, &n, 1) && n > 0) { d->point.x = x[0]; d->point.y = y[0]; d->state = LV_INDEV_STATE_PRESSED; }
	else d->state = LV_INDEV_STATE_RELEASED;
}

static void tick_cb(void *arg) { lv_tick_inc(2); }

static void lvgl_task(void *arg)
{
	esp_task_wdt_add(NULL);                                  /* rendu bloque plus de 15 s -> redemarrage (etat restaure) */
	while (1) {
		esp_task_wdt_reset();
		uint32_t wait = 10;
		if (example_lvgl_lock(-1)) { wait = lv_timer_handler(); example_lvgl_unlock(); }
		if (wait > 500) wait = 500;
		if (wait < 5) wait = 5;
		vTaskDelay(pdMS_TO_TICKS(wait));
	}
}

void app_main(void)
{
	/* I2C (tactile + CH422G), meme pilote que l'exemple Waveshare */
	i2c_config_t ic = { .mode = I2C_MODE_MASTER, .sda_io_num = 8, .scl_io_num = 9, .sda_pullup_en = GPIO_PULLUP_ENABLE,
	                    .scl_pullup_en = GPIO_PULLUP_ENABLE, .master.clk_speed = 400000 };
	ESP_ERROR_CHECK(i2c_param_config(I2C_PORT, &ic));
	ESP_ERROR_CHECK(i2c_driver_install(I2C_PORT, ic.mode, 0, 0, 0));

	/* reset du GT911 (adresse 0x5D : INT = GPIO4 a 0 pendant le reset), sequence Waveshare */
	gpio_config_t g = { .pin_bit_mask = 1ULL << 4, .mode = GPIO_MODE_OUTPUT };
	ESP_ERROR_CHECK(gpio_config(&g));
	if (ch422g(0x2C) != ESP_OK) ESP_LOGE(TAG, "CH422G muet");
	esp_rom_delay_us(100 * 1000); gpio_set_level(4, 0); esp_rom_delay_us(100 * 1000);
	ch422g(0x2E); esp_rom_delay_us(200 * 1000);

	/* dalle RGB 16 bits, 2 tampons d'image en PSRAM + tampons de rebond (chronogrammes Waveshare) */
	sem_vsync_end = xSemaphoreCreateBinary(); sem_gui_ready = xSemaphoreCreateBinary();
	lvgl_mux = xSemaphoreCreateRecursiveMutex();
	esp_lcd_panel_handle_t panel = NULL;
	esp_lcd_rgb_panel_config_t pc = {
		.clk_src = LCD_CLK_SRC_DEFAULT,
		.timings = { .pclk_hz = 16 * 1000 * 1000, .h_res = H_RES, .v_res = V_RES,
		             .hsync_pulse_width = 4, .hsync_back_porch = 8, .hsync_front_porch = 8,
		             .vsync_pulse_width = 4, .vsync_back_porch = 8, .vsync_front_porch = 8,
		             .flags.pclk_active_neg = 1 },
		.data_width = 16, .num_fbs = 2, .bounce_buffer_size_px = H_RES * 10, .sram_trans_align = 4, .psram_trans_align = 64,
		.hsync_gpio_num = 46, .vsync_gpio_num = 3, .de_gpio_num = 5, .pclk_gpio_num = 7, .disp_gpio_num = -1,
		.data_gpio_nums = { 14, 38, 18, 17, 10, 39, 0, 45, 48, 47, 21, 1, 2, 42, 41, 40 },
		.flags.fb_in_psram = 1,
	};
	ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&pc, &panel));
	static lv_disp_drv_t dd;
	esp_lcd_rgb_panel_event_callbacks_t cbs = { .on_vsync = on_vsync };
	ESP_ERROR_CHECK(esp_lcd_rgb_panel_register_event_callbacks(panel, &cbs, &dd));
	ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
	ESP_ERROR_CHECK(esp_lcd_panel_init(panel));

	/* tactile GT911 */
	esp_lcd_panel_io_handle_t tio = NULL;
	esp_lcd_panel_io_i2c_config_t tcfg = ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG();
	ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c((esp_lcd_i2c_bus_handle_t)I2C_PORT, &tcfg, &tio));
	esp_lcd_touch_config_t tc = { .x_max = H_RES, .y_max = V_RES, .rst_gpio_num = -1, .int_gpio_num = -1 };
	if (esp_lcd_touch_new_i2c_gt911(tio, &tc, &tp) != ESP_OK) { ESP_LOGE(TAG, "tactile GT911 absent"); tp = NULL; }

	/* LVGL : rafraichissement complet dans les 2 tampons de la dalle */
	lv_init();
	void *b1 = NULL, *b2 = NULL;
	ESP_ERROR_CHECK(esp_lcd_rgb_panel_get_frame_buffer(panel, 2, &b1, &b2));
	static lv_disp_draw_buf_t db;
	lv_disp_draw_buf_init(&db, b1, b2, H_RES * V_RES);
	lv_disp_drv_init(&dd);
	dd.hor_res = H_RES; dd.ver_res = V_RES; dd.flush_cb = flush_cb; dd.draw_buf = &db; dd.user_data = panel; dd.full_refresh = true;
	lv_disp_drv_register(&dd);
	if (tp) {
		static lv_indev_drv_t id;
		lv_indev_drv_init(&id); id.type = LV_INDEV_TYPE_POINTER; id.read_cb = touch_cb;
		lv_indev_drv_register(&id);
	}
	const esp_timer_create_args_t ta = { .callback = tick_cb, .name = "lv_tick" };
	esp_timer_handle_t th; ESP_ERROR_CHECK(esp_timer_create(&ta, &th)); ESP_ERROR_CHECK(esp_timer_start_periodic(th, 2000));
	xTaskCreatePinnedToCore(lvgl_task, "lvgl", 8192, NULL, 2, NULL, 1);

	/* retroeclairage allume, CS de la carte SD a 0 (EXIO1 reset tactile, EXIO2 retroeclairage, EXIO3 reset LCD) */
	ch422g(0x0E);
	toit_app_start();
}
