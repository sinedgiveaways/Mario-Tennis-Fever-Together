#pragma once
#include <stdint.h>
void rt_log(const char *fmt, ...);
void kern_signal_system_event(uint64_t event_id);
int kern_core_away(void);
void kern_core_back(int *out);
