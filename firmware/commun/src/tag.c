#include "tag.h"
#include "sha256.h"
#include <string.h>

static const uint8_t *champ_fab(const uint8_t *ad, int len, int *l)
{
	for (int i = 0; i + 1 < len;) {
		int n = ad[i];
		if (!n || i + 1 + n > len) return NULL;
		if (ad[i + 1] == 0xFF && n >= 3) { *l = n - 1; return ad + i + 2; }
		i += n + 1;
	}
	return NULL;
}
bool tag_lire(const uint8_t *ad, int len, tag_trame_t *t)
{
	int l; const uint8_t *m = champ_fab(ad, len, &l);
	if (!m || l < 11 || m[0] != 0xFF || m[1] != 0xFF || m[2] != 'F' || m[3] != 'R' || m[4] != TAG_FORMAT) return false;
	if (!m[5] || m[5] > 250) return false;
	t->id = m[5]; t->seq = m[6]; t->pile = m[7]; t->etat = m[8]; t->ack = m[9]; t->drap = m[10];
	t->prec = l >= 13 ? m[11] : 0; t->cours = l >= 13 ? m[12] : 0;   /* chrono du tag (firmware 5) */
	return true;
}
static void signe(uint8_t tag, uint8_t num, uint8_t ordre, const uint8_t *cle, uint8_t out[4])
{
	if (!cle) { memset(out, 0, 4); return; }
	uint8_t m[3] = { tag, num, ordre }, h[32];
	fr_hmac_sha256(cle, 32, m, 3, h);
	memcpy(out, h, 4);
}
int ordre_annonce(uint8_t *ad, uint8_t tag, uint8_t num, uint8_t ordre, const uint8_t *cle)
{
	int i = 0;
	ad[i++] = 2; ad[i++] = 0x01; ad[i++] = 0x06;              /* drapeaux */
	ad[i++] = 12; ad[i++] = 0xFF; ad[i++] = 0xFF; ad[i++] = 0xFF; ad[i++] = 'F'; ad[i++] = 'O';
	ad[i++] = tag; ad[i++] = num; ad[i++] = ordre;
	signe(tag, num, ordre, cle, ad + i); i += 4;
	return i;
}
bool ordre_entete(const uint8_t *ad, int len, uint8_t *tag, uint8_t *num, uint8_t *ordre)
{
	int l; const uint8_t *m = champ_fab(ad, len, &l);
	if (!m || l < 11 || m[0] != 0xFF || m[1] != 0xFF || m[2] != 'F' || m[3] != 'O') return false;
	*tag = m[4]; *num = m[5]; *ordre = m[6];
	return true;
}
bool ordre_lire(const uint8_t *ad, int len, uint8_t *tag, uint8_t *num, uint8_t *ordre, const uint8_t *cle)
{
	int l; const uint8_t *m = champ_fab(ad, len, &l);
	if (!m || l < 11 || m[0] != 0xFF || m[1] != 0xFF || m[2] != 'F' || m[3] != 'O') return false;
	uint8_t s[4]; signe(m[4], m[5], m[6], cle, s);
	if (cle && memcmp(s, m + 7, 4)) return false;
	*tag = m[4]; *num = m[5]; *ordre = m[6];
	return true;
}
