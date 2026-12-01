/* Boite noire : anneau de lignes R dans la memoire W25Q32 (4 Mo), relu par « bn <utc> » apres une coupure de liaison.
 * Enregistrements de 128 octets : numero (u32), utc (u32), longueur (u8), texte. Secteurs de 4 ko effaces a l'avance. */
#include "chef.h"
#include <zephyr/drivers/flash.h>
#include <string.h>

#define TE 128
#define SECT 4096
#define PAR_SECT (SECT / TE)
#define MAX_RELU 6000
typedef struct __packed { uint32_t num, utc; uint8_t len; char txt[TE - 9]; } enr_t;

static const struct device *mem = DEVICE_DT_GET(DT_NODELABEL(memoire));
static uint32_t taille, n_enr, pos, num;
static bool ok;
static K_MUTEX_DEFINE(mx);

static uint32_t num_a(uint32_t i) { uint32_t n = 0xffffffff; flash_read(mem, (off_t)i * TE, &n, 4); return n; }

void boite_init(void)
{
	uint64_t t = 0;
	if (!device_is_ready(mem) || flash_get_size(mem, &t) || t < SECT * 4) return;
	taille = (uint32_t)t; n_enr = taille / TE;
	/* dernier enregistrement ecrit : plus grand numero parmi les premiers de chaque secteur, puis dans ce secteur */
	uint32_t best = 0, bs = 0; bool vu = false;
	for (uint32_t s = 0; s < taille / SECT; s++) { uint32_t n = num_a(s * PAR_SECT); if (n != 0xffffffff && (!vu || n > best)) { best = n; bs = s; vu = true; } }
	if (!vu) { pos = 0; num = 1; flash_erase(mem, 0, SECT); }
	else {
		uint32_t i = bs * PAR_SECT, j = i;
		while (j + 1 < i + PAR_SECT && num_a(j + 1) != 0xffffffff) j++;
		num = num_a(j) + 1; pos = (j + 1) % n_enr;
		if (pos % PAR_SECT == 0) flash_erase(mem, (off_t)pos * TE, SECT);
	}
	ok = true;
}

void boite_ecrire(const char *ligne, int64_t utc)
{
	if (!ok) return;
	enr_t e; memset(&e, 0xff, sizeof e);
	e.num = num++; e.utc = (uint32_t)utc; e.len = (uint8_t)MIN(strlen(ligne), sizeof e.txt);
	memcpy(e.txt, ligne, e.len);
	k_mutex_lock(&mx, K_FOREVER);
	flash_write(mem, (off_t)pos * TE, &e, sizeof e);
	pos = (pos + 1) % n_enr;
	if (pos % PAR_SECT == 0) flash_erase(mem, (off_t)pos * TE, SECT);   /* prochain secteur, le plus ancien */
	k_mutex_unlock(&mx);
}

/* parcourt du plus ancien au plus recent ; f renvoie false pour arreter */
static void parcourir(bool (*f)(const enr_t *, void *), void *u)
{
	uint32_t fin = pos, i = (pos / PAR_SECT + 1) % (n_enr / PAR_SECT) * PAR_SECT;   /* debut du secteur suivant = le plus ancien */
	enr_t e;
	for (uint32_t k = 0; k < n_enr && i != fin; k++, i = (i + 1) % n_enr) {
		if (flash_read(mem, (off_t)i * TE, &e, sizeof e) || e.num == 0xffffffff || e.len > sizeof e.txt) continue;
		if (!f(&e, u)) return;
	}
}
typedef struct { uint32_t depuis, n, sauter, envoyes; } rel_t;
static bool compter(const enr_t *e, void *u) { rel_t *r = u; if (e->utc >= r->depuis && e->utc) r->n++; return true; }
static bool envoyer(const enr_t *e, void *u)
{
	rel_t *r = u;
	if (e->utc < r->depuis || !e->utc) return true;
	if (r->sauter) { r->sauter--; return true; }
	lien_printf("b,%.*s", e->len, e->txt); r->envoyes++;
	return lien_connecte();
}
void boite_relire(int64_t depuis)
{
	if (!ok) { lien_printf("K,BN,FIN,0"); return; }
	rel_t r = { .depuis = depuis > 0 ? (uint32_t)depuis : 1 };
	/* sans verrou : la boucle des releves continue d'ecrire pendant la relecture */
	parcourir(compter, &r);
	bool tronque = r.n > MAX_RELU;
	r.sauter = tronque ? r.n - MAX_RELU : 0;
	parcourir(envoyer, &r);
	lien_printf("K,BN,%s,%u", tronque ? "TRONQUE" : "FIN", r.envoyes);
}
