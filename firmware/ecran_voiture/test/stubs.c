/* Bouchons pour compiler le coeur de l'ecran sur PC (test_coeur.c). */
#include "toit_app.h"
#include <stdio.h>
#include <time.h>
#ifndef REJEU                                                     /* rejouer.c fournit sa propre horloge */
static int64_t t_ms; int64_t esp_timer_get_time(void) { return (t_ms += 50) * 1000; }
#endif
void state_save(void) {} void releves_log(const char *l) {} void releves_flush(void) {}
void journal_event(const char *f, ...) {} int64_t utc_now(void) { return 0; }
void alert_new_tag(uint8_t id) {} void alert_level(int r) {} void alert_beep(int ms) {} void alert_arrive(int s) {}
void alert_first_tag(uint8_t id) {} void alert_lipo(int l) {} void alert_hot(void) {} void alert_lost(void) {} void alert_ready(void) {} void tw_auto_tick(double a, double b) {}
bool g_noclic;
