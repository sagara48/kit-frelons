/* Mode mise a jour sous un nom particulier (SOL-MAJ, NACELLE-MAJ) : jeu d'annonce connectable a part, service SMP
 * enregistre ; redemarrage au bout du delai (la mise a jour, si elle a eu lieu, s'installe a ce moment-la). */
#include "lien.h"
#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/mgmt/mcumgr/transport/smp_bt.h>
#include <zephyr/sys/reboot.h>
#include <string.h>

static struct bt_le_ext_adv *jeu;
static struct k_work_delayable fin;
static bool actif;
static void terminer(struct k_work *w) { sys_reboot(SYS_REBOOT_COLD); }
bool maj_en_cours(void) { return actif; }

int maj_annoncer(const char *nom, int minutes)
{
	static char n[24];
	if (actif) { k_work_reschedule(&fin, K_MINUTES(minutes)); return 0; }
	strncpy(n, nom, sizeof n - 1);
	const struct bt_data ad[] = {
		BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
		BT_DATA(BT_DATA_NAME_COMPLETE, n, strlen(n)),
	};
	const struct bt_data sd[] = { BT_DATA_BYTES(BT_DATA_UUID128_ALL, SMP_BT_SVC_UUID_VAL) };
	smp_bt_register();                                      /* deja enregistre : sans effet */
	struct bt_le_adv_param p = BT_LE_ADV_PARAM_INIT(BT_LE_ADV_OPT_CONN, BT_GAP_ADV_FAST_INT_MIN_2, BT_GAP_ADV_FAST_INT_MAX_2, NULL);
	int e = jeu ? 0 : bt_le_ext_adv_create(&p, NULL, &jeu);
	if (!e) e = bt_le_ext_adv_set_data(jeu, ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));
	if (!e) e = bt_le_ext_adv_start(jeu, BT_LE_EXT_ADV_START_DEFAULT);
	if (e) return e;
	actif = true;
	k_work_init_delayable(&fin, terminer);
	k_work_reschedule(&fin, K_MINUTES(minutes));
	return 0;
}
