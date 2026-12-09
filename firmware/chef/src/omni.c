/* Radio du chef : mesure des tags sur l'antenne omni (indice 4), ordres aux tags, diffusion des nids au portatif,
 * nids annonces par le portatif (relayes en ligne N). Formats : docs/protocoles/radio_et_bus.md. */
#include <bluetooth/hci_vs_sdc.h>
#include "chef.h"
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/gap.h>
#include <string.h>

static rapport_t cours[2];
static struct k_spinlock verrou;
static struct bt_le_ext_adv *diff;                 /* ordres et nids (non connectable) */
static struct bt_le_ext_adv *diff_lp;                    /* ordres en longue portee (PHY codee) */
#define NORD 4
static struct bt_le_ext_adv *diff_ordre[NORD];           /* ordres : jeux rapides pour les fenetres d'ecoute du tag */

/* ordre en cours */
static struct { bool actif; uint8_t tag, num, ordre; int64_t t0; } od;
static uint8_t num_ordre;
static const char *NOM_ORDRE[] = { "", "ping", "rech", "fin", "off", "loin", "pres" };
/* nid diffuse */
static struct { bool actif; int64_t fin; uint8_t ad[31]; int len; } nd;

static void noter(rapport_t *f, const tag_trame_t *t, int8_t rssi)
{
	mes_t *m = NULL;
	for (int i = 0; i < f->n; i++) if (f->m[i].tag == t->id) { m = &f->m[i]; break; }
	if (!m) {
		if (f->n >= 12) return;
		m = &f->m[f->n++]; *m = (mes_t){ .tag = t->id, .max = -128, .moy = -128 };
	}
	int s = m->n ? m->moy * m->n + rssi : rssi;
	if (rssi > m->max) m->max = rssi;
	if (m->n < 255) m->n++;
	m->moy = s / m->n; m->seq = t->seq; m->etat = t->etat; m->pile = t->pile; m->prec = t->prec; m->cours = t->cours;
}
static const uint8_t *fab(const uint8_t *ad, int len, int *l)
{
	for (int i = 0; i + 1 < len;) {
		int n = ad[i]; if (!n || i + 1 + n > len) return NULL;
		if (ad[i + 1] == 0xFF) { *l = n - 1; return ad + i + 2; }
		i += n + 1;
	}
	return NULL;
}
static void recu(const struct bt_le_scan_recv_info *info, struct net_buf_simple *buf)
{
	tag_trame_t t;
	if (tag_lire(buf->data, buf->len, &t)) {
		k_spinlock_key_t k = k_spin_lock(&verrou);
		int v = tag_niveau_norm(info->rssi, t.drap); if (v > 0) v = 0;   /* ramene a +8 dBm d'emission */
		noter(&cours[info->primary_phy == BT_GAP_LE_PHY_CODED], &t, (int8_t)v);
		k_spin_unlock(&verrou, k);
		ecoute_trame(&g_ecoute, info->primary_phy == BT_GAP_LE_PHY_CODED, v, k_uptime_get_32());
		if (od.actif && t.id == od.tag && t.ack == od.num) {
			od.actif = false;
			lien_printf("K,TAG,%u,%s,ok,%lld", od.tag, NOM_ORDRE[od.ordre], k_uptime_get() - od.t0);
		}
		return;
	}
	/* nid annonce par le portatif : FFFF 'F' 'P' tag lat lon err */
	int l; const uint8_t *m = fab(buf->data, buf->len, &l);
	if (m && l >= 15 && m[0] == 0xFF && m[1] == 0xFF && m[2] == 'F' && m[3] == 'P') {
		static uint8_t dernier[15];
		if (!memcmp(dernier, m, 15)) return;
		memcpy(dernier, m, 15);
		int32_t la, lo; uint16_t e; memcpy(&la, m + 5, 4); memcpy(&lo, m + 9, 4); memcpy(&e, m + 13, 2);
		lien_printf("N,P,%u,%.7f,%.7f,%u", m[4], la * 1e-7, lo * 1e-7, e);
	}
}
static struct bt_le_scan_cb scb = { .recv = recu };

ecoute_t g_ecoute;
static struct bt_le_scan_param sp = { .type = BT_LE_SCAN_TYPE_PASSIVE, .options = ECOUTE_OPTIONS_DEPART, .interval = 0x0060, .window = ECOUTE_FENETRE };
/* Canal d'annonce (37 a 39, 0 = les trois a tour de role) et ecoute « loin », communs a l'omni et aux voies : le canal
 * annonce aux voies, puis ce qui est en cours sur l'omni. */
static uint8_t canal_voulu, canal;
static bool loin;
/* Essai du canal unique : l'omni et les 4 voies restent sur ce canal (37 a 39) au lieu d'en changer chaque seconde ;
 * 0 : les trois a tour de role. Non garde : au redemarrage, le toit reprend les trois canaux. */
static uint8_t canal_fixe;
uint8_t ecoute_canal_fixe(int c)
{
	if (c == 0 || (c >= 37 && c <= 39)) canal_fixe = (uint8_t)c;
	return canal_fixe;
}
/* relance l'ecoute de l'omni dans le format du moment, sur le canal annonce aux voies */
static void omni_ecoute(void)
{
	loin = g_ecoute.loin; canal = canal_voulu;
	bt_le_scan_stop();
	sdc_hci_cmd_vs_scan_channel_map_set_t cm;
	ecoute_carte_canaux(canal, cm.channel_map);
	hci_vs_sdc_scan_channel_map_set(&cm);
	sp.options = ecoute_options(loin);
	if (bt_le_scan_start(&sp, NULL)) { sp.options = ECOUTE_OPTIONS_DEPART; if (bt_le_scan_start(&sp, NULL)) { sp.options = BT_LE_SCAN_OPT_NONE; bt_le_scan_start(&sp, NULL); } }
}
/* Juste apres l'impulsion SYNC : l'omni prend le canal et le format annonces aux voies pendant la fenetre precedente,
 * au moment ou elles les prennent elles-memes (voies de protocole 5). Chaque fenetre se fait ainsi sur un seul canal,
 * le meme pour toutes les antennes. */
void omni_top(void)
{
	if (loin != g_ecoute.loin || canal != canal_voulu) omni_ecoute();
}
/* A chaque fenetre : annonce aux voies le canal et le format de la fenetre suivante. Le format est repete toutes les
 * 2 s (une voie redemarree repart dans son ecoute de depart, sur les trois canaux). */
void ecoute_chef_tick(void)
{
	static uint8_t n, tour;
	bool change = ecoute_tick(&g_ecoute, k_uptime_get_32());
	/* toutes les secondes (5 fenetres), l'omni et les 4 voies passent ensemble au canal d'annonce suivant : dans une
	 * meme seconde, toutes les antennes mesurent la meme copie de chaque trame, sur la meme frequence */
	if (++tour >= 5) {
		tour = 0;
		uint8_t suivant = ecoute_canal_a_prendre(canal_fixe, canal_voulu);
		canal_voulu = voies_canal(suivant) ? suivant : 0;
	}
	if (change || ++n >= 10) { n = 0; voies_ecoute(g_ecoute.loin); }
}
void omni_init(void)
{
	ecoute_init(&g_ecoute, k_uptime_get_32());
	bt_le_scan_cb_register(&scb);
	if (bt_le_scan_start(&sp, NULL)) { sp.options = BT_LE_SCAN_OPT_NONE; bt_le_scan_start(&sp, NULL); }
	struct bt_le_adv_param p = BT_LE_ADV_PARAM_INIT(BT_LE_ADV_OPT_USE_IDENTITY, 0xA0, 0xA0, NULL);   /* 100 ms */
	bt_le_ext_adv_create(&p, NULL, &diff);
	struct bt_le_adv_param po = BT_LE_ADV_PARAM_INIT(BT_LE_ADV_OPT_USE_IDENTITY, 0x20, 0x20, NULL);   /* 20 ms : le plus court permis */
	for (int k = 0; k < NORD; k++) if (bt_le_ext_adv_create(&po, NULL, &diff_ordre[k])) diff_ordre[k] = NULL;
	if (ECOUTE_CODEE) {
		struct bt_le_adv_param pl = BT_LE_ADV_PARAM_INIT(BT_LE_ADV_OPT_USE_IDENTITY | BT_LE_ADV_OPT_EXT_ADV | BT_LE_ADV_OPT_CODED, 0x50, 0x50, NULL);   /* 50 ms */
		if (bt_le_ext_adv_create(&pl, NULL, &diff_lp)) diff_lp = NULL;
	}
}
void omni_fenetre(rapport_t *r, rapport_t *lp)
{
	k_spinlock_key_t k = k_spin_lock(&verrou);
	*r = cours[0]; *lp = cours[1];
	memset(cours, 0, sizeof cours);
	k_spin_unlock(&verrou, k);
}

/* Ordres : le tag (firmware 6) n'ouvre qu'une fenetre d'ecoute de 1 a 1,5 ms toutes les 2 s, sa pile ne paie pas plus.
 * Pour qu'un paquet y tombe, l'ordre part aussi sur NORD jeux d'annonce a l'intervalle le plus court permis (20 ms) :
 * un paquet toutes les 6 ms en moyenne sur chaque canal, et l'ordre arrive en 9 a 15 s en moyenne
 * (firmware/essais/essai_tag.c). Le jeu habituel (100 ms) continue : un tag plus ancien n'y voit aucune difference. */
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
	if (!ECOUTE_CODEE && (ordre == ORDRE_LOIN || ordre == ORDRE_PRES)) { lien_printf("K,TAG,%u,%s,echec", tag, NOM_ORDRE[ordre]); return 0; }
	if (od.actif) return -1;
	if (++num_ordre == 0) num_ordre = 1;
	od = (__typeof__(od)){ true, tag, num_ordre, ordre, k_uptime_get() };
	uint8_t ad[31]; int len = ordre_annonce(ad, tag, num_ordre, ordre, g_cfg.cle_ok ? g_cfg.cle : NULL);
	diffuser(ad, len);
	diffuser_ordre(ad, len);
	diffuser_lp(ad, len);
	lien_printf("K,TAG,%u,%s,go", tag, NOM_ORDRE[ordre]);
	return 0;
}
void nid_diffuser(double lat, double lon, float err, uint8_t tag)
{
	uint8_t *a = nd.ad; int i = 0;
	a[i++] = 2; a[i++] = 0x01; a[i++] = 0x06;
	a[i++] = 16; a[i++] = 0xFF; a[i++] = 0xFF; a[i++] = 0xFF; a[i++] = 'F'; a[i++] = 'N'; a[i++] = tag;
	int32_t la = (int32_t)(lat * 1e7), lo = (int32_t)(lon * 1e7); uint16_t e = err > 65000 ? 65000 : (uint16_t)err;
	memcpy(a + i, &la, 4); i += 4; memcpy(a + i, &lo, 4); i += 4; memcpy(a + i, &e, 2); i += 2;
	nd.len = i; nd.actif = true; nd.fin = k_uptime_get() + 15 * 60000;
	if (!od.actif) diffuser(nd.ad, nd.len);
}
/* appele a chaque fenetre : fin d'ordre (60 s), reprise de la diffusion du nid, arret au bout de 15 min */
void ordre_tick(void)
{
	int64_t now = k_uptime_get();
	if (od.actif && now - od.t0 > 60000) {
		od.actif = false;
		lien_printf("K,TAG,%u,%s,echec", od.tag, NOM_ORDRE[od.ordre]);
		if (nd.actif) diffuser(nd.ad, nd.len); else bt_le_ext_adv_stop(diff);
	} else if (!od.actif && nd.actif && now > nd.fin) { nd.actif = false; bt_le_ext_adv_stop(diff); }
	static bool od_avant;
	if (od_avant && !od.actif) { arreter_ordre(); if (diff_lp) bt_le_ext_adv_stop(diff_lp); if (nd.actif) diffuser(nd.ad, nd.len); else bt_le_ext_adv_stop(diff); }
	od_avant = od.actif;
}
