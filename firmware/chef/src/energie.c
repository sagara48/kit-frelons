/* Batterie (AIN6, pont 1/2), charge (CHRG), alimentation USB (VBUS) et extinction automatique. */
#include "chef.h"
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/poweroff.h>
#include <hal/nrf_gpio.h>
#include <hal/nrf_power.h>

energie_t g_en;
static const struct adc_dt_spec ain = ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 0);
static const struct gpio_dt_spec chrg = GPIO_DT_SPEC_GET(DT_NODELABEL(chrg), gpios);
static int64_t sans_usb_ms = -1;
static float lisse;

static int pct(float v)
{
	static const float t[][2] = { { 4.15f, 100 }, { 4.05f, 90 }, { 3.95f, 78 }, { 3.85f, 62 }, { 3.78f, 50 },
				      { 3.72f, 38 }, { 3.67f, 25 }, { 3.60f, 12 }, { 3.50f, 5 }, { 3.30f, 0 } };
	if (v >= t[0][0]) return 100;
	for (int i = 1; i < 10; i++)
		if (v >= t[i][0]) return (int)(t[i][1] + (v - t[i][0]) / (t[i - 1][0] - t[i][0]) * (t[i - 1][1] - t[i][1]) + 0.5f);
	return 0;
}

static float mesurer(void)
{
	int16_t b; struct adc_sequence s = { .buffer = &b, .buffer_size = sizeof b };
	adc_sequence_init_dt(&ain, &s);
	if (adc_read_dt(&ain, &s)) return 0;
	int32_t mv = b; adc_raw_to_millivolts_dt(&ain, &mv);
	return mv * 2 / 1000.f;
}

void energie_init(void)
{
	adc_channel_setup_dt(&ain);
	gpio_pin_configure_dt(&chrg, GPIO_INPUT);
	lisse = mesurer();
	energie_tick();
}

void energie_tick(void)          /* appele chaque seconde */
{
	float v = mesurer();
	if (v > 1) lisse = lisse * 0.8f + v * 0.2f;
	g_en.vbat = lisse;
	g_en.usb = nrf_power_usbregstatus_vbusdet_get(NRF_POWER);
	g_en.charge = g_en.usb && gpio_pin_get_dt(&chrg) == 1;
	g_en.pct = pct(lisse);

	if (g_en.usb) sans_usb_ms = -1;
	else if (sans_usb_ms < 0) sans_usb_ms = k_uptime_get();
	/* contact coupe depuis auto_min minutes (et personne connecte), ou batterie vide */
	bool tard = g_cfg.auto_min > 0 && sans_usb_ms >= 0 && k_uptime_get() - sans_usb_ms > g_cfg.auto_min * 60000LL;
	if ((tard && !lien_connecte()) || (!g_en.usb && lisse > 1 && lisse < 3.3f && k_uptime_get() > 30000)) {
		lien_printf("E,chef,0,0,extinction (%s)", tard ? "contact coupe" : "batterie vide");
		k_msleep(300);
		energie_eteindre();
	}
}

void energie_eteindre(void)
{
	/* reveil : branchement USB (contact remis) ou appui sur le bouton */
	nrf_power_int_enable(NRF_POWER, NRF_POWER_INT_USBDETECTED_MASK);
	nrf_gpio_cfg_sense_input(29, NRF_GPIO_PIN_PULLUP, NRF_GPIO_PIN_SENSE_LOW);
	sys_poweroff();
}
