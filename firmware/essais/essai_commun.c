/* Essais du code commun : SHA-256 / HMAC (vecteurs de reference), annonces des tags, ordres signes, trames LoRa,
 * et simulation de la liaison nacelle -> SOL avec pertes et coupure (rattrapage complet attendu). */
#include "essai.h"
#include <math.h>
#include <string.h>
#include "sha256.h"
#include "tag.h"
#include "air.h"
int64_t essai_ms;

static void hex(const uint8_t *b, int n, char *o) { for (int i = 0; i < n; i++) sprintf(o + 2 * i, "%02x", b[i]); }

static void essai_sha(void)
{
	uint8_t h[32]; char x[65];
	fr_sha256((const uint8_t *)"abc", 3, h); hex(h, 32, x);
	VERIF(!strcmp(x, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"), "SHA-256(abc) = %s", x);
	fr_hmac_sha256((const uint8_t *)"Jefe", 4, (const uint8_t *)"what do ya want for nothing?", 28, h); hex(h, 32, x);
	VERIF(!strcmp(x, "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843"), "HMAC RFC 4231 n2 = %s", x);
	/* cle longue (> 64 octets) : RFC 4231 n6 */
	uint8_t k[131]; memset(k, 0xaa, sizeof k);
	const char *m = "Test Using Larger Than Block-Size Key - Hash Key First";
	fr_hmac_sha256(k, sizeof k, (const uint8_t *)m, strlen(m), h); hex(h, 32, x);
	VERIF(!strcmp(x, "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54"), "HMAC RFC 4231 n6 = %s", x);
}

static void essai_tags(void)
{
	/* annonce telle que le tag la construit : FFFF 'F' 'R' 2 id seq pile etat ack drap */
	uint8_t ad[] = { 12, 0xFF, 0xFF, 0xFF, 'F', 'R', 2, 17, 200, 95, 0x80 | 62, 9, 0x21 };
	tag_trame_t t;
	VERIF(tag_lire(ad, sizeof ad, &t), "annonce de tag non reconnue");
	VERIF(t.id == 17 && t.seq == 200 && t.pile == 95 && t.etat == (0x80 | 62) && t.ack == 9 && t.drap == 0x21, "champs du tag faux");
	VERIF(tag_pile_mv(t.pile) == 2950 && tag_pile_pct(t.pile) == 90, "pile %d mV %d %%", tag_pile_mv(t.pile), tag_pile_pct(t.pile));
	ad[6] = 1; VERIF(!tag_lire(ad, sizeof ad, &t), "ancien format accepte");
	ad[6] = 2; ad[7] = 0; VERIF(!tag_lire(ad, sizeof ad, &t), "tag 0 accepte");
	VERIF(t.prec == 0 && t.cours == 0, "chrono invente pour un tag sans chrono");
	{
		uint8_t a5[] = { 14, 0xFF, 0xFF, 0xFF, 'F', 'R', 2, 17, 201, 95, 62, 9, 0x50, 55, 171 };   /* tag firmware 5 : 2 octets de plus */
		tag_trame_t t5;
		VERIF(tag_lire(a5, sizeof a5, &t5) && t5.id == 17 && t5.prec == 55 && t5.cours == 171 && tag_duree_s(t5.cours) == 360, "chrono du tag non lu");
	}
	uint8_t court[] = { 6, 0xFF, 0xFF, 0xFF, 'F', 'R', 2 };
	VERIF(!tag_lire(court, sizeof court, &t), "annonce tronquee acceptee");

	/* ordres : signe avec la cle du kit, refuse avec une autre cle, non signe accepte par un tag sans cle */
	uint8_t cle[32], autre[32], o[31]; uint8_t tg, num, ord;
	fr_sha256((const uint8_t *)"frelons-kit:ABC123", 18, cle); fr_sha256((const uint8_t *)"frelons-kit:XYZ", 15, autre);
	int n = ordre_annonce(o, 42, 7, ORDRE_OFF, cle);
	VERIF(n <= 31, "annonce d'ordre trop longue (%d)", n);
	VERIF(ordre_lire(o, n, &tg, &num, &ord, cle) && tg == 42 && num == 7 && ord == ORDRE_OFF, "ordre signe refuse");
	VERIF(!ordre_lire(o, n, &tg, &num, &ord, autre), "ordre accepte avec une autre cle");
	o[n - 5] ^= 1; VERIF(!ordre_lire(o, n, &tg, &num, &ord, cle), "ordre modifie accepte");
	n = ordre_annonce(o, 42, 8, ORDRE_PING, NULL);
	VERIF(ordre_lire(o, n, &tg, &num, &ord, NULL) && num == 8, "ordre non signe refuse par un tag sans cle");
	VERIF(!ordre_lire(o, n, &tg, &num, &ord, cle), "ordre non signe accepte par un tag avec cle");
	VERIF(!tag_lire(o, n, &t), "un ordre est pris pour une annonce de tag");
}

static void essai_trames_lora(void)
{
	air_trame_t f = { .type = AIR_TRAME, .sess = 9, .seq = 65535, .plus_ancien = 64512, .lat = 450483716, .lon = 38839642, .alt_cm = 61234,
			  .drap = AIR_FIX | AIR_BALISE, .sats = 11, .batt = 87, .n = 3, .t = { { 7, -61, 4 }, { 12, -95, 1 }, { 250, -128, 255 } } };
	uint8_t b[64]; air_trame_t g;
	int n = air_ecrire(&f, b);
	VERIF(n == 23 + 9, "taille %d", n);
	VERIF(!air_lire(b, n, &g) && !memcmp(&f.t, &g.t, sizeof f.t[0] * 3) && g.seq == f.seq && g.lat == f.lat && g.lon == f.lon && g.alt_cm == f.alt_cm
	      && g.drap == f.drap && g.plus_ancien == f.plus_ancien && g.sess == 9 && g.batt == 87, "aller-retour de la trame");
	VERIF(air_lire(b, n - 1, &g), "trame tronquee acceptee");
	air_acq_t a = { 3, 100, 140, 0x8000000000000001ULL, -7 }, c;
	n = air_ecrire_acq(&a, b);
	VERIF(n == 16 && !air_lire_acq(b, n, &c) && c.cont == 100 && c.dernier == 140 && c.masque == a.masque && c.sess == 3 && c.snr == -7, "aller-retour de l'accuse");
	VERIF(air_lire(b, n, &g), "un accuse est pris pour une trame");
}

/* Simulation de la liaison : la nacelle emet toutes les 500 ms, le SOL accuse ; pertes aleatoires dans les deux sens,
 * puis une coupure de 60 s (drone derriere une colline) et une de 10 min (plus longue que la memoire de la nacelle). */
#define NR 1024
/* temps d'emission : tags par trame, compte tenu ou non (comme avant), et resultat : la plus forte part du temps emise
 * sur une minute glissante, le nombre de trames rejouees */
static int sim_tags; static bool sim_sans_compte; static double sim_part_max; static int sim_rejeux;
static int simuler(double perte, int coupure_debut, int coupure_duree, int ncycles, int *recues, int *doublons, int *attendues, uint32_t graine)
{
	static air_trame_t R[NR]; static int64_t rejoue[NR]; static uint8_t vu[65536]; static uint32_t emis[120];
	air_suivi_t sol = { 0 }; air_acq_t acq = { 0 }; bool acq_ok = false;
	memset(vu, 0, sizeof vu); memset(emis, 0, sizeof emis); *recues = *doublons = 0; sim_part_max = 0; sim_rejeux = 0;
	uint32_t s = graine; uint16_t seq = 0; int64_t t = 0;
	air_compte_t compte; air_compte_init(&compte, t);
	uint32_t duree = air_duree_us(23 + 3 * sim_tags, AIR_SF_RAPIDE); uint64_t minute = 0;
	for (int c = 0; c < ncycles; c++, seq++, t += 500) {
		bool coupe = c >= coupure_debut && c < coupure_debut + coupure_duree;
		air_trame_t f = { .type = AIR_TRAME, .sess = 5, .seq = seq, .plus_ancien = c >= NR - 1 ? (uint16_t)(seq - (NR - 1)) : 0 };
		R[seq % NR] = f; rejoue[seq % NR] = -100000; vu[seq] = 0;   /* nouveau tour de numerotation */
		air_trame_t envois[3]; int ne = 0; envois[ne++] = f;
		minute -= emis[c % 120]; emis[c % 120] = duree;
		/* trame courante : elle part toujours */
		air_compte_temps(&compte, t); air_compte_prendre(&compte, duree);
		bool passe = !coupe && alea01(&s) > perte;
		if (passe) {
			if (air_suivi_noter(&sol, &f)) { if (vu[f.seq]++) (*doublons)++; else (*recues)++; }
			air_acq_t a; air_suivi_acq(&sol, &a);
			if (alea01(&s) > perte) { acq = a; acq_ok = true; }
		}
		/* rejeux (2 au plus) */
		if (acq_ok) {
			uint16_t m[65]; int nm = air_manquantes(&acq, seq, m, 65), fait = 0;
			for (int i = 0; i < nm && fait < 2; i++) {
				uint16_t q = m[i];
				if ((uint16_t)(seq - q) > NR - 1 || R[q % NR].seq != q || t - rejoue[q % NR] < 3000) continue;
				if (!sim_sans_compte && !air_compte_couvre(&compte, duree)) break;   /* temps d'emission epuise */
				air_compte_prendre(&compte, duree); emis[c % 120] += duree; sim_rejeux++;
				air_trame_t r = R[q % NR]; r.type = AIR_RATTRAP; rejoue[q % NR] = t; fait++;
				if (!coupe && alea01(&s) > perte && air_suivi_noter(&sol, &r)) { if (vu[r.seq]++) (*doublons)++; else (*recues)++; }
			}
		}
		(void)envois; (void)ne;
		minute += emis[c % 120];
		if (c >= 119 && minute / 60e6 > sim_part_max) sim_part_max = minute / 60e6;
	}
	/* trames qu'on pouvait encore recuperer : toutes sauf celles sorties de la memoire de la nacelle pendant la coupure */
	int perdues_memoire = coupure_duree > NR - 1 ? coupure_duree - (NR - 1) : 0;
	*attendues = ncycles - perdues_memoire;
	return 0;
}
static void essai_liaison(void)
{
	int r, d, a;
	simuler(0.0, 1 << 30, 0, 2000, &r, &d, &a, 1);
	VERIF(r == 2000 && d == 0, "liaison parfaite : %d recues, %d doublons", r, d);
	simuler(0.15, 1 << 30, 0, 3000, &r, &d, &a, 2);
	VERIF(d == 0 && r >= 2998, "15 %% de pertes : %d / 3000 recues, %d doublons", r, d);
	simuler(0.10, 600, 120, 3000, &r, &d, &a, 3);              /* coupure de 60 s */
	VERIF(d == 0 && r >= a - 2, "coupure de 60 s : %d / %d recues, %d doublons", r, a, d);
	simuler(0.05, 600, 1200, 4000, &r, &d, &a, 4);             /* coupure de 10 min : la memoire de la nacelle deborde */
	VERIF(d == 0 && r >= a - 2 && r <= a, "coupure de 10 min : %d / %d recues, %d doublons", r, a, d);
	simuler(0.30, 1 << 30, 0, 70000, &r, &d, &a, 5);           /* plus de 65536 trames : le numero fait le tour */
	VERIF(d == 0 && r >= 69998, "numero qui fait le tour, 30 %% de pertes : %d / 70000 recues, %d doublons", r, d);
	printf("  liaison LoRa simulee : rattrapage verifie (pertes, coupures de 1 et 10 min, numero qui fait le tour)\n");
}

/* Temps d'emission de la nacelle : duree des trames, et compte qui borne les trames rejouees a 10 % du temps */
static void essai_temps_emission(void)
{
	/* durees calculees a la main d'apres la fiche du SX1262 (500 kHz, CR 4/5, preambule de 8, en-tete explicite, CRC) */
	VERIF(air_duree_us(23, 7) == 15424 && air_duree_us(47, 7) == 23104, "trames en SF7 : %u et %u us (15,4 et 23,1 ms attendus)", air_duree_us(23, 7), air_duree_us(47, 7));
	VERIF(air_duree_us(47, 9) == 77056 && air_duree_us(16, 7) == 12864 && air_duree_us(16, 9) == 41216, "trame en SF9 %u us, accuses %u et %u us", air_duree_us(47, 9), air_duree_us(16, 7), air_duree_us(16, 9));
	/* la trame courante seule : 5 % au plus, dans les deux modes */
	VERIF(air_duree_us(47, 7) < 500 * 50 && air_duree_us(47, 9) < 2000 * 50, "la trame courante depasse 5 %% du temps");
	/* le compte : plein au depart, 95 us par ms, un quart de seconde au plus */
	air_compte_t c; air_compte_init(&c, 1000);
	VERIF(air_compte_couvre(&c, 250000) && !air_compte_couvre(&c, 250001), "compte au depart : %d us", c.us);
	air_compte_prendre(&c, 200000); air_compte_temps(&c, 2000);
	VERIF(c.us == 145000, "apres 0,2 s d'emission et 1 s d'attente : %d us (145000 attendus)", c.us);
	air_compte_temps(&c, 1500); VERIF(c.us == 145000, "le temps ne recule pas");
	air_compte_temps(&c, 3600000LL * 24 * 60); VERIF(c.us == AIR_COMPTE_MAX_US, "apres 60 jours : %d us", c.us);
	for (int i = 0; i < 100; i++) air_compte_prendre(&c, 77000);
	VERIF(c.us == -AIR_COMPTE_MAX_US && !air_compte_couvre(&c, 1), "compte borne en bas : %d us", c.us);
	/* Coupure de 60 s puis rattrapage, 8 tags par trame (23 ms). Sans compte, deux rejeux par cycle : 13 % du temps.
	 * Avec : moins de 10 %, et toutes les trames arrivent quand meme (la nacelle rejoue aussi pendant la coupure, sans
	 * savoir que rien ne passe : ces rejeux-la sont perdus dans les deux cas). */
	int r, d, a;
	sim_tags = 8; sim_sans_compte = true;
	simuler(0.0, 600, 120, 3000, &r, &d, &a, 3);
	double sans = sim_part_max; int rejeux_sans = sim_rejeux;
	sim_sans_compte = false;
	simuler(0.0, 600, 120, 3000, &r, &d, &a, 3);
	printf("  nacelle, 8 tags par trame, rattrapage apres 60 s de coupure : %.1f %% du temps d'emission sur une minute sans compte, %.1f %% avec\n", 100 * sans, 100 * sim_part_max);
	VERIF(sans > 0.11, "sans compte : %.1f %% (plus de 11 %% attendus)", 100 * sans);
	VERIF(sim_part_max < 0.10, "avec le compte : %.2f %% du temps d'emission sur une minute", 100 * sim_part_max);
	VERIF(r == a && d == 0 && sim_rejeux < rejeux_sans, "avec le compte : %d / %d trames recues, %d rejouees (%d sans compte)", r, a, sim_rejeux, rejeux_sans);
	/* pertes et longue coupure, 8 tags : jamais plus de 10 % */
	simuler(0.15, 600, 1200, 6000, &r, &d, &a, 7);
	VERIF(sim_part_max < 0.10 && d == 0, "8 tags, 15 %% de pertes, coupure de 10 min : %.2f %% du temps, %d doublons", 100 * sim_part_max, d);
	/* sans tag (trames de 15 ms), le compte ne retient rien : deux rejeux par cycle font 9,3 % */
	sim_tags = 0; sim_sans_compte = true;
	simuler(0.0, 600, 120, 3000, &r, &d, &a, 3); rejeux_sans = sim_rejeux; sans = sim_part_max;
	sim_sans_compte = false;
	simuler(0.0, 600, 120, 3000, &r, &d, &a, 3);
	VERIF(sim_rejeux == rejeux_sans && sim_part_max == sans && sim_part_max < 0.095 && r == a, "sans tag : %.2f %% du temps, %d rejeux (%d sans compte)", 100 * sim_part_max, sim_rejeux, rejeux_sans);
}

/* mode longue portee (SF9) au milieu : une trame tous les 4 numeros, drapeau AIR_LENT ; pertes 20 % ;
 * toutes les trames emises doivent arriver une fois, et le suivi ne doit pas rester bloque sur les numeros jamais emis */
static void essai_lent(void)
{
	static air_trame_t R[NR]; static int64_t rejoue[NR]; static uint8_t vu[65536]; static bool emise[65536];
	memset(vu, 0, sizeof vu); memset(emise, 0, sizeof emise);
	air_suivi_t sol = { 0 }; air_acq_t acq = { 0 }; bool acq_ok = false;
	uint32_t s = 9; uint16_t seq = 0; int64_t t = 0; int emises = 0, recues = 0, doublons = 0;
	for (int c = 0; c < 2500; c++) {
		bool lent = c >= 500 && c < 1300, fin = c >= 2300;  /* fin : liaison parfaite pour tout rattraper */
		double perte = fin ? 0 : 0.2;
		air_trame_t f = { .type = AIR_TRAME, .sess = 3, .seq = seq, .drap = lent ? AIR_LENT : 0, .plus_ancien = emises >= NR - 1 ? (uint16_t)(seq - (NR - 1)) : 0 };
		R[seq % NR] = f; rejoue[seq % NR] = -100000; emise[seq] = true; emises++;
		if (alea01(&s) > perte) {
			if (air_suivi_noter(&sol, &f)) { if (vu[f.seq]++) doublons++; else recues++; }
			air_acq_t a; air_suivi_acq(&sol, &a);
			if (alea01(&s) > perte) { acq = a; acq_ok = true; }
		}
		if (acq_ok) {
			uint16_t m[65]; int nm = air_manquantes(&acq, seq, m, 65), fait = 0;
			for (int i = 0; i < nm && fait < (lent ? 1 : 2); i++) {
				uint16_t q = m[i];
				if ((uint16_t)(seq - q) > NR - 1 || R[q % NR].seq != q || !emise[q] || t - rejoue[q % NR] < 3000) continue;
				air_trame_t r = R[q % NR]; r.type = AIR_RATTRAP; rejoue[q % NR] = t; fait++;
				if (alea01(&s) > perte && air_suivi_noter(&sol, &r)) { if (vu[r.seq]++) doublons++; else recues++; }
			}
		}
		bool suivant_lent = c + 1 >= 500 && c + 1 < 1300;      /* comme la nacelle : l'ecart suit le mode de la trame suivante */
		seq += suivant_lent ? 4 : 1; t += lent ? 2000 : 500;
	}
	printf("  mode longue portee : %d / %d trames emises recues, %d doublons, suivi %s\n", recues, emises, doublons, sol.cont == sol.dernier ? "a jour" : "bloque");
	VERIF(doublons == 0 && recues == emises, "SF9 : %d / %d recues, %d doublons", recues, emises, doublons);
	VERIF(sol.cont == sol.dernier, "suivi bloque (cont %u, dernier %u)", sol.cont, sol.dernier);
}

/* ecoute « loin » : PHY codee seule quand plus rien n'arrive en 1M, retour sur trame forte ou au bout de 60 s
 * (essai compile avec ECOUTE_CODEE=1 ; le reglage par defaut des firmwares, 1M seul, est verifie dans essai_tag.c) */
#include "ecoute.h"
static void essai_ecoute(void)
{
	ecoute_t e; uint32_t t = 4000000000u;                    /* pres du retour a zero du compteur 32 bits */
	ecoute_init(&e, t);
	int chg = 0;
	/* canal impose sur le toit : 37, 38, 39, 37... ; carte des canaux du controleur (bits 37 a 39 dans le dernier octet) */
	VERIF(ecoute_canal_suivant(0) == 37 && ecoute_canal_suivant(37) == 38 && ecoute_canal_suivant(38) == 39 && ecoute_canal_suivant(39) == 37
	      && ecoute_canal_suivant(200) == 37, "suite des canaux");
	VERIF(ecoute_canal_a_prendre(0, 37) == 38 && ecoute_canal_a_prendre(0, 39) == 37 && ecoute_canal_a_prendre(38, 37) == 38 && ecoute_canal_a_prendre(38, 38) == 38
	      && ecoute_canal_a_prendre(39, 0) == 39 && ecoute_canal_a_prendre(12, 38) == 39 && ecoute_canal_a_prendre(40, 39) == 37, "canal fixe (essai du canal unique)");
	uint8_t c[5];
	ecoute_carte_canaux(37, c); VERIF(c[0] == 0xFF && c[3] == 0xFF && c[4] == 0x3F, "carte du canal 37 : %02x", c[4]);
	ecoute_carte_canaux(38, c); VERIF(c[4] == 0x5F, "carte du canal 38 : %02x", c[4]);
	ecoute_carte_canaux(39, c); VERIF(c[4] == 0x9F, "carte du canal 39 : %02x", c[4]);
	ecoute_carte_canaux(0, c); VERIF(c[4] == 0xFF, "carte des trois canaux : %02x", c[4]);
	ecoute_carte_canaux(12, c); VERIF(c[4] == 0xFF, "canal hors annonce : %02x", c[4]);

	for (int i = 0; i < 90; i++) { t += 100; ecoute_trame(&e, false, -80, t); chg += ecoute_tick(&e, t); }      /* 9 s de 1M */
	VERIF(!e.loin && chg == 0, "ecoute loin avec du 1M");
	for (int i = 0; i < 99; i++) { t += 100; if (i % 10 == 0) ecoute_trame(&e, true, -97, t); chg += ecoute_tick(&e, t); }
	VERIF(!e.loin, "ecoute loin avant 10 s sans 1M");
	t += 200; chg += ecoute_tick(&e, t);
	VERIF(e.loin && chg == 1, "pas d'ecoute loin apres 10 s sans 1M");
	for (int i = 0; i < 300; i++) { t += 100; if (i % 10 == 0) ecoute_trame(&e, true, -96, t); chg += ecoute_tick(&e, t); }   /* 30 s, trames faibles */
	VERIF(e.loin && chg == 1, "ecoute loin quittee sans raison");
	ecoute_trame(&e, true, -80, t); t += 100; chg += ecoute_tick(&e, t);                                          /* trame codee forte : tag pres */
	VERIF(!e.loin && chg == 2, "trame forte : pas de retour a l'ecoute double");
	for (int i = 0; i < 95; i++) { t += 100; chg += ecoute_tick(&e, t); }
	VERIF(!e.loin, "ecoute double tenue moins de 10 s");
	for (int i = 0; i < 10; i++) { t += 100; chg += ecoute_tick(&e, t); }
	VERIF(e.loin && chg == 3, "retour a l'ecoute loin");
	for (int i = 0; i < 585; i++) { t += 100; chg += ecoute_tick(&e, t); }
	VERIF(e.loin, "ecoute loin quittee avant 60 s");
	for (int i = 0; i < 20; i++) { t += 100; chg += ecoute_tick(&e, t); }
	VERIF(!e.loin && chg == 4, "pas de retour periodique a l'ecoute double (tags sans trame codee)");
}

/* ---------- envoi par paquets a deux connexions (commun/include/envoi.h, utilise par lien.c) ----------
 * Une file de lignes part vers deux connexions dont les tampons sont pleins par moments, chacune a son rythme ; la
 * seconde part et revient avec une autre taille de paquet ; des lignes s'ajoutent pendant les essais.
 * Chaque connexion doit recevoir la suite exacte de la file : ni octet en double, ni trou, ni paquet trop grand. */
#include "envoi.h"
#define FLUX 60000
static struct {
	uint8_t flux[FLUX]; int ecrit, tete;                     /* file : octets [tete, ecrit) */
	bool present[2]; int taille[2], refus[2];                /* refus : chances sur 1000 que les tampons soient pleins */
	int attendu[2]; long recus[2], doubles[2], trous[2], faux[2];
	uint32_t g;
} S;
static bool s_recoit(int i, void *u) { (void)u; return S.present[i]; }
static int s_taille(int i, void *u) { (void)u; return S.taille[i]; }
static int s_envoyer(int i, const uint8_t *b, int n, void *u)
{
	(void)u;
	if ((int)(alea01(&S.g) * 1000) < S.refus[i]) return -ENOMEM;
	/* le paquet commence toujours a la tete de la file : ce doit etre la suite de ce que la connexion a deja recu */
	if (S.attendu[i] >= 0 && S.tete < S.attendu[i]) S.doubles[i] += S.attendu[i] - S.tete;
	if (S.attendu[i] >= 0 && S.tete > S.attendu[i]) S.trous[i] += S.tete - S.attendu[i];
	if (n > S.taille[i] || S.tete + n > S.ecrit || memcmp(b, S.flux + S.tete, n)) S.faux[i]++;
	S.attendu[i] = S.tete + n; S.recus[i] += n;
	return 0;
}
static int s_regarder(uint8_t *b, int max, void *u)
{
	(void)u;
	int n = S.ecrit - S.tete < max ? S.ecrit - S.tete : max;
	memcpy(b, S.flux + S.tete, n);
	return n;
}
static void s_retirer(int n, void *u) { (void)u; S.tete += n; }
static const envoi_ops_t s_ops = { .nc = 2, .recoit = s_recoit, .taille = s_taille, .envoyer = s_envoyer, .regarder = s_regarder, .retirer = s_retirer };

/* la boucle d'avant la correction (lien.c) : le paquet entier est renvoye a toutes les connexions */
static void ancien_tour(uint8_t *b)
{
	int mtu = 244;
	for (int i = 0; i < 2; i++) if (s_recoit(i, NULL) && s_taille(i, NULL) < mtu) mtu = s_taille(i, NULL);
	if (mtu < 20) mtu = 20;
	int n = s_regarder(b, mtu, NULL);
	if (!n) return;
	int err = 0;
	for (int i = 0; i < 2; i++) if (s_recoit(i, NULL)) { int e = s_envoyer(i, b, n, NULL); if (e == -ENOMEM || e == -EAGAIN) err = e; }
	if (!err) s_retirer(n, NULL);
}

static void scenario_envoi(bool ancien)
{
	static uint8_t b[244];
	envoi_t e = { 0 };
	memset(&S, 0, sizeof S); S.g = 20261208;
	for (int i = 0; i < FLUX; i++) S.flux[i] = (uint8_t)(i % 31 == 30 ? '\n' : 'A' + (i * 7 + i / 31) % 26);
	S.present[0] = S.present[1] = true; S.taille[0] = S.taille[1] = 244; S.attendu[0] = S.attendu[1] = -1;
	int pas = 0;
	for (; pas < 2000000 && S.tete < FLUX; pas++) {
		/* des lignes s'ajoutent a la file pendant que l'envoi tourne */
		if (S.ecrit < FLUX && alea01(&S.g) < 0.4) { int k = 1 + (int)(alea01(&S.g) * 90); S.ecrit += k < FLUX - S.ecrit ? k : FLUX - S.ecrit; }
		/* la connexion 1 part, puis revient avec une autre taille de paquet */
		if (pas % 1500 == 900) S.present[1] = false;
		if (pas % 1500 == 1200) { S.present[1] = true; S.taille[1] = (pas / 1500) % 2 ? 20 : 244; S.attendu[1] = -1; }
		/* tampons pleins par moments : tout refuse pendant une periode, sinon un essai sur quatre ou sur trois */
		S.refus[0] = (pas / 400) % 5 == 2 ? 1000 : 250;
		S.refus[1] = (pas / 550) % 4 == 1 ? 1000 : 330;
		if (ancien) ancien_tour(b); else envoi_avancer(&e, &s_ops, b, sizeof b, NULL);
	}
	long d = S.doubles[0] + S.doubles[1], t = S.trous[0] + S.trous[1], f = S.faux[0] + S.faux[1];
	printf("  envoi a deux connexions, %s : %ld octets en double, %ld manquants, %ld paquets faux ; %ld et %ld octets recus sur %d\n",
	       ancien ? "ancienne boucle" : "nouvelle boucle", d, t, f, S.recus[0], S.recus[1], FLUX);
	if (ancien) VERIF(d > 0, "le scenario ne reproduit pas le defaut de l'ancienne boucle");
	else {
		VERIF(S.tete == FLUX, "file non videe (%d sur %d en %d pas)", S.tete, FLUX, pas);
		VERIF(d == 0 && t == 0 && f == 0, "nouvelle boucle : %ld en double, %ld manquants, %ld faux", d, t, f);
		VERIF(S.recus[0] == FLUX, "la connexion toujours presente a recu %ld octets sur %d", S.recus[0], FLUX);
		VERIF(S.recus[1] > FLUX / 2 && S.recus[1] < FLUX, "la connexion intermittente a recu %ld octets", S.recus[1]);
	}
}
static void essai_envoi(void)
{
	scenario_envoi(true);
	scenario_envoi(false);
	/* personne ne recoit : la file est videe quand meme (rien ne s'accumule), sans appel d'envoi */
	static uint8_t b[244]; envoi_t e = { 0 };
	memset(&S, 0, sizeof S); S.ecrit = 500; S.taille[0] = S.taille[1] = 244;
	int tours = 0; while (envoi_avancer(&e, &s_ops, b, sizeof b, NULL) == ENVOI_FAIT) tours++;
	VERIF(S.tete == 500 && S.recus[0] + S.recus[1] == 0 && tours >= 3, "file sans destinataire : %d octets retires en %d tours", S.tete, tours);
	/* taille de paquet annoncee trop petite : 20 octets au moins, comme une liaison sans negociation */
	memset(&S, 0, sizeof S); S.ecrit = 100; S.present[0] = true; S.taille[0] = 5; S.attendu[0] = -1;
	e = (envoi_t){ 0 }; envoi_avancer(&e, &s_ops, b, sizeof b, NULL);
	VERIF(S.recus[0] == ENVOI_MINI, "paquet minimal : %ld octets", S.recus[0]);
	/* tampons pleins : le paquet reste en attente pour cette connexion seulement, puis part a la reprise */
	memset(&S, 0, sizeof S); S.ecrit = 100; S.present[0] = S.present[1] = true; S.taille[0] = S.taille[1] = 244; S.attendu[0] = S.attendu[1] = -1;
	S.refus[1] = 1000; e = (envoi_t){ 0 };
	int r1 = envoi_avancer(&e, &s_ops, b, sizeof b, NULL), r2 = envoi_avancer(&e, &s_ops, b, sizeof b, NULL);
	VERIF(r1 == ENVOI_ATTENDRE && r2 == ENVOI_ATTENDRE && envoi_en_attente(&e) == 2 && S.recus[0] == 100 && S.recus[1] == 0 && S.tete == 0,
	      "attente : %d %d, en attente %u, recus %ld et %ld", r1, r2, envoi_en_attente(&e), S.recus[0], S.recus[1]);
	S.refus[1] = 0;
	VERIF(envoi_avancer(&e, &s_ops, b, sizeof b, NULL) == ENVOI_FAIT && S.recus[0] == 100 && S.recus[1] == 100 && S.tete == 100, "reprise apres l'attente");
	/* la connexion en attente tombe : le paquet est termine sans elle */
	memset(&S, 0, sizeof S); S.ecrit = 100; S.present[0] = S.present[1] = true; S.taille[0] = S.taille[1] = 244; S.attendu[0] = S.attendu[1] = -1;
	S.refus[1] = 1000; e = (envoi_t){ 0 };
	envoi_avancer(&e, &s_ops, b, sizeof b, NULL); S.present[1] = false;
	VERIF(envoi_avancer(&e, &s_ops, b, sizeof b, NULL) == ENVOI_FAIT && S.tete == 100 && S.recus[0] == 100, "connexion tombee pendant l'attente");
}

int main(void)
{
	essai_sha();
	essai_ecoute();
	essai_envoi();
	essai_tags();
	essai_trames_lora();
	essai_liaison();
	essai_temps_emission();
	essai_lent();
	return BILAN("commun");
}
