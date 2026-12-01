/* Mini-cadre d'essais : VERIF(condition, message...) ; le programme renvoie le nombre d'echecs. */
#pragma once
#include <stdio.h>
#include <stdint.h>
static int essai_echecs, essai_total;
#define VERIF(c, ...) do { essai_total++; if (!(c)) { essai_echecs++; printf("  ECHEC %s:%d : ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define BILAN(nom) (printf("%s : %d verifications, %d echec(s)\n", nom, essai_total, essai_echecs), essai_echecs ? 1 : 0)
static inline uint32_t alea32(uint32_t *s) { *s ^= *s << 13; *s ^= *s >> 17; *s ^= *s << 5; return *s; }
static inline double alea01(uint32_t *s) { return (alea32(s) >> 8) / 16777216.0; }
static inline double gauss(uint32_t *s) { double a = alea01(s) + 1e-9, b = alea01(s); extern double sqrt(double), log(double), cos(double); return sqrt(-2 * log(a)) * cos(6.283185307 * b); }
