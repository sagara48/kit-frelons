/* Cap a l'arret par gyroscope (facultatif) : centrale 6 axes branchee sur le bus des voies (I2C du chef), carte posee
 * a plat, axe Z vers le haut. Reconnue au demarrage : MPU-6050/6500 (0x68/0x69) ou LSM6DS3/DSO (0x6A/0x6B).
 * Cap = derniere route GPS fiable (vitesse >= vmin) + rotation mesuree depuis ; biais du gyroscope appris a l'arret.
 * Marche arriere : route GPS opposee (> 135 deg) au cap du gyroscope a petite vitesse. Sans centrale : cap GPS seul. */
#include "chef.h"
#include <zephyr/drivers/i2c.h>
#include <math.h>

static const struct device *bus = DEVICE_DT_GET(DT_NODELABEL(i2c0));
static enum { AUCUNE, C_MPU, C_LSM } type;
static uint8_t adr;
static float cap_g = -1, biais;                   /* cap tenu par le gyroscope, biais (deg/s) */
static int etat;                                  /* 0 GPS seul, 1 gyroscope, 2 gyroscope en marche arriere */
static struct k_spinlock lk;

static int lire(uint8_t r, uint8_t *b, int n) { return i2c_write_read(bus, adr, &r, 1, b, n); }
static int ecrire(uint8_t r, uint8_t v) { uint8_t b[2] = { r, v }; return i2c_write(bus, b, 2, adr); }

static bool detecter(void)
{
	static const uint8_t mpu[] = { 0x68, 0x69 }, lsm[] = { 0x6A, 0x6B };
	uint8_t w;
	for (int i = 0; i < 2; i++) {
		adr = mpu[i];
		if (!lire(0x75, &w, 1) && (w == 0x68 || (w >= 0x70 && w <= 0x75))) {
			ecrire(0x6B, 0x01); ecrire(0x1A, 0x03); ecrire(0x1B, 0x00);   /* reveil, filtre 44 Hz, +-250 deg/s */
			type = C_MPU; return true;
		}
	}
	for (int i = 0; i < 2; i++) {
		adr = lsm[i];
		if (!lire(0x0F, &w, 1) && (w == 0x69 || w == 0x6A || w == 0x6C)) {
			ecrire(0x11, 0x40);                                    /* gyroscope 104 Hz, +-250 deg/s */
			type = C_LSM; return true;
		}
	}
	return false;
}
/* vitesse de rotation autour de Z (deg/s, positive dans le sens trigonometrique vu de dessus) */
static bool gz(float *v)
{
	uint8_t b[2];
	if (type == C_MPU) { if (lire(0x47, b, 2)) return false; *v = (int16_t)(b[0] << 8 | b[1]) / 131.f; return true; }
	if (type == C_LSM) { if (lire(0x26, b, 2)) return false; *v = (int16_t)(b[1] << 8 | b[0]) * 0.00875f; return true; }
	return false;
}

static void tache(void)
{
	k_msleep(1500);
	if (!detecter()) return;                                       /* pas de centrale : rien a faire */
	int64_t t = k_uptime_get();
	for (;;) {
		k_msleep(20);
		int64_t now = k_uptime_get(); float dt = (now - t) / 1000.f; t = now;
		float w;
		if (!gz(&w)) continue;
		gps_t *g = &g_gps;
		bool frais = g->fix && now - g->vu_ms < 2000;
		k_spinlock_key_t k = k_spin_lock(&lk);
		if (frais && g->kmh < 1) biais = biais * 0.98f + w * 0.02f;   /* a l'arret : apprend le biais */
		if (cap_g >= 0) cap_g = fmodf(cap_g - (w - biais) * dt + 720, 360);   /* rotation a gauche = cap qui diminue */
		if (frais && g->cap >= 0 && g->kmh >= g_cfg.vmin) {
			float d = fabsf(fmodf(g->cap - cap_g + 540, 360) - 180);
			if (cap_g < 0 || d < 135) { cap_g = g->cap; etat = 0; }   /* route GPS fiable : reference */
			else etat = 2;                                         /* route opposee au cap : marche arriere */
		} else if (cap_g >= 0) {
			etat = etat == 2 ? 2 : 1;
			if (frais && g->kmh >= 2 && g->cap >= 0 && fabsf(fmodf(g->cap - cap_g + 540, 360) - 180) > 135) etat = 2;
			else if (frais && g->kmh >= 2 && g->cap >= 0) etat = 1;
		}
		k_spin_unlock(&lk, k);
	}
}
K_THREAD_DEFINE(imu_t, 1024, tache, NULL, NULL, NULL, 9, 0, 0);

bool imu_presente(void) { return type != AUCUNE; }
/* cap de la voiture (deg) : gyroscope s'il tient le cap, sinon route GPS ; *source = 0 GPS, 1 gyroscope, 2 marche arriere */
float cap_voiture(int *source)
{
	gps_t *g = &g_gps;
	k_spinlock_key_t k = k_spin_lock(&lk);
	float c = -1; int s = 0;
	if (type != AUCUNE && cap_g >= 0 && (etat || g->kmh < g_cfg.vmin)) { c = cap_g; s = etat ? etat : 1; }
	k_spin_unlock(&lk, k);
	if (c < 0) { s = 0; c = g->fix && g->cap >= 0 && g->kmh >= g_cfg.vmin ? g->cap : -1; }
	if (source) *source = s;
	return c;
}
