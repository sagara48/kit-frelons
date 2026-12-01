/* Carte du signal a pied (points position + niveau du tag suivi), cible de navigation (nid, voiture), calculs geo.
 * Les points pris sans telephone connecte sont renvoyes a la connexion (lignes « pas »). */
#include "porta.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

#define NPAS 2000
static pas_t pas[NPAS]; static int deb, npas;
static int64_t dern_ms; static double dern_lat, dern_lon;
bool g_cible; double g_cible_lat, g_cible_lon; char g_cible_nom[20];

float distance_m(double la1, double lo1, double la2, double lo2)
{
	double k = 0.017453292519943295, dla = (la2 - la1) * k, dlo = (lo2 - lo1) * k;
	double a = sin(dla / 2) * sin(dla / 2) + cos(la1 * k) * cos(la2 * k) * sin(dlo / 2) * sin(dlo / 2);
	return (float)(6371000.0 * 2 * atan2(sqrt(a), sqrt(1 - a)));
}
float cap_vers(double la1, double lo1, double la2, double lo2)
{
	double k = 0.017453292519943295, y = sin((lo2 - lo1) * k) * cos(la2 * k);
	double x = cos(la1 * k) * sin(la2 * k) - sin(la1 * k) * cos(la2 * k) * cos((lo2 - lo1) * k);
	return (float)fmod(atan2(y, x) / k + 360, 360);
}

int pas_n(void) { return npas; }
const pas_t *pas_get(int i) { return &pas[(deb + i) % NPAS]; }

static void envoyer(pas_t *p)
{
	lien_printf("{\"type\":\"pas\",\"tag\":%u,\"lat\":%.7f,\"lon\":%.7f,\"rssi\":%d,\"utc\":%u}", p->tag, p->lat * 1e-7, p->lon * 1e-7, p->rssi, p->utc);
	p->env = true;
}
void pas_ajouter(uint8_t tag, double lat, double lon, float rssi)
{
	int64_t now = k_uptime_get();
	if (now - dern_ms < 2000) return;
	if (npas && distance_m(dern_lat, dern_lon, lat, lon) < 3 && now - dern_ms < 15000) return;
	dern_ms = now; dern_lat = lat; dern_lon = lon;
	pas_t *p;
	if (npas < NPAS) p = &pas[(deb + npas++) % NPAS];
	else { p = &pas[deb]; deb = (deb + 1) % NPAS; }
	*p = (pas_t){ (int32_t)lrint(lat * 1e7), (int32_t)lrint(lon * 1e7), (uint32_t)gps_utc(), (int8_t)lrintf(rssi), tag, lien_connecte() };
}
void pas_renvoyer(void)
{
	for (int i = 0; i < npas && lien_connecte(); i++) { pas_t *p = &pas[(deb + i) % NPAS]; if (!p->env) envoyer(p); }
}

void cible_poser(double lat, double lon, const char *nom)
{
	g_cible_lat = lat; g_cible_lon = lon; g_cible = true;
	strncpy(g_cible_nom, nom, sizeof g_cible_nom - 1); g_cible_nom[sizeof g_cible_nom - 1] = 0;
	vibrer(150);
}
void cible_off(void) { g_cible = false; if (g_page == PAGE_NAV) g_page = PAGE_PISTE; }
void pas_effacer(void) { deb = 0; npas = 0; }

/* ---------- mini-carte du portatif : 160 derniers points du tag suivi, un tous les 4 m ---------- */
#define NMINI 160
static mini_t mini[NMINI]; static int mdeb, mn;
void mini_ajouter(double lat, double lon, float rssi)
{
	if (mn) { const mini_t *d = mini_get(mn - 1); if (distance_m(d->lat * 1e-7, d->lon * 1e-7, lat, lon) < 4) return; }
	mini_t *p;
	if (mn < NMINI) p = &mini[(mdeb + mn++) % NMINI];
	else { p = &mini[mdeb]; mdeb = (mdeb + 1) % NMINI; }
	*p = (mini_t){ (int32_t)lrint(lat * 1e7), (int32_t)lrint(lon * 1e7), (int8_t)lrintf(rssi) };
}
int mini_n(void) { return mn; }
const mini_t *mini_get(int i) { return &mini[(mdeb + i) % NMINI]; }
void mini_effacer(void) { mdeb = mn = 0; }
