/* Commandes de l'appli (appli/src/proto/portatif.ts, cmdPortatif) et lignes JSON envoyees chaque seconde. */
#include "porta.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- etalonnage d'un tag a 1 m ---------- */
static struct { bool actif; uint8_t id; int n; int8_t v[20]; int64_t t0; } et;
static int cmp8(const void *a, const void *b) { return *(const int8_t *)a - *(const int8_t *)b; }
static void etal_fin(void)
{
	et.actif = false;
	int p = 0;
	if (et.n >= 10) { qsort(et.v, et.n, 1, cmp8); p = et.v[et.n / 2]; g_cfg.p1m[et.id] = (int8_t)p; cfg_save(); }
	lien_printf("{\"type\":\"etal\",\"id\":%u,\"p1m\":%d,\"n\":%d}", et.id, p, et.n);
	char m[48]; snprintf(m, sizeof m, p ? "Tag %u : %d dBm a 1 m" : "Etalonnage du tag %u rate", et.id, p);
	ui_message(m, 3000); bip(p ? 2400 : 900, 200);
}
void etal_trame(uint8_t id, float niveau)
{
	if (!et.actif) return;
	if (k_uptime_get() - et.t0 > 30000) { etal_fin(); return; }
	if (id != et.id) return;
	et.v[et.n++] = (int8_t)lrintf(niveau);
	if (et.n == 20) etal_fin();
}

float niveau_dist(float niveau, float p1m)
{
	if (!p1m || niveau < -127) return -1;
	return powf(10, (p1m - niveau) / (10 * g_cfg.nexp));
}

/* ---------- lignes ---------- */
void ligne_ver(void)
{
	/* rfc / lna / att / cmpc : etat des etalonnages, rappele a chaque connexion (appli : services/etalonnages.ts) ;
	 * ecoute (1.9.0) : 0 = 1M seul, 1 = automatique (double et « loin ») */
	lien_printf("{\"type\":\"ver\",\"fw\":\"%s\",\"proto\":%d,\"rst\":%u,\"up\":%u,\"rfc\":%d,\"lna\":%d,\"att\":%d,\"cmpc\":%d,\"ecoute\":%d}", version_fw(), PROTO_PORTATIF,
		    g_cause_rst, (unsigned)(k_uptime_get() / 1000), g_cfg.rf_ok, (int)lrintf(g_cfg.rf_gain[0]), (int)lrintf(g_cfg.rf_gain[2]), g_cfg.mag_ok, g_cfg.ecoute);
}
void ligne_st(void)
{
	tagv_t *t = g_cfg.tag >= 0 ? tag_trouver(g_cfg.tag) : NULL;
	bool f = gps_frais();
	lien_printf("{\"type\":\"st\",\"tag\":%d,\"rssi\":%d,\"raw\":%d,\"trend\":%.1f,\"age\":%.1f,\"hdg\":%d,\"fix\":%d,\"lat\":%.7f,\"lon\":%.7f,"
		    "\"sats\":%d,\"bat\":%d,\"lna\":%u,\"etat\":%u,\"poche\":%d,\"cmp\":%u,\"prec\":%u,\"cours\":%u}",
		    g_cfg.tag, t ? (int)lrintf(t->lisse) : -128, t ? t->brut : -128, (double)(t ? t->tendance : 0), (double)(t ? fminf(tag_age(t), 999) : 999),
		    g_cap < 0 ? -1 : (int)g_cap, f, f ? g_gps.lat : 0, f ? g_gps.lon : 0, g_gps.sats, g_bat, g_voie, t ? t->etat : 0, g_poche, g_cmp, t ? t->prec : 0, t ? t->cours : 0);
	/* autres tags entendus depuis 5 s ; tags poses sur le chargeur */
	for (int i = 0; i < NT; i++) {
		tagv_t *o = &g_tags[i];
		if (!o->vu) continue;
		float age = tag_age(o);
		if (o->id != g_cfg.tag && age < 5)
			lien_printf("{\"type\":\"tag\",\"id\":%u,\"rssi\":%d,\"age\":%.1f,\"lat\":%.7f,\"lon\":%.7f,\"etat\":%u}", o->id, (int)lrintf(o->lisse),
				    (double)age, f ? g_gps.lat : 0, f ? g_gps.lon : 0, o->etat);
		if (o->chg_annonce && lien_connecte()) {
			o->chg_annonce = false;
			lien_printf("{\"type\":\"chg\",\"tag\":%u,\"batt\":%d,\"fw\":%u,\"rssi\":%d,\"utc\":%lld}", o->id, tag_pile_pct(o->pile), o->drap >> 4,
				    o->brut, gps_utc() - (int64_t)age);
		}
	}
}
static void ligne_voit(void)
{
	if (g_cfg.voit_lat == 0) return;
	lien_printf("{\"type\":\"voit\",\"lat\":%.7f,\"lon\":%.7f,\"utc\":%u}", g_cfg.voit_lat, g_cfg.voit_lon, g_cfg.voit_utc);
}
void voiture_ici(void)
{
	if (!gps_frais()) { ui_message("Voiture : pas de position GPS", 2000); return; }
	g_cfg.voit_lat = g_gps.lat; g_cfg.voit_lon = g_gps.lon; g_cfg.voit_utc = (uint32_t)gps_utc(); cfg_save();
	ui_message("Voiture notee ici", 1500); bip(2400, 100);
	ligne_voit();                                             /* l'appli la garde (services/voiture.ts) */
}

void voiture_auto(void)
{
	g_cfg.voit_lat = g_gps.lat; g_cfg.voit_lon = g_gps.lon; g_cfg.voit_utc = (uint32_t)gps_utc(); cfg_save();
	ui_message("Voiture notee ici\n(toit entendu tout pres)", 1500);
	ligne_voit();
}

void annoncer_connexion(void)
{
	k_mutex_lock(&g_verrou, K_FOREVER);
	ligne_ver();
	ligne_voit();
	k_mutex_unlock(&g_verrou);
	tour_renvoyer();
	pas_renvoyer();
}

/* ---------- commandes ---------- */
static void executer(char *l)
{
	char *a[5] = { 0 }; int n = 0;
	char *reste = NULL;
	for (char *p = strtok_r(l, " ", &reste); p && n < 4; p = strtok_r(NULL, " ", &reste)) a[n++] = p;
	if (!n) return;
	const char *c = a[0];
	int x = n > 1 ? atoi(a[1]) : 0;

	if (!strcmp(c, "tag") && n > 1) { int a2 = x >= 0 && x < 256 ? x : -1; if (a2 != g_cfg.tag) mini_effacer(); g_cfg.tag = a2; cfg_save(); est_raz(); }
	else if (!strcmp(c, "son")) { g_cfg.son = x; cfg_save(); }
	else if (!strcmp(c, "lna") && n > 1) {
		static const char *M[] = { "auto", "on", "off", "att" };
		for (int i = 0; i < 4; i++) if (!strcmp(a[1], M[i])) rf_mode(i);
	}
	else if (!strcmp(c, "rfcal")) rfcal_debut();
	else if (!strcmp(c, "cmpcal")) cmpcal_debut();
	else if (!strcmp(c, "gps") && n > 1) { g_cfg.gps_ext = !strcmp(a[1], "ext"); gps_antenne(g_cfg.gps_ext); cfg_save(); }
	else if (!strcmp(c, "enroll")) {
		/* le tag le plus fort entendu depuis 3 s devient le tag suivi */
		tagv_t *b = NULL;
		for (int i = 0; i < NT; i++) if (g_tags[i].vu && tag_age(&g_tags[i]) < 3 && (!b || g_tags[i].lisse > b->lisse)) b = &g_tags[i];
		if (!b) { ui_message("Aucun tag entendu", 2000); return; }
		g_cfg.tag = b->id; cfg_save(); est_raz();
		char m[32]; snprintf(m, sizeof m, "Tag %u suivi", b->id); ui_message(m, 2000); bip(2400, 100);
	}
	else if (!strcmp(c, "sweep")) tour_debut();
	else if (!strcmp(c, "ant") && n > 1) antenne_choisir(!strcmp(a[1], "parabole") || x == 1);
	else if (!strcmp(c, "ecoute") && n > 1) {
		/* ecoute des tags : « 1m » (1M seul, par defaut) ou « auto » (double et « loin », pour des tags a PHY codee) */
		if (!strcmp(a[1], "auto")) ecoute_choisir(1); else if (!strcmp(a[1], "1m")) ecoute_choisir(0);
		ligne_ver();
	}
	else if (!strcmp(c, "carte")) g_page = PAGE_CARTE;
	else if (!strcmp(c, "voit") && n > 2) { g_cfg.voit_lat = strtod(a[1], NULL); g_cfg.voit_lon = strtod(a[2], NULL); g_cfg.voit_utc = (uint32_t)gps_utc(); cfg_save(); }
	else if (!strcmp(c, "retour")) {
		if (g_cfg.voit_lat == 0) { ui_message("Voiture inconnue", 1500); return; }
		cible_poser(g_cfg.voit_lat, g_cfg.voit_lon, "VOITURE"); g_page = PAGE_NAV;
	}
	else if (!strcmp(c, "carteclr")) mini_effacer();     /* efface la mini-carte (les points a renvoyer restent) */
	else if (!strcmp(c, "fix")) tour_fixer();
	else if (!strcmp(c, "clr")) tour_effacer();
	else if (!strcmp(c, "off")) eteindre();
	else if (!strcmp(c, "ver")) ligne_ver();
	else if (!strcmp(c, "cible") && n > 1) {
		if (!strcmp(a[1], "off")) { cible_off(); return; }
		if (n < 3) return;
		double la = strtod(a[1], NULL), lo = strtod(a[2], NULL);
		if (fabs(la) > 90 || fabs(lo) > 180) return;
		cible_poser(la, lo, n > 3 ? a[3] + 0 : "point");
		if (n > 3 && reste && *reste) {                         /* nom avec espaces : on recolle la fin */
			char nom[20]; snprintf(nom, sizeof nom, "%s %s", a[3], reste); strncpy(g_cible_nom, nom, sizeof g_cible_nom - 1);
		}
		g_page = PAGE_NAV;
	}
	else if (!strcmp(c, "poche")) poche(x);
	else if (!strcmp(c, "etal") && n > 1) {
		et = (__typeof__(et)){ .actif = true, .id = (uint8_t)x, .t0 = k_uptime_get() };
		ui_message("Etalonnage : tag a 1 m\ndevant l'antenne", 3000);
	}
	else if (!strcmp(c, "p1m") && n > 2) { int v = atoi(a[2]); if (x >= 0 && x < 256 && v > -100 && v < 0) { g_cfg.p1m[x] = (int8_t)v; cfg_save(); } }
	else if (!strcmp(c, "est") && n > 1 && !strcmp(a[1], "raz")) est_raz();
	else if (!strcmp(c, "nexp") && n > 1) { float v = strtof(a[1], NULL); if (v >= 1.5f && v <= 5) { g_cfg.nexp = v; cfg_save(); } }
	else if (!strcmp(c, "brut")) g_brut = x;
	else if (!strcmp(c, "ordre") && n > 2) {
		static const char *O[] = { "", "ping", "rech", "fin", "off", "loin", "pres" };
		int o = 0; for (int i = 1; i < 7; i++) if (!strcmp(a[2], O[i])) o = i;
		if (!o) return;
		if (ordre_lancer((uint8_t)x, o)) lien_printf("{\"type\":\"ordre\",\"tag\":%d,\"ordre\":\"%s\",\"res\":\"occupe\"}", x, a[2]);
	}
}

void commande(const char *ligne)
{
	char l[160]; strncpy(l, ligne, sizeof l - 1); l[sizeof l - 1] = 0;
	k_mutex_lock(&g_verrou, K_FOREVER);
	executer(l);
	k_mutex_unlock(&g_verrou);
}
