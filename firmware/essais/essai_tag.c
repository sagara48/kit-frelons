/* Essais du tag (firmware/tag, firmware 6) sans materiel : paquet d'annonce relu par le lecteur des recepteurs, plan
 * des emissions, puissance et ecoute reglees sur les creux de tension, calibrage de l'horloge, ordres signes, et une
 * pile simulee (600 ohms, condensateurs) qui suit le plan du firmware en boucle fermee.
 * DETAIL=1 ./construit/essai_tag : dit dans quel cas une coupure simulee est arrivee. */
#include "essai.h"
#include "tag.h"
#include "../tag/src/logique.h"
#include "ecoute.h"
#include <math.h>
#include <stdlib.h>

static uint32_t graine = 20261206;

/* ---------- trame ---------- */
static void essai_trame(void)
{
	uint8_t adr[6], pdu[TRAME_PDU], mfr[13];
	trame_remplir(mfr, 12, 200, 95, true, 62, 7, true, false, 4, 6, 33, 151);
	trame_adresse(adr, 0xA1B2C3D4, 0x12345E6F);
	VERIF(adr[0] == 0xD4 && adr[3] == 0xA1 && adr[4] == 0x6F && adr[5] == (0x5E | 0xC0), "adresse %02x..%02x %02x", adr[0], adr[4], adr[5]);
	VERIF((adr[5] & 0xC0) == 0xC0, "adresse aleatoire statique : deux bits de poids fort a 1");
	int n = trame_pdu(pdu, adr, mfr);
	VERIF(n == 23 && pdu[0] == 0x42 && pdu[1] == 21, "en-tete %02x longueur %d taille %d", pdu[0], pdu[1], n);
	VERIF(pdu[1] == n - 2 && pdu[1] <= 37, "longueur annoncee = octets qui suivent, dans la limite d'une annonce");
	/* le paquet sur l'air : preambule 1 + adresse d'acces 4 + en-tete 2 + charge + CRC 3, a 1 Mbit/s */
	VERIF((1 + 4 + n + 3) * 8 == 248, "duree sur l'air %d us", (1 + 4 + n + 3) * 8);
	/* les recepteurs lisent les donnees d'annonce avec tag_lire() : ce qui suit l'adresse */
	tag_trame_t t;
	VERIF(tag_lire(pdu + 8, pdu[1] - 6, &t), "donnees d'annonce refusees par tag_lire");
	VERIF(t.id == 12 && t.seq == 200 && t.pile == 95 && t.etat == (TAG_ETAT_NUIT | 62) && t.ack == 7, "numero %d compteur %d pile %d etat %02x accuse %d", t.id, t.seq, t.pile, t.etat, t.ack);
	VERIF(t.prec == 33 && t.cours == 151 && tag_duree_s(t.cours) == 160, "chrono %d %d", t.prec, t.cours);
	VERIF(tag_puissance(t.drap) == 4 && (t.drap & TAG_DRAP_CHARGEUR) && !(t.drap & TAG_DRAP_RECH) && (t.drap >> 4) == 6, "drapeaux %02x", t.drap);
	VERIF(tag_pile_mv(t.pile) == 2950, "pile %d mV", tag_pile_mv(t.pile));
	trame_remplir(mfr, 250, 0, 0, false, 200, 0, false, true, 8, 6, 0, 0);
	trame_pdu(pdu, adr, mfr);
	VERIF(tag_lire(pdu + 8, pdu[1] - 6, &t) && t.id == 250 && (t.drap & TAG_DRAP_RECH) && tag_puissance(t.drap) == 8 && !(t.etat & TAG_ETAT_NUIT), "trame en mode recherche");
	VERIF((t.etat & 0x7f) == (200 & 0x7f), "la temperature ne deborde pas sur le bit « au nid »");
	/* un ordre du kit n'est pas pris pour une trame de tag, et inversement */
	VERIF(!pdu_candidat(pdu), "une trame de tag n'est pas un ordre");
}

/* ---------- plan du cycle ---------- */
typedef struct { int trames[3], rafales, ecoutes, compteurs; double ecart_min_ms; int canaux_ecoute; } bilan_t;
static bilan_t derouler(const situation_t *s, int cycles)
{
	plan_t p; plan_faire(&p, s);
	bilan_t b = { .ecart_min_ms = 1e9 };
	double prec = -1e9;
	for (int n = 0; n < cycles; n++) for (int pas = 0; pas < PAS_PAR_CYCLE; pas++) {
		int c = 0, a = plan_pas(&p, (uint32_t)n, pas, &c);
		if (plan_nouvelle(&p, (uint32_t)n, pas)) b.compteurs++;
		if (a == PAS_RIEN) continue;
		double t = (n * 16384.0 + pas_tics(pas, 16384)) * 1000 / 32768;
		if (t - prec < b.ecart_min_ms) b.ecart_min_ms = t - prec;
		prec = t;
		if (a == PAS_TRAME) { VERIF(c >= 37 && c <= 39, "canal de trame %d", c); b.trames[c - 37]++; }
		if (a == PAS_RAFALE) b.rafales++;
		if (a == PAS_ECOUTE) { VERIF(c >= 37 && c <= 39, "canal d'ecoute %d", c); b.ecoutes++; b.canaux_ecoute |= 1 << (c - 37); }
	}
	return b;
}
static void essai_plan(void)
{
	situation_t jour = { .repos_mv = 2950 };
	bilan_t b = derouler(&jour, 120);                          /* une minute */
	VERIF(b.trames[0] == 120 && b.trames[1] == 120 && b.trames[2] == 120 && b.rafales == 0, "jour : %d/%d/%d trames par minute et par canal, %d rafale", b.trames[0], b.trames[1], b.trames[2], b.rafales);
	VERIF(b.ecoutes == 30 && b.canaux_ecoute == 7, "jour : %d ecoutes par minute, canaux %d", b.ecoutes, b.canaux_ecoute);
	VERIF(b.compteurs == 120, "jour : le compteur avance une fois par cycle (%d)", b.compteurs);
	/* au moins 80 ms entre deux evenements radio : la pile recharge les condensateurs (constante de temps 31 ms) */
	VERIF(b.ecart_min_ms >= 80, "jour : ecart minimal entre deux evenements radio %.1f ms", b.ecart_min_ms);
	VERIF(pas_tics(0, 16384) == 0 && pas_tics(6, 16384) == 16384, "le cycle dure exactement 16384 tics");

	situation_t essai = jour; essai.rafale = true;
	b = derouler(&essai, 120);
	VERIF(b.rafales == 120 && b.trames[0] == 120 && b.ecoutes == 30 && b.ecart_min_ms >= 80, "variante d'essai : %d rafales par minute, ecart %.1f ms", b.rafales, b.ecart_min_ms);
	for (int i = 1; i <= 250; i++) VERIF(rafale_mhz((uint8_t)i) >= 2476 && rafale_mhz((uint8_t)i) <= 2478, "rafale du tag %d a %d MHz", i, rafale_mhz((uint8_t)i));
	VERIF(rafale_mhz(1) != rafale_mhz(2) && rafale_mhz(2) != rafale_mhz(3) && rafale_mhz(1) == rafale_mhz(4), "trois frequences de rafale selon le numero");
	VERIF(canal_mhz(37) == 2402 && canal_mhz(38) == 2426 && canal_mhz(39) == 2480, "frequences des canaux d'annonce");

	situation_t nid = jour; nid.pause_nuit = true;
	b = derouler(&nid, 120);
	VERIF(b.trames[0] == 4 && b.trames[1] == 4 && b.trames[2] == 4, "au nid depuis une heure : un cycle toutes les 15 s (%d trames par canal et par minute)", b.trames[0]);
	VERIF(b.ecoutes == 15, "au nid : une ecoute toutes les 4 s (%d par minute)", b.ecoutes);

	situation_t charge = jour; charge.chargeur = true;
	b = derouler(&charge, 120);
	VERIF(b.trames[0] == 12 && b.ecoutes == 30, "chargeur : un cycle toutes les 5 s (%d), %d ecoutes par minute", b.trames[0], b.ecoutes);

	situation_t rech = jour; rech.rech = true;
	b = derouler(&rech, 120);
	VERIF(b.trames[1] == 240 && b.trames[2] == 240 && b.trames[0] == 180, "recherche : %d/%d/%d trames par minute et par canal", b.trames[0], b.trames[1], b.trames[2]);
	VERIF(b.ecoutes == 60 && b.compteurs == 240, "recherche : %d ecoutes par minute, compteur %d", b.ecoutes, b.compteurs);
	VERIF(b.ecart_min_ms >= 80, "recherche : ecart minimal %.1f ms", b.ecart_min_ms);
	rech.chargeur = true; rech.pause_nuit = true;
	b = derouler(&rech, 120);
	VERIF(b.trames[1] == 240, "recherche : ni le chargeur ni la nuit ne la ralentissent (%d)", b.trames[1]);
	situation_t rech_bas = jour; rech_bas.rech = true; rech_bas.repos_mv = 2350;
	b = derouler(&rech_bas, 120);
	VERIF(b.trames[0] == 120 && b.trames[1] == 120 && b.ecoutes == 0, "recherche, pile basse : cadence simple (%d), plus d'ecoute (%d)", b.trames[0], b.ecoutes);
	situation_t rech_bout = jour; rech_bout.rech = true; rech_bout.a_bout = true;
	b = derouler(&rech_bout, 120);
	VERIF(b.trames[0] == 120, "recherche, tension a bout : cadence simple (%d)", b.trames[0]);

	situation_t fin = jour; fin.repos_mv = 2350;
	b = derouler(&fin, 120);
	VERIF(b.trames[0] == 40 && b.ecoutes == 0, "sous 2,4 V : un cycle sur 3 (%d), plus d'ecoute (%d)", b.trames[0], b.ecoutes);
	fin.repos_mv = 2450; b = derouler(&fin, 120);
	VERIF(b.trames[0] == 120 && b.ecoutes == 0, "entre 2,4 et 2,5 V : rythme normal (%d), plus d'ecoute (%d)", b.trames[0], b.ecoutes);
	fin.repos_mv = 2550; b = derouler(&fin, 120);
	VERIF(b.ecoutes == 30, "au-dessus de 2,5 V : l'ecoute continue (%d par minute)", b.ecoutes);
	fin.repos_mv = 2050;
	b = derouler(&fin, 120);
	VERIF(b.trames[0] == 12, "sous 2,1 V : un cycle sur 10 (%d)", b.trames[0]);
	situation_t sourd = jour; sourd.cran_ecoute = ECOUTE_SUSPENDUE;
	b = derouler(&sourd, 120);
	VERIF(b.ecoutes == 0 && b.trames[0] == 120, "ecoute suspendue : plus d'ecoute, les trames continuent");

	VERIF(cycle_facteur(false, 2950, false) == 1 && cycle_facteur(true, 2950, false) == 30, "rythme de jour et de nuit");
	VERIF(cycle_facteur(false, 2950, true) == 3, "a bout : un cycle sur 3");
	VERIF(cycle_facteur(true, 2050, false) == 60, "jamais plus de 30 s entre deux cycles");
}

/* ---------- cycle propre a chaque tag ---------- */
#define TRAME_MS 0.248                                      /* une trame : 31 octets a 1 Mbit/s */
/* Deux tags aux cycles de ca et cb tics, dont les horloges s'ecartent de `ppm` millioniemes, pendant `cycles` cycles :
 * plus longue suite de cycles du premier dont une trame en recouvre une de l'autre sur le meme canal. Les trois trames
 * d'un cycle sont au debut, au tiers et aux deux tiers (canaux 37, 38, 39). *perdues : trames du premier touchees. */
static int rencontres(uint32_t ca, uint32_t cb, double ppm, double phase_ms, int cycles, int *perdues)
{
	double pa = ca * 1000.0 / 32768, pb = cb * 1000.0 / 32768 * (1 + ppm * 1e-6);
	int suite = 0, pire = 0; *perdues = 0;
	for (int n = 0; n < cycles; n++) {
		bool touche = false;
		for (int c = 0; c < 3; c++) {
			double t = n * pa + pas_tics(2 * c, ca) * 1000.0 / 32768;     /* trame du premier sur le canal 37 + c */
			/* la trame de l'autre sur ce canal la plus proche de t */
			double u = (t - phase_ms - pas_tics(2 * c, cb) * 1000.0 / 32768 * (1 + ppm * 1e-6)) / pb, ecart = (u - floor(u + 0.5)) * pb;
			if (fabs(ecart) < TRAME_MS) { touche = true; (*perdues)++; }
		}
		suite = touche ? suite + 1 : 0;
		if (suite > pire) pire = suite;
	}
	return pire;
}
static void essai_cycle(void)
{
	/* 16 durees, de 500 a 514,6 ms, par pas de 0,98 ms ; le numero modulo 16 les choisit */
	VERIF(cycle_tics(0, 32768) == 16384 && cycle_tics(16, 32768) == 16384 && cycle_tics(32, 32768) == 16384, "cycle de base : %u tics", cycle_tics(0, 32768));
	VERIF(cycle_tics(1, 32768) == 16416 && cycle_tics(15, 32768) == 16864 && cycle_tics(250, 32768) == 16704, "cycles des tags 1, 15 et 250 : %u, %u, %u tics",
	      cycle_tics(1, 32768), cycle_tics(15, 32768), cycle_tics(250, 32768));
	for (int i = 1; i <= 250; i++) {
		uint32_t c = cycle_tics((uint8_t)i, 32768);
		VERIF(c >= 16384 && c <= 16864 && c == cycle_tics((uint8_t)(i % 16), 32768), "cycle du tag %d : %u tics", i, c);
		/* les pas ne se rapprochent jamais : 83 ms au moins entre deux evenements radio, comme avec le cycle de base */
		for (int pas = 0; pas < PAS_PAR_CYCLE; pas++)
			VERIF(pas_tics(pas + 1, c) - pas_tics(pas, c) >= 2730, "tag %d : pas %d de %u tics", i, pas, pas_tics(pas + 1, c) - pas_tics(pas, c));
		VERIF(pas_tics(PAS_PAR_CYCLE, c) == c, "tag %d : le dernier pas finit le cycle", i);
	}
	/* un calibrage de l'horloge tous les 8 cycles : la fiche de la puce en demande un toutes les 8 s au plus */
	VERIF(CAL_CYCLES * cycle_tics(15, 32768) / 32768.0 < 8, "calibrage toutes les %.1f s avec le cycle le plus long", CAL_CYCLES * cycle_tics(15, 32768) / 32768.0);
	/* Rencontres. Meme cycle (numeros egaux modulo 16), horloges a 20 millioniemes l'une de l'autre : quand les trames
	 * se rattrapent, elles restent ensemble des dizaines de cycles. C'etait le cas de tous les tags. */
	int perdues, pire = rencontres(cycle_tics(3, 32768), cycle_tics(19, 32768), -20, 0.5, 2400, &perdues);   /* le second rattrape le premier */
	printf("  deux tags de meme cycle, horloges a 20 ppm : %d cycles de suite en collision (%d trames) en 20 min\n", pire, perdues);
	VERIF(pire >= 40, "meme cycle : la rencontre ne dure que %d cycles ?", pire);
	/* Cycles differents : pour toutes les paires de numeros, tous les ecarts d'horloge permis (0,05 % chacune, soit
	 * 0,1 % entre elles) et plusieurs departs, jamais plus de deux cycles de suite, et moins d'une trame sur 100. */
	int pire_tout = 0, pire_perdues = 0;
	for (int a = 0; a < 16; a++) for (int b = 0; b < 16; b++) {
		if (a == b) continue;
		for (double ppm = -1000; ppm <= 1000; ppm += 250) for (double ph = 0; ph < 1.0; ph += 0.27) {
			int p = rencontres(cycle_tics((uint8_t)a, 32768), cycle_tics((uint8_t)b, 32768), ppm, ph, 2400, &perdues);
			if (p > pire_tout) pire_tout = p;
			if (perdues > pire_perdues) pire_perdues = perdues;
		}
	}
	printf("  deux tags de cycles differents (toutes les paires, horloges a 0,1 %% pres) : %d cycles de suite au pire, %d trames touchees sur 7200 en 20 min\n", pire_tout, pire_perdues);
	VERIF(pire_tout <= 2, "cycles differents : %d cycles de suite en collision", pire_tout);
	VERIF(pire_perdues < 72, "cycles differents : %d trames touchees sur 7200", pire_perdues);
}

/* ---------- variante « canal unique » ---------- */
static void essai_canal_unique(void)
{
	situation_t jour = { .repos_mv = 2950 }, un = jour; un.canal = 38;
	bilan_t a = derouler(&jour, 120), b = derouler(&un, 120);
	VERIF(b.trames[1] == 360 && b.trames[0] == 0 && b.trames[2] == 0, "canal 38 seul : %d/%d/%d trames par minute et par canal", b.trames[0], b.trames[1], b.trames[2]);
	/* le reste ne change pas : memes instants, memes ecoutes (sur les trois canaux, ou les ordres sont diffuses), meme compteur */
	VERIF(b.ecoutes == a.ecoutes && b.canaux_ecoute == 7 && b.compteurs == a.compteurs && b.ecart_min_ms == a.ecart_min_ms && b.rafales == a.rafales,
	      "canal seul : %d ecoutes (canaux %d), compteur %d, ecart %.1f ms", b.ecoutes, b.canaux_ecoute, b.compteurs, b.ecart_min_ms);
	situation_t rech = un; rech.rech = true;
	situation_t rech3 = jour; rech3.rech = true;
	a = derouler(&rech3, 120); b = derouler(&rech, 120);
	VERIF(b.trames[1] == a.trames[0] + a.trames[1] + a.trames[2] && b.trames[0] == 0 && b.trames[2] == 0 && b.ecoutes == a.ecoutes && b.compteurs == a.compteurs,
	      "canal seul, recherche : %d trames sur le canal, %d ecoutes", b.trames[1], b.ecoutes);
	situation_t nid = un; nid.pause_nuit = true;
	b = derouler(&nid, 120);
	VERIF(b.trames[1] == 12, "canal seul, au nid : %d trames par minute", b.trames[1]);
	/* un numero de canal qui n'en est pas un : le plan normal */
	for (int c = 0; c < 256; c++) {
		if (c >= 37 && c <= 39) continue;
		situation_t faux = jour; faux.canal = (uint8_t)c;
		b = derouler(&faux, 12);
		VERIF(b.trames[0] == 12 && b.trames[1] == 12 && b.trames[2] == 12, "canal %d : plan normal attendu", c);
	}
}

/* ---------- puissance ---------- */
static void essai_puissance(void)
{
	puis_t p;
	puis_depart(&p, 2950); VERIF(puis_dbm(&p) == 8, "pile pleine : +8 dBm");
	puis_depart(&p, 2650); VERIF(puis_dbm(&p) == 4, "2,65 V : +4 dBm");
	puis_depart(&p, 2500); VERIF(puis_dbm(&p) == 0, "2,5 V : 0 dBm");
	/* un creux : un cran de moins tout de suite */
	puis_depart(&p, 2950);
	puis_suite(&p, true, 2950); VERIF(puis_dbm(&p) == 4 && !p.a_bout, "creux a +8 dBm : +4 dBm");
	puis_suite(&p, true, 2950); VERIF(puis_dbm(&p) == 0 && !p.a_bout, "creux a +4 dBm : 0 dBm");
	puis_suite(&p, true, 2950); VERIF(puis_dbm(&p) == 0 && p.a_bout, "creux a 0 dBm : a bout");
	/* pas de remontee avant une minute sans creux, puis un cran a la fois */
	for (int i = 0; i < PUIS_CALME - 1; i++) puis_suite(&p, false, 2950);
	VERIF(puis_dbm(&p) == 0 && p.a_bout, "pas de remontee avant %d emissions calmes", PUIS_CALME);
	puis_suite(&p, false, 2950); VERIF(puis_dbm(&p) == 4 && !p.a_bout, "remontee a +4 dBm");
	for (int i = 0; i < PUIS_CALME; i++) puis_suite(&p, false, 2950);
	VERIF(puis_dbm(&p) == 8, "remontee a +8 dBm");
	/* pile moyenne : on ne remonte pas au-dessus de ce qu'elle permet */
	puis_depart(&p, 2650); puis_suite(&p, true, 2650);
	for (int i = 0; i < 3 * PUIS_CALME; i++) puis_suite(&p, false, 2650);
	VERIF(puis_dbm(&p) == 4, "pile a 2,65 V : remontee limitee a +4 dBm (%d)", puis_dbm(&p));
	/* un creux isole fait repartir l'attente */
	puis_depart(&p, 2950); puis_suite(&p, true, 2950);
	for (int i = 0; i < PUIS_CALME - 10; i++) puis_suite(&p, false, 2950);
	puis_suite(&p, true, 2950);
	for (int i = 0; i < PUIS_CALME - 10; i++) puis_suite(&p, false, 2950);
	VERIF(puis_dbm(&p) == 0, "deux creux rapproches : 0 dBm tant que le calme n'est pas revenu");
	/* depart prudent (apres une coupure d'alimentation) : au plus bas, puis un cran par minute calme */
	puis_prudent(&p); VERIF(puis_dbm(&p) == 0 && !p.a_bout, "depart prudent : 0 dBm");
	for (int i = 0; i < PUIS_CALME - 1; i++) puis_suite(&p, false, 2950);
	VERIF(puis_dbm(&p) == 0, "depart prudent : pas de remontee avant une minute");
	puis_suite(&p, false, 2950); VERIF(puis_dbm(&p) == 4, "puis +4 dBm");
	for (int i = 0; i < PUIS_CALME; i++) puis_suite(&p, false, 2950);
	VERIF(puis_dbm(&p) == 8, "puis +8 dBm");
	puis_prudent(&p); for (int i = 0; i < 3 * PUIS_CALME; i++) puis_suite(&p, false, 2500);
	VERIF(puis_dbm(&p) == 0, "depart prudent, pile basse : on reste a 0 dBm");
}

/* ---------- fenetre d'ecoute ---------- */
static void essai_ecoute(void)
{
	ecoute_tag_t e;
	ecoute_depart(&e); VERIF(e.cran == 0 && ecoute_us(&e) == 500, "depart : sonde de 0,5 ms");
	ecoute_suite(&e, false, 2950); ecoute_suite(&e, false, 2950);
	VERIF(ecoute_us(&e) == 500, "deux sondes ne suffisent pas");
	ecoute_suite(&e, false, 2950); VERIF(ecoute_us(&e) == 750, "trois sondes sans alerte : 0,75 ms");
	for (int i = 0; i < 3 * ECOUTE_MONTEE; i++) ecoute_suite(&e, false, 2950);
	VERIF(ecoute_us(&e) == 1500, "pile haute : 1,5 ms apres %d ecoutes sans alerte", 4 * ECOUTE_MONTEE);
	for (int i = 0; i < 100; i++) ecoute_suite(&e, false, 2950);
	VERIF(ecoute_us(&e) == 1500, "jamais plus de 1,5 ms");
	ecoute_suite(&e, false, 2650); VERIF(ecoute_us(&e) == 1000, "la pile baisse : 1,0 ms sans attendre une alerte");
	for (int i = 0; i < 100; i++) ecoute_suite(&e, false, 2650);
	VERIF(ecoute_us(&e) == 1000, "pile moyenne : la fenetre reste a 1,0 ms");
	/* une alerte : un pas en arriere, puis une minute de calme avant de retenter */
	ecoute_suite(&e, true, 2650); VERIF(ecoute_us(&e) == 750 && e.prudent, "alerte a 1,0 ms : 0,75 ms");
	for (int i = 0; i < ECOUTE_CALME - 1; i++) ecoute_suite(&e, false, 2650);
	VERIF(ecoute_us(&e) == 750, "apres une alerte, pas de nouvel essai avant %d ecoutes calmes", ECOUTE_CALME);
	ecoute_suite(&e, false, 2650); VERIF(ecoute_us(&e) == 1000, "puis un pas de plus");
	ecoute_suite(&e, true, 2650); ecoute_suite(&e, true, 2650); VERIF(ecoute_us(&e) == 500 && e.cran == 0, "deux alertes : retour a la sonde");
	ecoute_suite(&e, true, 2650); VERIF(e.cran == ECOUTE_SUSPENDUE, "alerte a la sonde : ecoute suspendue");
	ecoute_suite(&e, false, 2650); ecoute_suite(&e, true, 2650); VERIF(e.cran == ECOUTE_SUSPENDUE, "suspendue : plus rien ne bouge");
	for (int i = 0; i < ECOUTE_CALME - 1; i++) ecoute_sautee(&e);
	VERIF(e.cran == ECOUTE_SUSPENDUE, "suspendue pendant %d essais (une minute)", ECOUTE_CALME);
	ecoute_sautee(&e); VERIF(e.cran == 0 && e.calme == 0 && e.prudent, "puis nouvel essai, a la sonde, en restant prudent");
	ecoute_depart(&e); ecoute_sautee(&e); VERIF(e.cran == 0 && e.calme == 0 && !e.prudent, "nouveau depart : la prudence est oubliee");
	VERIF(ecoute_plafond(2950) == 4 && ecoute_plafond(2750) == 4 && ecoute_plafond(2650) == 2, "plafond de la fenetre selon la pile");
	/* depart prudent : une minute sans ecoute, puis la sonde, et une montee lente */
	ecoute_suspendre(&e); VERIF(e.cran == ECOUTE_SUSPENDUE && e.prudent, "depart prudent : ecoute suspendue");
	for (int i = 0; i < ECOUTE_CALME; i++) ecoute_sautee(&e);
	VERIF(e.cran == 0 && e.prudent, "reprise a la sonde au bout d'une minute");
	for (int i = 0; i < ECOUTE_MONTEE; i++) ecoute_suite(&e, false, 2950);
	VERIF(ecoute_us(&e) == 500, "et montee lente : trois ecoutes calmes ne suffisent plus");
}

/* ---------- ordres ---------- */
/* paquet d'annonce tel que l'emet un recepteur (toit, portatif) : en-tete, longueur, adresse, donnees d'ordre_annonce() */
static int paquet_ordre(uint8_t *pdu, uint8_t tag, uint8_t num, uint8_t ordre, const uint8_t *cle)
{
	uint8_t ad[31]; int n = ordre_annonce(ad, tag, num, ordre, cle);
	pdu[0] = 0x42; pdu[1] = (uint8_t)(6 + n);
	for (int i = 0; i < 6; i++) pdu[2 + i] = (uint8_t)(0xC0 + i);
	memcpy(pdu + 8, ad, (size_t)n);
	return 2 + 6 + n;
}
static void essai_ordres(void)
{
	uint8_t cle[32], autre[32], pdu[40], t, num, o;
	for (int i = 0; i < 32; i++) { cle[i] = (uint8_t)(i * 7 + 1); autre[i] = (uint8_t)(i * 5 + 3); }
	int n = paquet_ordre(pdu, 12, 3, ORDRE_RECH, cle);
	VERIF(n == 24 && (1 + 4 + n + 3) * 8 == 256, "ordre : %d octets, %d us sur l'air", n, (1 + 4 + n + 3) * 8);
	VERIF(pdu_candidat(pdu), "un ordre du kit passe le tri rapide");
	VERIF(pdu_ordre(pdu, cle, &t, &num, &o) && t == 12 && num == 3 && o == ORDRE_RECH, "ordre lu avec la cle du kit");
	VERIF(!pdu_ordre(pdu, autre, &t, &num, &o), "ordre refuse avec une autre cle");
	pdu[20] ^= 1; VERIF(!pdu_ordre(pdu, cle, &t, &num, &o), "ordre refuse si un octet change"); pdu[20] ^= 1;
	paquet_ordre(pdu, 12, 3, ORDRE_RECH, NULL);
	VERIF(pdu_ordre(pdu, NULL, &t, &num, &o) && !pdu_ordre(pdu, cle, &t, &num, &o), "ordre sans code : lu par un tag sans cle, refuse par un tag du kit");
	/* tri rapide : types et longueurs */
	paquet_ordre(pdu, 12, 3, ORDRE_RECH, cle);
	pdu[0] = 0x44; VERIF(!pdu_candidat(pdu), "une reponse de scan n'est pas un ordre"); pdu[0] = 0x40; VERIF(pdu_candidat(pdu), "annonce connectable acceptee"); pdu[0] = 0x42;
	pdu[1] = 60; VERIF(!pdu_candidat(pdu), "longueur impossible refusee"); pdu[1] = 10; VERIF(!pdu_candidat(pdu), "paquet trop court refuse");
	for (int k = 0; k < 2000; k++) {                          /* paquets quelconques : jamais lus comme un ordre signe */
		for (int i = 0; i < 40; i++) pdu[i] = (uint8_t)alea32(&graine);
		pdu[1] = (uint8_t)(pdu[1] % 38);
		VERIF(!pdu_ordre(pdu, cle, &t, &num, &o), "paquet quelconque pris pour un ordre");
	}

	/* tri avant la verification de la signature : seulement un ordre pour ce tag, pas encore accuse */
	paquet_ordre(pdu, 12, 3, ORDRE_RECH, cle);
	VERIF(pdu_a_verifier(pdu, 12, 0) && pdu_a_verifier(pdu, 12, 2), "ordre nouveau pour ce tag : a verifier");
	VERIF(!pdu_a_verifier(pdu, 13, 0), "ordre pour un autre tag : pas de calcul");
	VERIF(!pdu_a_verifier(pdu, 12, 3), "ordre deja accuse, rediffuse : pas de calcul");
	paquet_ordre(pdu, 12, 0, ORDRE_RECH, cle); VERIF(!pdu_a_verifier(pdu, 12, 5), "numero 0 : pas de calcul");
	paquet_ordre(pdu, 12, 3, ORDRE_RECH, autre); VERIF(pdu_a_verifier(pdu, 12, 0) && !pdu_ordre(pdu, cle, &t, &num, &o), "un faux ordre passe le tri mais pas la signature");
	{ uint8_t tg, nm, od_; uint8_t ad[31]; int l = ordre_annonce(ad, 42, 7, ORDRE_OFF, cle);
	  VERIF(ordre_entete(ad, l, &tg, &nm, &od_) && tg == 42 && nm == 7 && od_ == ORDRE_OFF, "en-tete d'un ordre lu sans la cle");
	  VERIF(!ordre_entete(ad, l - 5, &tg, &nm, &od_), "ordre tronque : en-tete refuse"); }

	ordres_t od = { 0 };
	int64_t ms = 100000;
	VERIF(ordre_appliquer(&od, 12, 13, 1, ORDRE_PING, ms) == EFFET_AUCUN && od.ack == 0, "ordre pour un autre tag : ignore");
	VERIF(ordre_appliquer(&od, 12, 12, 1, ORDRE_PING, ms) == EFFET_PING && od.ack == 1, "ping : accuse 1");
	VERIF(ordre_appliquer(&od, 12, 12, 1, ORDRE_OFF, ms) == EFFET_AUCUN && !od.off_ms, "meme numero rediffuse : ignore");
	VERIF(ordre_appliquer(&od, 12, 12, 0, ORDRE_OFF, ms) == EFFET_AUCUN, "numero 0 : ignore");
	VERIF(ordre_appliquer(&od, 12, 12, 2, ORDRE_RECH, ms) == EFFET_RECH && od.rech && od.ack == 2, "recherche");
	VERIF(!ordres_temps(&od, false, ms + 599000) && od.rech, "recherche encore active a 9 min 59");
	VERIF(!ordres_temps(&od, false, ms + 601000) && !od.rech, "recherche finie apres 10 min");
	ordre_appliquer(&od, 12, 12, 3, ORDRE_RECH, ms);
	VERIF(ordre_appliquer(&od, 12, 12, 4, ORDRE_FIN, ms) == EFFET_FIN && !od.rech && od.ack == 4, "fin de recherche");
	VERIF(ordre_appliquer(&od, 12, 12, 5, ORDRE_LOIN, ms) == EFFET_AUCUN && od.ack == 4, "« loin » : sans effet, sans accuse");
	VERIF(ordre_appliquer(&od, 12, 12, 6, ORDRE_PRES, ms) == EFFET_AUCUN && od.ack == 4, "« pres » : sans effet, sans accuse");
	VERIF(ordre_appliquer(&od, 12, 12, 7, 99, ms) == EFFET_AUCUN && od.ack == 4, "ordre inconnu : ignore");
	VERIF(ordre_appliquer(&od, 12, 12, 8, ORDRE_OFF, ms) == EFFET_OFF && od.ack == 8, "extinction demandee");
	VERIF(!ordres_temps(&od, false, ms + 4000), "extinction : l'accuse part encore 5 s");
	VERIF(ordres_temps(&od, false, ms + 5100), "extinction au bout de 5 s");
	VERIF(!ordres_temps(&od, true, ms + 5100) && !od.off_ms, "sur le chargeur : le tag reste allume");
	VERIF(!ordres_temps(&od, false, ms + 9000), "et l'ordre d'extinction est oublie");
}

/* ---------- pile simulee ----------
 * Meme modele que appli/scripts/calc_tag_radio.ts : la pile (f.e.m., resistance interne) recharge les condensateurs ;
 * un evenement est une suite de (duree, courant). Le plan des evenements est celui du firmware (plan_pas, cal_prevu),
 * et la boucle est fermee : un creux sous 1,9 V est rapporte a puis_suite(), une alerte a ecoute_suite() ou a
 * cal_suite(), la tension au repos est mesuree par paliers de 0,1 V comme le comparateur d'alimentation.
 * Tout ce qui tire du courant y est : trames, rafales, ecoutes, mesures toutes les 2 s, mesure de la pile chaque
 * minute, calibrage de l'horloge toutes les 4 s, verification de la signature d'un ordre recu. */
typedef struct { double fem, r, c_uf, v, vmin, charge_uc; int creux, coupures; } pile_t;
#define I_CPU 4.0
/* veille : 1,7 uA (fiche : 1,2 uA horloge lente en marche, plus la memoire conservee et le chien de garde).
 * Le calibrage de l'horloge est simule a part : 0,5 ms de demarrage du quartz et 17 ms a 0,6 mA toutes les 4 s, soit
 * 2,7 uA de jour (appli/scripts/calc_tag_radio.ts fait le meme compte). */
#define I_VEILLE 0.0017
#define I_QUARTZ 0.8                                         /* mA, demarrage du quartz (fiche : 0,36 a 0,79 mA) */
#define I_CAL 0.6                                            /* mA pendant un calibrage : ordre de grandeur, pas dans la fiche */
#define CAL_MS 17.0
#define SIGNATURE_MS 0.8                                     /* verification d'une signature : 0,5 ms attendue, 0,8 simulee */
static const double I_TX[3] = { 30.0, 20.4, 10.4 };          /* mA a +8, +4, 0 dBm, sans convertisseur */
static double seg(pile_t *b, double ms, double ma)           /* renvoie la tension la plus basse du segment */
{
	double bas = b->v;
	for (double x = 0; x < ms; x += 0.005) {
		b->v += ((b->fem - b->v) / b->r * 1000 - ma) * 0.005 / b->c_uf;      /* mA . ms / uF = V */
		if (b->v < bas) bas = b->v;
	}
	b->charge_uc += ms * ma;
	if (bas < b->vmin) b->vmin = bas;
	if (bas < 1.7) b->coupures++;
	return bas;
}
static void repos(pile_t *b, double ms)
{
	double tau = b->r * b->c_uf * 1e-3, cible = b->fem - I_VEILLE * b->r / 1000;   /* ohms . uF = us -> ms */
	b->v = cible + (b->v - cible) * exp(-ms / tau);
	b->charge_uc += ms * I_VEILLE;
}
static double plus_bas(double a, double b) { return a < b ? a : b; }
/* un evenement radio ; renvoie la tension la plus basse atteinte */
static double evenement(pile_t *b, int action, int dbm, int ecoute_us_)
{
	double bas = seg(b, 0.5, I_CPU);
	if (action == PAS_ECOUTE) { bas = plus_bas(bas, seg(b, 0.14, 6.8)); bas = plus_bas(bas, seg(b, ecoute_us_ / 1000.0, 9.8)); }
	else { bas = plus_bas(bas, seg(b, 0.14, 9.0)); bas = plus_bas(bas, seg(b, 0.248, I_TX[dbm >= 8 ? 0 : dbm >= 4 ? 1 : 2])); }
	return plus_bas(bas, seg(b, 0.3, I_CPU));
}
/* tension au repos telle que le firmware la lit (mesurer_pile) : palier de 0,1 V, + 50 mV ; au-dessus de 2,8 V : 2,95 V */
static int lire_repos_mv(double v) { int palier = (int)floor(v * 10 + 1e-9) * 100; return palier >= 2800 ? 2950 : palier < 1700 ? 2000 : palier + 50; }
typedef struct {
	double fem, r, c_uf;
	double fem_fin, r_fin; /* decharge : la f.e.m. et la resistance glissent jusqu'a ces valeurs pendant l'essai (0 : fixes) */
	bool rech, rafale, chargeur, nuit;
	bool prudent;        /* demarrage apres une coupure d'alimentation */
	bool ordres;         /* un ordre pour ce tag arrive a chaque ecoute : signature verifiee 40 ms apres */
	double i_cal;        /* mA pendant un calibrage (0 : I_CAL) */
	bool cal_sur;        /* des calibrages sont deja passes sans alerte (pile plus haute, auparavant) */
	int secondes;
} sim_t;
typedef struct { double ua, vmin; int creux, alertes, coupures, dbm_fin, ecoute_fin, calibrages, cal_alertes, dbm_1min, ecoutes_1min, ecoutes_fin, cal_fin; bool a_bout; } res_pile_t;
static res_pile_t simuler(const sim_t *q)
{
	pile_t b = { .fem = q->fem, .r = q->r, .c_uf = q->c_uf, .v = q->fem, .vmin = q->fem };
	puis_t pu; ecoute_tag_t ec; cal_t cal = { .sur = q->cal_sur }; int repos_mv = lire_repos_mv(q->fem);
	res_pile_t res = { 0 };
	if (q->prudent) { puis_prudent(&pu); ecoute_suspendre(&ec); cal.pause = CAL_PAUSE_DEPART; }
	else { puis_depart(&pu, repos_mv); ecoute_depart(&ec); }
	double t = 0, i_cal = q->i_cal > 0 ? q->i_cal : I_CAL;      /* ms */
	int appels = 1;                                            /* de mesurer() : le premier a lieu au demarrage, avant la boucle */
	for (int n = 0; n < q->secondes * 2; n++) {
		situation_t s = { .rech = q->rech, .chargeur = q->chargeur, .pause_nuit = q->nuit, .a_bout = pu.a_bout, .rafale = q->rafale, .repos_mv = repos_mv, .cran_ecoute = ec.cran };
		plan_t p; plan_faire(&p, &s);
		double part = (double)n / (q->secondes * 2);
		if (q->fem_fin > 0) b.fem = q->fem + (q->fem_fin - q->fem) * part;
		if (q->r_fin > 0) b.r = q->r + (q->r_fin - q->r) * part;
		if (n == 119) res.dbm_1min = puis_dbm(&pu);
		for (int pas = 0; pas < PAS_PAR_CYCLE; pas++) {
			int c = 0, a = plan_pas(&p, (uint32_t)n, pas, &c);
			bool mesures = mesures_prevues((uint32_t)n, pas);
			bool calibrage = plan_calibrage(&p, (uint32_t)n, pas, a) && cal_permis(&cal, repos_mv);
			if (a == PAS_RIEN && !mesures && !calibrage) continue;
			double quand = (n * 16384.0 + pas_tics(pas, 16384)) * 1000 / 32768;
			repos(&b, quand - t); t = quand;
			if (mesures) {
				seg(&b, 0.05, I_CPU); t += 0.05;                                                   /* lumiere, chargeur */
				if (appels++ % 30 == 0) { repos_mv = lire_repos_mv(b.v); seg(&b, 0.4, I_CPU); t += 0.4; a = PAS_RIEN; }   /* pile et temperature : pas de trame a ce pas */
				if (ec.cran == ECOUTE_SUSPENDUE) ecoute_sautee(&ec);
			}
			if (a != PAS_RIEN) {
				bool ralenti = q->chargeur && !q->rech;
				int dbm = ralenti ? 0 : puis_dbm(&pu);
				double bas = evenement(&b, a, dbm, ecoute_us(&ec));
				t += a == PAS_ECOUTE ? 0.94 + ecoute_us(&ec) / 1000.0 : 1.188;
				if (a == PAS_ECOUTE) {
					if (n < 120) res.ecoutes_1min++;
					if (n >= q->secondes * 2 - 120) res.ecoutes_fin++;                         /* dans la derniere minute */
					if (bas < 2.1) res.alertes++;
					ecoute_suite(&ec, bas < 2.1, repos_mv);                                   /* alerte du comparateur a 2,1 V */
					if (q->ordres) { repos(&b, 40); seg(&b, SIGNATURE_MS, I_CPU); t += 40 + SIGNATURE_MS; }
				} else { if (bas < 1.9) b.creux++; if (!ralenti) puis_suite(&pu, bas < 1.9, repos_mv); }      /* garde a 1,9 V */
			}
			if (calibrage) {
				double bas = plus_bas(seg(&b, 0.5, I_QUARTZ), seg(&b, CAL_MS, i_cal));
				t += 0.5 + CAL_MS;
				res.calibrages++; if (bas < 2.3) res.cal_alertes++;
				if (n >= q->secondes * 2 - 120) res.cal_fin++;
				cal_suite(&cal, bas < 2.3);                                                       /* alerte a 2,3 V */
			}
		}
	}
	res.ua = b.charge_uc / (q->secondes * 1000.0) * 1000; res.vmin = b.vmin; res.creux = b.creux; res.coupures = b.coupures;
	res.dbm_fin = puis_dbm(&pu); res.ecoute_fin = ec.cran == ECOUTE_SUSPENDUE ? 0 : ecoute_us(&ec); res.a_bout = pu.a_bout;
	return res;
}
static void essai_pile(void)
{
	const double NOMINAL = 51.7;                               /* uF : 47 + 4,7 a leur valeur marquee */
	sim_t q = { .fem = 3.0, .r = 600, .c_uf = NOMINAL, .secondes = 120 };
	res_pile_t r = simuler(&q);
	printf("  pile pleine, condensateurs a leur valeur : %.0f uA de jour, tension la plus basse %.2f V\n", r.ua, r.vmin);
	VERIF(r.creux == 0 && r.alertes == 0 && r.coupures == 0 && r.dbm_fin == 8 && r.ecoute_fin == 1500, "pile pleine : +%d dBm, fenetre %d us, %d creux, %d alertes", r.dbm_fin, r.ecoute_fin, r.creux, r.alertes);
	VERIF(r.ua > 60 && r.ua < 100, "consommation de jour %.0f uA (calcul : environ 85)", r.ua);
	VERIF(r.calibrages == 30 && r.cal_alertes == 0, "pile pleine : un calibrage de l'horloge toutes les 4 s (%d en 2 min), %d alerte", r.calibrages, r.cal_alertes);
	q.rafale = true; r = simuler(&q); q.rafale = false;
	printf("  variante d'essai (rafale) : %.0f uA, tension la plus basse %.2f V\n", r.ua, r.vmin);
	VERIF(r.creux == 0 && r.ua > 80 && r.ua < 125, "variante d'essai : %.0f uA, %d creux", r.ua, r.creux);
	q.rech = true; r = simuler(&q); q.rech = false;
	printf("  mode recherche : %.0f uA, tension la plus basse %.2f V\n", r.ua, r.vmin);
	VERIF(r.creux == 0 && r.coupures == 0 && r.dbm_fin == 8 && r.ua < 200, "recherche, pile pleine : %.0f uA, +%d dBm, %d creux", r.ua, r.dbm_fin, r.creux);
	VERIF(r.calibrages == 0, "recherche a cadence double : pas de calibrage, le pas 5 porte une trame (%d)", r.calibrages);
	q.chargeur = true; r = simuler(&q); q.chargeur = false;
	printf("  sur le chargeur : %.0f uA (le chargeur en donne %.0f a 2,95 V)\n", r.ua, (3.0 - 2.95) / 2200 * 1e6);
	VERIF(r.ua < 20 && r.calibrages == 0, "sur le chargeur : %.0f uA, la pile doit pouvoir se remplir (%d calibrage)", r.ua, r.calibrages);
	q.nuit = true; q.secondes = 600; r = simuler(&q); q.nuit = false; q.secondes = 120;
	printf("  au nid depuis une heure : %.0f uA\n", r.ua);
	VERIF(r.ua < 12 && r.calibrages == 0 && r.coupures == 0, "au nid la nuit : %.0f uA, pas de calibrage (%d)", r.ua, r.calibrages);
	/* un ordre recu a chaque ecoute : la verification de sa signature, 40 ms apres, ne coute presque rien */
	q.ordres = true; r = simuler(&q); q.ordres = false;
	VERIF(r.creux == 0 && r.alertes == 0 && r.coupures == 0 && r.dbm_fin == 8 && r.ecoute_fin == 1500, "ordres recus sans arret : %d creux, %d alertes, fenetre %d us", r.creux, r.alertes, r.ecoute_fin);

	/* demarrage apres une coupure d'alimentation : au plus bas la premiere minute, puis remontee */
	q.prudent = true; q.secondes = 400; r = simuler(&q); q.prudent = false; q.secondes = 120;
	VERIF(r.dbm_1min == 0 && r.ecoutes_1min == 0, "depart prudent : %d dBm et %d ecoute la premiere minute", r.dbm_1min, r.ecoutes_1min);
	VERIF(r.dbm_fin == 8 && r.ecoute_fin == 1500 && r.calibrages > 60 && r.coupures == 0, "depart prudent, pile pleine : tout est remonte en 7 min (+%d dBm, %d us, %d calibrages)", r.dbm_fin, r.ecoute_fin, r.calibrages);

	/* La capacite reelle sous 3 V n'est pas connue (un 47 uF en boitier 0603 peut en perdre les deux tiers), la
	 * resistance de la pile monte au froid, le courant d'un calibrage n'est pas dans la fiche : aucune coupure ne doit
	 * arriver de 12 a 52 uF, de 600 a 1500 ohms, de 0,6 a 1,0 mA de calibrage, a toute tension de pile, de jour comme
	 * en mode recherche, depart normal ou prudent, ordres recus ou non. On note jusqu'ou l'ecoute des ordres et le
	 * calibrage restent en service. */
	static const double C[] = { 12, 15, 18, 22.1, 30, 51.7 }, R[] = { 600, 1000, 1500 };
	printf("  selon la capacite reelle et la resistance de la pile : tension de pile jusqu'ou l'ecoute des ordres et le calibrage tiennent, tension la plus basse vue\n");
	for (int ir = 0; ir < 3; ir++) for (int ic = 0; ic < 6; ic++) {
		double pire = 9, utile = 9, cal_utile = 9; int coupures = 0;
		for (int variante = 0; variante < 6; variante++) for (int mv = 3000; mv >= 2300; mv -= 50) {
			sim_t g = { .fem = mv / 1000.0, .r = R[ir], .c_uf = C[ic], .secondes = 150,
				    .rech = variante == 1, .i_cal = variante == 2 ? 1.0 : 0, .ordres = variante == 3 || variante == 5, .prudent = variante >= 4 };
			if (variante >= 4) { g.secondes = 420; g.i_cal = 1.0; }
			r = simuler(&g);
			if (r.vmin < pire) pire = r.vmin;
			coupures += r.coupures;
			if (r.coupures && getenv("DETAIL")) printf("      coupure : variante %d, pile a %.2f V, tension la plus basse %.2f V, %d calibrages, %d alertes\n", variante, g.fem, r.vmin, r.calibrages, r.cal_alertes);
			if (variante == 0 && r.ecoute_fin >= 1000 && g.fem < utile) utile = g.fem;
			if (variante != 0) continue;
			g.cal_sur = true; r = simuler(&g);                 /* la pile a ete plus haute : des calibrages sont deja passes */
			if (r.vmin < pire) pire = r.vmin;
			coupures += r.coupures;
			if (r.calibrages >= 30 && r.cal_alertes == 0 && g.fem < cal_utile) cal_utile = g.fem;
		}
		char u[16], k[16];
		if (utile > 8) snprintf(u, sizeof u, "jamais"); else snprintf(u, sizeof u, "%.2f V", utile);
		if (cal_utile > 8) snprintf(k, sizeof k, "jamais"); else snprintf(k, sizeof k, "%.2f V", cal_utile);
		printf("    %4.0f ohms, %4.1f uF : ecoute de 1,0 ms jusqu'a %-7s calibrage jusqu'a %-7s tension la plus basse %.2f V\n", R[ir], C[ic], u, k, pire);
		VERIF(coupures == 0, "%.0f ohms, %.1f uF : %d coupure(s), tension la plus basse %.2f V", R[ir], C[ic], coupures, pire);
	}
	/* Une decharge entiere, de 3,0 a 2,3 V en 40 min, la resistance de la pile montant de 600 a 1500 ohms : puissance,
	 * ecoute et calibrage doivent se retirer d'eux-memes, sans une coupure, quels que soient les condensateurs et le
	 * courant du calibrage. */
	for (int ic = 0; ic < 6; ic++) for (int k = 0; k < 4; k++) {
		sim_t d = { .fem = 3.0, .fem_fin = 2.3, .r = 600, .r_fin = 1500, .c_uf = C[ic], .secondes = 2400, .i_cal = k & 1 ? 1.0 : 0.6, .ordres = k >= 2 };
		r = simuler(&d);
		VERIF(r.coupures == 0, "decharge, %.1f uF, calibrage a %.1f mA : %d coupure(s), tension la plus basse %.2f V", C[ic], d.i_cal, r.coupures, r.vmin);
		VERIF(r.ecoutes_fin == 0 && r.cal_fin == 0, "decharge, %.1f uF : a 2,3 V, plus d'ecoute (%d) ni de calibrage (%d)", C[ic], r.ecoutes_fin, r.cal_fin);
		VERIF(r.calibrages >= 20, "decharge, %.1f uF : l'horloge a ete calibree tant que la pile etait haute (%d fois)", C[ic], r.calibrages);
		if (k == 0) printf("    decharge de 3,0 a 2,3 V, %4.1f uF : %3d calibrages (%d alerte), %d creux, %d alertes d'ecoute, +%d dBm a la fin, tension la plus basse %.2f V\n", C[ic], r.calibrages, r.cal_alertes, r.creux, r.alertes, r.dbm_fin, r.vmin);
	}
	/* la boucle sert a quelque chose : avec 12 uF, les creux et les alertes font baisser la puissance ou l'ecoute */
	sim_t dur = { .fem = 2.75, .r = 1500, .c_uf = 12.0, .secondes = 180 };
	r = simuler(&dur);
	VERIF(r.creux + r.alertes > 0 && (r.dbm_fin < 8 || r.ecoute_fin < 1500) && r.coupures == 0, "12 uF, 1500 ohms : la boucle doit reagir sans coupure (%d creux, %d alertes, +%d dBm, %d us, %d coupures)", r.creux, r.alertes, r.dbm_fin, r.ecoute_fin, r.coupures);
	/* et le calibrage : une alerte, puis cinq minutes de pause, puis plus rien tant que la pile n'est pas haute */
	dur.i_cal = 1.0; dur.secondes = 900; r = simuler(&dur);
	VERIF(r.cal_alertes >= 1 && r.calibrages <= 3 && r.coupures == 0, "12 uF, 1500 ohms, calibrage a 1 mA : %d calibrages en 15 min, %d alertes, %d coupures", r.calibrages, r.cal_alertes, r.coupures);
}

/* ---------- calibrage de l'horloge ---------- */
static void essai_calibrage(void)
{
	int prevus = 0, au_pas5 = 0;
	int mesures = 0;
	for (uint32_t n = 0; n < 960; n++) for (int pas = 0; pas < PAS_PAR_CYCLE; pas++) {
		if (mesures_prevues(n, pas)) { mesures++; VERIF(pas == 5 && n % 2 == 1, "mesures au pas 5 d'un cycle impair (%u)", n); }
		if (!cal_prevu(n, pas)) continue;
		prevus++; au_pas5 += pas == 5;
		VERIF(n % 2 == 1 && !mesures_prevues(n, pas), "calibrage : cycle impair, sans ecoute ni mesures (%u)", n);
	}
	VERIF(mesures == 240, "mesures toutes les 2 s (%d en 8 min)", mesures);
	VERIF(prevus == 120 && au_pas5 == 120, "un calibrage prevu toutes les 4 s, au pas 5 (%d en 8 min)", prevus);
	/* le pas 5 ne porte une trame qu'en recherche a cadence double : c'est le seul cas ou le calibrage saute */
	situation_t s = { .repos_mv = 2950 }; plan_t p; int c;
	plan_faire(&p, &s); VERIF(plan_pas(&p, 1, 5, &c) == PAS_RIEN && plan_calibrage(&p, 1, 5, PAS_RIEN), "de jour, le pas 5 est libre : calibrage");
	VERIF(!plan_calibrage(&p, 1, 4, PAS_RIEN) && !plan_calibrage(&p, 2, 5, PAS_RIEN) && !plan_calibrage(&p, 1, 5, PAS_TRAME), "ni a un autre pas, ni a un autre cycle, ni sur une trame");
	for (uint32_t n = 0; n < 64; n++) VERIF(plan_pas(&p, n, 3, &c) != PAS_ECOUTE || (!cal_prevu(n, 5) && !mesures_prevues(n, 5)), "pas d'ecoute dans un cycle de mesures ou de calibrage (%u)", n);
	s.pause_nuit = true; plan_faire(&p, &s);
	for (uint32_t n = 0; n < 64; n++) VERIF(plan_pas(&p, n, 3, &c) != PAS_ECOUTE || (!cal_prevu(n, 5) && !mesures_prevues(n, 5)), "au nid non plus (%u)", n);
	VERIF(!plan_calibrage(&p, 1, 5, PAS_RIEN), "au nid depuis une heure : pas de calibrage");
	s.pause_nuit = false; s.chargeur = true; plan_faire(&p, &s); VERIF(!plan_calibrage(&p, 1, 5, PAS_RIEN), "sur le chargeur : pas de calibrage");
	s.chargeur = false; s.rech = true; plan_faire(&p, &s); VERIF(plan_pas(&p, 1, 5, &c) == PAS_TRAME, "en recherche, le pas 5 porte une trame");
	VERIF(!plan_calibrage(&p, 1, 5, plan_pas(&p, 1, 5, &c)), "donc pas de calibrage en recherche a cadence double");
	s.repos_mv = 2350; plan_faire(&p, &s); VERIF(plan_calibrage(&p, 1, 5, plan_pas(&p, 1, 5, &c)), "recherche a cadence simple : le pas 5 est libre (la tension decide ensuite)");
	s.repos_mv = 2950;
	for (uint32_t n = 0; n < 64; n++) VERIF(plan_pas(&p, n, 3, &c) != PAS_ECOUTE || (!cal_prevu(n, 5) && !mesures_prevues(n, 5)), "ni en recherche (%u)", n);
	/* dans le pas : 83 ms avant la trame suivante, le calibrage en prend 17 */
	VERIF((pas_tics(6, 16384) - pas_tics(5, 16384)) * 1000.0 / 32768 - 0.5 - CAL_MS > 60, "au moins 60 ms entre la fin d'un calibrage et la trame suivante");

	cal_t k = { 0 };
	VERIF(!cal_permis(&k, 2650) && cal_permis(&k, 2750), "premier calibrage : seulement pile haute");
	cal_suite(&k, false);
	VERIF(k.sur && cal_permis(&k, 2550) && !cal_permis(&k, 2450), "apres un calibrage sans alerte : jusqu'a 2,5 V");
	cal_suite(&k, true);
	int sautes = 0; while (!cal_permis(&k, 2950) && sautes < 1000) sautes++;
	VERIF(sautes == CAL_PAUSE && !k.sur, "apres une alerte : %d calibrages sautes (cinq minutes)", sautes);
	VERIF(!cal_permis(&k, 2650), "et il faut de nouveau une pile haute");
	VERIF(CAL_PAUSE * CAL_CYCLES / 2 == 300 && CAL_PAUSE_DEPART * CAL_CYCLES / 2 == 60 && CAL_CYCLES % 4 == 0, "pauses : cinq minutes, et une minute au depart prudent");
}

/* ---------- un ordre arrive-t-il ? ----------
 * L'emetteur diffuse l'ordre sur `jeux` jeux d'annonce rapides (20 ms + 0 a 10 ms au hasard, les trois canaux a la
 * suite) et sur son jeu habituel (100 ms). Le tag ouvre une fenetre toutes les `periode_s` secondes. Tirage au hasard
 * des phases : part des fenetres qui recoivent un paquet entier, delai moyen, part des ordres perdus en 60 s. */
static void arrivee(int jeux, double fenetre_ms, double periode_s, double *p, double *moyen_s, double *perdus)
{
	const double PAQUET = 0.256, ENTRE_CANAUX = 0.45;
	int essais = 4000, recus_fenetres = 0, fenetres = 0, perdu = 0; double somme = 0;
	for (int e = 0; e < essais; e++) {
		double prochain[8], inter[8]; int nj = jeux + 1;
		for (int j = 0; j < nj; j++) { inter[j] = j < jeux ? 20 : 100; prochain[j] = alea01(&graine) * (inter[j] + 5); }
		double t0 = alea01(&graine) * periode_s * 1000; bool recu = false; int k = 0;
		for (; k * periode_s < 60 && !recu; k++) {
			double debut = t0 + k * periode_s * 1000, fin = debut + fenetre_ms; int canal = k % 3;
			for (int j = 0; j < nj && !recu; j++) {
				while (prochain[j] + canal * ENTRE_CANAUX + PAQUET < debut) prochain[j] += inter[j] + alea01(&graine) * 10;
				double d = prochain[j] + canal * ENTRE_CANAUX;
				if (d >= debut && d + PAQUET <= fin) recu = true;
			}
			fenetres++; if (recu) recus_fenetres++;
		}
		if (recu) somme += (k - 1) * periode_s + t0 / 1000; else perdu++;
	}
	*p = (double)recus_fenetres / fenetres; *moyen_s = somme / (essais - perdu ? essais - perdu : 1); *perdus = (double)perdu / essais;
}
static void essai_arrivee(void)
{
	double p, m, perdus;
	arrivee(4, 1.5, 2, &p, &m, &perdus);
	printf("  ordre, 4 jeux rapides, fenetre de 1,5 ms toutes les 2 s : %.0f %% par fenetre, %.0f s en moyenne, %.1f %% perdus en 60 s\n", 100 * p, m, 100 * perdus);
	VERIF(p > 0.13 && p < 0.25 && m < 16 && perdus < 0.02, "fenetre de 1,5 ms : %.1f %% par fenetre, %.1f s, %.1f %% perdus", 100 * p, m, 100 * perdus);
	arrivee(4, 1.0, 2, &p, &m, &perdus);
	printf("  ordre, 4 jeux rapides, fenetre de 1,0 ms toutes les 2 s : %.0f %% par fenetre, %.0f s en moyenne, %.1f %% perdus en 60 s\n", 100 * p, m, 100 * perdus);
	VERIF(p > 0.07 && p < 0.16 && perdus < 0.10, "fenetre de 1,0 ms : %.1f %% par fenetre, %.1f %% perdus", 100 * p, 100 * perdus);
	arrivee(4, 1.5, 1, &p, &m, &perdus);
	printf("  en mode recherche (une ecoute par seconde) : %.0f s en moyenne\n", m);
	VERIF(m < 9, "recherche : %.1f s en moyenne", m);
	arrivee(0, 1.5, 2, &p, &m, &perdus);
	printf("  avec un emetteur d'avant (un seul jeu, toutes les 100 ms) : %.1f %% par fenetre, %.0f %% perdus en 60 s\n", 100 * p, 100 * perdus);
	VERIF(perdus > 0.5, "un emetteur non mis a jour ne suffit pas : c'est bien pour cela que les recepteurs changent (%.0f %% perdus)", 100 * perdus);
}

/* ---------- recepteurs : plus d'ecoute de la PHY codee par defaut ---------- */
static void essai_recepteurs(void)
{
	VERIF(ECOUTE_CODEE == 0, "par defaut les recepteurs n'ecoutent que le 1M");
	ecoute_t e; uint32_t t = 1000; int chg = 0;
	ecoute_init(&e, t);
	for (int i = 0; i < 3000; i++) { t += 100; if (i % 7 == 0) ecoute_trame(&e, true, -70, t); chg += ecoute_tick(&e, t); }   /* 5 min sans une trame 1M */
	VERIF(!e.loin && chg == 0, "sans PHY codee, un recepteur ne quitte jamais l'ecoute 1M (%d changements)", chg);
}

int main(void)
{
	essai_recepteurs();
	essai_trame();
	essai_plan();
	essai_cycle();
	essai_canal_unique();
	essai_puissance();
	essai_ecoute();
	essai_ordres();
	essai_calibrage();
	essai_pile();
	essai_arrivee();
	return BILAN("tag");
}
