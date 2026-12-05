/* Essais du tag d'essai (firmware/tag_essai) : paquet d'annonce relu par le lecteur des recepteurs, cycle des emissions,
 * reglage de la puissance sur les creux de tension, rythme selon la pile. */
#include "essai.h"
#include "tag.h"
#include "../tag_essai/src/logique.h"

static void essai_trame(void)
{
	uint8_t adr[6], pdu[TRAME_PDU];
	uint8_t mfr[13] = { 0xFF, 0xFF, 'F', 'R', TAG_FORMAT, 12, 200, 95, TAG_ETAT_NUIT | 62, 0, (6 << 4) | (1 << TAG_DRAP_PUIS_POS) | TAG_DRAP_CHARGEUR, 33, 151 };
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
	VERIF(t.id == 12 && t.seq == 200 && t.pile == 95 && t.etat == (TAG_ETAT_NUIT | 62) && t.ack == 0, "numero %d compteur %d pile %d etat %02x", t.id, t.seq, t.pile, t.etat);
	VERIF(t.prec == 33 && t.cours == 151 && tag_duree_s(t.cours) == 160, "chrono %d %d", t.prec, t.cours);
	VERIF(tag_puissance(t.drap) == 4 && (t.drap & TAG_DRAP_CHARGEUR) && (t.drap >> 4) == 6, "drapeaux %02x", t.drap);
	VERIF(tag_pile_mv(t.pile) == 2950, "pile %d mV", tag_pile_mv(t.pile));
}

static void essai_cycle(void)
{
	int trames = 0, rafales = 0, canaux = 0, c;
	uint32_t prec = 0, min = 1 << 30, cyc = 16384;
	bool premier = true;
	for (int tour = 0; tour < 2; tour++) for (int p = 0; p < PAS_PAR_CYCLE; p++) {
		c = 0;
		int a = pas_action(p, &c);
		if (a == PAS_RIEN) continue;
		if (a == PAS_TRAME) { trames++; canaux |= 1 << (c - 37); VERIF(canal_mhz(c) == (c == 37 ? 2402 : c == 38 ? 2426 : 2480), "frequence du canal %d", c); }
		if (a == PAS_RAFALE) rafales++;
		uint32_t t = tour * cyc + pas_tics(p, cyc);
		if (!premier && t - prec < min) min = t - prec;
		prec = t; premier = false;
	}
	VERIF(trames == 6 && rafales == 2 && canaux == 7, "par cycle : %d trames, %d rafale, canaux %d", trames / 2, rafales / 2, canaux);
	/* au moins 80 ms entre deux emissions : la pile recharge les condensateurs (constante de temps 31 ms au plus) */
	VERIF(min * 1000 / 32768 >= 80, "ecart minimal entre deux emissions : %u ms", min * 1000 / 32768);
	VERIF(pas_tics(0, cyc) == 0 && pas_tics(6, cyc) == cyc, "le cycle dure exactement %u tics", cyc);
	for (int i = 1; i <= 250; i++) VERIF(rafale_mhz(i) >= 2476 && rafale_mhz(i) <= 2478, "rafale du tag %d a %d MHz", i, rafale_mhz(i));
	VERIF(rafale_mhz(1) != rafale_mhz(2) && rafale_mhz(2) != rafale_mhz(3) && rafale_mhz(1) == rafale_mhz(4), "trois frequences de rafale selon le numero");
}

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
	VERIF(cycle_facteur(false, 2950, p.a_bout) == 3, "a bout : un cycle sur 3");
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
}

static void essai_rythme(void)
{
	VERIF(cycle_facteur(false, 2950, false) == 1, "jour : tous les cycles");
	VERIF(cycle_facteur(true, 2950, false) == 30, "au nid depuis une heure : un cycle sur 30 (15 s)");
	VERIF(cycle_facteur(false, 2350, false) == 3 && cycle_facteur(false, 2050, false) == 10, "fin de vie : un cycle sur 3 puis sur 10");
	VERIF(cycle_facteur(true, 2050, false) == 60, "jamais plus de 30 s entre deux cycles");
}

int main(void)
{
	essai_trame();
	essai_cycle();
	essai_puissance();
	essai_rythme();
	return BILAN("tag d'essai");
}
