/* Suivi des trames LoRa nacelle -> SOL (commun/include/air.h) : partage par le SOL, la nacelle et les essais sur ordinateur. */
#include "air.h"

static bool vue(const air_suivi_t *s, uint16_t q) { return s->recues[(q % AIR_FEN) / 8] & (1 << (q % 8)); }
static void marquer(air_suivi_t *s, uint16_t q, bool v)
{
	if (v) s->recues[(q % AIR_FEN) / 8] |= 1 << (q % 8); else s->recues[(q % AIR_FEN) / 8] &= ~(1 << (q % 8));
}

bool air_suivi_noter(air_suivi_t *s, const air_trame_t *f)
{
	if (!s->suivi || f->sess != s->sess) {                    /* nacelle (re)demarree */
		if (f->type == AIR_RATTRAP) return false;
		s->suivi = true; s->sess = f->sess; memset(s->recues, 0, sizeof s->recues);
		s->cont = (uint16_t)(f->plus_ancien - 1); s->dernier = s->cont;
	}
	uint16_t d = (uint16_t)(f->seq - s->cont);
	if (d == 0 || d > 0x8000) return false;                   /* deja compte dans le continu */
	if (d >= AIR_FEN) {                                       /* trop loin devant : on abandonne les plus anciennes */
		uint16_t nc = (uint16_t)(f->seq - (AIR_FEN - 1));
		for (uint16_t q = s->cont + 1; q != (uint16_t)(nc + 1); q++) marquer(s, q, false);
		s->cont = nc;
		if ((uint16_t)(s->dernier - s->cont) > 0x8000) s->dernier = s->cont;
	}
	if (vue(s, f->seq)) return false;
	marquer(s, f->seq, true);
	if ((uint16_t)(f->seq - s->dernier) < 0x8000) {                  /* plus recente que tout ce qui a ete recu */
		/* les trames que la nacelle ne garde plus sont perdues pour de bon */
		while ((uint16_t)(f->plus_ancien - (uint16_t)(s->cont + 1)) < 0x8000 && (uint16_t)(s->cont + 1) != f->plus_ancien) {
			s->cont++; marquer(s, s->cont, false);
		}
		for (uint16_t q = s->dernier + 1; q != f->seq; q++) if ((uint16_t)(q - s->cont) < 0x8000) marquer(s, q, false);
		s->dernier = f->seq;
	}
	/* mode longue portee : les 3 numeros precedents n'ont jamais ete emis, rien a redemander */
	if (f->drap & AIR_LENT)
		for (int k = 1; k <= 3; k++) { uint16_t q = f->seq - k; uint16_t dq = (uint16_t)(q - s->cont); if (dq && dq < 0x8000) marquer(s, q, true); }
	while (s->cont != s->dernier && vue(s, (uint16_t)(s->cont + 1))) { s->cont++; marquer(s, s->cont, false); }
	return true;
}

void air_suivi_acq(const air_suivi_t *s, air_acq_t *a)
{
	a->sess = s->sess; a->cont = s->cont; a->dernier = s->dernier; a->masque = 0;
	for (int i = 0; i < 64; i++) {
		uint16_t q = s->cont + 2 + i;
		if ((uint16_t)(s->dernier - q) < 0x8000 && vue(s, q)) a->masque |= 1ULL << i;
	}
}

int air_manquantes(const air_acq_t *a, uint16_t seq_courant, uint16_t *out, int max)
{
	int n = 0;
	uint16_t q = a->cont + 1;
	for (int i = -1; i < 64 && n < max; i++, q++) {
		if (i >= 0 && (a->masque >> i) & 1) continue;
		uint16_t d = (uint16_t)(seq_courant - q);
		if (d == 0 || d > 0x8000) break;                      /* trame courante ou future : fin */
		out[n++] = q;
	}
	return n;
}
