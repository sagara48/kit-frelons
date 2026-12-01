/* GPS ATGM336H (NMEA 9600 bauds) : trames RMC (position, cap, vitesse, heure) et GGA (satellites). */
#include "chef.h"
#include <zephyr/drivers/uart.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <zephyr/sys/timeutil.h>

gps_t g_gps;
static const struct device *uart = DEVICE_DT_GET(DT_NODELABEL(uart0));
static char ligne[100]; static int n;
static char pret[100]; static volatile bool dispo;

static double degres(const char *s, const char *h)
{
	if (!*s) return 0;
	double v = atof(s); int d = (int)(v / 100); double r = d + (v - d * 100) / 60.0;
	return (*h == 'S' || *h == 'W') ? -r : r;
}
static int champs(char *s, char **f, int max)
{
	int k = 0; f[k++] = s;
	for (; *s && k < max; s++) if (*s == ',' || *s == '*') { *s = 0; f[k++] = s + 1; }
	return k;
}
static void traiter(char *l)
{
	char *f[20]; int k = champs(l, f, 20);
	if (k > 9 && !strcmp(f[0] + 3, "RMC")) {
		bool ok = f[2][0] == 'A';
		g_gps.fix = ok;
		if (ok) {
			g_gps.lat = degres(f[3], f[4]); g_gps.lon = degres(f[5], f[6]);
			g_gps.kmh = (float)(atof(f[7]) * 1.852);
			g_gps.cap = f[8][0] ? atof(f[8]) : -1;
			g_gps.vu_ms = k_uptime_get();
		}
		if (strlen(f[1]) >= 6 && strlen(f[9]) == 6) {
			struct tm t = { 0 };
			t.tm_hour = (f[1][0] - '0') * 10 + f[1][1] - '0'; t.tm_min = (f[1][2] - '0') * 10 + f[1][3] - '0';
			t.tm_sec = (f[1][4] - '0') * 10 + f[1][5] - '0';
			t.tm_mday = (f[9][0] - '0') * 10 + f[9][1] - '0'; t.tm_mon = (f[9][2] - '0') * 10 + f[9][3] - '0' - 1;
			t.tm_year = 100 + (f[9][4] - '0') * 10 + f[9][5] - '0';
			int64_t u = timeutil_timegm64(&t);
			if (u > 1600000000LL) { g_gps.utc = u; g_gps.utc_ms = k_uptime_get(); }
		}
	} else if (k > 7 && !strcmp(f[0] + 3, "GGA")) {
		g_gps.sats = atoi(f[7]);
	}
}
static void isr(const struct device *d, void *u)
{
	uint8_t c;
	while (uart_irq_update(d) && uart_irq_rx_ready(d)) {
		while (uart_fifo_read(d, &c, 1) == 1) {
			if (c == '$') n = 0;
			if (c == '\r' || c == '\n') {
				if (n > 6 && !dispo) { ligne[n] = 0; memcpy(pret, ligne, n + 1); dispo = true; }
				n = 0;
			} else if (n < (int)sizeof ligne - 1) ligne[n++] = c;
		}
	}
}
static void tache(void)
{
	for (;;) {
		if (dispo) { char l[100]; strcpy(l, pret); dispo = false; traiter(l); }
		k_sleep(K_MSEC(20));
	}
}
K_THREAD_DEFINE(gps_t_id, 1536, tache, NULL, NULL, NULL, 8, 0, 0);

void gps_init(void)
{
	if (!device_is_ready(uart)) return;
	uart_irq_callback_set(uart, isr);
	uart_irq_rx_enable(uart);
}
int64_t gps_utc(void) { return g_gps.utc ? g_gps.utc + (k_uptime_get() - g_gps.utc_ms) / 1000 : 0; }
