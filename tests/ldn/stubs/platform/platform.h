#pragma once
#include <stddef.h>
#include <stdint.h>
typedef struct { void *p; } PlatMutex;
#define PLAT_MUTEX_INIT {0}
typedef void (*PlatThreadFn)(void *);
int plat_thread_spawn(PlatThreadFn fn, void *arg, const char *name, size_t stack);
uint64_t plat_now_ns(void);
void plat_wait_ns(uint64_t ns);
void plat_mutex_lock(PlatMutex *m);
void plat_mutex_unlock(PlatMutex *m);
