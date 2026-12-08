/* Radio du portatif : reception des tags (1M et longue portee), voie RF (preampli / direct / attenuateur), ordres aux
 * tags, nids echanges avec le toit (FN recu, FP diffuse). Formats : docs/protocoles/radio_et_bus.md. */
#include "porta.h"
#include "ecoute.h"
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/gap.h>
#include <zephyr/drivers/gpio.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

tagv_t g_tags[NT];
int8_t g_toit_rssi = -128;
static volatile int64_t toit_ms;
static void toit_proche(void);
uint8_t g_voie = 1;
bool g_brut;
double g_nid_fn_lat, g_nid_fn_lon; int g_nid_fn_tag = -1;

static const struct gpio_dt_spec rf_mod = GPIO_DT_SPEC_GET(DT_NODELABEL(rf_mod), gpios);
static const struct gpio_dt_spec rf_ant = GPIO_DT_SPEC_GET(DT_NODELABEL(rf_ant), gpios);
typedef struct { tag_trame_t t; int8_t rssi; uint8_t voie; bool lp; int64_t ms; } rx_t;
K_MSGQ_DEFINE(rxq, sizeof(rx_t), 48, 4);
static struct bt_le_ext_adv *diff;
static int64_t voie_ms;                     /* changement de voie : les trames des 30 ms suivantes sont ignorees */

/* ordre en cours, nid diffuse */
static struct { bool actif; uint8_t tag, num, ordre; int64_t t0; } od;
static uint8_t num_ordre;
static const char *NOM_ORDRE[] = { "", "ping", "rech", "fin", "off", "loin", "pres" };
static struct { bool actif; int64_t fin; uint8_t ad[31]; int len; } nd;
static volatile bool ack_recu; static volatile int64_t ack_ms;

/* etalonnage RF */
static struct { bool actif; int64_t t0; float s[3]; int n[3]; } rc;

/* ---------- voie RF ---------- */
static void voie(uint8_t v)
{
	if (v == g_voie) return;
	g_voie = v;
	gpio_pin_set_dt(&rf_mod, v == 0);
	gpio_pin_set_dt(&rf_ant, v == 1);
	voie_ms = k_uptime_get();
}
void rf_mode(uint8_t m)
{
	g_cfg.lna_mode = m; cfg_save();
	if (m == 1) voie(0); else if (m == 2) voie(1); else if (m == 3) voie(2);
}
static void voie_auto(float brut)
{
	if (g_cfg.lna_mode || rc.actif) return;
	if (g_voie == 0 && brut > -45) voie(1);
	else if (g_voie == 1 && brut < -82) voie(0);
	else if (g_voie == 1 && brut > -32) voie(2);
	else if (g_voie == 2 && brut < -62) voie(1);
}
void rfcal_debut(void)
{
	if (g_cfg.tag < 0) {
		ui_message("Etalonnage RF : choisir un tag\net le poser a 2-3 m", 3000);
		lien_printf("{\"type\":\"cal\",\"quoi\":\"rf\",\"ok\":0,\"err\":\"tag\"}");
		return;
	}
	memset(&rc, 0, sizeof rc); rc.actif = true; rc.t0 = k_uptime_get();
	voie(0);
	ui_message("Etalonnage RF (18 s) :\nne pas bouger", 2500);
}
static void rfcal_tick(void)
{
	if (!rc.actif) return;
	int64_t dt = k_uptime_get() - rc.t0;
	int etape = dt / 2000;                                    /* 0,1,2,0,1,2,... toutes les 2 s, 9 etapes */
	if (etape < 9) { voie(etape % 3); return; }
	rc.actif = false;
	if (rc.n[0] < 5 || rc.n[1] < 5 || rc.n[2] < 5) { ui_message("Etalonnage RF rate :\ntag pas assez entendu", 3000); lien_printf("{\"type\":\"cal\",\"quoi\":\"rf\",\"ok\":0}"); }
	else {
		float d = rc.s[1] / rc.n[1];
		for (int v = 0; v < 3; v++) g_cfg.rf_gain[v] = rc.s[v] / rc.n[v] - d;
		g_cfg.rf_ok = true; cfg_save();
		char m[64]; snprintf(m, sizeof m, "RF etalonnee : preampli %+.0f dB\nattenuateur %+.0f dB", (double)g_cfg.rf_gain[0], (double)g_cfg.rf_gain[2]);
		ui_message(m, 3000);
		/* format de l'appli (services/etalonnages.ts) : gain du preampli et de l'attenuateur par rapport a la voie directe */
		lien_printf("{\"type\":\"cal\",\"quoi\":\"rf\",\"ok\":1,\"lna\":%d,\"att\":%d}", (int)lrintf(g_cfg.rf_gain[0]), (int)lrintf(g_cfg.rf_gain[2]));
	}
	rf_mode(g_cfg.lna_mode);
	if (!g_cfg.lna_mode) voie(1);
}

/* ---------- reception (fil Bluetooth) ---------- */
static const uint8_t *fab(const uint8_t *ad, int len, int *l)
{
	for (int i = 0; i + 1 < len;) {
		int n = ad[i]; if (!n || i + 1 + n > len) return NULL;
		if (ad[i + 1] == 0xFF) { *l = n - 1; return ad + i + 2; }
		i += n + 1;
	}
	return NULL;
}
/* ecoute « loin » (commun/include/ecoute.h) : PHY codee seule quand plus aucun tag n'arrive en 1M */
static ecoute_t ecoute;
static struct bt_le_scan_param sp = { .type = BT_LE_SCAN_TYPE_PASSIVE, .options = ECOUTE_OPTIONS_DEPART, .interval = 0x0060, .window = ECOUTE_FENETRE };
static void ecoute_appliquer(void)
{
	bt_le_scan_stop();
	sp.options = ecoute_options(ecoute.loin);
	if (bt_le_scan_start(&sp, NULL)) { sp.options = ECOUTE_OPTIONS_DEPART; if (bt_le_scan_start(&sp, NULL)) { sp.options = BT_LE_SCAN_OPT_NONE; bt_le_scan_start(&sp, NULL); } }
}
static void recu(const struct bt_le_scan_recv_info *info, struct net_buf_simple *buf)
{
	rx_t r;
	if (tag_lire(buf->data, buf->len, &r.t)) {
		if (k_uptime_get() - voie_ms < 30) return;
		r.rssi = info->rssi; r.voie = g_voie; r.lp = info->primary_phy == BT_GAP_LE_PHY_CODED; r.ms = k_uptime_get();
		ecoute_trame(&ecoute, r.lp, tag_niveau_norm(info->rssi, r.t.drap), k_uptime_get_32());
		k_msgq_put(&rxq, &r, K_NO_WAIT);
		if (od.actif && r.t.id == od.tag && r.t.ack == od.num) { od.actif = false; ack_recu = true; ack_ms = r.ms - od.t0; }
		return;
	}
	/* annonce du toit (« TOIT-Frelons ») : la voiture est la ; niveau garde pour noter la voiture toute seule */
	for (int i = 0; i + 1 < buf->len;) {
		int n = buf->data[i]; if (!n || i + 1 + n > buf->len) break;
		if (buf->data[i + 1] == 0x09 && n - 1 == 12 && !memcmp(buf->data + i + 2, "TOIT-Frelons", 12)) {
			if (info->rssi > g_toit_rssi || k_uptime_get() - toit_ms > 1000) g_toit_rssi = info->rssi;
			toit_ms = k_uptime_get();
			return;
		}
		i += n + 1;
	}
	/* nid envoye par le toit : FFFF 'F' 'N' tag lat lon err */
	int l; const uint8_t *m = fab(buf->data, buf->len, &l);
	if (m && l >= 15 && m[0] == 0xFF && m[1] == 0xFF && m[2] == 'F' && m[3] == 'N') {
		int32_t la, lo; memcpy(&la, m + 5, 4); memcpy(&lo, m + 9, 4);
		g_nid_fn_lat = la * 1e-7; g_nid_fn_lon = lo * 1e-7; g_nid_fn_tag = m[4];
	}
}
static struct bt_le_scan_cb scb = { .recv = recu };

tagv_t *tag_trouver(int id)
{
	for (int i = 0; i < NT; i++) if (g_tags[i].vu && g_tags[i].id == id) return &g_tags[i];
	return NULL;
}
float tag_age(const tagv_t *t) { return t && t->vu ? (k_uptime_get() - t->vu) / 1000.f : 999; }

static tagv_t *tag_place(uint8_t id)
{
	tagv_t *t = tag_trouver(id);
	if (t) return t;
	int k = 0;                                                /* place libre ou la plus ancienne */
	for (int i = 1; i < NT; i++) if (g_tags[i].vu < g_tags[k].vu) k = i;
	t = &g_tags[k]; memset(t, 0, sizeof *t); t->id = id; t->lisse = -128;
	return t;
}

/* Filtre de Kalman du niveau (niveau, tendance en dB/s) ; mesure ecretee a +-15 dB du niveau filtre (reflets, trames
 * aberrantes). Bruit de mesure 4 dB, le niveau peut changer de 1 dB/s et la tendance de 0,7 dB/s par seconde. */
static void kalman(tagv_t *t, float z, float dt)
{
	if (t->lisse < -120 || dt > 5 || dt <= 0) {
		t->lisse = z; t->tendance = 0; t->k00 = 16; t->k01 = 0; t->k11 = 4; return;
	}
	/* prediction */
	t->lisse += t->tendance * dt;
	float p00 = t->k00 + dt * (2 * t->k01 + dt * t->k11) + 1.0f * dt, p01 = t->k01 + dt * t->k11, p11 = t->k11 + 0.5f * dt;
	/* mesure */
	if (z > t->lisse + 15) z = t->lisse + 15;
	if (z < t->lisse - 15) z = t->lisse - 15;
	float s = p00 + 16, g0 = p00 / s, g1 = p01 / s, e = z - t->lisse;
	t->lisse += g0 * e; t->tendance += g1 * e;
	t->k00 = (1 - g0) * p00; t->k01 = (1 - g0) * p01; t->k11 = p11 - g1 * p01;
}

/* une trame regroupee (meilleure des receptions sur les 3 canaux) */
static void trame(tagv_t *t)
{
	t->p_actif = false;
	float niv = t->p_niv, dt = t->vu ? (t->p_ms - t->vu) / 1000.f : 99;
	kalman(t, niv, dt);
	t->brut = t->p_brut; t->voie = t->p_voie; t->vu = t->p_ms;
	if (rc.actif && t->id == g_cfg.tag) { rc.s[t->p_voie] += t->p_brut; rc.n[t->p_voie]++; }
	etal_trame(t->id, niv);
	if (t->id == g_cfg.tag) {
		voie_auto(t->p_brut);
		trame_suivie(t, niv);
		if (g_brut) lien_printf("{\"type\":\"f\",\"tag\":%u,\"rssi\":%d,\"lna\":%u,\"lp\":%d,\"seq\":%u,\"hdg\":%.0f}", t->id, t->p_brut, t->p_voie, t->p_lp, t->p_seq, (double)g_cap);
	}
}

static void traiter(const rx_t *r)
{
	tagv_t *t = tag_place(r->t.id);
	/* niveau ramene a la voie directe et a +8 dBm d'emission du tag */
	float niv = tag_niveau_norm(r->rssi, r->t.drap) - g_cfg.rf_gain[r->voie];
	if (t->p_actif && r->t.seq == t->p_seq && r->ms - t->p_ms < 120) {   /* meme trame sur un autre canal */
		if (niv > t->p_niv) { t->p_niv = niv; t->p_brut = r->rssi; t->p_voie = r->voie; }
		return;
	}
	if (t->p_actif) trame(t);
	t->p_actif = true; t->p_seq = r->t.seq; t->p_niv = niv; t->p_brut = r->rssi; t->p_voie = r->voie; t->p_ms = r->ms; t->p_lp = r->lp;
	t->seq = r->t.seq; t->etat = r->t.etat; t->pile = r->t.pile; t->prec = r->t.prec; t->cours = r->t.cours;
	bool chg = r->t.drap & TAG_DRAP_CHARGEUR;
	if (chg && !(t->drap & TAG_DRAP_CHARGEUR)) t->chg_annonce = true;
	t->drap = r->t.drap;
}

void radio_tick(void)
{
	rx_t r;
	while (!k_msgq_get(&rxq, &r, K_NO_WAIT)) traiter(&r);
	if (ecoute_tick(&ecoute, k_uptime_get_32())) ecoute_appliquer();
	for (int i = 0; i < NT; i++) if (g_tags[i].p_actif && k_uptime_get() - g_tags[i].p_ms >= 120) trame(&g_tags[i]);
	if (k_uptime_get() - toit_ms > 3000) g_toit_rssi = -128;
	toit_proche();
	rfcal_tick();
	if (ack_recu) {
		ack_recu = false;
		lien_printf("{\"type\":\"ordre\",\"tag\":%u,\"ordre\":\"%s\",\"res\":\"ok\",\"ms\":%lld}", od.tag, NOM_ORDRE[od.ordre], ack_ms);
		char m[48]; snprintf(m, sizeof m, "Tag %u : ordre %s recu (%d s)", od.tag, NOM_ORDRE[od.ordre], (int)(ack_ms / 1000)); ui_message(m, 2500);
		bip(2400, 80);
	}
	/* tag suivi perdu depuis longtemps : retour en voie preamplifiee pour le retrouver */
	tagv_t *s = g_cfg.tag >= 0 ? tag_trouver(g_cfg.tag) : NULL;
	if (!g_cfg.lna_mode && !rc.actif && (!s || tag_age(s) > 4)) voie(0);
}

/* voiture notee toute seule : toit entendu tout pres (au-dessus de -55 dBm) pendant 5 s, portatif a l'arret,
 * position differente de la voiture deja notee (30 m) ou notee il y a plus de 10 min */
static void toit_proche(void)
{
	static int64_t depuis = -1;
	if (g_toit_rssi < -55 || !gps_frais() || g_gps.kmh > 4) { depuis = -1; return; }
	if (depuis < 0) { depuis = k_uptime_get(); return; }
	if (k_uptime_get() - depuis < 5000) return;
	depuis = -1;
	bool loin = g_cfg.voit_lat == 0 || distance_m(g_cfg.voit_lat, g_cfg.voit_lon, g_gps.lat, g_gps.lon) > 30;
	bool vieux = (uint32_t)gps_utc() - g_cfg.voit_utc > 600;
	if (loin || vieux) voiture_auto();
}

/* ---------- emission : ordres, nid du portatif ---------- */
/* Ordres : le tag (firmware 6) n'ouvre qu'une fenetre d'ecoute de 1 a 1,5 ms toutes les 2 s, sa pile ne paie pas plus.
 * Pour qu'un paquet y tombe, l'ordre part aussi sur NORD jeux d'annonce a l'intervalle le plus court permis (20 ms) :
 * un paquet toutes les 6 ms en moyenne sur chaque canal, et l'ordre arrive en 9 a 15 s en moyenne
 * (firmware/essais/essai_tag.c). Le jeu habituel (100 ms) continue : un tag plus ancien n'y voit aucune difference. */
#define NORD 4
static struct bt_le_ext_adv *diff_ordre[NORD];
static void diffuser_ordre(const uint8_t *ad, int len)
{
	struct bt_data d[2]; int n = 0, i = 0;
	while (i < len && n < 2) { d[n].type = ad[i + 1]; d[n].data_len = ad[i] - 1; d[n].data = ad + i + 2; i += ad[i] + 1; n++; }
	for (int k = 0; k < NORD; k++) {
		if (!diff_ordre[k]) continue;
		bt_le_ext_adv_stop(diff_ordre[k]);
		bt_le_ext_adv_set_data(diff_ordre[k], d, n, NULL, 0);
		bt_le_ext_adv_start(diff_ordre[k], BT_LE_EXT_ADV_START_DEFAULT);
	}
}
static void arreter_ordre(void) { for (int k = 0; k < NORD; k++) if (diff_ordre[k]) bt_le_ext_adv_stop(diff_ordre[k]); }
/* Avec ECOUTE_CODEE : les ordres partent aussi en longue portee (PHY codee, toutes les 50 ms), pour les tags des
 * firmwares 4 et 5 qui ecoutent ce format. */
static struct bt_le_ext_adv *diff_lp;
static void diffuser_lp(const uint8_t *ad, int len)
{
	if (!diff_lp) return;
	struct bt_data d[2]; int n = 0, i = 0;
	while (i < len && n < 2) { d[n].type = ad[i + 1]; d[n].data_len = ad[i] - 1; d[n].data = ad + i + 2; i += ad[i] + 1; n++; }
	bt_le_ext_adv_stop(diff_lp);
	bt_le_ext_adv_set_data(diff_lp, d, n, NULL, 0);
	bt_le_ext_adv_start(diff_lp, BT_LE_EXT_ADV_START_DEFAULT);
}
static void diffuser(const uint8_t *ad, int len)
{
	if (!diff) return;
	struct bt_data d[2]; int n = 0, i = 0;
	while (i < len && n < 2) { d[n].type = ad[i + 1]; d[n].data_len = ad[i] - 1; d[n].data = ad + i + 2; i += ad[i] + 1; n++; }
	bt_le_ext_adv_stop(diff);
	bt_le_ext_adv_set_data(diff, d, n, NULL, 0);
	bt_le_ext_adv_start(diff, BT_LE_EXT_ADV_START_DEFAULT);
}
int ordre_lancer(uint8_t tag, uint8_t ordre)
{
	/* « loin » et « pres » reglaient la trame en PHY codee : sans elle, le tag n'y repond plus. Echec tout de suite,
	 * plutot qu'une minute de diffusion pour rien. */
	if (!ECOUTE_CODEE && (ordre == ORDRE_LOIN || ordre == ORDRE_PRES)) {
		lien_printf("{\"type\":\"ordre\",\"tag\":%u,\"ordre\":\"%s\",\"res\":\"echec\"}", tag, NOM_ORDRE[ordre]);
		return 0;
	}
	if (od.actif) return -1;
	if (++num_ordre == 0) num_ordre = 1;
	od.tag = tag; od.num = num_ordre; od.ordre = ordre; od.t0 = k_uptime_get(); od.actif = true;
	uint8_t ad[31]; int len = ordre_annonce(ad, tag, num_ordre, ordre, g_cfg.cle_ok ? g_cfg.cle : NULL);
	diffuser(ad, len);
	diffuser_ordre(ad, len);
	diffuser_lp(ad, len);
	lien_printf("{\"type\":\"ordre\",\"tag\":%u,\"ordre\":\"%s\",\"res\":\"go\"}", tag, NOM_ORDRE[ordre]);
	return 0;
}
void fp_diffuser(uint8_t tag, double lat, double lon, float err)
{
	uint8_t *a = nd.ad; int i = 0;
	a[i++] = 2; a[i++] = 0x01; a[i++] = 0x06;
	a[i++] = 16; a[i++] = 0xFF; a[i++] = 0xFF; a[i++] = 0xFF; a[i++] = 'F'; a[i++] = 'P'; a[i++] = tag;
	int32_t la = (int32_t)(lat * 1e7), lo = (int32_t)(lon * 1e7); uint16_t e = err > 65000 ? 65000 : (uint16_t)err;
	memcpy(a + i, &la, 4); i += 4; memcpy(a + i, &lo, 4); i += 4; memcpy(a + i, &e, 2); i += 2;
	nd.len = i; nd.actif = true; nd.fin = k_uptime_get() + 15 * 60000;
	if (!od.actif) diffuser(nd.ad, nd.len);
}
void ordre_tick(void)
{
	int64_t now = k_uptime_get();
	if (od.actif && now - od.t0 > 60000) {
		od.actif = false;
		lien_printf("{\"type\":\"ordre\",\"tag\":%u,\"ordre\":\"%s\",\"res\":\"echec\"}", od.tag, NOM_ORDRE[od.ordre]);
	} else if (!od.actif && nd.actif && now > nd.fin) { nd.actif = false; bt_le_ext_adv_stop(diff); }
	static bool od_avant;
	if (od_avant && !od.actif) { arreter_ordre(); if (diff_lp) bt_le_ext_adv_stop(diff_lp); if (nd.actif) diffuser(nd.ad, nd.len); else bt_le_ext_adv_stop(diff); }
	od_avant = od.actif;
}

void radio_init(void)
{
	gpio_pin_configure_dt(&rf_mod, GPIO_OUTPUT);
	gpio_pin_configure_dt(&rf_ant, GPIO_OUTPUT);
	g_voie = 255; voie(0);
	rf_mode(g_cfg.lna_mode);
	bt_le_scan_cb_register(&scb);
	ecoute_init(&ecoute, k_uptime_get_32());
	if (bt_le_scan_start(&sp, NULL)) { sp.options = BT_LE_SCAN_OPT_NONE; bt_le_scan_start(&sp, NULL); }
	struct bt_le_adv_param p = BT_LE_ADV_PARAM_INIT(BT_LE_ADV_OPT_USE_IDENTITY, 0xA0, 0xA0, NULL);
	bt_le_ext_adv_create(&p, NULL, &diff);
	struct bt_le_adv_param po = BT_LE_ADV_PARAM_INIT(BT_LE_ADV_OPT_USE_IDENTITY, 0x20, 0x20, NULL);   /* 20 ms : le plus court permis */
	for (int k = 0; k < NORD; k++) if (bt_le_ext_adv_create(&po, NULL, &diff_ordre[k])) diff_ordre[k] = NULL;
	if (ECOUTE_CODEE) {
		struct bt_le_adv_param pl = BT_LE_ADV_PARAM_INIT(BT_LE_ADV_OPT_USE_IDENTITY | BT_LE_ADV_OPT_EXT_ADV | BT_LE_ADV_OPT_CODED, 0x50, 0x50, NULL);   /* 50 ms */
		if (bt_le_ext_adv_create(&pl, NULL, &diff_lp)) diff_lp = NULL;
	}
}

/* Avant l'extinction : ecoute et diffusions arretees (ordre en cours compris), plus aucune sortie RF a l'etat haut. Le
 * preampli est alimente par la sortie rf_mod (materiel/BROCHAGE.md) et une sortie garde son etat quand la puce
 * s'eteint : sans cela il resterait alimente, portatif eteint (12 mA d'apres sa fiche), puisque la voie preampli est
 * celle du portatif sans tag entendu. */
void radio_arret(void)
{
	bt_le_scan_stop();
	if (diff) bt_le_ext_adv_stop(diff);
	arreter_ordre();
	if (diff_lp) bt_le_ext_adv_stop(diff_lp);
	gpio_pin_set_dt(&rf_mod, 0);
	gpio_pin_set_dt(&rf_ant, 0);
}
