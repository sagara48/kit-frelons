/* GPS ATGM336H (NMEA 9600 bauds, regle a 2 positions par seconde) : trames RMC (position, cap, vitesse, heure) et GGA
 * (satellites). Les positions sont gardees avec leur instant (reception - 150 ms de retard NMEA) pour donner la
 * position de la voiture a l'instant exact d'une mesure : interpolee entre deux points, ou prolongee avec la vitesse
 * et la route (2 s au plus). */
#include "chef.h"
#include <zephyr/drivers/uart.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <zephyr/sys/timeutil.h>

#define RETARD_NMEA_MS 150
#define NH 8
gps_t g_gps;
static const struct device *uart = DEVICE_DT_GET(DT_NODELABEL(uart0));
static char ligne[100]; static int n;
K_MSGQ_DEFINE(nmea, 100, 6, 1);
typedef struct { int64_t t; double lat, lon; float cap, kmh; } point_t;
static point_t H[NH]; static int nh, ih;
static K_MUTEX_DEFINE(mx);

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
static bool somme_ok(const char *l)
{
	const char *e = strchr(l, '*'); uint8_t x = 0;
	if (!e || l[0] != '$') return false;
	for (const char *p = l + 1; p < e; p++) x ^= (uint8_t)*p;
	return strtol(e + 1, NULL, 16) == x;
}
static void traiter(char *l, int64_t recu)
{
	if (!somme_ok(l)) return;
	char *f[20]; int k = champs(l, f, 20);
	if (k > 9 && !strcmp(f[0] + 3, "RMC")) {
		bool ok = f[2][0] == 'A';
		g_gps.fix = ok;
		if (ok) {
			g_gps.lat = degres(f[3], f[4]); g_gps.lon = degres(f[5], f[6]);
			g_gps.kmh = (float)(atof(f[7]) * 1.852);
			g_gps.cap = f[8][0] ? (float)atof(f[8]) : -1;
			g_gps.vu_ms = recu;
			k_mutex_lock(&mx, K_FOREVER);
			H[ih] = (point_t){ recu - RETARD_NMEA_MS, g_gps.lat, g_gps.lon, g_gps.cap, g_gps.kmh };
			ih = (ih + 1) % NH; if (nh < NH) nh++;
			k_mutex_unlock(&mx);
		}
		if (strlen(f[1]) >= 6 && strlen(f[9]) == 6) {
			struct tm t = { 0 };
			t.tm_hour = (f[1][0] - '0') * 10 + f[1][1] - '0'; t.tm_min = (f[1][2] - '0') * 10 + f[1][3] - '0';
			t.tm_sec = (f[1][4] - '0') * 10 + f[1][5] - '0';
			t.tm_mday = (f[9][0] - '0') * 10 + f[9][1] - '0'; t.tm_mon = (f[9][2] - '0') * 10 + f[9][3] - '0' - 1;
			t.tm_year = 100 + (f[9][4] - '0') * 10 + f[9][5] - '0';
			int64_t u = timeutil_timegm64(&t);
			if (u > 1600000000LL) { g_gps.utc = u; g_gps.utc_ms = recu; }
		}
	} else if (k > 7 && !strcmp(f[0] + 3, "GGA")) {
		g_gps.sats = atoi(f[7]);
	}
}
typedef struct { char l[92]; int64_t t; } msg_t;
static void isr(const struct device *d, void *u)
{
	uint8_t c;
	while (uart_irq_update(d) && uart_irq_rx_ready(d)) {
		while (uart_fifo_read(d, &c, 1) == 1) {
			if (c == '$') n = 0;
			if (c == '\r' || c == '\n') {
				if (n > 6 && n < 92) { msg_t m; memcpy(m.l, ligne, n); m.l[n] = 0; m.t = k_uptime_get(); k_msgq_put(&nmea, &m, K_NO_WAIT); }
				n = 0;
			} else if (n < (int)sizeof ligne - 1) ligne[n++] = c;
		}
	}
}
static void tache(void)
{
	msg_t m;
	for (;;) { k_msgq_get(&nmea, &m, K_FOREVER); traiter(m.l, m.t); }
}
K_THREAD_DEFINE(gps_t_id, 1536, tache, NULL, NULL, NULL, 8, 0, 0);

static void envoyer(const char *corps)            /* commande CASIC : $corps*XX */
{
	uint8_t x = 0; for (const char *p = corps; *p; p++) x ^= (uint8_t)*p;
	char b[40]; int k = snprintf(b, sizeof b, "$%s*%02X\r\n", corps, x);
	for (int i = 0; i < k; i++) uart_poll_out(uart, b[i]);
}

void gps_init(void)
{
	if (!device_is_ready(uart)) return;
	uart_irq_callback_set(uart, isr);
	uart_irq_rx_enable(uart);
	envoyer("PCAS02,500");                        /* 2 positions par seconde */
}
int64_t gps_utc(void) { return g_gps.utc ? g_gps.utc + (k_uptime_get() - g_gps.utc_ms) / 1000 : 0; }

/* position a l'instant t (ms) : interpolation entre les deux points qui l'encadrent, ou prolongement du dernier point
 * avec sa vitesse et sa route (2 s au plus) ; faux si aucun point recent */
bool gps_position_a(int64_t t, double *lat, double *lon, float *cap, float *kmh)
{
	bool ok = false;
	k_mutex_lock(&mx, K_FOREVER);
	if (nh) {
		const point_t *der = &H[(ih + NH - 1) % NH];
		if (t >= der->t) {
			float dt = (t - der->t) / 1000.f;
			if (dt <= 2.0f) {
				*lat = der->lat; *lon = der->lon; *cap = der->cap; *kmh = der->kmh;
				if (der->cap >= 0 && der->kmh > 3) {
					double d = (double)der->kmh / 3.6 * (double)dt, c = (double)der->cap * 0.017453292519943295;
					*lat += d * cos(c) / 110540.0; *lon += d * sin(c) / (111320.0 * cos(der->lat * 0.017453292519943295));
				}
				ok = true;
			}
		} else {
			for (int k = 1; k < nh; k++) {
				const point_t *b = &H[(ih + NH - k) % NH], *a = &H[(ih + NH - k - 1) % NH];
				if (t >= a->t && t <= b->t && b->t - a->t < 3000) {
					double u = b->t > a->t ? (double)(t - a->t) / (b->t - a->t) : 0;
					*lat = a->lat + (b->lat - a->lat) * u; *lon = a->lon + (b->lon - a->lon) * u;
					*cap = u < 0.5 ? a->cap : b->cap; *kmh = (float)((double)a->kmh + (double)(b->kmh - a->kmh) * u);
					ok = true; break;
				}
			}
		}
	}
	k_mutex_unlock(&mx);
	return ok;
}
