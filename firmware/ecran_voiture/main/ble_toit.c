/* Bluetooth (NimBLE, central) : deux liaisons UART Nordic (NUS) en meme temps.
 *  - TOIT-Frelons : chef du toit -> lignes S, R, C, K, N, V, E (protocole de appli/src/proto/toit.ts) ;
 *  - SOL-Frelons  : dos de l'ecran -> trames D/d/P de la nacelle (appli/src/calc/vol.ts).
 * Securite (identique a l'appli, appli/src/sources/ble.ts) : « hello » -> A,<defi 32 hex>,<cle 0/1>,<ok 0/1> ;
 * appareil protege et non autorise -> « auth <16 premiers octets de HMAC-SHA256(cle du kit, defi) en hex> » -> K,AUTH,OK|ERR.
 * Appareil ouvert et code saisi -> « cle <64 hex> » le protege (K,CLE,OK). Cle du kit = SHA256("frelons-kit:" + code normalise),
 * gardee dans la NVS de l'ecran (jamais le code lui-meme). Les lignes sont traitees par une tache a part, sous le verrou LVGL. */
#include "toit_app.h"
#include "sha256.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "nvs.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "services/gap/ble_svc_gap.h"

static const char *TAG = "ble";
char g_secu_msg[80];

static const ble_uuid128_t NUS = BLE_UUID128_INIT(0x9e, 0xca, 0xdc, 0x24, 0x0e, 0xe5, 0xa9, 0xe0, 0x93, 0xf3, 0xa3, 0xb5, 0x01, 0x00, 0x40, 0x6e);
static const ble_uuid128_t NUS_RX = BLE_UUID128_INIT(0x9e, 0xca, 0xdc, 0x24, 0x0e, 0xe5, 0xa9, 0xe0, 0x93, 0xf3, 0xa3, 0xb5, 0x02, 0x00, 0x40, 0x6e);
static const ble_uuid128_t NUS_TX = BLE_UUID128_INIT(0x9e, 0xca, 0xdc, 0x24, 0x0e, 0xe5, 0xa9, 0xe0, 0x93, 0xf3, 0xa3, 0xb5, 0x03, 0x00, 0x40, 0x6e);

enum { TOIT, SOL, NP };
static const char *NOM[NP] = { "TOIT-Frelons", "SOL-Frelons" };
static const char *QUI[NP] = { "Toit", "Dos de l'ecran" };
enum { S_AUCUN, S_HELLO, S_OUVERT, S_PROTEGE, S_CODE, S_REFUSE, S_ANCIEN, S_AUTH };
typedef struct {
	bool connecte, pret; uint16_t conn, svc_fin, rx, tx, mtu;
	int secu; int64_t secu_ms, connect_ms;
	char buf[512]; int n;
} pair_t;
static pair_t P[NP];
static uint8_t own_addr; static volatile bool connexion_en_cours;
static uint8_t cle[32]; static bool cle_ok;
typedef struct { uint8_t qui; char l[200]; } ligne_t;
static QueueHandle_t q;

static void scanner(void);
static int gap_ev(struct ble_gap_event *e, void *arg);

static int role_de(uint16_t conn) { for (int i = 0; i < NP; i++) if (P[i].connecte && P[i].conn == conn) return i; return -1; }
static void msg(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void msg(const char *fmt, ...) { va_list ap; va_start(ap, fmt); vsnprintf(g_secu_msg, sizeof g_secu_msg, fmt, ap); va_end(ap); }

/* ---------- envoi ---------- */
static int envoyer(int r, const char *cmd)
{
	pair_t *p = &P[r];
	if (!p->connecte || !p->rx) return -1;
	char b[200]; int n = snprintf(b, sizeof b, "%s%s", cmd, cmd[0] && cmd[strlen(cmd) - 1] == '\n' ? "" : "\n");
	if (n >= (int)sizeof b) n = sizeof b - 1;
	int max = (p->mtu > 23 ? p->mtu : 23) - 3;
	for (int o = 0; o < n; o += max) {
		int k = n - o < max ? n - o : max, rc, essai = 0;
		while ((rc = ble_gattc_write_no_rsp_flat(p->conn, p->rx, b + o, k)) == BLE_HS_ENOMEM && essai++ < 10) vTaskDelay(pdMS_TO_TICKS(10));
		if (rc) return -1;
	}
	return 0;
}
int ble_toit_send(const char *cmd) { return envoyer(TOIT, cmd); }
int ble_sol_send(const char *cmd) { return envoyer(SOL, cmd); }

/* ---------- code du kit ---------- */
static void hexa(const uint8_t *d, int n, char *o) { for (int i = 0; i < n; i++) sprintf(o + 2 * i, "%02x", d[i]); }
static int dehex(const char *h, uint8_t *o, int max)
{
	int n = 0;
	for (; h[0] && h[1] && n < max; h += 2) { unsigned v; if (sscanf(h, "%2x", &v) != 1) break; o[n++] = (uint8_t)v; }
	return n;
}
static void charger_cle(void)
{
	nvs_handle_t h; size_t l = sizeof cle; cle_ok = false;
	if (nvs_open("secu", NVS_READONLY, &h) != ESP_OK) return;
	cle_ok = nvs_get_blob(h, "kit", cle, &l) == ESP_OK && l == 32;
	nvs_close(h);
}
bool ble_code_present(void) { return cle_ok; }
static void securiser(int r) { P[r].secu = S_HELLO; P[r].secu_ms = now_ms(); envoyer(r, "hello"); }
void ble_code_kit(const char *code)
{
	char c[48]; int n = 0;
	for (; *code && n < 40; code++) if (isalnum((unsigned char)*code)) c[n++] = (char)toupper((unsigned char)*code);
	c[n] = 0;
	nvs_handle_t h;
	if (nvs_open("secu", NVS_READWRITE, &h) != ESP_OK) return;
	if (!n) { nvs_erase_key(h, "kit"); cle_ok = false; msg("Code du kit efface"); }
	else {
		char s[64]; int l = snprintf(s, sizeof s, "frelons-kit:%s", c);
		fr_sha256((const uint8_t *)s, l, cle); cle_ok = true;
		nvs_set_blob(h, "kit", cle, 32); msg("Code du kit enregistre");
	}
	nvs_commit(h); nvs_close(h);
	for (int r = 0; r < NP; r++) if (P[r].pret && (P[r].secu == S_CODE || P[r].secu == S_REFUSE || P[r].secu == S_OUVERT)) securiser(r);
}

/* ---------- lignes recues ---------- */
static void apres_secu(int r)
{
	if (r == TOIT) { envoyer(TOIT, "ver"); envoyer(TOIT, "cfg"); }
}
static bool ligne_secu(int r, const char *l)                    /* vrai si la ligne est pour la securite */
{
	pair_t *p = &P[r];
	if (l[0] == 'A' && l[1] == ',') {
		char defi[33] = ""; int c = 0, ok = 0;
		if (sscanf(l, "A,%32[0-9a-f],%d,%d", defi, &c, &ok) < 3) return true;
		if (!c) {
			p->secu = S_OUVERT;
			if (cle_ok) { char b[72] = "cle "; hexa(cle, 32, b + 4); envoyer(r, b); }
			else msg("%s sans code du kit (non protege)", QUI[r]);
			apres_secu(r);
		} else if (ok) { p->secu = S_PROTEGE; msg("%s protege : connexion autorisee", QUI[r]); apres_secu(r); }
		else if (!cle_ok) { p->secu = S_CODE; msg("%s protege : entrer le code du kit", QUI[r]); }
		else {
			uint8_t d[16], m[32]; int n = dehex(defi, d, 16);
			fr_hmac_sha256(cle, 32, d, n, m);
			char b[40] = "auth "; hexa(m, 16, b + 5);
			p->secu = S_AUTH; p->secu_ms = now_ms(); envoyer(r, b);
		}
		return true;
	}
	if (!strncmp(l, "K,AUTH,", 7)) {
		if (!strncmp(l + 7, "OK", 2)) { p->secu = S_PROTEGE; msg("%s protege : connexion autorisee", QUI[r]); apres_secu(r); }
		else { p->secu = S_REFUSE; msg("Code du kit refuse par %s : verifier le code", r == TOIT ? "le toit" : "le dos de l'ecran"); }
		return true;
	}
	if (!strncmp(l, "K,CLE,", 6)) { if (!strncmp(l + 6, "OK", 2)) { p->secu = S_PROTEGE; msg("%s protege par le code du kit", QUI[r]); } return true; }
	if (!strncmp(l, "K,MAJOK,", 8)) return true;
	return false;
}
static void recevoir(int r, const uint8_t *d, int n)
{
	pair_t *p = &P[r];
	for (int i = 0; i < n; i++) {
		char c = (char)d[i];
		if (c == '\r') continue;
		if (c != '\n') { if (p->n < (int)sizeof p->buf - 1) p->buf[p->n++] = c; continue; }
		p->buf[p->n] = 0;
		if (p->n && !ligne_secu(r, p->buf)) {
			ligne_t L; L.qui = (uint8_t)r; snprintf(L.l, sizeof L.l, "%s", p->buf);
			if (q) xQueueSend(q, &L, 0);
		}
		p->n = 0;
	}
}
static void tache_lignes(void *a)
{
	static ligne_t L;
	for (;;) {
		if (xQueueReceive(q, &L, portMAX_DELAY) != pdTRUE) continue;
		if (!toit_lvgl_lock(2000)) continue;
		if (L.qui == TOIT) data_line(L.l); else drone_line(L.l);
		toit_lvgl_unlock();
	}
}

/* ---------- decouverte du service ---------- */
static int dsc_cb(uint16_t conn, const struct ble_gatt_error *err, uint16_t chr, const struct ble_gatt_dsc *dsc, void *arg)
{
	int r = (int)(intptr_t)arg; pair_t *p = &P[r];
	if (err->status == 0 && dsc && ble_uuid_cmp(&dsc->uuid.u, BLE_UUID16_DECLARE(0x2902)) == 0 && !p->pret) {
		uint8_t v[2] = { 1, 0 };
		ble_gattc_write_flat(conn, dsc->handle, v, 2, NULL, NULL);
		p->pret = true;
		if (r == TOIT) g_roof.connected = true; else g_sol.connected = true;
		g_roof.last_status_ms = now_ms();
		securiser(r);
	}
	if (err->status == BLE_HS_EDONE && !p->pret) ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM);
	return 0;
}
static int chr_cb(uint16_t conn, const struct ble_gatt_error *err, const struct ble_gatt_chr *c, void *arg)
{
	int r = (int)(intptr_t)arg; pair_t *p = &P[r];
	if (err->status == 0 && c) {
		if (ble_uuid_cmp(&c->uuid.u, &NUS_RX.u) == 0) p->rx = c->val_handle;
		if (ble_uuid_cmp(&c->uuid.u, &NUS_TX.u) == 0) p->tx = c->val_handle;
	} else if (err->status == BLE_HS_EDONE) {
		if (p->rx && p->tx) ble_gattc_disc_all_dscs(conn, p->tx, p->svc_fin, dsc_cb, arg);
		else ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM);
	}
	return 0;
}
static int svc_cb(uint16_t conn, const struct ble_gatt_error *err, const struct ble_gatt_svc *s, void *arg)
{
	int r = (int)(intptr_t)arg;
	if (err->status == 0 && s) { P[r].svc_fin = s->end_handle; ble_gattc_disc_all_chrs(conn, s->start_handle, s->end_handle, chr_cb, arg); }
	else if (err->status != BLE_HS_EDONE) ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM);
	return 0;
}
static int mtu_cb(uint16_t conn, const struct ble_gatt_error *err, uint16_t mtu, void *arg)
{
	int r = (int)(intptr_t)arg;
	if (err->status == 0) P[r].mtu = mtu;
	ble_gattc_disc_svc_by_uuid(conn, &NUS.u, svc_cb, arg);
	return 0;
}

/* ---------- GAP ---------- */
static int voulu(const struct ble_hs_adv_fields *f)
{
	if (!f->name || !f->name_len) return -1;
	for (int r = 0; r < NP; r++)
		if (!P[r].connecte && f->name_len == strlen(NOM[r]) && !memcmp(f->name, NOM[r], f->name_len)) return r;
	return -1;
}
static int gap_ev(struct ble_gap_event *e, void *arg)
{
	int r;
	switch (e->type) {
	case BLE_GAP_EVENT_DISC: {
		struct ble_hs_adv_fields f;
		if (ble_hs_adv_parse_fields(&f, e->disc.data, e->disc.length_data) || (r = voulu(&f)) < 0 || connexion_en_cours) return 0;
		ble_gap_disc_cancel();
		struct ble_gap_conn_params cp = { .scan_itvl = 0x30, .scan_window = 0x30, .itvl_min = 24, .itvl_max = 40, .latency = 0,
			.supervision_timeout = 400, .min_ce_len = 0, .max_ce_len = 0 };
		connexion_en_cours = true;
		if (ble_gap_connect(own_addr, &e->disc.addr, 8000, &cp, gap_ev, (void *)(intptr_t)r)) { connexion_en_cours = false; scanner(); }
		return 0;
	}
	case BLE_GAP_EVENT_DISC_COMPLETE: if (!connexion_en_cours) scanner(); return 0;
	case BLE_GAP_EVENT_CONNECT:
		r = (int)(intptr_t)arg; connexion_en_cours = false;
		if (e->connect.status == 0) {
			pair_t *p = &P[r]; memset(p, 0, sizeof *p);
			p->connecte = true; p->conn = e->connect.conn_handle; p->mtu = 23; p->connect_ms = now_ms();
			ESP_LOGI(TAG, "%s : connecte (%d)", NOM[r], p->conn);
			ble_gattc_exchange_mtu(p->conn, mtu_cb, arg);
		}
		scanner();
		return 0;
	case BLE_GAP_EVENT_DISCONNECT:
		r = role_de(e->disconnect.conn.conn_handle);
		if (r >= 0) {
			ESP_LOGW(TAG, "%s : deconnecte (%d)", NOM[r], e->disconnect.reason);
			memset(&P[r], 0, sizeof P[r]);
			if (r == TOIT) g_roof.connected = false; else g_sol.connected = false;
		}
		scanner();
		return 0;
	case BLE_GAP_EVENT_NOTIFY_RX:
		r = role_de(e->notify_rx.conn_handle);
		if (r >= 0) {
			uint8_t b[256]; int n = OS_MBUF_PKTLEN(e->notify_rx.om); if (n > (int)sizeof b) n = sizeof b;
			os_mbuf_copydata(e->notify_rx.om, 0, n, b); recevoir(r, b, n);
		}
		return 0;
	case BLE_GAP_EVENT_MTU:
		r = role_de(e->mtu.conn_handle); if (r >= 0) P[r].mtu = e->mtu.value;
		return 0;
	default: return 0;
	}
}
static void scanner(void)
{
	bool manque = false; for (int r = 0; r < NP; r++) if (!P[r].connecte) manque = true;
	if (!manque || connexion_en_cours || ble_gap_disc_active()) return;
	struct ble_gap_disc_params d = { .itvl = 0x50, .window = 0x30, .filter_duplicates = 1, .passive = 0 };
	int rc = ble_gap_disc(own_addr, 30000, &d, gap_ev, NULL);
	if (rc && rc != BLE_HS_EALREADY) ESP_LOGW(TAG, "scan %d", rc);
}
static void on_sync(void) { ble_hs_util_ensure_addr(0); ble_hs_id_infer_auto(0, &own_addr); scanner(); }
static void on_reset(int raison)
{
	ESP_LOGW(TAG, "pile BLE reinitialisee (%d)", raison);
	for (int r = 0; r < NP; r++) memset(&P[r], 0, sizeof P[r]);
	g_roof.connected = g_sol.connected = false; connexion_en_cours = false;
}
static void hote(void *a) { nimble_port_run(); nimble_port_freertos_deinit(); }

void ble_toit_start(void)
{
	charger_cle();
	q = xQueueCreate(48, sizeof(ligne_t));
	xTaskCreatePinnedToCore(tache_lignes, "ble_lignes", 6144, NULL, 4, NULL, 1);
	if (nimble_port_init() != ESP_OK) { ESP_LOGE(TAG, "NimBLE"); return; }
	ble_hs_cfg.sync_cb = on_sync; ble_hs_cfg.reset_cb = on_reset;
	ble_svc_gap_device_name_set("Ecran-Toit");
	nimble_port_freertos_init(hote);
	if (!cle_ok) msg("Aucun code saisi");
}

/* surveillance (appelee par l'interface toutes les ~2 s) : toit muet, reponse de securite absente, scan relance */
void ble_toit_watch(void)
{
	int64_t now = now_ms();
	for (int r = 0; r < NP; r++) {
		pair_t *p = &P[r];
		if (!p->connecte) continue;
		if (!p->pret && now - p->connect_ms > 15000) { ble_gap_terminate(p->conn, BLE_ERR_REM_USER_CONN_TERM); continue; }
		if (p->secu == S_HELLO && now - p->secu_ms > 2500) { p->secu = S_ANCIEN; apres_secu(r); }   /* firmware sans securite */
		if (p->secu == S_AUTH && now - p->secu_ms > 4000) securiser(r);
	}
	if (P[TOIT].pret && (P[TOIT].secu == S_PROTEGE || P[TOIT].secu == S_OUVERT || P[TOIT].secu == S_ANCIEN) && now - g_roof.last_status_ms > 20000) {
		ESP_LOGW(TAG, "toit muet : reconnexion");
		g_roof.last_status_ms = now;
		ble_gap_terminate(P[TOIT].conn, BLE_ERR_REM_USER_CONN_TERM);
	}
	scanner();
}
