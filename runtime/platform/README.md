# runtime/platform

The OS layer of the runtime: threads, time, locks, files.

| File | What it is |
|---|---|
| `common.c` | The parts of platform.h built on its locks rather than on the OS: recursive mutexes, one-time initialisation and events |
| `fp_x86.h` | FP control on x86-64: MXCSR (rounding control bits 13-14, FTZ bit 15, DAZ bit 6, exception flags and masks) |
| `linux.c` | Linux implementation of platform.h |
| `platform.h` | Platform layer: threads, time, locks, atomics, files |
| `win32.c` | Windows implementation of platform.h: CreateThread, QueryPerformanceCounter, high-resolution waitable timers, SRW locks and condition variables |
