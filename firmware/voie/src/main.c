/* Voie du toit (x 4) : ecoute les tags sur son panneau directif et rend compte au chef par I2C.
 * Fenetres de mesure synchronisees par l'impulsion SYNC du chef ; protocole : docs/protocoles/radio_et_bus.md (section 3).
 * Ecoute : 1M seul (ECOUTE_CODEE a 0, commun/include/ecoute.h) ; le chef choisit le canal, et la voie applique le
 * changement a l'impulsion SYNC suivante, en meme temps que les trois autres.
 * Apres une mise a jour, la nouvelle image n'est gardee qu'une fois prouvee en service avec le chef (garder_image). */
#include <zephyr/kernel.h>
#include <zephyr/dfu/mcuboot.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/hwinfo.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/gap.h>
#include <zephyr/mgmt/mcumgr/transport/smp_bt.h>
#include <app_version.h>
#include <string.h>
#include <stdio.h>
#include <bluetooth/hci_vs_sdc.h>
#include "tag.h"
#include "ecoute.h"

/* 3 : commandes d'ecoute (codee seule / double) ; 4 : canal d'ecoute ; 5 : ecoute 1M seul sans ECOUTE_CODEE, et
 * changements d'ecoute (canal, format) appliques a l'impulsion SYNC */
#define PROTO 5
#define MAX_TAGS 12
#define MAJ_MS (10 * 60 * 1000)

static const struct gpio_dt_spec sync = GPIO_DT_SPEC_GET(DT_NODELABEL(sync), gpios);
static const struct gpio_dt_spec idp[3] = { GPIO_DT_SPEC_GET(DT_NODELABEL(id0), gpios), GPIO_DT_SPEC_GET(DT_NODELABEL(id1), gpios),
					    GPIO_DT_SPEC_GET(DT_NODELABEL(id2), gpios) };
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_NODELABEL(led), gpios);
static const struct device *i2c = DEVICE_DT_GET(DT_NODELABEL(i2c0));
static const struct device *wdt = DEVICE_DT_GET(DT_NODELABEL(wdt0));
static int wdt_canal;
static uint8_t id, cause;

/* ---------- mesures : fenetre en cours et rapports prets (1M et PHY codee) ---------- */
typedef struct { uint8_t tag; int8_t max; int16_t somme; uint8_t n, seq, etat, pile; } mesure_t;
typedef struct { uint8_t n; mesure_t m[MAX_TAGS]; } fenetre_t;
static fenetre_t cours[2], pret[2];
static uint8_t num_fenetre;
static struct k_spinlock verrou;

static void noter(fenetre_t *f, const tag_trame_t *t, int8_t rssi)
{
	mesure_t *m = NULL;
	for (int i = 0; i < f->n; i++) if (f->m[i].tag == t->id) { m = &f->m[i]; break; }
	if (!m) {
		if (f->n < MAX_TAGS) m = &f->m[f->n++];
		else {                                             /* table pleine : remplace le plus faible */
			m = &f->m[0];
			for (int i = 1; i < f->n; i++) if (f->m[i].max < m->max) m = &f->m[i];
			if (rssi <= m->max) return;
		}
		*m = (mesure_t){ .tag = t->id, .max = -128 };
	}
	if (rssi > m->max) m->max = rssi;
	m->somme += rssi; if (m->n < 255) m->n++;
	m->seq = t->seq; m->etat = t->etat; m->pile = t->pile;
}
static void scan_recu(const struct bt_le_scan_recv_info *info, struct net_buf_simple *buf)
{
	tag_trame_t t;
	if (!tag_lire(buf->data, buf->len, &t)) return;
	k_spinlock_key_t k = k_spin_lock(&verrou);
	/* niveau ramene a +8 dBm d'emission (le tag baisse sa puissance quand sa pile faiblit) */
	int v = tag_niveau_norm(info->rssi, t.drap); if (v > 0) v = 0;
	noter(&cours[info->primary_phy == BT_GAP_LE_PHY_CODED ? 1 : 0], &t, (int8_t)v);
	k_spin_unlock(&verrou, k);
}
static struct bt_le_scan_cb scan_cb = { .recv = scan_recu };

/* Ecoute demandee par le chef (commandes du bus) : « loin » (PHY codee seule, avec ECOUTE_CODEE seulement) ou non
 * (commun/include/ecoute.h) ; canal 37 a 39, ou 0 pour les trois canaux d'annonce a tour de role. */
static volatile bool veut_loin;
static volatile uint8_t veut_canal;
/* La meme, telle qu'elle etait a la derniere impulsion SYNC : c'est celle-la que la boucle principale applique. Un
 * ordre recu entre deux impulsions attend donc la suivante, sur les 4 voies. */
static volatile bool top_loin;
static volatile uint8_t top_canal;
static K_SEM_DEFINE(top, 0, 1);

/* ---------- image gardee une fois en service ---------- */
/* Apres une mise a jour, MCUboot demarre la nouvelle image a l'essai : tant qu'elle ne s'est pas validee, il remet
 * l'ancienne au redemarrage suivant. La voie ne se valide donc qu'une fois prouvee en service : ecoute des tags
 * lancee, impulsion SYNC recue, rapport lu par le chef. Une image qui ne sait plus parler au chef reste muette pour
 * lui : il relance les voies (chef/src/secours.h), et l'ancienne image revient. Une image deja gardee, ou programmee
 * au J-Link, n'est pas concernee. */
static bool ecoute_ok, image_gardee;
static volatile bool vu_sync, vu_rapport;
static void ecoute_lancer(void);
static void garder_image(void)
{
	if (image_gardee || !ecoute_ok || !vu_sync || !vu_rapport) return;
	image_gardee = true;
	bt_le_scan_stop();                                       /* radio au repos : l'ecriture en memoire n'attend pas son tour */
	boot_write_img_confirmed();
	ecoute_lancer();
}

static struct gpio_callback sync_cb;
static volatile uint32_t dernier_sync;
static bool chef_la(void) { return k_uptime_get_32() - dernier_sync < 2000; }
static void sur_sync(const struct device *d, struct gpio_callback *cb, uint32_t pins)
{
	k_spinlock_key_t k = k_spin_lock(&verrou);
	pret[0] = cours[0]; pret[1] = cours[1];
	memset(cours, 0, sizeof cours);
	num_fenetre++;
	k_spin_unlock(&verrou, k);
	dernier_sync = k_uptime_get_32();
	top_loin = veut_loin; top_canal = veut_canal;
	vu_sync = true;
	k_sem_give(&top);
}

/* ---------- I2C esclave ---------- */
enum { CMD_INFO = 1, CMD_RAPPORT = 2, CMD_RAPPORT_LP = 3, CMD_MAJ = 0x10, CMD_RAZ = 0x11, CMD_ECOUTE_LOIN = 0x12, CMD_ECOUTE_DOUBLE = 0x13,
       CMD_CANAL_37 = 0x14, CMD_CANAL_38 = 0x15, CMD_CANAL_39 = 0x16, CMD_CANAL_TOUS = 0x17 };
static uint8_t cmd, tx[2 + MAX_TAGS * 7];
/* Le pilote copie la reponse dans son propre tampon (64 octets par defaut) et, si elle n'y tient pas, ne la prepare
 * pas : la voie retient alors l'horloge du bus sans fin, et plus aucune voie n'est lisible. Un rapport de 9 tags ou
 * plus fait 65 octets au moins : le tampon est agrandi dans prj.conf, et la compilation le controle ici. */
BUILD_ASSERT(CONFIG_I2C_NRFX_TWIS_BUF_SIZE >= sizeof tx, "tampon du pilote I2C trop petit pour un rapport complet (prj.conf)");
static volatile bool demande_maj, demande_raz;

static int t_write_requested(struct i2c_target_config *c) { return 0; }
static void t_buf_write_received(struct i2c_target_config *c, uint8_t *b, uint32_t len)
{
	if (!len) return;
	cmd = b[0];
	if (cmd == CMD_MAJ) demande_maj = true;
	if (cmd == CMD_RAZ) demande_raz = true;
	if (cmd == CMD_ECOUTE_LOIN) veut_loin = true;
	if (cmd == CMD_ECOUTE_DOUBLE) veut_loin = false;
	if (cmd >= CMD_CANAL_37 && cmd <= CMD_CANAL_39) veut_canal = 37 + (cmd - CMD_CANAL_37);
	if (cmd == CMD_CANAL_TOUS) veut_canal = 0;
}
static int remplir(uint8_t **b, uint32_t *len)
{
	int n = 0;
	if (cmd == CMD_INFO) {
		uint32_t up = k_uptime_get_32() / 1000;
		tx[0] = APP_VERSION_MAJOR; tx[1] = PROTO; tx[2] = id; tx[3] = cause;
		memcpy(tx + 4, &up, 4); n = 8;
	} else if (cmd == CMD_RAPPORT || cmd == CMD_RAPPORT_LP) {
		if (cmd == CMD_RAPPORT) vu_rapport = true;
		k_spinlock_key_t k = k_spin_lock(&verrou);
		fenetre_t *f = &pret[cmd == CMD_RAPPORT_LP];
		tx[0] = f->n; tx[1] = num_fenetre; n = 2;
		for (int i = 0; i < f->n; i++) {
			mesure_t *m = &f->m[i];
			tx[n++] = m->tag; tx[n++] = (uint8_t)m->max; tx[n++] = (uint8_t)(int8_t)(m->n ? m->somme / m->n : -128);
			tx[n++] = m->n; tx[n++] = m->seq; tx[n++] = m->etat; tx[n++] = m->pile;
		}
		k_spin_unlock(&verrou, k);
	} else { tx[0] = 0; n = 1; }
	*b = tx; *len = n;
	return 0;
}
static int t_buf_read_requested(struct i2c_target_config *c, uint8_t **b, uint32_t *len) { return remplir(b, len); }
static int t_stop(struct i2c_target_config *c) { return 0; }
static const struct i2c_target_callbacks tcb = {
	.write_requested = t_write_requested, .buf_write_received = t_buf_write_received,
	.buf_read_requested = t_buf_read_requested, .stop = t_stop,
};
static struct i2c_target_config tcfg = { .callbacks = &tcb };

/* ---------- ecoute : format et canal ---------- */
static bool fait_loin; static uint8_t fait_canal;            /* derniere demande appliquee (boucle principale) */
static struct bt_le_scan_param sp = { .type = BT_LE_SCAN_TYPE_PASSIVE, .options = ECOUTE_OPTIONS_DEPART, .interval = 0x0060, .window = 0x0060 };
/* Lance l'ecoute avec les options de sp ; si le controleur les refuse, avec celles de depart, puis sans option. Note
 * si l'ecoute tourne (garder_image). */
static void ecoute_lancer(void)
{
	int e = bt_le_scan_start(&sp, NULL);
	if (e) { sp.options = ECOUTE_OPTIONS_DEPART; e = bt_le_scan_start(&sp, NULL); }
	if (e) { sp.options = BT_LE_SCAN_OPT_NONE; e = bt_le_scan_start(&sp, NULL); }
	ecoute_ok = !e;
}
/* Relance l'ecoute dans le format et sur le canal demandes, s'ils ont change. Une demande refusee par le controleur
 * n'est pas retentee tant qu'elle ne change pas (le chef change de canal chaque seconde). */
static void ecoute_appliquer(bool l, uint8_t c)
{
	if (!ECOUTE_CODEE) l = false;                            /* 1M seul : la commande « loin » d'un chef plus ancien est ignoree */
	if (l == fait_loin && c == fait_canal) return;
	fait_loin = l; fait_canal = c;
	bt_le_scan_stop();
	/* canal d'ecoute (commande du controleur Nordic) : les 4 voies sur la meme frequence au meme instant, pour comparer
	 * des niveaux pris sur la meme copie de la trame ; pris en compte au demarrage de l'ecoute */
	sdc_hci_cmd_vs_scan_channel_map_set_t cm;
	ecoute_carte_canaux(c, cm.channel_map);
	hci_vs_sdc_scan_channel_map_set(&cm);
	sp.options = ecoute_options(l);
	ecoute_lancer();
}
/* Attend `ms`. A chaque impulsion SYNC recue pendant ce temps, applique l'ecoute demandee a cet instant : les 4 voies
 * changent ainsi ensemble, a quelques millisecondes pres, et chaque fenetre de mesure se fait sur un seul canal. */
static void attendre(int ms)
{
	int64_t fin = k_uptime_get() + ms;
	for (int64_t reste = ms; reste > 0; reste = fin - k_uptime_get())
		if (k_sem_take(&top, K_MSEC(reste)) == 0) ecoute_appliquer(top_loin, top_canal);
}

/* ---------- mode mise a jour : annonce connectable « VOIE-AV-MAJ » avec le service SMP ---------- */
static const char *NOMS[] = { "VOIE-AV-MAJ", "VOIE-DR-MAJ", "VOIE-AR-MAJ", "VOIE-GA-MAJ" };
static void mode_maj(void)
{
	bt_le_scan_stop();
	char nom[16]; snprintf(nom, sizeof nom, "%s", id < 4 ? NOMS[id] : "VOIE-XX-MAJ");
	bt_set_name(nom);
	static const uint8_t smp_uuid[] = { 0x84, 0xaa, 0x60, 0x74, 0x52, 0x8a, 0x8b, 0x86, 0xd3, 0x4c, 0xb7, 0x1d, 0x1d, 0xdc, 0x53, 0x8d };
	struct bt_data ad[] = { BT_DATA_BYTES(BT_DATA_FLAGS, BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR),
				BT_DATA(BT_DATA_UUID128_ALL, smp_uuid, sizeof smp_uuid) };
	struct bt_data sd[] = { BT_DATA(BT_DATA_NAME_COMPLETE, nom, strlen(nom)) };
	bt_le_adv_start(BT_LE_ADV_CONN_FAST_1, ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));
	int64_t fin = k_uptime_get() + MAJ_MS;
	while (k_uptime_get() < fin) {
		gpio_pin_toggle_dt(&led); wdt_feed(wdt, wdt_canal); k_sleep(K_MSEC(250));
	}
	sys_reboot(SYS_REBOOT_COLD);
}

int main(void)
{
	uint32_t rc = 0;
	if (!hwinfo_get_reset_cause(&rc)) { hwinfo_clear_reset_cause(); }
	/* masque hwinfo sur un octet (protocole du bus) ; le blocage du processeur (bit 8) passe en bit 6, le chef le remet */
	cause = (uint8_t)((rc & 0xBF) | (rc & RESET_CPU_LOCKUP ? 0x40 : 0));

	struct wdt_timeout_cfg wc = { .window = { 0, 4000 }, .flags = WDT_FLAG_RESET_SOC };
	wdt_canal = wdt_install_timeout(wdt, &wc);
	wdt_setup(wdt, WDT_OPT_PAUSE_HALTED_BY_DBG);

	gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);
	for (int i = 0; i < 3; i++) { gpio_pin_configure_dt(&idp[i], GPIO_INPUT); }
	k_sleep(K_MSEC(2));
	id = 0;                                              /* pont soude = 0 (entree a la masse), ouvert = 1 */
	for (int i = 0; i < 3; i++) id |= (gpio_pin_get_dt(&idp[i]) ? 1 : 0) << i;

	gpio_pin_configure_dt(&sync, GPIO_INPUT);
	gpio_pin_interrupt_configure_dt(&sync, GPIO_INT_EDGE_RISING);
	gpio_init_callback(&sync_cb, sur_sync, BIT(sync.pin));
	gpio_add_callback(sync.port, &sync_cb);

	tcfg.address = 0x30 + id;
	i2c_target_register(i2c, &tcfg);

	/* Sans Bluetooth, la voie n'entend rien : le chien de garde la relance (4 s). Une image a l'essai n'est alors pas
	 * validee, et MCUboot remet l'ancienne. */
	if (bt_enable(NULL)) return 0;
	image_gardee = boot_is_img_confirmed();                  /* deja gardee, ou programmee au J-Link : rien a valider */
	bt_le_scan_cb_register(&scan_cb);
	/* ecoute de depart (1M seul sans ECOUTE_CODEE), trois canaux, jusqu'aux ordres du chef */
	ecoute_lancer();

	for (;;) {
		wdt_feed(wdt, wdt_canal);
		garder_image();
		/* plus de chef : ecoute de depart, trois canaux, sans attendre d'impulsion */
		if (!chef_la()) { veut_loin = false; veut_canal = 0; ecoute_appliquer(false, 0); }
		if (demande_raz) { k_sleep(K_MSEC(5)); sys_reboot(SYS_REBOOT_COLD); }
		if (demande_maj) mode_maj();
		/* LED : clignote si des tags sont entendus ; flash lent si le chef n'envoie plus de SYNC */
		bool tags = pret[0].n || pret[1].n;
		bool chef = chef_la();
		gpio_pin_set_dt(&led, tags ? 1 : 0);
		attendre(chef ? 50 : 900);
		gpio_pin_set_dt(&led, chef ? 0 : 1);
		attendre(chef ? 150 : 100);
	}
}
