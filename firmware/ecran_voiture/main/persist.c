/* Sauvegarde sur la carte SD (montee par carte.c) :
 *  /sd/etat.bin        etat de la sortie en cours (ecrit dans etat.tmp, l'ancien devient etat.bak), relu au demarrage ;
 *  /sd/SAUV/E%04d.BIN  copie de l'etat de la sortie precedente a chaque demarrage (+ N%04d.CSV pour les nids) ;
 *  /sd/RELEV/R%04d.CSV lignes brutes du toit et journal (@heure,evenement) de la session ;
 *  /sd/nids.csv        tous les nids valides (numero, heure UTC, tag, lat, lon, +-m, source) ;
 *  /sd/export/...      trace + nids + relevements en GPX et KML.
 * Format 3.0 de etat.bin : en-tete (magie, version, taille, CRC32) puis blocs ; un fichier d'une autre version est ignore. */
#include "toit_app.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <sys/stat.h>
#include <unistd.h>
#include "esp_rom_crc.h"
#include "esp_log.h"
#include "esp_heap_caps.h"

static const char *TAG = "persist";
#define MAGIC 0x46524C45u    /* « ELRF » */
#define VERSION 30
static int session = -1;
static FILE *frel;
static int64_t utc_base, utc_base_ms;

bool sd_ok(void) { return carte_sd_ok(); }

int64_t utc_now(void)
{
	if (g_roof.utc != utc_base) { utc_base = g_roof.utc; utc_base_ms = now_ms(); }
	return utc_base ? utc_base + (now_ms() - utc_base_ms) / 1000 : 0;
}

/* ---------- etat.bin ---------- */
typedef struct { uint32_t magic, version, size, crc; } hdr_t;
typedef struct {
	int id; uint8_t tag; double lat, lon; uint8_t source; int64_t cree_ms;
	uint16_t trip[MAX_TRIPS]; int16_t trip_dep[MAX_TRIPS], trip_ret[MAX_TRIPS]; int ntrip; int ndep, nret; float dep_deg;
} bait_sav_t;
typedef struct {
	int32_t ntags, ntrack, nheat, nnests, nbaits, nvis, ndpts;
	int32_t sel, theme; uint8_t mute, noclic, drone_mode, pad; float rt_v, rt_p;
	grid_t grid; float ground_alt;
} corps_t;

static uint8_t *buf; static size_t cap, len;
static bool put(const void *p, size_t n)
{
	if (len + n > cap) {
		size_t c = cap ? cap * 2 : 65536; while (c < len + n) c *= 2;
		uint8_t *b = heap_caps_realloc(buf, c, MALLOC_CAP_SPIRAM); if (!b) return false;
		buf = b; cap = c;
	}
	memcpy(buf + len, p, n); len += n; return true;
}

void state_save(void)
{
	if (!sd_ok()) return;
	len = 0;
	hdr_t h = { MAGIC, VERSION, 0, 0 };
	corps_t c = { 0 };
	for (int i = 0; i < MAX_TAGS; i++) c.ntags += g_tags[i].used;
	c.ntrack = g_ntrack; c.nheat = g_nheat; c.nnests = g_nnests; c.nbaits = g_nbaits; c.nvis = g_nvis; c.ndpts = g_ndpts;
	c.sel = g_sel; c.theme = g_theme; c.mute = g_mute; c.noclic = g_noclic; c.drone_mode = g_drone_mode;
	c.rt_v = g_rt_v; c.rt_p = g_rt_p; c.grid = g_grid; c.ground_alt = g_drone.ground_alt;
	bool ok = put(&h, sizeof h) && put(&c, sizeof c);
	for (int i = 0; i < MAX_TAGS && ok; i++) if (g_tags[i].used) ok = put(&i, sizeof i) && put(&g_tags[i], sizeof g_tags[i]);
	ok = ok && put(g_track, sizeof g_track[0] * g_ntrack) && put(g_heat, sizeof g_heat[0] * g_nheat) && put(g_nests, sizeof g_nests[0] * g_nnests);
	for (int i = 0; i < g_nbaits && ok; i++) {
		bait_t *a = &g_baits[i];
		bait_sav_t s = { a->id, a->tag, a->lat, a->lon, a->source, a->cree_ms, {0}, {0}, {0}, a->ntrip, a->ndep, a->nret, a->dep_deg };
		memcpy(s.trip, a->trip, sizeof s.trip); memcpy(s.trip_dep, a->trip_dep, sizeof s.trip_dep); memcpy(s.trip_ret, a->trip_ret, sizeof s.trip_ret);
		ok = put(&s, sizeof s);
	}
	ok = ok && put(g_vis, sizeof g_vis[0] * g_nvis) && put(g_dpts, sizeof g_dpts[0] * g_ndpts);
	if (!ok) { ESP_LOGW(TAG, "memoire"); return; }
	hdr_t *hp = (hdr_t *)buf; hp->size = len - sizeof h; hp->crc = esp_rom_crc32_le(0, buf + sizeof h, hp->size);
	FILE *f = fopen("/sd/etat.tmp", "wb");
	if (!f) return;
	size_t w = fwrite(buf, 1, len, f);
	fflush(f); fsync(fileno(f)); fclose(f);
	if (w != len) { ESP_LOGW(TAG, "ecriture incomplete"); return; }
	unlink("/sd/etat.bak"); rename("/sd/etat.bin", "/sd/etat.bak"); rename("/sd/etat.tmp", "/sd/etat.bin");
	g_dirty = false;
}

#define GET(p, n) do { if (o + (n) > sz) goto bad; memcpy((p), b + o, (n)); o += (n); } while (0)
static bool load_file(const char *path)
{
	FILE *f = fopen(path, "rb"); if (!f) return false;
	hdr_t h; bool ok = false; uint8_t *b = NULL;
	if (fread(&h, sizeof h, 1, f) != 1 || h.magic != MAGIC || h.version != VERSION || h.size > 4 * 1024 * 1024) goto fin;
	b = heap_caps_malloc(h.size ? h.size : 1, MALLOC_CAP_SPIRAM); if (!b) goto fin;
	if (fread(b, 1, h.size, f) != h.size || esp_rom_crc32_le(0, b, h.size) != h.crc) goto fin;
	size_t o = 0, sz = h.size; corps_t c;
	GET(&c, sizeof c);
	if (c.ntrack > MAX_TRACK || c.nheat > MAX_HEAT || c.nnests > MAX_NESTS || c.nbaits > MAX_BAITS || c.nvis > MAX_VIS || c.ndpts > MAX_DPTS || c.ntags > MAX_TAGS) goto bad;
	memset(g_tags, 0, sizeof g_tags);
	for (int k = 0; k < c.ntags; k++) { int i; GET(&i, sizeof i); if (i < 0 || i >= MAX_TAGS) goto bad; GET(&g_tags[i], sizeof g_tags[i]); }
	GET(g_track, sizeof g_track[0] * c.ntrack); g_ntrack = c.ntrack;
	GET(g_heat, sizeof g_heat[0] * c.nheat); g_nheat = c.nheat;
	GET(g_nests, sizeof g_nests[0] * c.nnests); g_nnests = c.nnests;
	memset(g_baits, 0, sizeof g_baits);
	for (int i = 0; i < c.nbaits; i++) {
		bait_sav_t s; GET(&s, sizeof s); bait_t *a = &g_baits[i];
		a->id = s.id; a->tag = s.tag; a->lat = s.lat; a->lon = s.lon; a->source = s.source; a->cree_ms = 0;
		memcpy(a->trip, s.trip, sizeof s.trip); memcpy(a->trip_dep, s.trip_dep, sizeof s.trip_dep); memcpy(a->trip_ret, s.trip_ret, sizeof s.trip_ret);
		a->ntrip = s.ntrip; a->ndep = s.ndep; a->nret = s.nret; a->dep_deg = s.dep_deg; a->maxr = -128;   /* suivi reparti de zero */
	}
	g_nbaits = c.nbaits;
	GET(g_vis, sizeof g_vis[0] * c.nvis); g_nvis = c.nvis;
	GET(g_dpts, sizeof g_dpts[0] * c.ndpts); g_ndpts = c.ndpts;
	for (int i = 0; i < MAX_TAGS; i++) { g_tags[i].last_ms = 0; g_tags[i].fus_ok = false; }   /* horloge repartie de zero */
	for (int i = 0; i < g_nvis; i++) g_vis[i].t = 0;
	g_sel = c.sel; g_theme = c.theme; g_mute = c.mute; g_noclic = c.noclic; g_drone_mode = c.drone_mode;
	if (c.rt_v > 0.5f && c.rt_v < 10) g_rt_v = c.rt_v;
	if (c.rt_p >= 0 && c.rt_p < 600) g_rt_p = c.rt_p;
	g_grid = c.grid; if (g_grid.nl > 64 || g_grid.nseg > 16) memset(&g_grid, 0, sizeof g_grid);
	g_drone.ground_alt = c.ground_alt;
	ok = true; goto fin;
bad:
	ESP_LOGW(TAG, "%s illisible", path);
	g_ntrack = g_nheat = g_nnests = g_nbaits = g_nvis = g_ndpts = 0; memset(g_tags, 0, sizeof g_tags); g_sel = -1;
fin:
	free(b); fclose(f);
	return ok;
}
void state_load(void)
{
	if (!sd_ok()) return;
	if (load_file("/sd/etat.bin") || load_file("/sd/etat.bak")) {
		int nl = 0; for (int i = 0; i < MAX_TAGS; i++) nl += g_tags[i].nlines;
		snprintf(g_roof.cal_msg, sizeof g_roof.cal_msg, "Sortie reprise : %d releves, %d nids, %d points de trajet", nl, g_nnests, g_ntrack);
	}
}

/* ---------- copie de la sortie precedente, numero de session ---------- */
static void copy(const char *src, const char *dst)
{
	FILE *a = fopen(src, "rb"); if (!a) return;
	FILE *b = fopen(dst, "wb"); if (!b) { fclose(a); return; }
	char *t = malloc(8192); size_t n;
	if (t) { while ((n = fread(t, 1, 8192, a)) > 0) if (fwrite(t, 1, n, b) != n) break; free(t); }
	fclose(a); fclose(b);
}
void backup_at_start(void)
{
	if (!sd_ok()) return;
	mkdir("/sd/SAUV", 0777); mkdir("/sd/RELEV", 0777);
	FILE *f = fopen("/sd/SAUV/COMPTEUR.TXT", "r");
	int n = 0; if (f) { if (fscanf(f, "%d", &n) != 1) n = 0; fclose(f); }
	n = (n + 1) % 10000; session = n;
	f = fopen("/sd/SAUV/COMPTEUR.TXT", "w"); if (f) { fprintf(f, "%d\n", n); fclose(f); }
	char p[40];
	snprintf(p, sizeof p, "/sd/SAUV/E%04d.BIN", n); copy("/sd/etat.bin", p);
	snprintf(p, sizeof p, "/sd/SAUV/N%04d.CSV", n); copy("/sd/nids.csv", p);
	snprintf(p, sizeof p, "/sd/SAUV/E%04d.BIN", (n + 9950) % 10000); unlink(p);   /* on garde les 50 dernieres */
	snprintf(p, sizeof p, "/sd/SAUV/N%04d.CSV", (n + 9950) % 10000); unlink(p);
}

/* ---------- releves bruts et journal ---------- */
static bool rel_open(void)
{
	if (frel) return true;
	if (!sd_ok() || session < 0) return false;
	char p[32]; snprintf(p, sizeof p, "/sd/RELEV/R%04d.CSV", session);
	frel = fopen(p, "a");
	if (frel) setvbuf(frel, NULL, _IOFBF, 4096);
	return frel != NULL;
}
void releves_log(const char *line)
{
	if (rel_open()) { fputs(line, frel); if (!strchr(line, '\n')) fputc('\n', frel); }
}
void releves_flush(void) { if (frel) { fflush(frel); fsync(fileno(frel)); } }
void journal_event(const char *fmt, ...)
{
	char b[160]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
	int64_t u = utc_now();
	if (rel_open()) fprintf(frel, "@%lld,%s\n", (long long)(u ? u : now_ms() / 1000), b);
	if (!strncmp(b, "NID,", 4) && sd_ok()) {                    /* et le registre des nids */
		FILE *f = fopen("/sd/nids.csv", "a");
		if (f && g_nnests) {
			nest_t *n = &g_nests[g_nnests - 1];
			fprintf(f, "%d,%lld,%u,%.6f,%.6f,%.0f,%s\n", g_nnests, (long long)n->utc, n->tag, n->lat, n->lon, n->err, n->src);
		}
		if (f) fclose(f);
	}
}

/* ---------- export GPX / KML ---------- */
static void iso(int64_t u, char *s, int l) { time_t t = (time_t)u; struct tm tm; gmtime_r(&t, &tm); strftime(s, l, "%Y-%m-%dT%H:%M:%SZ", &tm); }
int export_gpx_kml(char *msg, int len)
{
	if (!sd_ok()) return snprintf(msg, len, "Pas de carte SD");
	mkdir("/sd/export", 0777);
	char base[48]; int64_t u = utc_now();
	if (u) { time_t t = (time_t)u; struct tm tm; localtime_r(&t, &tm); strftime(base, sizeof base, "/sd/export/%Y%m%d_%H%M", &tm); }
	else snprintf(base, sizeof base, "/sd/export/sortie_%lld", (long long)(now_ms() / 1000));
	char p[64]; snprintf(p, sizeof p, "%s.gpx", base);
	FILE *f = fopen(p, "w"); if (!f) return snprintf(msg, len, "Ecriture impossible");
	setvbuf(f, NULL, _IOFBF, 4096);
	fprintf(f, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<gpx version=\"1.1\" creator=\"Ecran toit frelons\" xmlns=\"http://www.topografix.com/GPX/1/1\">\n");
	char ts[32];
	for (int i = 0; i < g_nnests; i++) {
		nest_t *n = &g_nests[i]; iso(n->utc, ts, sizeof ts);
		fprintf(f, "<wpt lat=\"%.6f\" lon=\"%.6f\"><time>%s</time><name>Nid %d (tag %u)</name><desc>+-%.0f m</desc><sym>Flag, Red</sym></wpt>\n", n->lat, n->lon, ts, i + 1, n->tag, n->err);
	}
	for (int i = 0; i < MAX_TAGS; i++) {
		tag_t *t = &g_tags[i]; if (!t->used) continue;
		if (t->fus_ok) fprintf(f, "<wpt lat=\"%.6f\" lon=\"%.6f\"><name>Estimation tag %u</name><desc>+-%.0f m, %d releves</desc></wpt>\n", t->fus_lat, t->fus_lon, t->id, t->fus_err, t->nlines);
		else if (t->nest_ok) fprintf(f, "<wpt lat=\"%.6f\" lon=\"%.6f\"><name>Estimation tag %u</name><desc>+-%.0f m, %d releves</desc></wpt>\n", t->nest_lat, t->nest_lon, t->id, t->nest_err_m, t->nlines);
	}
	fprintf(f, "<trk><name>Trajet</name><trkseg>\n");
	for (int i = 0; i < g_ntrack; i++) fprintf(f, "<trkpt lat=\"%.6f\" lon=\"%.6f\"/>\n", g_track[i][0], g_track[i][1]);
	fprintf(f, "</trkseg></trk>\n</gpx>\n"); fclose(f);

	snprintf(p, sizeof p, "%s.kml", base);
	f = fopen(p, "w"); if (!f) return snprintf(msg, len, "Ecriture impossible");
	setvbuf(f, NULL, _IOFBF, 4096);
	fprintf(f, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<kml xmlns=\"http://www.opengis.net/kml/2.2\"><Document><name>Sortie frelons</name>\n"
		"<Style id=\"trk\"><LineStyle><color>ffff8000</color><width>4</width></LineStyle></Style>\n"
		"<Style id=\"brg\"><LineStyle><color>9900a5ff</color><width>2</width></LineStyle></Style>\n"
		"<Style id=\"nid\"><IconStyle><color>ff0000ff</color><scale>1.3</scale></IconStyle></Style>\n"
		"<Placemark><name>Trajet</name><styleUrl>#trk</styleUrl><LineString><coordinates>\n");
	for (int i = 0; i < g_ntrack; i++) fprintf(f, "%.6f,%.6f,0\n", g_track[i][1], g_track[i][0]);
	fprintf(f, "</coordinates></LineString></Placemark>\n");
	for (int i = 0; i < g_nnests; i++) {
		nest_t *n = &g_nests[i];
		fprintf(f, "<Placemark><name>Nid %d (tag %u)</name><description>+-%.0f m</description><styleUrl>#nid</styleUrl><Point><coordinates>%.6f,%.6f,0</coordinates></Point></Placemark>\n", i + 1, n->tag, n->err, n->lon, n->lat);
	}
	for (int i = 0; i < MAX_TAGS; i++) {
		tag_t *t = &g_tags[i]; if (!t->used || (!t->nlines && !t->fus_ok)) continue;
		fprintf(f, "<Folder><name>Tag %u</name>\n", t->id);
		for (int k = 0; k < t->nlines; k++) {
			bline_t *l = &t->lines[k]; double L = 400, a = l->abs_deg * D2R;
			double la2 = l->lat + L * cos(a) / KY, lo2 = l->lon + L * sin(a) / kx_of(l->lat);
			fprintf(f, "<Placemark><name>%.0f deg q%u</name><styleUrl>#brg</styleUrl><LineString><coordinates>%.6f,%.6f,0 %.6f,%.6f,0</coordinates></LineString></Placemark>\n",
				l->abs_deg, l->q, l->lon, l->lat, lo2, la2);
		}
		bool e = t->fus_ok || t->nest_ok;
		if (e) fprintf(f, "<Placemark><name>Estimation nid tag %u (+-%.0f m)</name><styleUrl>#nid</styleUrl><Point><coordinates>%.6f,%.6f,0</coordinates></Point></Placemark>\n",
			t->id, t->fus_ok ? t->fus_err : t->nest_err_m, t->fus_ok ? t->fus_lon : t->nest_lon, t->fus_ok ? t->fus_lat : t->nest_lat);
		fprintf(f, "</Folder>\n");
	}
	fprintf(f, "</Document></kml>\n"); fclose(f);
	return snprintf(msg, len, "Exporte : %s.gpx / .kml", base + 4);
}

/* ---------- rapport de diagnostic (Reglages > Etalonnage, mise a jour, export) ---------- */
/* Un fichier texte sur la carte SD, a envoyer pour la mise au point : versions, etat du toit, du dos de l'ecran et du
 * drone, tags, memoire, et la fin du fichier de releves de la session (lignes brutes du toit et evenements). */
int diagnostic_ecrire(char *msg, int len)
{
	if (!sd_ok()) return snprintf(msg, len, "Pas de carte SD");
	releves_flush();
	char p[48]; int64_t u = utc_now();
	if (u) { time_t t = (time_t)u; struct tm tm; localtime_r(&t, &tm); strftime(p, sizeof p, "/sd/diagnostic_%Y%m%d_%H%M.txt", &tm); }
	else snprintf(p, sizeof p, "/sd/diagnostic_%lld.txt", (long long)(now_ms() / 1000));
	FILE *f = fopen(p, "w"); if (!f) return snprintf(msg, len, "Ecriture impossible");
	setvbuf(f, NULL, _IOFBF, 4096);
	char d[300]; diag_text(d, sizeof d);
	fprintf(f, "Rapport de diagnostic - ecran de la voiture\n%s\nSession %d\n\n", d, session);
	roof_t *r = &g_roof;
	fprintf(f, "Toit : %s, firmware %s protocole %d, voies %d/%d/%d/%d\n", r->connected ? "connecte" : "non connecte", r->fw[0] ? r->fw : "?", r->proto,
		r->fw_voies[0], r->fw_voies[1], r->fw_voies[2], r->fw_voies[3]);
	fprintf(f, "  batterie %d %% (%.2f V)%s%s, voies OK %u, GPS %d sat. (%s), cap %.0f (%s), %d km/h, %d releves, derniere ligne S il y a %lld s\n",
		r->batt_pct, r->vbat, r->charge ? ", en charge" : "", r->usb ? ", USB" : "", r->voies_ok, r->sats, r->fix ? "position" : "sans position",
		r->heading, r->cap_gyro ? "gyroscope" : "GPS", (int)r->speed, r->n_bearings, (long long)(r->last_status_ms ? (now_ms() - r->last_status_ms) / 1000 : -1));
	fprintf(f, "  reglages : avant %.0f, ouverture %.0f, gains %.1f/%.1f/%.1f/%.1f dB, vitesse mini %.0f km/h\n", r->fwd, r->beam, r->gain[0], r->gain[1], r->gain[2], r->gain[3], r->vmin);
	fprintf(f, "Dos de l'ecran : %s, batterie %d %%%s\n", g_sol.connected ? "connecte" : "non connecte", g_sol.pct, g_sol.usb ? ", USB" : "");
	fprintf(f, "Drone : %s, GPS %d sat., LiPo %d %%, LoRa %d dBm, %u recues / %u perdues\n", g_drone_mode ? "mode drone" : "hors mode drone",
		g_drone.sats, g_drone.batt, g_drone.lr_rssi, (unsigned)g_drone.rx, (unsigned)g_drone.lost);
	fprintf(f, "Carte SD : trajet %d points, %d nids, %d appats ; Wi-Fi : %s\n\nTags :\n", g_ntrack, g_nnests, g_nbaits, g_tw.msg[0] ? g_tw.msg : "-");
	for (int i = 0; i < MAX_TAGS; i++) {
		tag_t *t = &g_tags[i]; if (!t->used) continue;
		fprintf(f, "  tag %3u : %lu trames, %d releves gardes (%d rejetes), max %d dBm, vu il y a %lld s, %s\n", t->id, (unsigned long)t->n, t->nlines, t->nrej, t->rssi_max,
			(long long)(t->last_ms ? (now_ms() - t->last_ms) / 1000 : -1), t->fus_ok ? "nid estime" : t->nest_ok ? "nid (releves)" : "pas de nid");
	}
	/* fin du fichier de releves de la session : 32 Ko au plus */
	snprintf(d, sizeof d, "/sd/RELEV/R%04d.CSV", session);
	FILE *g = session >= 0 ? fopen(d, "rb") : NULL;
	if (g) {
		fseek(g, 0, SEEK_END); long n = ftell(g), deb = n > 32768 ? n - 32768 : 0; fseek(g, deb, SEEK_SET);
		fprintf(f, "\nFin de %s (%ld octets sur %ld) :\n", d + 4, n - deb, n);
		char b[512]; size_t k; if (deb) fgets(b, sizeof b, g);          /* premiere ligne coupee */
		while ((k = fread(b, 1, sizeof b, g)) > 0) fwrite(b, 1, k, f);
		fclose(g);
	}
	fclose(f);
	journal_event("DIAG,%s", p + 4);
	return snprintf(msg, len, "Rapport écrit sur la carte SD : %s", p + 4);
}
