/* Chargeur 6 places : chaque place recoit le 3,0 V par 2,2 kOhm (charge lente de la pile du tag) ; le CH32V003 mesure
 * la tension de chaque pile, allume la LED de la place et affiche l'etat sur l'OLED (SSD1306 128 x 64, 0x3C).
 *   LED eteinte : place vide (ou pile pleine retiree / remise : la mesure ne les distingue pas)
 *   LED clignotant lentement : en charge ; LED allumee : pleine (30 min, puis eteinte) ; clignotement rapide : defaut
 *   ou pile usee (« U » : pleine en moins de 10 min depuis moins de 2,5 V, ou pas pleine apres 4 h) ;
 *   double eclat : toujours en charge apres 8 h (« ! », RETIRER PILE n)
 * Au demarrage : verification que les places 5 (PA1) et 6 (PA2) ne sont pas reliees (defaut des cartes rev2). */
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <hal_ch32fun.h>
#include <string.h>
#include "police.h"

#define NP 6
#define OLED 0x3C
/* voies analogiques des places : PD3 A4, PD4 A7, PD5 A5, PD6 A6, PA1 A1, PA2 A0 */
static const uint8_t VOIE[NP] = { 4, 7, 5, 6, 1, 0 };
static const struct gpio_dt_spec led[NP] = { GPIO_DT_SPEC_GET(DT_NODELABEL(led1), gpios), GPIO_DT_SPEC_GET(DT_NODELABEL(led2), gpios),
	GPIO_DT_SPEC_GET(DT_NODELABEL(led3), gpios), GPIO_DT_SPEC_GET(DT_NODELABEL(led4), gpios),
	GPIO_DT_SPEC_GET(DT_NODELABEL(led5), gpios), GPIO_DT_SPEC_GET(DT_NODELABEL(led6), gpios) };
static const struct device *bus = DEVICE_DT_GET(DT_NODELABEL(i2c1));

enum { VIDE, CHARGE, PLEIN, DEFAUT, EXCLUE, USEE, RETIRER };
static uint8_t etat[NP]; static uint16_t mv[NP]; static int32_t plein_depuis[NP];
/* debut de la charge en cours (s) et tension de depart (mV) : pile usee si pleine en moins de 10 min en partant de
 * moins de 2,5 V, ou pas pleine apres 4 h ; toujours en charge apres 8 h : a retirer (pas d'interrupteur par place) */
static int32_t charge_depuis[NP]; static uint16_t v_depart[NP];
static uint16_t vdd = 3000;
static bool oled_ok, court_56;

/* ---------- convertisseur analogique (registres, pas de pilote Zephyr) ---------- */
static void adc_init(void)
{
	RCC->APB2PCENR |= RCC_APB2Periph_ADC1 | RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOD;
	RCC->CFGR0 &= ~RCC_ADCPRE;                                /* ADC a HCLK/2 = 24 MHz */
	/* PA1, PA2, PD3-PD6 en entree analogique */
	GPIOA->CFGLR &= ~((0xF << 4) | (0xF << 8));
	GPIOD->CFGLR &= ~((0xF << 12) | (0xF << 16) | (0xF << 20) | (0xF << 24));
	ADC1->SAMPTR2 = 0x3FFFFFFF;                               /* 241 cycles pour toutes les voies 0-9 */
	ADC1->SAMPTR1 = 0x3F;
	ADC1->CTLR2 = ADC_ADON | ADC_EXTSEL | ADC_TSVREFE;        /* declenchement logiciel, reference interne en marche */
	k_busy_wait(100);
	ADC1->CTLR2 |= ADC_RSTCAL; while (ADC1->CTLR2 & ADC_RSTCAL);
	ADC1->CTLR2 |= ADC_CAL; while (ADC1->CTLR2 & ADC_CAL);
}
static uint16_t lire(uint8_t voie)
{
	ADC1->RSQR3 = voie;
	ADC1->STATR &= ~ADC_EOC;
	ADC1->CTLR2 |= ADC_SWSTART;
	for (int i = 0; i < 10000 && !(ADC1->STATR & ADC_EOC); i++);
	return ADC1->RDATAR & 0x3FF;
}
static uint16_t moyenne(uint8_t voie) { uint32_t s = 0; for (int i = 0; i < 16; i++) s += lire(voie); return s / 16; }

/* ---------- OLED ---------- */
static void oled_cmd(const uint8_t *c, int n) { uint8_t b[8] = { 0x00 }; memcpy(b + 1, c, n); if (i2c_write(bus, b, n + 1, OLED)) oled_ok = false; }
static void oled_init(void)
{
	static const uint8_t init[] = { 0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40, 0x8D, 0x14, 0x20, 0x02, 0xA1, 0xC8,
					0xDA, 0x12, 0x81, 0x8F, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF };
	oled_ok = true;
	for (unsigned i = 0; i < sizeof init && oled_ok; i++) oled_cmd(&init[i], 1);
}
/* une ligne de 21 caracteres sur la page p (0-7) */
static void oled_ligne(int p, const char *s)
{
	if (!oled_ok) return;
	uint8_t c[3] = { (uint8_t)(0xB0 | p), 0x00, 0x10 };
	oled_cmd(c, 3);
	uint8_t b[1 + 6 * 7]; b[0] = 0x40;
	bool fin = false;
	for (int bloc = 0; bloc < 3; bloc++) {                    /* 3 envois de 7 caracteres (petit tampon : 2 ko de RAM) */
		for (int k = 0; k < 7; k++) {
			char ch = fin ? ' ' : s[bloc * 7 + k];
			if (!ch) { fin = true; ch = ' '; }
			if (ch < 32 || ch > 126) ch = '?';
			memcpy(b + 1 + 6 * k, POLICE[ch - 32], 6);
		}
		if (i2c_write(bus, b, sizeof b, OLED)) { oled_ok = false; return; }
	}
}

/* petit formatage sans printf (flash comptee) */
static char *nombre(char *o, int v, int chiffres) { char t[6]; int n = 0; do { t[n++] = '0' + v % 10; v /= 10; } while (v || n < chiffres); while (n) *o++ = t[--n]; return o; }

static void afficher(void)
{
	static const char *NOM[] = { "vide", "en charge", "pleine", "defaut", "5-6 reliees", "U usee ?", "! retirer" };
	oled_ligne(0, "Chargeur Frelons");
	for (int i = 0; i < NP; i++) {
		char l[22], *o = l;
		*o++ = '1' + i; *o++ = ' ';
		if (etat[i] == CHARGE || etat[i] == PLEIN || etat[i] == DEFAUT || etat[i] == USEE || etat[i] == RETIRER) {
			o = nombre(o, mv[i] / 1000, 1); *o++ = '.'; o = nombre(o, (mv[i] % 1000) / 10, 2); *o++ = 'V'; *o++ = ' ';
		}
		const char *n = NOM[etat[i]]; while (*n && o < l + 21) *o++ = *n++;
		*o = 0;
		oled_ligne(1 + i, l);
	}
	/* derniere ligne : alerte (pile a retirer, pile usee) ou tension d'alimentation */
	char l[22] = "alim ", *o = l + 5;
	o = nombre(o, vdd / 1000, 1); *o++ = '.'; o = nombre(o, (vdd % 1000) / 10, 2); *o++ = 'V'; *o = 0;
	for (int i = 0; i < NP; i++) if (etat[i] == USEE) { memcpy(l, "PILE x USEE ?", 14); l[5] = '1' + i; }
	for (int i = 0; i < NP; i++) if (etat[i] == RETIRER) { memcpy(l, "RETIRER PILE x", 15); l[13] = '1' + i; }
	oled_ligne(7, l);
}

/* ---------- places ---------- */
static void verifier_56(void)
{
	/* PA1 tiree a la masse 20 us : si PA2 suit, les places 5 et 6 sont reliees (rev2 non reparee) */
	if (moyenne(1) < 900 || moyenne(0) < 900) return;         /* une pile en charge : verification au prochain demarrage */
	GPIOA->BCR = 1 << 1;
	GPIOA->CFGLR = (GPIOA->CFGLR & ~(0xF << 4)) | (0x1 << 4); /* sortie 10 MHz */
	uint16_t v = lire(0);
	GPIOA->CFGLR &= ~(0xF << 4);                              /* retour en analogique */
	court_56 = v < 512;
	if (court_56) etat[4] = etat[5] = EXCLUE;
}

static void mesurer(void)
{
	uint16_t r = moyenne(8);                                  /* reference interne 1,2 V */
	if (r > 300) vdd = (uint16_t)(1200UL * 1023 / r);
	int32_t now = k_uptime_get_32() / 1000;
	for (int i = 0; i < NP; i++) {
		if (etat[i] == EXCLUE) continue;
		mv[i] = (uint16_t)((uint32_t)moyenne(VOIE[i]) * vdd / 1023);
		int haut = vdd - 30;                                      /* pile pleine ou place vide : tension du rail */
		uint8_t e = etat[i];
		bool en_charge = e == CHARGE || e == USEE || e == RETIRER;
		if (mv[i] < 1500) e = DEFAUT;                             /* pile a plat, a l'envers ou court-circuit */
		else if (mv[i] < haut) {
			if (!en_charge) { e = CHARGE; charge_depuis[i] = now; v_depart[i] = mv[i]; }
			else if (now - charge_depuis[i] > 8 * 3600) e = RETIRER;
			else if (now - charge_depuis[i] > 4 * 3600) e = USEE;
		}
		else if (en_charge) {
			bool trop_vite = now - charge_depuis[i] < 600 && v_depart[i] < 2500;   /* pleine en moins de 10 min */
			e = trop_vite || e == USEE ? USEE : PLEIN; plein_depuis[i] = now;
		}
		else if ((e == PLEIN || e == USEE) && now - plein_depuis[i] > 1800) e = VIDE;
		else if (e == DEFAUT || e == RETIRER) e = VIDE;
		etat[i] = e;
	}
}

int main(void)
{
	for (int i = 0; i < NP; i++) gpio_pin_configure_dt(&led[i], GPIO_OUTPUT_ACTIVE);   /* essai des LED */
	/* chien de garde independant (LSI 128 kHz / 64 : 2 ms par pas, 1000 pas = 2 s) */
	IWDG->CTLR = 0x5555; IWDG->PSCR = 4; IWDG->RLDR = 1000; IWDG->CTLR = 0xAAAA; IWDG->CTLR = 0xCCCC;
	adc_init();
	oled_init();
	k_msleep(500);
	verifier_56();
	for (int t = 0; ; t++) {
		if (t % 4 == 0) mesurer();
		if (t % 8 == 0) { if (!oled_ok && t % 80 == 0) oled_init(); afficher(); }
		for (int i = 0; i < NP; i++) {
			bool on = etat[i] == PLEIN || (etat[i] == CHARGE && (t / 4) % 2 == 0)
				  || ((etat[i] == DEFAUT || etat[i] == EXCLUE || etat[i] == USEE) && t % 2 == 0)   /* clignotement rapide */
				  || (etat[i] == RETIRER && (t % 8 == 0 || t % 8 == 2));                            /* double eclat */
			gpio_pin_set_dt(&led[i], on);
		}
		IWDG->CTLR = 0xAAAA;
		k_msleep(125);
	}
}
