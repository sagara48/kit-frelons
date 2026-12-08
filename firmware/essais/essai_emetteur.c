/* Essais de l'emetteur d'essai (firmware/emetteur) sans materiel : reglages par cavaliers, scenario « nid », et ce
 * qu'il emet relu par le lecteur des recepteurs. Le paquet, le plan du cycle et les ordres sont ceux du tag
 * (firmware/tag/src/logique.h), deja essayes par essai_tag.c : ici on verifie que l'emetteur les emploie comme un tag
 * de jour a pile pleine. */
#include "essai.h"
#include "tag.h"
#include "../tag/src/logique.h"
#include "../emetteur/src/reglages.h"

static void essai_cavaliers(void)
{
	VERIF(emetteur_dbm(false, false) == 8 && emetteur_dbm(true, false) == 0 && emetteur_dbm(false, true) == -8 && emetteur_dbm(true, true) == -20,
	      "puissances : %d %d %d %d dBm", emetteur_dbm(false, false), emetteur_dbm(true, false), emetteur_dbm(false, true), emetteur_dbm(true, true));
	VERIF(emetteur_attenuation_db(false, false) == 0 && emetteur_attenuation_db(true, false) == 8 && emetteur_attenuation_db(false, true) == 16
	      && emetteur_attenuation_db(true, true) == 28, "attenuations 0, 8, 16 et 28 dB sous la puissance annoncee");
	/* registre de puissance de la radio du nRF52840 : valeurs de sa table (+8 dBm 0x08, 0 dBm 0x00, -8 dBm 0xF8, -20 dBm 0xEC) */
	VERIF(emetteur_txpower(8) == 0x08 && emetteur_txpower(0) == 0x00 && emetteur_txpower(-8) == 0xF8 && emetteur_txpower(-20) == 0xEC,
	      "registre de puissance : %02x %02x %02x %02x", (unsigned)emetteur_txpower(8), (unsigned)emetteur_txpower(0), (unsigned)emetteur_txpower(-8), (unsigned)emetteur_txpower(-20));
}

static void essai_scenario(void)
{
	VERIF(!scenario_au_nid(0) && !scenario_au_nid(179) && scenario_au_nid(180) && scenario_au_nid(239) && !scenario_au_nid(240) && scenario_au_nid(420),
	      "scenario : 3 min dehors, 1 min au nid, en boucle");
	etat_emetteur_t e; etat_depart(&e);
	int64_t ms = 5000;
	/* sans cavalier : dehors, chrono inconnu (comme un tag qui n'a pas encore change d'etat) */
	for (int i = 0; i < 300; i++, ms += 2000) etat_suivre(&e, false, ms);
	VERIF(!e.nid && e.prec == 0 && etat_cours(&e, ms) == 0, "sans scenario : dehors, chrono inconnu (%d %d)", e.prec, etat_cours(&e, ms));
	/* cavalier pose : le scenario commence dehors ; 3 min plus tard au nid, le premier chrono reste inconnu */
	int64_t t0 = ms; int changements = 0; bool avant = e.nid; uint8_t prec_nid = 0, prec_dehors = 0;
	for (int i = 0; i < 400; i++, ms += 2000) {
		etat_suivre(&e, true, ms);
		if (e.nid != avant) { changements++; avant = e.nid; if (changements == 2) prec_nid = e.prec; if (changements == 3) prec_dehors = e.prec; }
		if (ms - t0 == 100000) VERIF(!e.nid, "scenario : encore dehors a 100 s");
		if (ms - t0 == 200000) VERIF(e.nid && e.prec == 0 && etat_cours(&e, ms) == tag_duree_code(20), "au nid depuis 20 s : chrono %d, precedent %d", etat_cours(&e, ms), e.prec);
	}
	/* 800 s : au nid a 180, dehors a 240, au nid a 420, dehors a 480, au nid a 660, dehors a 720 */
	VERIF(changements == 6 && !e.nid, "scenario : %d changements en 800 s", changements);
	VERIF(tag_duree_s(prec_nid) == 60 && tag_duree_s(prec_dehors) == 180, "chrono : sejour au nid %d s, sortie %d s", tag_duree_s(prec_nid), tag_duree_s(prec_dehors));
	/* cavalier retire au nid : retour dehors tout de suite, le sejour interrompu devient la periode precedente */
	while (!e.nid) { etat_suivre(&e, true, ms); ms += 2000; }
	ms += 10000; etat_suivre(&e, false, ms);
	VERIF(!e.nid && !e.scenario && tag_duree_s(e.prec) >= 10 && tag_duree_s(e.prec) <= 14, "cavalier retire au nid : dehors, sejour de %d s", tag_duree_s(e.prec));
}

/* ce que l'emetteur met sur l'air, relu comme le font les recepteurs */
static void essai_trame(void)
{
	uint8_t adr[6], pdu[TRAME_PDU], mfr[13];
	etat_emetteur_t e; etat_depart(&e);
	trame_adresse(adr, 0x11223344, 0x5566);
	trame_remplir(mfr, 250, 17, 95, e.nid, 0, 3, false, false, EMETTEUR_DBM_ANNONCE, 6, e.prec, etat_cours(&e, 1000));
	trame_pdu(pdu, adr, mfr);
	tag_trame_t t;
	VERIF(tag_lire(pdu + 8, pdu[1] - 6, &t), "trame de l'emetteur refusee par le lecteur des recepteurs");
	VERIF(t.id == 250 && t.seq == 17 && t.ack == 3 && tag_pile_mv(t.pile) == 2950 && tag_pile_pct(t.pile) == 90, "numero %d compteur %d accuse %d pile %d mV (%d %%)", t.id, t.seq, t.ack, tag_pile_mv(t.pile), tag_pile_pct(t.pile));
	VERIF((t.drap >> 4) == 6 && tag_puissance(t.drap) == 8 && !(t.drap & (TAG_DRAP_CHARGEUR | TAG_DRAP_RECH)), "drapeaux %02x : firmware 6, +8 dBm annonces", t.drap);
	VERIF(t.etat == 0 && t.prec == 0 && t.cours == 0, "dehors, temperature et chrono inconnus (%02x %d %d)", t.etat, t.prec, t.cours);
	/* quelle que soit l'attenuation, les recepteurs ne corrigent rien : le niveau affiche baisse d'autant */
	VERIF(tag_niveau_norm(-70, t.drap) == -70, "niveau ramene a +8 dBm : inchange (%d)", tag_niveau_norm(-70, t.drap));
}

/* le plan que suit l'emetteur : celui d'un tag de jour, pile pleine */
static void essai_plan(void)
{
	for (int rafale = 0; rafale < 2; rafale++) for (int rech = 0; rech < 2; rech++) {
		situation_t s = { .rech = rech, .rafale = rafale, .repos_mv = 2950, .cran_ecoute = ECOUTE_CRANS - 1 };
		plan_t p; plan_faire(&p, &s);
		int trames[3] = { 0 }, ecoutes = 0, rafales = 0, compteurs = 0;
		for (uint32_t n = 0; n < 120; n++) for (int pas = 0; pas < PAS_PAR_CYCLE; pas++) {
			int c = 0, a = plan_pas(&p, n, pas, &c);
			if (a == PAS_TRAME) trames[c - 37]++;
			if (a == PAS_ECOUTE) ecoutes++;
			if (a == PAS_RAFALE) rafales++;
			compteurs += plan_nouvelle(&p, n, pas);
		}
		if (!rech) VERIF(trames[0] == 120 && trames[1] == 120 && trames[2] == 120 && ecoutes == 30 && compteurs == 120 && rafales == (rafale ? 120 : 0),
				 "jour%s : %d/%d/%d trames, %d ecoutes, %d rafales par minute", rafale ? ", variante rafale" : "", trames[0], trames[1], trames[2], ecoutes, rafales);
		else VERIF(trames[0] + trames[1] + trames[2] == 660 && ecoutes == 60 && compteurs == 240, "recherche : %d trames et %d ecoutes par minute", trames[0] + trames[1] + trames[2], ecoutes);
	}
	VERIF(ecoute_us(&(ecoute_tag_t){ .cran = ECOUTE_CRANS - 1 }) == 1500, "fenetre d'ecoute d'un tag a pile pleine : 1,5 ms");
}

int main(void)
{
	essai_cavaliers();
	essai_scenario();
	essai_trame();
	essai_plan();
	return BILAN("emetteur");
}
