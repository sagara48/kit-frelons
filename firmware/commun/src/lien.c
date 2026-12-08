/* Liaison Bluetooth (TOIT-Frelons, RX-Frelons) : service UART Nordic (NUS), lignes terminees par \n, jusqu'a 2 connexions
 * (appli du telephone et ecran de la voiture). Avec CONFIG_FRELONS_LIEN_JSON (portatif), les lignes de securite sont en
 * JSON : {"type":"defi","n":"<hex>","cle":0|1,"ok":0|1} et {"type":"secu","AUTH":"OK"} (appli/src/calc/hmac.ts). Securite identique a appli/src/sources/ble.ts et calc/hmac.ts :
 *   hello      -> A,<defi 32 hex>,<cle 0/1>,<ok 0/1>
 *   auth <hex> -> K,AUTH,OK|ERR   (16 premiers octets de HMAC-SHA256(cle du kit, defi))
 *   cle <hex>  -> K,CLE,OK|ERR    (appareil ouvert : seulement 10 min apres la mise sous tension ; sinon connexion authentifiee)
 *   cle raz    -> K,CLE,RAZ|ERR
 *   majok      -> K,MAJOK,OK|ERR  (service de mise a jour SMP ouvert 10 min)
 * Appareil protege : une connexion non authentifiee ne recoit que les lignes de securite et ses commandes sont ignorees. */
#include "lien.h"
#include "envoi.h"
#include "sha256.h"
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/mgmt/mcumgr/transport/smp_bt.h>
#include <zephyr/sys/ring_buffer.h>
#include <bluetooth/services/nus.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define NC 2
#define LMAX 160
typedef struct { struct bt_conn *c; bool auth, defi_ok; uint8_t defi[16]; char rx[LMAX]; int nrx; } cx_t;
static cx_t C[NC];
static K_MUTEX_DEFINE(mx);
RING_BUF_DECLARE(tx, 4096);
static K_SEM_DEFINE(tx_sem, 0, 1);
typedef struct { uint8_t i; char l[LMAX]; } cmd_t;
K_MSGQ_DEFINE(cmdq, sizeof(cmd_t), 6, 4);
static k_tid_t tid_cmd;
static bool smp_on;
static const lien_ops_t *ops;
static uint8_t cle[32];
static bool cle_ok(void) { return ops->cle(cle); }
static struct k_work_delayable smp_fin, adv_work;

static bool permis(cx_t *c) { return c->c && (c->auth || !cle_ok()); }
bool lien_maj_permise(void) { return smp_on; }
static bool recoit(cx_t *c) { return c->c && (ops->lecture_libre || permis(c)); }
bool lien_connecte(void) { for (int i = 0; i < NC; i++) if (recoit(&C[i])) return true; return false; }


/* ---------- envoi ---------- */
static void ecrire(const char *b, int n)
{
	bool attendre = k_current_get() == tid_cmd;              /* relecture de la boite noire : ne rien perdre */
	for (int essai = 0; ; essai++) {
		k_mutex_lock(&mx, K_FOREVER);
		bool place = ring_buf_space_get(&tx) >= (uint32_t)n;
		if (place) ring_buf_put(&tx, b, n);
		k_mutex_unlock(&mx);
		if (place) { k_sem_give(&tx_sem); return; }
		if (!attendre && essai > 10) return;               /* liaison saturee : la ligne est perdue (la boite noire la garde) */
		if (!lien_connecte()) return;
		k_sem_give(&tx_sem); k_msleep(5);
	}
}
void lien_printf(const char *fmt, ...)
{
	if (!lien_connecte()) return;
	char b[LMAX + 40]; va_list a; va_start(a, fmt);
	int n = vsnprintf(b, sizeof b - 1, fmt, a); va_end(a);
	if (n < 0) return;
	if (n > (int)sizeof b - 2) n = sizeof b - 2;
	b[n++] = '\n';
	ecrire(b, n);
}
/* ligne de securite : a une seule connexion, meme non authentifiee */
static void repondre(cx_t *c, const char *l)
{
	char b[80]; int n = snprintf(b, sizeof b, "%s\n", l);
	for (int k = 0; k < 50 && c->c; k++) { if (!bt_nus_send(c->c, b, n)) return; k_msleep(10); }
}
/* La file part par paquets vers les connexions qui recoivent les lignes ; chacune ne recoit un paquet qu'une fois
 * (commun/include/envoi.h). La connexion est relue a chaque appel : elle peut tomber entre deux instructions. */
static bool tx_recoit(int i, void *u) { return recoit(&C[i]); }
static int tx_taille(int i, void *u) { struct bt_conn *c = C[i].c; return c ? (int)bt_nus_get_mtu(c) : ENVOI_MINI; }
static int tx_envoyer(int i, const uint8_t *b, int n, void *u) { struct bt_conn *c = C[i].c; return c ? bt_nus_send(c, b, n) : -ENOTCONN; }
static int tx_regarder(uint8_t *b, int max, void *u)
{
	k_mutex_lock(&mx, K_FOREVER);
	int n = (int)ring_buf_peek(&tx, b, max);
	k_mutex_unlock(&mx);
	return n;
}
static void tx_retirer(int n, void *u) { k_mutex_lock(&mx, K_FOREVER); ring_buf_get(&tx, NULL, n); k_mutex_unlock(&mx); }
static const envoi_ops_t tx_ops = { .nc = NC, .recoit = tx_recoit, .taille = tx_taille, .envoyer = tx_envoyer,
				    .regarder = tx_regarder, .retirer = tx_retirer };
static void tache_tx(void)
{
	static uint8_t b[244];
	static envoi_t env;
	for (;;) {
		k_sem_take(&tx_sem, K_MSEC(100));
		for (;;) {
			int r = envoi_avancer(&env, &tx_ops, b, sizeof b, NULL);
			if (r == ENVOI_VIDE) break;
			if (r == ENVOI_ATTENDRE) k_msleep(8);            /* tampons pleins : seules les connexions en attente sont reessayees */
		}
	}
}
K_THREAD_DEFINE(lien_tx, 2048, tache_tx, NULL, NULL, NULL, 6, 0, 0);

/* ---------- securite ---------- */
static int dehex(const char *s, uint8_t *o, int max)
{
	int n = 0;
	while (s[0] && s[1] && n < max) {
		char h[3] = { s[0], s[1], 0 }; char *f; long v = strtol(h, &f, 16);
		if (*f) return -1;
		o[n++] = (uint8_t)v; s += 2;
	}
	return *s ? -1 : n;
}
static void smp_ouvrir(void)
{
	if (!smp_on && !smp_bt_register()) smp_on = true;
	if (cle_ok()) k_work_reschedule(&smp_fin, K_MINUTES(10));
}
void lien_maj_ouvrir(void) { smp_ouvrir(); }
static void smp_fermer(struct k_work *w) { if (smp_on && cle_ok() && !smp_bt_unregister()) smp_on = false; }

/* resultat d'une commande de securite : « K,AUTH,OK » ou {"type":"secu","AUTH":"OK"} */
static void resultat(cx_t *c, const char *quoi, const char *val)
{
	char r[64];
	if (IS_ENABLED(CONFIG_FRELONS_LIEN_JSON)) snprintf(r, sizeof r, "{\"type\":\"secu\",\"%s\":\"%s\"}", quoi, val);
	else snprintf(r, sizeof r, "K,%s,%s", quoi, val);
	repondre(c, r);
}
static void autorisee(cx_t *c) { if (permis(c) && ops->autorisee) ops->autorisee(); }

static bool securite(cx_t *c, const char *l)
{
	char r[96];
	if (!strcmp(l, "hello")) {
		bt_rand(c->defi, 16); c->defi_ok = true;
		char h[33]; for (int i = 0; i < 16; i++) sprintf(h + 2 * i, "%02x", c->defi[i]);
		bool k = cle_ok();
		if (IS_ENABLED(CONFIG_FRELONS_LIEN_JSON)) snprintf(r, sizeof r, "{\"type\":\"defi\",\"n\":\"%s\",\"cle\":%d,\"ok\":%d}", h, k, k && c->auth);
		else snprintf(r, sizeof r, "A,%s,%d,%d", h, k, k && c->auth);
		repondre(c, r);
		autorisee(c);                                           /* appareil ouvert ou deja authentifie */
		return true;
	}
	if (!strncmp(l, "auth ", 5)) {
		uint8_t m[32], v[16];
		bool ok = cle_ok() && c->defi_ok && dehex(l + 5, v, 16) == 16;
		if (ok) { fr_hmac_sha256(cle, 32, c->defi, 16, m); ok = !memcmp(m, v, 16); }
		c->defi_ok = false;                                     /* un defi ne sert qu'une fois */
		c->auth = ok;
		resultat(c, "AUTH", ok ? "OK" : "ERR");
		if (!ok) k_msleep(500);                                 /* freine les essais en serie */
		else autorisee(c);
		return true;
	}
	if (!strcmp(l, "cle raz")) {
		bool ok = !cle_ok() || c->auth;
		if (ok) { ops->cle_poser(NULL); smp_ouvrir(); }
		resultat(c, "CLE", ok ? "RAZ" : "ERR"); return true;
	}
	if (!strncmp(l, "cle ", 4)) {
		uint8_t k[32];
		bool ok = (cle_ok() ? c->auth : k_uptime_get() < 10 * 60000LL) && dehex(l + 4, k, 32) == 32;
		if (ok) {
			ops->cle_poser(k); c->auth = true;
			/* les autres connexions devront s'authentifier avec la nouvelle cle : on les coupe pour qu'elles reprennent */
			for (int i = 0; i < NC; i++) if (&C[i] != c && C[i].c) { C[i].auth = false; bt_conn_disconnect(C[i].c, BT_HCI_ERR_REMOTE_USER_TERM_CONN); }
			if (smp_on) k_work_reschedule(&smp_fin, K_MINUTES(10));
		}
		resultat(c, "CLE", ok ? "OK" : "ERR"); return true;
	}
	if (!strcmp(l, "majok")) {
		bool ok = permis(c);
		if (ok) smp_ouvrir();
		resultat(c, "MAJOK", ok ? "OK" : "ERR"); return true;
	}
	return false;
}

static void tache_cmd(void)
{
	cmd_t m;
	for (;;) {
		k_msgq_get(&cmdq, &m, K_FOREVER);
		cx_t *c = &C[m.i];
		if (!c->c) continue;
		if (securite(c, m.l)) continue;
		if (!permis(c)) continue;
		ops->commande(m.l);
	}
}
K_THREAD_DEFINE(lien_cmd, 3072, tache_cmd, NULL, NULL, NULL, 7, 0, 0);

/* ---------- reception ---------- */
static void recu(struct bt_conn *conn, const uint8_t *const d, uint16_t n)
{
	for (int i = 0; i < NC; i++) if (C[i].c == conn) {
		cx_t *c = &C[i];
		for (int k = 0; k < n; k++) {
			char ch = d[k];
			if (ch == '\r') continue;
			if (ch == '\n') {
				if (c->nrx) { cmd_t m = { .i = i }; memcpy(m.l, c->rx, c->nrx); m.l[c->nrx] = 0; k_msgq_put(&cmdq, &m, K_NO_WAIT); }
				c->nrx = 0;
			} else if (c->nrx < LMAX - 1) c->rx[c->nrx++] = ch;
		}
	}
}
static struct bt_nus_cb nus_cb = { .received = recu };

/* ---------- connexions et annonces ---------- */
static const struct bt_data ad[] = {
	BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
	BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME, sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};
static const struct bt_data sd[] = { BT_DATA_BYTES(BT_DATA_UUID128_ALL, BT_UUID_NUS_VAL) };

static void annoncer(struct k_work *w)
{
	int n = 0; for (int i = 0; i < NC; i++) n += C[i].c != NULL;
	if (n >= NC) return;
	int e = bt_le_adv_start(BT_LE_ADV_CONN_FAST_2, ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));
	if (e && e != -EALREADY) k_work_reschedule(&adv_work, K_SECONDS(1));
}
static void connecte(struct bt_conn *conn, uint8_t err)
{
	if (err) { k_work_reschedule(&adv_work, K_MSEC(100)); return; }
	for (int i = 0; i < NC; i++) if (!C[i].c) { memset(&C[i], 0, sizeof C[i]); C[i].c = bt_conn_ref(conn); break; }
	k_work_reschedule(&adv_work, K_MSEC(100));              /* reste visible pour la seconde connexion */
}
static void deconnecte(struct bt_conn *conn, uint8_t r)
{
	for (int i = 0; i < NC; i++) if (C[i].c == conn) { bt_conn_unref(C[i].c); C[i].c = NULL; C[i].auth = false; }
	k_work_reschedule(&adv_work, K_MSEC(100));
}
static void recycle(void) { k_work_reschedule(&adv_work, K_MSEC(100)); }
BT_CONN_CB_DEFINE(cb) = { .connected = connecte, .disconnected = deconnecte, .recycled = recycle };

void lien_init(const lien_ops_t *o)
{
	ops = o;
	tid_cmd = lien_cmd;
	k_work_init_delayable(&smp_fin, smp_fermer);
	k_work_init_delayable(&adv_work, annoncer);
	bt_nus_init(&nus_cb);
	if (!cle_ok()) smp_ouvrir();                        /* appareil ouvert : mise a jour toujours possible */
	k_work_reschedule(&adv_work, K_NO_WAIT);
}
