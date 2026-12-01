/* Bouchon minimal de Zephyr pour compiler la logique des firmwares sur ordinateur (essais). */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
extern int64_t essai_ms;                      /* horloge simulee */
static inline int64_t k_uptime_get(void) { return essai_ms; }
static inline uint32_t k_uptime_get_32(void) { return (uint32_t)essai_ms; }
static inline int32_t k_msleep(int32_t ms) { essai_ms += ms; return 0; }
static inline void *k_malloc(size_t n) { return malloc(n); }
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#define __packed __attribute__((packed))
struct k_spinlock { int x; };
typedef int k_spinlock_key_t;
static inline k_spinlock_key_t k_spin_lock(struct k_spinlock *l) { (void)l; return 0; }
static inline void k_spin_unlock(struct k_spinlock *l, k_spinlock_key_t k) { (void)l; (void)k; }
struct k_mutex { int x; };
#define K_MUTEX_DEFINE(n) struct k_mutex n
static inline int k_mutex_lock(struct k_mutex *m, int t) { (void)m; (void)t; return 0; }
static inline int k_mutex_unlock(struct k_mutex *m) { (void)m; return 0; }
#define K_FOREVER 0
