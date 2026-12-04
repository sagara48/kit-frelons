/* Donnees recues du toit : lignes S (etat), R (trame d'un tag), C (reglages), K (resultats et messages), N (nid du
 * portatif relaye), V (versions), E (redemarrage d'une voie). Format : appli/src/proto/toit.ts (reference).
 * Relevements gardes par tag : add_line() et lines_mark_outliers() (port de appli/src/calc/releves.ts). */
#include "toit_app.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_timer.h"

roof_t g_roof = { .cal_n = -1, .heading = -1 };
EXT_RAM_BSS_ATTR tag_t g_tags[MAX_TAGS];
int g_sel = -1;
EXT_RAM_BSS_ATTR double g_track[MAX_TRACK][2]; int g_ntrack;
EXT_RAM_BSS_ATTR heat_t g_heat[MAX_HEAT]; int g_nheat;
nest_t g_nests[MAX_NESTS]; int g_nnests;
bool g_mute, g_dirty;
int g_theme;

int64_t now_ms(void) { return esp_timer_get_time() / 1000; }

double geo_dist_m(double la1, double lo1, double la2, double lo2)
{
	double kx = kx_of((la1 + la2) / 2), dx = (lo2 - lo1) * kx, dy = (la2 - la1) * KY;
	return sqrt(dx * dx + dy * dy);
}
float geo_bearing(double la1, double lo1, double la2, double lo2)
{
	double kx = kx_of((la1 + la2) / 2), dx = (lo2 - lo1) * kx, dy = (la2 - la1) * KY;
	double b = atan2(dx, dy) / D2R; if (b < 0) b += 360;
	return (float)b;
}

/* valeurs recues du toit : une ligne abimee (BLE) ne doit jamais produire d'angle ou de position absurde */
static float angle_ok(const char *s)      /* -1 = inconnu */
{
	float a = s && *s ? (float)atof(s) : -1.0f;
	if (!isfinite(a) || a < 0) return -1.0f;
	return fmodf(a, 360.0f);
}
bool pos_ok(double la, double lo) { return isfinite(la) && isfinite(lo) && la != 0 && fabs(la) <= 90 && fabs(lo) <= 180; }
int split(char *s, char **f, int max)
{
	int n = 0; f[n++] = s;
	for (; *s && n < max; s++) if (*s == ',') { *s = 0; f[n++] = s + 1; }
	return n;
}

/* ---------- tags ---------- */
tag_t *tag_selected(void) { return g_sel >= 0 && g_sel < MAX_TAGS && g_tags[g_sel].used ? &g_tags[g_sel] : NULL; }
tag_t *tag_get(uint8_t id, bool create)
{
	for (int i = 0; i < MAX_TAGS; i++) if (g_tags[i].used && g_tags[i].id == id) return &g_tags[i];
	if (!create) return NULL;
	int k = -1; int64_t oldest = INT64_MAX;
	for (int i = 0; i < MAX_TAGS; i++) {
		if (!g_tags[i].used) { k = i; break; }
		if (g_tags[i].last_ms < oldest && i != g_sel) { oldest = g_tags[i].last_ms; k = i; }
	}
	if (k < 0) k = 0;
	memset(&g_tags[k], 0, sizeof g_tags[k]);
	g_tags[k].used = true; g_tags[k].id = id; g_tags[k].rel_deg = g_tags[k].abs_deg = -1; g_tags[k].rssi_max = -128;
	for (int v = 0; v <= NV; v++) g_tags[k].r[v] = -128;
	if (g_sel < 0) g_sel = k;
	return &g_tags[k];
}
void tags_clear_lines(void)
{
	for (int i = 0; i < MAX_TAGS; i++) {
		tag_t *t = &g_tags[i];
		t->nlines = t->nrej = 0; t->nest_ok = t->fus_ok = false;
	}
	g_nheat = 0; pfr_reset();
}

/* ---------- relevements (releves.ts) ---------- */
static bool solve(tag_t *t, double la0, double lo0, double kx, double *px, double *py)
{
	double A11 = 0, A12 = 0, A22 = 0, b1 = 0, b2 = 0; float amin = 400, amax = -400; int n = 0;
	for (int i = 0; i < t->nlines; i++) {
		bline_t *l = &t->lines[i]; if (l->out) continue;
		double x = (l->lon - lo0) * kx, y = (l->lat - la0) * KY, a = l->abs_deg * D2R;
		double nx = cos(a), ny = -sin(a), w = l->q / 100.0 + 0.1;
		A11 += w * nx * nx; A12 += w * nx * ny; A22 += w * ny * ny;
		double c = nx * x + ny * y; b1 += w * nx * c; b2 += w * ny * c;
		if (l->abs_deg < amin) amin = l->abs_deg;
		if (l->abs_deg > amax) amax = l->abs_deg;
		n++;
	}
	double det = A11 * A22 - A12 * A12;
	if (n < 3 || fabs(det) < 1e-6 || amax - amin < 15) return false;
	*px = (A22 * b1 - A12 * b2) / det; *py = (A11 * b2 - A12 * b1) / det;
	return true;
}
static int cmpf(const void *a, const void *b) { float x = *(const float *)a, y = *(const float *)b; return x < y ? -1 : x > y; }
void lines_mark_outliers(tag_t *t)
{
	for (int i = 0; i < t->nlines; i++) t->lines[i].out = false;
	t->nrej = 0;
	if (t->nlines < 3) return;
	double la0 = t->lines[0].lat, lo0 = t->lines[0].lon, kx = kx_of(la0);
	for (int pass = 0; pass < 3; pass++) {
		double px, py; if (!solve(t, la0, lo0, kx, &px, &py)) return;
		float d[MAX_LINES]; int n = 0;
		for (int i = 0; i < t->nlines; i++) {
			bline_t *l = &t->lines[i]; if (l->out) continue;
			double a = l->abs_deg * D2R, x = (l->lon - lo0) * kx, y = (l->lat - la0) * KY;
			d[n++] = (float)fabs((px - x) * cos(a) - (py - y) * sin(a));
		}
		if (!n) return;
		qsort(d, n, sizeof d[0], cmpf);
		float lim = 3 * 1.4826f * d[n / 2]; if (lim < 60) lim = 60;
		bool change = false;
		for (int i = 0; i < t->nlines; i++) {
			bline_t *l = &t->lines[i]; if (l->out) continue;
			double a = l->abs_deg * D2R, x = (l->lon - lo0) * kx, y = (l->lat - la0) * KY, dx = px - x, dy = py - y;
			bool derriere = dx * sin(a) + dy * cos(a) < -50;          /* le nid serait derriere le releve */
			if (fabs(dx * cos(a) - dy * sin(a)) > lim || derriere) { l->out = true; change = true; t->nrej++; }
		}
		if (!change) break;
	}
}
/* qualite d'un relevement selon l'octet d'etat du tag (meme regle que qSelonEtat() de calc/releves.ts) : tag dans le
 * noir (au nid) -> le relevement vise le nid : + 25 ; tag dehors -> il vise le frelon : - 30 (40 au moins) */
static uint8_t q_selon_etat(uint8_t q, uint8_t etat)
{
	if (!etat || q < 40) return q;
	if (etat & 0x80) return q > 75 ? 100 : q + 25;
	return q < 70 ? 40 : q - 30;
}
static void add_line(tag_t *t, double lat, double lon, float abs_deg, uint8_t q)
{
	if (abs_deg < 0 || q < 40 || lat == 0) return;
	if (t->nlines) {
		bline_t *der = &t->lines[t->nlines - 1];
		if (geo_dist_m(lat, lon, der->lat, der->lon) < 15) {     /* un releve tous les 15 m au moins */
			if (q > der->q) { der->abs_deg = abs_deg; der->q = q; }
			lines_mark_outliers(t); return;
		}
	}
	if (t->nlines == MAX_LINES) { memmove(t->lines, t->lines + 1, sizeof t->lines[0] * (MAX_LINES - 1)); t->nlines--; }
	t->lines[t->nlines++] = (bline_t){ lat, lon, abs_deg, q, now_ms(), false };
	lines_mark_outliers(t);
}
/* nid par moindres carres des relevements retenus ; incertitude = 2 x ecart quadratique perpendiculaire */
void nest_estimate(tag_t *t)
{
	t->nest_ok = false;
	if (t->nlines < 3) return;
	double la0 = t->lines[0].lat, lo0 = t->lines[0].lon, kx = kx_of(la0), px, py;
	if (!solve(t, la0, lo0, kx, &px, &py)) return;
	double s2 = 0; int n = 0;
	for (int i = 0; i < t->nlines; i++) {
		bline_t *l = &t->lines[i]; if (l->out) continue;
		double a = l->abs_deg * D2R, x = (l->lon - lo0) * kx, y = (l->lat - la0) * KY;
		double e = (px - x) * cos(a) - (py - y) * sin(a); s2 += e * e; n++;
	}
	float err = n ? 2.0f * (float)sqrt(s2 / n) : 100; if (err < 15) err = 15;
	if (fabs(px) > 20000 || fabs(py) > 20000) return;
	t->nest_lat = la0 + py / KY; t->nest_lon = lo0 + px / kx; t->nest_err_m = err; t->nest_ok = true;
}

/* ---------- nids valides ---------- */
static int nest_push(uint8_t tag, double lat, double lon, float err, const char *src)
{
	if (!pos_ok(lat, lon)) return 0;
	if (g_nnests == MAX_NESTS) { memmove(g_nests, g_nests + 1, sizeof g_nests[0] * (MAX_NESTS - 1)); g_nnests--; }
	nest_t *n = &g_nests[g_nnests++];
	*n = (nest_t){ lat, lon, err, tag, g_roof.utc, "" };
	snprintf(n->src, sizeof n->src, "%s", src);
	journal_event("NID,%u,%.7f,%.7f,%.0f,%s", tag, lat, lon, err, src);
	g_dirty = true; state_save();
	return g_nnests;
}
int nest_validate(tag_t *t)
{
	if (!t) return 0;
	if (t->fus_ok) return nest_push(t->id, t->fus_lat, t->fus_lon, t->fus_err, "fusion");
	if (t->nest_ok) return nest_push(t->id, t->nest_lat, t->nest_lon, t->nest_err_m, "toit");
	return 0;
}
int nest_add_ext(uint8_t tag, double lat, double lon, float err, const char *src) { return nest_push(tag, lat, lon, err, src); }

/* ---------- messages des resultats du toit ---------- */
static void msg(const char *fmt, const char *a, const char *b, const char *c, const char *d)
{
	snprintf(g_roof.cal_msg, sizeof g_roof.cal_msg, fmt, a, b, c, d);
}
static const char *ordre_txt(const char *o)
{
	if (!strcmp(o, "rech")) return "recherche 10 min";
	if (!strcmp(o, "fin")) return "fin de recherche";
	if (!strcmp(o, "off")) return "desactivation";
	return o;
}

void data_line(char *line)
{
	size_t L = strlen(line);
	while (L && (line[L - 1] == '\r' || line[L - 1] == '\n' || line[L - 1] == ' ')) line[--L] = 0;
	if (!L) return;
	if (line[0] == 'R' || line[0] == 'S' || line[0] == 'N' || line[0] == 'E') releves_log(line);
	char *f[24] = { 0 }; int n = split(line, f, 24);
	for (int i = n; i < 24; i++) f[i] = "";
	int64_t now = now_ms();

	if (!strcmp(f[0], "S") && n >= 12) {
		g_roof.batt_pct = atoi(f[1]); g_roof.vbat = atof(f[2]); g_roof.charge = f[3][0] == '1'; g_roof.usb = f[4][0] == '1';
		g_roof.voies_ok = (uint8_t)atoi(f[5]); g_roof.sats = atoi(f[6]);
		g_roof.lat = atof(f[7]); g_roof.lon = atof(f[8]);
		g_roof.heading = angle_ok(f[9]); g_roof.speed = atof(f[10]); g_roof.n_bearings = atoi(f[11]);
		if (!isfinite(g_roof.speed) || g_roof.speed < 0 || g_roof.speed > 300) g_roof.speed = 0;
		if (n > 12 && atoll(f[12]) > 1600000000LL && atoll(f[12]) < 4000000000LL) g_roof.utc = atoll(f[12]);
		g_roof.cal_n = n > 13 ? atoi(f[13]) : -1;
		g_roof.cap_gyro = n > 14 ? atoi(f[14]) : 0;
		g_roof.fix = g_roof.sats > 0 && pos_ok(g_roof.lat, g_roof.lon);
		g_roof.last_status_ms = now;
		if (g_roof.fix) {                                         /* trajet : un point tous les 10 m */
			if (!g_ntrack || geo_dist_m(g_track[g_ntrack - 1][0], g_track[g_ntrack - 1][1], g_roof.lat, g_roof.lon) > 10) {
				if (g_ntrack == MAX_TRACK) { memmove(g_track, g_track + 1, sizeof g_track[0] * (MAX_TRACK - 1)); g_ntrack--; }
				g_track[g_ntrack][0] = g_roof.lat; g_track[g_ntrack][1] = g_roof.lon; g_ntrack++; g_dirty = true;
			}
			tw_auto_tick(g_roof.lat, g_roof.lon);
		}
		return;
	}
	if (!strcmp(f[0], "R") && n >= 17) {
		if (n > 12 && atoll(f[1]) > 1600000000LL && atoll(f[1]) < 4000000000LL) g_roof.utc = atoll(f[1]);
		int id = atoi(f[2]); if (id < 0 || id > 255) return;
		bool nouveau = tag_get((uint8_t)id, false) == NULL;
		tag_t *t = tag_get((uint8_t)id, true);
		bool revu = !nouveau && now - t->last_ms > 60000;
		int best = -128;
		for (int k = 0; k <= NV; k++) { int v = atoi(f[4 + k]); t->r[k] = v < -128 || v > 20 ? -128 : v; if (t->r[k] > best && t->r[k] != -128) best = t->r[k]; }
		t->rel_deg = angle_ok(f[9]); t->abs_deg = angle_ok(f[10]); t->q = (uint8_t)atoi(f[11]); if (t->q > 100) t->q = 100;
		t->batt = (uint8_t)atoi(f[16]); t->etat = n > 17 ? (uint8_t)atoi(f[17]) : 0; t->lp = n > 18 && f[18][0] == '1';
		t->last_ms = now; t->n++;
		if (best > t->rssi_max) t->rssi_max = best;
		double hla = atof(f[12]), hlo = atof(f[13]);
		if (!pos_ok(hla, hlo)) hla = hlo = 0;
		if (hla != 0 && best > -128) {                            /* carte de chaleur */
			if (g_nheat == MAX_HEAT) { memmove(g_heat, g_heat + 1, sizeof g_heat[0] * (MAX_HEAT - 1)); g_nheat--; }
			g_heat[g_nheat++] = (heat_t){ hla, hlo, (uint8_t)id, (int8_t)best };
		}
		if ((!t->lp || t->abs_deg >= 0) && hla != 0) {            /* longue portee : relevement seulement si le toit en donne un (toit 1.6.0, ecoute « loin ») */
			uint8_t qe = q_selon_etat(t->q, t->etat); bool dehors = t->etat && !(t->etat & 0x80);
			add_line(t, hla, hlo, t->abs_deg, qe); nest_estimate(t);
			pfr_frame((uint8_t)id, hla, hlo, t->abs_deg, qe, dehors ? -128 : best);   /* dehors : le niveau ne dit pas la distance du nid */
			g_dirty = true;
		}
		bait_frame((uint8_t)id, best, t->abs_deg, t->q);
		if (nouveau) alert_first_tag((uint8_t)id);
		else if (revu) alert_new_tag((uint8_t)id);
		if (t == tag_selected() && best > -128) alert_level(best);
		return;
	}
	if (!strcmp(f[0], "C") && n >= 8) {
		g_roof.fwd = angle_ok(f[1]); if (g_roof.fwd < 0) g_roof.fwd = 0;
		g_roof.beam = atof(f[2]);
		for (int k = 0; k < NV; k++) { float gn = atof(f[3 + k]); g_roof.gain[k] = isfinite(gn) && fabsf(gn) < 30 ? gn : 0; }
		g_roof.vmin = atof(f[7]);
		return;
	}
	if (!strcmp(f[0], "N") && n >= 6) {                           /* N,P,tag,lat,lon,err : nid du portatif */
		double la = atof(f[3]), lo = atof(f[4]);
		if (!pos_ok(la, lo)) return;
		fusion_add_point((uint8_t)atoi(f[2]), la, lo, atof(f[5]), "portatif");
		msg("Nid du portatif enregistre (tag %s, +/- %s m)", f[2], f[5], "", "");
		alert_beep(200);
		return;
	}
	if (!strcmp(f[0], "V") && n >= 3) {
		snprintf(g_roof.fw, sizeof g_roof.fw, "%s", f[1]); g_roof.proto = atoi(f[2]);
		for (int k = 0; k < NV; k++) g_roof.fw_voies[k] = n > 3 + k ? atoi(f[3 + k]) : 0;
		return;
	}
	if (!strcmp(f[0], "E") && n >= 4) {
		journal_event("E,%s,%s,%s", f[1], f[2], f[3]);
		snprintf(g_roof.cal_msg, sizeof g_roof.cal_msg, "Toit : %s %s a redemarre (%s)", f[1], f[2], f[4][0] ? f[4] : f[3]);
		return;
	}
	if (!strcmp(f[0], "K")) {
		if (!strcmp(f[1], "POS")) { msg("Position du tag memorisee", "", "", "", ""); return; }
		if (!strcmp(f[1], "GO")) { msg("Etalonnage en cours : tournez autour du tag", "", "", "", ""); return; }
		if (!strcmp(f[1], "NID")) { msg("Nid diffuse au portatif (15 min)", "", "", "", ""); return; }
		if (!strcmp(f[1], "ERR")) { msg("Erreur : %s", f[2], "", "", ""); return; }
		if (!strcmp(f[1], "AUTH")) return;                        /* traite par ble_toit.c */
		if (!strcmp(f[1], "MAJ")) {
			if (!strcmp(f[2], "SOL")) msg("Dos de l'ecran : SOL-MAJ visible 10 min", "", "", "", "");
			else msg("Toit : TOIT-Frelons + %s voie(s) VOIE-xx-MAJ, 10 min", f[3], "", "", "");
			return;
		}
		if (!strcmp(f[1], "TAG") && n >= 5) {
			const char *o = ordre_txt(f[3]); char lower[12]; snprintf(lower, sizeof lower, "%s", f[4]);
			for (char *p = lower; *p; p++) if (*p >= 'A' && *p <= 'Z') *p += 32;
			if (!strcmp(lower, "go")) msg("Tag %s : %s, envoi...", f[2], o, "", "");
			else if (!strcmp(lower, "ok")) snprintf(g_roof.cal_msg, sizeof g_roof.cal_msg, "Tag %s : %s OK (%d s)", f[2], o, atoi(f[5]) / 1000);
			else if (!strcmp(lower, "occupe")) msg("Ordre precedent en cours, patientez", "", "", "", "");
			else msg("Tag %s : pas de reponse (trop loin ou ancien firmware)", f[2], "", "", "");
			return;
		}
		if (!strcmp(f[1], "ROT") || !strcmp(f[1], "BN")) return;
		if (n >= 9) {                                             /* resultat d'etalonnage */
			msg("Etalonne : avant %s, ouverture %s, erreur %s deg (%s trames)", f[1], f[2], f[7], f[8]);
			g_roof.cal_n = -1;
			return;
		}
	}
}
