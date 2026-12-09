/* Commandes recues de l'appli ou de l'ecran (appli/src/proto/toit.ts, cmdToit). Executees dans le fil de la liaison,
 * sous g_verrou pour ne pas croiser la boucle des fenetres. */
#include "chef.h"
#include <zephyr/sys/reboot.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void ligne_c(void)
{
	lien_printf("C,%.0f,%.0f,%.1f,%.1f,%.1f,%.1f,%.1f", (double)g_cfg.fwd, (double)g_cfg.beam, (double)g_cfg.gain[0], (double)g_cfg.gain[1],
		    (double)g_cfg.gain[2], (double)g_cfg.gain[3], (double)g_cfg.vmin);
}
static void ligne_v(void)
{
	lien_printf("V,%s,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u", version_fw(), PROTO_TOIT, g_voie_fw[0], g_voie_fw[1], g_voie_fw[2], g_voie_fw[3],
		    g_cause_rst, (unsigned)(k_uptime_get() / 1000), g_voie_rst[0], g_voie_rst[1], g_voie_rst[2], g_voie_rst[3]);
}
static const char *const ORDRES[] = { [ORDRE_PING] = "ping", [ORDRE_RECH] = "rech", [ORDRE_FIN] = "fin", [ORDRE_OFF] = "off", [ORDRE_LOIN] = "loin", [ORDRE_PRES] = "pres" };

static void executer(char *l)
{
	char *a[6] = { 0 }; int n = 0;
	for (char *p = strtok(l, " "); p && n < 6; p = strtok(NULL, " ")) a[n++] = p;
	if (!n) return;
	const char *c = a[0];
	float x = n > 1 ? strtof(a[1], NULL) : NAN;

	if (!strcmp(c, "cfg")) { ligne_c(); ligne_v(); }
	else if (!strcmp(c, "ver")) ligne_v();
	else if (!strcmp(c, "fwd") && isfinite(x)) { g_cfg.fwd = fmodf(fmodf(x, 360) + 360, 360); cfg_save(); ligne_c(); }
	else if (!strcmp(c, "beam") && x >= 30 && x <= 150) { g_cfg.beam = x; cfg_save(); ligne_c(); }
	else if (!strcmp(c, "gain") && n > 2 && x >= 0 && x < NV) {
		float db = strtof(a[2], NULL);
		if (fabsf(db) > 20) { lien_printf("K,ERR,gain hors limites"); return; }
		g_cfg.gain[(int)x] = db; cfg_save(); ligne_c();
	}
	else if (!strcmp(c, "vmin") && x >= 0 && x <= 30) { g_cfg.vmin = x; cfg_save(); ligne_c(); }
	else if (!strcmp(c, "auto") && x >= 0 && x <= 600) { g_cfg.auto_min = (int)x; cfg_save(); }
	else if (!strcmp(c, "calpos")) calib_pos();
	else if (!strcmp(c, "cal") && n > 1) calib_debut((uint8_t)atoi(a[1]));
	else if (!strcmp(c, "calfin")) calib_fin();
	else if (!strcmp(c, "rot") && isfinite(x)) {
		g_cfg.fwd = fmodf(fmodf(g_cfg.fwd + x, 360) + 360, 360); cfg_save();
		lien_printf("K,ROT,%.0f,%.0f", (double)x, (double)g_cfg.fwd);
	}
	else if (!strcmp(c, "brut")) g_brut = x > 0;
	else if (!strcmp(c, "canal")) {
		/* essai du canal unique : « canal 37 » (38, 39) tient l'omni et les voies sur ce canal jusqu'au redemarrage,
		 * « canal 0 » rend les trois ; « canal » seul dit ou on en est. La reponse part comme un message du toit. */
		uint8_t f = ecoute_canal_fixe(n > 1 ? atoi(a[1]) : -1);
		if (f) lien_printf("K,ERR,ecoute sur le canal %u seul (essai ; jusqu'au redemarrage)", f);
		else lien_printf("K,ERR,ecoute sur les trois canaux");
	}
	else if (!strcmp(c, "pat") && n > 1 && x == 0) { g_cfg.pat_ok = false; cfg_save(); ligne_c(); }   /* retour au modele */
	else if (!strcmp(c, "nid") && n > 4) {
		double la = strtod(a[1], NULL), lo = strtod(a[2], NULL);
		if (fabs(la) > 90 || fabs(lo) > 180) { lien_printf("K,ERR,position invalide"); return; }
		nid_diffuser(la, lo, strtof(a[3], NULL), (uint8_t)atoi(a[4]));
		lien_printf("K,NID");
	}
	else if (!strcmp(c, "maj")) {
		/* l'ecran demande la mise a jour du toit entier : voies en VOIE-xx-MAJ et service SMP du chef ouvert 10 min */
		lien_maj_ouvrir();
		lien_printf("K,MAJ,VOIES,%d", voies_maj());
	}
	else if (!strcmp(c, "ordre") && n > 2) {
		int o = 0;
		for (int i = 1; i < (int)ARRAY_SIZE(ORDRES); i++) if (!strcmp(a[2], ORDRES[i])) o = i;
		if (!o) { lien_printf("K,ERR,ordre inconnu"); return; }
		if (ordre_lancer((uint8_t)atoi(a[1]), o)) lien_printf("K,TAG,%s,%s,occupe", a[1], a[2]);
	}
	else if (!strcmp(c, "reset")) { lien_printf("E,chef,0,%u,redemarrage demande", g_cause_rst); k_msleep(300); sys_reboot(SYS_REBOOT_COLD); }
	else if (!strcmp(c, "off")) { lien_printf("E,chef,0,%u,extinction demandee", g_cause_rst); k_msleep(300); energie_eteindre(); }
	else lien_printf("K,ERR,commande inconnue : %s", c);
}

void lien_commande(const char *ligne)
{
	char l[160]; strncpy(l, ligne, sizeof l - 1); l[sizeof l - 1] = 0;
	if (!strncmp(l, "bn", 2) && (l[2] == ' ' || !l[2])) { boite_relire(l[2] ? strtoll(l + 3, NULL, 10) : 0); return; }   /* long : hors verrou */
	if (!strcmp(l, "calfin")) { calib_fin(); return; }   /* calcul de quelques secondes : hors verrou */
	k_mutex_lock(&g_verrou, K_FOREVER);
	executer(l);
	k_mutex_unlock(&g_verrou);
}
