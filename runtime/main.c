// mtf-recomp.exe entry: reserves the guest address space, parses the command line and runs one mode.
//
//   mtf-recomp.exe [--exefs DIR] [--romfs DIR] [--profile DIR] <mode>
//     --selftest        layout, dispatch table, host-function registry and memory SVCs; needs no game files
//     --probe-loader    load and relocate the modules, list overrides and unresolved imports
//     --capture-nro     run the game until nn::ro::LoadModule and save the decoded NRO (verified against the NRR)
//     --boot            run the game with boot checkpoints
//     (no mode)         run the game
//
// Also here: the runtime services the generated code calls besides rt_dispatch and rt_svc (rt_brk, rt_udf,
// rt_ticks, the function profiler hook), logging, SHA-256, and the crash reporter.
// Contains adapted code under the MIT licence: authors and licence texts in THIRD_PARTY_NOTICES.md.
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cfg.h"
#include "game_abi.h"
#include "host.h"
#include "ov.h"
#include "ui_text.h"
#include "ui/launcher/launcher.h"
#include "ui/launcher/launcher_firewall.h"
#include "platform/platform.h"
#include "players.h"
#include "sha256.h"
#include "steam_rpt.h"

#define MAX_MODULES 16

// ---- logging, tracing, hashing
unsigned rt_trace;

// Log file. A game run whose stderr is not a file already (started from Explorer, a shortcut or a console) also
// writes its log to logs\mtf-together-<date>-<time>.log of the game folder (cfg_game_dir), so a player has one to
// attach to a report; a run with `2> file` keeps that file. Each start has its own name, as the diagnostics do (the maintainer,
// 26/12/2026: two logs sent one after the other must never be confused); the LOG_KEEP newest stay. A file stops at 64 MiB
// (MTF_TRACE can write that much). Lines from before log_open wait in a static buffer: mem_init runs first so that
// nothing else lands in the guest address space, and an earlier open would put the CRT's heap there.
#define LOG_KEEP 10
#define LOG_CAP (64ull << 20)
enum { LOG_EARLY, LOG_FILE, LOG_OFF };
static int g_log_state;
static PlatAppend *g_log_file;
static char g_log_path[PLAT_PATH_MAX * 3];
const char *rt_log_file(void) { return g_log_path; }   // the menu's "Open log folder": "" without a log
static char g_log_early[32768];
static size_t g_log_early_n;
static uint64_t g_log_bytes;

void rt_log_raw(const char *p, size_t n) {
    fwrite(p, 1, n, stderr);
    int state = __atomic_load_n(&g_log_state, __ATOMIC_ACQUIRE);
    if (state == LOG_EARLY) {
        size_t at = __atomic_fetch_add(&g_log_early_n, n, __ATOMIC_RELAXED);
        if (at + n <= sizeof g_log_early) memcpy(g_log_early + at, p, n);
    } else if (state == LOG_FILE) {
        uint64_t at = __atomic_fetch_add(&g_log_bytes, n, __ATOMIC_RELAXED);
        if (at + n <= LOG_CAP) {
            plat_append_write(g_log_file, p, n);
        } else if (at <= LOG_CAP) {   // the first write past the cap says so, once
            static const char cut[] = "[host] log: the file reached 64 MiB, the rest of this run goes to stderr only\n";
            plat_append_write(g_log_file, cut, sizeof cut - 1);
        }
    }
}

void rt_vlogf(const char *fmt, va_list ap) {
    char buf[2048];
    int n = vsnprintf(buf, sizeof buf, fmt, ap);
    if (n > 0) rt_log_raw(buf, n < (int)sizeof buf ? (size_t)n : sizeof buf - 1);
}

void rt_logf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    rt_vlogf(fmt, ap);
    va_end(ap);
}

void rt_log(const char *fmt, ...) {
    char buf[2048];
    int n = snprintf(buf, sizeof buf, "[host] ");
    va_list ap;
    va_start(ap, fmt);
    int k = vsnprintf(buf + n, sizeof buf - n - 1, fmt, ap);
    va_end(ap);
    n = k < 0 ? n : n + k < (int)sizeof buf - 1 ? n + k : (int)sizeof buf - 2;
    buf[n++] = '\n';
    rt_log_raw(buf, n);
}

// The names of logs/'s dated logs (mtf-together-YYYYMMDD-HHMMSS[-n].log), for keeping the newest: their names sort
// by date.
typedef struct { char names[64][64]; int n; const char *prefix; } LogNames;
static int log_name(const char *name, void *ctx) {
    LogNames *l = ctx;
    size_t k = strlen(l->prefix);
    // this prefix's own: the start screen's "mtf-together-launcher-" logs are not the game's "mtf-together-<digit>"
    if (!strncmp(name, l->prefix, k) && name[k] >= '0' && name[k] <= '9' && strlen(name) < sizeof l->names[0] &&
        l->n < 64)
        strcpy(l->names[l->n++], name);
    return 1;
}
static int log_name_cmp(const void *a, const void *b) { return strcmp(a, b); }

// Opens the log file for a game run (game = 1), named prefix<date>-<time>.log, and writes the buffered lines to it;
// anything else drops them. Runs on the main thread before the boot starts other threads.
static void log_open_as(int game, const char *prefix) {
    char dir[PLAT_PATH_MAX * 3], from[PLAT_PATH_MAX * 3 + 80];
    char *cut = NULL;
    // logs/ of the game folder (cfg_game_dir: RecompLauncher's {data}, else beside the program)
    if (game && !plat_stderr_path(dir, sizeof dir) && strlen(cfg_game_dir()) < sizeof dir - sizeof "/logs") {
        strcpy(dir, cfg_game_dir());
        cut = dir + strlen(dir);
    }
    if (cut && (size_t)(cut - dir) + sizeof "/logs" <= sizeof dir) {
        strcpy(cut, "/logs");
        plat_file_mkdir_p(dir);
        // the oldest dated logs go first, so that this one makes LOG_KEEP
        static LogNames old;
        old.n = 0;
        old.prefix = prefix;
        plat_file_list(dir, ".log", log_name, &old);
        qsort(old.names, (size_t)old.n, sizeof old.names[0], log_name_cmp);
        for (int i = 0; i + LOG_KEEP - 1 < old.n; i++) {
            snprintf(from, sizeof from, "%s/%s", dir, old.names[i]);
            plat_fs_unlink(from);
        }
        struct tm t;
        plat_local_time(&t);
        char stamp[32];
        snprintf(stamp, sizeof stamp, "%04d%02d%02d-%02d%02d%02d", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
                 t.tm_hour, t.tm_min, t.tm_sec);
        snprintf(g_log_path, sizeof g_log_path, "%s/%s%s.log", dir, prefix, stamp);
        for (int k = 2; plat_file_exists(g_log_path) && k < 100; k++)   // two starts in the same second
            snprintf(g_log_path, sizeof g_log_path, "%s/%s%s-%d.log", dir, prefix, stamp, k);
        g_log_file = plat_append_open(g_log_path);
    }
    if (!g_log_file) {
        __atomic_store_n(&g_log_state, LOG_OFF, __ATOMIC_RELEASE);
        return;
    }
    size_t n = __atomic_load_n(&g_log_early_n, __ATOMIC_RELAXED);
    if (n > sizeof g_log_early) n = sizeof g_log_early;
    plat_append_write(g_log_file, g_log_early, n);
    g_log_bytes = n;
    __atomic_store_n(&g_log_state, LOG_FILE, __ATOMIC_RELEASE);
    rt_log("log: %s", g_log_path);
}

static void log_open(int game) { log_open_as(game, "mtf-together-"); }

static void parse_trace(void) {
    const char *e = cfg_get("MTF_TRACE");   // no default: nothing is traced when unset
    if (!e) return;
    static const struct { const char *name; unsigned bit; } names[] = {
        {"svc", RT_TRACE_SVC}, {"host", RT_TRACE_HOSTCALL}, {"ipc", RT_TRACE_IPC}, {"fs", RT_TRACE_FS},
        {"gfx", RT_TRACE_GFX}, {"perf", RT_TRACE_PERF}, {"sched", RT_TRACE_SCHED}, {"audio", RT_TRACE_AUDIO},
        {"present", RT_TRACE_PRESENT}, {"all", ~0u}};
    for (const char *p = e; *p;) {
        size_t n = strcspn(p, ",");
        int known = 0;
        for (unsigned i = 0; i < sizeof names / sizeof *names; i++)
            if (strlen(names[i].name) == n && !strncmp(p, names[i].name, n)) rt_trace |= names[i].bit, known = 1;
        if (!known && n) rt_log("MTF_TRACE: unknown item '%.*s' (svc, host, ipc, fs, gfx, perf, sched, audio, present, all)", (int)n, p);
        p += n + (p[n] == ',');
    }
}

void rt_sha256(const void *p, size_t n, uint8_t out[32]) { sha256(p, n, out); }

// ---- configuration
static RtConfig cfg;
const RtConfig *rt_config(void) { return &cfg; }

// ---- runtime services the generated code calls (cpu.h)
// The function-entry hook stays off: the NRO capture and the boot checkpoints use host observers instead.
volatile int g_fnprof = 0;
void fnprof_hit(Cpu *c, uint64_t addr, uint64_t lr, uint64_t x0) { (void)c, (void)addr, (void)lr, (void)x0; }

void rt_brk(Cpu *c, uint32_t imm, uint64_t pc) {
    char at[128], lr[128];
    rt_fatal("brk #%#x at %s (lr %s)", imm, ldr_describe(pc, at, sizeof at), ldr_describe(c->x[30], lr, sizeof lr));
}

void rt_udf(Cpu *c, uint64_t pc) {
    char at[128], lr[128];
    rt_fatal("undefined instruction at %s (lr %s)", ldr_describe(pc, at, sizeof at),
             ldr_describe(c->x[30], lr, sizeof lr));
}

// CNTPCT_EL0 at 31.25 MHz: the Switch 2's counter runs at 31.25 MHz (32 ns a tick; 19.2 MHz on the Switch) and its
// SDK converts with that rate. At 19.2 MHz the game measured 0.61 of the real time and slept its frames out to 37 fps.
// The scale is set before main, so no thread reads it half written, and by the first constructor (priority 101; the
// order between other files' constructors is unspecified), so constructors that read the clock see it set.
static PlatScale tick_scale;

__attribute__((constructor(101))) static void tick_scale_init(void) { tick_scale = plat_scale(31250000u, plat_counter_hz()); }

uint64_t rt_ticks(void) { return plat_scaled(tick_scale, plat_counter()); }

// ---- crash reporter
typedef struct { uintptr_t host; uint64_t guest; } FnRev;
static FnRev *fn_rev;
static uint64_t fn_rev_n;

static int by_host(const void *a, const void *b) {
    uintptr_t x = ((const FnRev *)a)->host, y = ((const FnRev *)b)->host;
    return x < y ? -1 : x > y;
}

// The lifted function that contains a host code address, by the nearest function start below it; 0 outside the lifted
// code. The first call builds the table: make it before other threads can call (the crash reporter, diag_watch_init).
uint64_t rt_lifted_function(uintptr_t rip) {
    if (!fn_rev) {
        static RtModule mods[MAX_MODULES];
        int n = rt_linked_modules(mods, MAX_MODULES);
        uint64_t total = 0;
        for (int i = 0; i < n; i++) total += mods[i].count;
        fn_rev = malloc((total ? total : 1) * sizeof *fn_rev);
        if (!fn_rev) return 0;
        for (int i = 0; i < n; i++)
            for (uint64_t k = 0; k < mods[i].count; k++)
                fn_rev[fn_rev_n++] = (FnRev){(uintptr_t)mods[i].fns[k], mods[i].addrs[k]};
        qsort(fn_rev, fn_rev_n, sizeof *fn_rev, by_host);
    }
    // The lifted code is one range with the host code outside it (kernel.c ap_init checks that); an address above the
    // last function start is taken for host code, which costs only the last function's body.
    if (!fn_rev_n || rip > fn_rev[fn_rev_n - 1].host) return 0;
    uint64_t lo = 0, hi = fn_rev_n;
    while (lo < hi) {
        uint64_t mid = (lo + hi) / 2;
        if (fn_rev[mid].host <= rip) lo = mid + 1;
        else hi = mid;
    }
    return lo ? fn_rev[lo - 1].guest : 0;
}

static int readable(uint64_t a, uint64_t n) { return plat_mem_readable(a, n); }

static void crash_handler(const PlatCrash *x) {
    static volatile int32_t busy;
    if (plat_xchg32(&busy, 1)) plat_exit(71);
    char d[160];
    uintptr_t rip = x->rip;
    rt_logf("FATAL: %s (%#x) at host %p (", x->what, x->code, (void *)rip);
    if (x->module && !*x->module) rt_logf("outside every module)");
    else rt_logf("%s+%#llx)", x->module ? x->module : "mtf-recomp", (unsigned long long)x->offset);
    if (x->access >= 0)
        rt_logf(", %s address %#llx", x->access == 1 ? "writing" : x->access == 8 ? "executing" : "reading",
                (unsigned long long)x->addr);
    rt_log_raw("\n", 1);
    uint64_t f = x->module ? 0 : rt_lifted_function(rip);
    if (f) rt_logf("  in lifted function f_%llx = %s\n", (unsigned long long)f, ldr_describe(f, d, sizeof d));
    // abort and invalid parameter: where the host code called it; a fault in another module: the host calls that led
    // into it
    uintptr_t exe = plat_exe_base();
    for (int i = 0; i < x->nframes; i++) {
        uint64_t g = rt_lifted_function(x->frames[i]);
        rt_logf("  host frame %2d: mtf-recomp+%#llx", i, (unsigned long long)(x->frames[i] - exe));
        if (g) rt_logf(" in lifted function f_%llx", (unsigned long long)g);
        rt_log_raw("\n", 1);
    }
    Cpu *c = kern_cpu();
    if (c) {
        for (int i = 0; i < 31; i++)
            rt_logf("  x%-2d %016llx%s", i, (unsigned long long)c->x[i], i % 4 == 3 ? "\n" : "");
        rt_logf("  sp  %016llx\n  pc  %016llx  lr %s\n", (unsigned long long)c->sp, (unsigned long long)c->pc,
                ldr_describe(c->x[30], d, sizeof d));
        const char *hf = hostfn_name(c->pc);   // a host function the game called: which one, not only its slot
        if (hf) rt_logf("  in host function %s\n", hf);
        uint64_t fp = c->x[29];
        for (int n = 0; n < 32 && fp && !(fp & 7) && readable(fp, 16); n++) {
            uint64_t next = LD64(fp), lr = LD64(fp + 8);
            rt_logf("  guest frame %2d: %s\n", n, ldr_describe(lr, d, sizeof d));
            if (next <= fp || next - fp > (64u << 20)) break;
            fp = next;
        }
    } else {
        rt_logf("  not on a guest thread\n");
    }
    // where a faulting address lies: a read of the guest heap with MTF_HEAP_LAZY commits on the fault, so a fault there
    // is a commit that failed, and outside the heap a page the guest never had or gave back
    if (x->access >= 0) {
        const RtGuestLayout *g = mem_layout();
        uint64_t end, fa;
        int st = plat_mem_state(x->addr, x->addr + 1, &end);
        uint32_t err = plat_mem_lazy_failure(&fa);
        const char *where = x->addr - g->heap.base < g->heap.size     ? "the guest heap"
                            : x->addr - g->alias.base < g->alias.size ? "the alias region"
                            : x->addr - g->stack.base < g->stack.size ? "the stack region"
                            : x->addr < RT_ADDRESS_LIMIT              ? "guest addresses outside heap, alias and stack"
                                                                      : "host memory";
        rt_logf("  the address is in %s (heap %#llx+%#llx, alias %#llx+%#llx), page %s\n", where,
                (unsigned long long)g->heap.base, (unsigned long long)g->heap.size, (unsigned long long)g->alias.base,
                (unsigned long long)g->alias.size,
                st == PLAT_MEM_FREE ? "not reserved" : st == PLAT_MEM_RESERVED ? "reserved, not committed"
                : st == PLAT_PROT_NONE ? "committed, no access" : st == PLAT_PROT_READ ? "read-only" : "read-write");
        if (err) rt_logf("  the lazy heap could not commit %#llx (error %u)\n", (unsigned long long)fa, err);
    }
    kern_free_cores_note();
    fflush(stderr);
    plat_exit(71);
}

// ---- self-test: layout, dispatch table, host-function registry, without game files
static int failures;
#define CHECK(cond, ...) do { if (!(cond)) { failures++; printf("  FAIL: " __VA_ARGS__); putchar('\n'); } } while (0)

static double now_s(void) { return (double)plat_now_ns() / 1e9; }

static volatile int host_probe_hits;
static void host_probe(Cpu *c) { host_probe_hits++; c->x[0] = 42; }

// The instruction set build_game.py --cpu compiled for: v3 (AVX2/FMA/BMI2, the default) or v2 (SSE4.2/POPCNT).
#ifndef RT_CPU_LEVEL
#define RT_CPU_LEVEL 3
#endif

#include <cpuid.h>

static void check_cpu(void) {
    unsigned int eax = 0, ebx = 0, ecx = 0, edx = 0;
    __cpuid(1, eax, ebx, ecx, edx);
#if RT_CPU_LEVEL >= 3
    unsigned int eax7 = 0, ebx7 = 0, ecx7 = 0, edx7 = 0;
    __cpuid_count(7, 0, eax7, ebx7, ecx7, edx7);
    int ok = ((ecx >> 12) & 1) && ((ebx7 >> 5) & 1) && ((ebx7 >> 8) & 1);
    printf("cpu: x86-64-v3 (AVX2, FMA, BMI2) %s\n", ok ? "present" : "MISSING");
    CHECK(ok, "the lifted code is built for x86-64-v3");
#else
    int ok = ((ecx >> 20) & 1) && ((ecx >> 23) & 1);
    printf("cpu: x86-64-v2 (SSE4.2, POPCNT) %s\n", ok ? "present" : "MISSING");
    CHECK(ok, "the lifted code is built for x86-64-v2");
#endif
}

// Layout: ascending, no overlap, below 2^39, and inside the window mem_init reserved.
static void check_layout(void) {
    const RtLayoutEntry *lay = rt_layout;
    int n = rt_layout_count;
    printf("layout: %d modules\n", n);
    for (int i = 0; i < n; i++) {
        printf("  %-8s base %#llx  size %#10llx  end %#llx\n", lay[i].name, (unsigned long long)lay[i].base,
               (unsigned long long)lay[i].size, (unsigned long long)(lay[i].base + lay[i].size));
        CHECK(lay[i].size > 0, "%s has size 0", lay[i].name);
        CHECK(lay[i].base % 0x10000 == 0, "%s base is not 64 KiB aligned", lay[i].name);
        CHECK(lay[i].base + lay[i].size <= RT_KERNEL_BASE, "%s reaches into the kernel region", lay[i].name);
        if (i) {
            CHECK(lay[i].base > lay[i - 1].base, "%s base is not above %s", lay[i].name, lay[i - 1].name);
            CHECK(lay[i - 1].base + lay[i - 1].size <= lay[i].base, "%s overlaps %s", lay[i - 1].name, lay[i].name);
        }
        uint64_t end;
        int ours = plat_mem_state(lay[i].base, lay[i].base + 1, &end) == PLAT_MEM_RESERVED;
        CHECK(ours, "%s is not inside the reserved module window", lay[i].name);
    }
    const RtGuestLayout *g = mem_layout();
    printf("guest memory: aslr %#llx+%#llx stack %#llx heap %#llx alias %#llx+%#llx kernel %#llx host functions %#llx\n",
           (unsigned long long)g->aslr.base, (unsigned long long)g->aslr.size, (unsigned long long)g->stack.base,
           (unsigned long long)g->heap.base, (unsigned long long)g->alias.base, (unsigned long long)g->alias.size,
           (unsigned long long)g->kernel.base, (unsigned long long)g->hostfn.base);
    CHECK(g->alias.base + g->alias.size <= lay[0].base && g->heap.base + g->heap.size <= g->alias.base,
          "guest regions overlap");
}

// Every function start dispatches to its own function. The word after a start (unless that is a start too), a
// misaligned address and the word below the module dispatch to nothing.
static void check_modules(const RtModule *mods, int n) {
    uint64_t total = 0;
    for (int i = 0; i < n; i++) {
        const RtModule *m = &mods[i];
        const RtLayoutEntry *l = NULL;
        for (int k = 0; k < rt_layout_count; k++)
            if (!strcmp(rt_layout[k].name, m->name)) l = &rt_layout[k];
        CHECK(l && l->base == m->base && l->size == m->size, "%s: linked base/size differ from the layout", m->name);

        uint64_t bad = 0, bad_neg = 0;
        for (uint64_t k = 0; k < m->count; k++) {
            uint64_t a = m->addrs[k];
            if (rt_dispatch_lookup(a) != m->fns[k] && bad++ < 5)
                printf("  FAIL: %s_fn_addrs[%llu] %#llx does not dispatch to its function\n", m->name,
                       (unsigned long long)k, (unsigned long long)a);
            int next_is_start = k + 1 < m->count && m->addrs[k + 1] == a + 4;
            if ((!next_is_start && rt_dispatch_lookup(a + 4)) || rt_dispatch_lookup(a + 2)) bad_neg++;
        }
        if (rt_dispatch_lookup(m->base - 4)) bad_neg++;
        failures += bad > 0;
        CHECK(!bad_neg, "%s: %llu addresses that are not function starts dispatch to a function", m->name,
              (unsigned long long)bad_neg);
        uint64_t lo = m->count ? m->addrs[0] : 0, hi = m->count ? m->addrs[m->count - 1] : 0;
        printf("  %-8s %8llu functions, first %#llx, last %#llx: %s\n", m->name, (unsigned long long)m->count,
               (unsigned long long)lo, (unsigned long long)hi, bad || bad_neg ? "FAIL" : "ok");
        total += m->count;
    }
    printf("  total    %8llu functions\n", (unsigned long long)total);
}

static void bench(const RtModule *mods, int n) {
    uint64_t total = 0, sink = 0;
    double t0 = now_s();
    for (int i = 0; i < n; i++) {
        for (uint64_t k = 0; k < mods[i].count; k++) sink += (uintptr_t)rt_dispatch_lookup(mods[i].addrs[k]);
        total += mods[i].count;
    }
    double dt = now_s() - t0;
    __asm__ volatile("" ::"r"(sink));
    if (total) printf("lookup: %.1f ns per function start (address order)\n", dt * 1e9 / (double)total);
}

// Memory SVCs without modules: heap, physical memory in the alias region, a stack move, QueryMemory, GetInfo.
static void check_memory(void) {
    const RtGuestLayout *g = mem_layout();
    RtMemoryInfo q;
    uint64_t heap = 0, v = 0;
    int before = failures;
    CHECK(mem_set_heap_size(0x400000, &heap) == 0 && heap == g->heap.base, "SetHeapSize 4 MiB");
    memset((void *)(uintptr_t)heap, 0xAB, 0x400000);
    mem_query(heap + 0x1000, &q);
    CHECK(q.base == heap && q.size == 0x400000 && q.state == 5 && q.perm == 3, "QueryMemory on the heap");
    CHECK(mem_set_heap_size(0x300000, &heap) != 0, "SetHeapSize accepts a size that is not a 2 MiB multiple");

    uint64_t a = g->alias.base + 0x100000;
    CHECK(mem_map_physical(a, 0x10000) == 0, "MapPhysicalMemory");
    ST64(a + 0x8000, 0x1234);
    CHECK(mem_map_physical(a - 0x4000, 0x20000) == 0 && LD64(a + 0x8000) == 0x1234,
          "MapPhysicalMemory over a mapped range lost its contents");
    mem_query(a, &q);
    CHECK(q.base == a - 0x4000 && q.size == 0x20000 && q.state == 5, "QueryMemory on mapped alias pages");
    mem_info(7, &v);
    CHECK(v == 0x400000 + 0x20000, "GetInfo 7 (used memory) %#llx", (unsigned long long)v);

    uint64_t stack = g->stack.base + 0x100000;
    ST64(a + 8, 0x99);
    CHECK(mem_map(stack, a, 0x4000) == 0 && LD64(stack + 8) == 0x99, "MapMemory alias -> stack did not copy");
    ST64(stack + 0x10, 0x5678);
    mem_query(stack, &q);
    CHECK(q.base == stack && q.size == 0x4000 && q.state == 0xB, "QueryMemory on a moved stack");
    mem_query(a, &q);
    CHECK(q.base == a && q.state == 5 && q.perm == 0, "QueryMemory on a moved stack's source");
    CHECK(mem_unmap_physical(a, 0x4000) != 0, "UnmapPhysicalMemory under a moved stack");
    CHECK(mem_unmap(stack, a, 0x4000) == 0 && LD64(a + 0x10) == 0x5678, "UnmapMemory did not copy the stack back");

    CHECK(mem_unmap_physical(a - 0x4000, 0x20000) == 0, "UnmapPhysicalMemory");
    mem_query(a, &q);
    CHECK(q.state == 0 && q.base == g->alias.base && q.size == g->alias.size, "QueryMemory on the free alias region");
    CHECK(mem_map_physical(a, 0x1000) == 0 && LD64(a + 0x10) == 0 && mem_unmap_physical(a, 0x1000) == 0,
          "remapped physical memory is not zeroed");
    // past the pool whatever its size (MTF_APP_POOL, MTF_TEX_HEAP_EXTRA_MB): 4 GiB fits a grown one
    CHECK(mem_map_physical(a, (g->pool + 0x100000) & ~0xfffffull) == 0x10801,
          "MapPhysicalMemory beyond the pool is not LimitReached");
    mem_query(RT_HOSTFN_BASE + 0x40, &q);
    CHECK(q.state == 0x10 && q.base == RT_HOSTFN_BASE, "QueryMemory on the host-function window");
    mem_query(g->alias.base + g->alias.size + 0x1000, &q);
    CHECK(q.state == 3 && q.base == g->alias.base + g->alias.size, "QueryMemory on host memory");
    CHECK(mem_set_heap_size(0, &heap) == 0, "SetHeapSize 0");
    printf("memory: heap, physical memory, stack move, QueryMemory, GetInfo: %s\n", failures > before ? "FAIL" : "ok");
}

static int selftest(void) {
    static RtModule mods[MAX_MODULES];
    int n = rt_linked_modules(mods, MAX_MODULES);

    check_cpu();
    check_layout();
    uint64_t probe = hostfn_register("<selftest probe>", host_probe);

    double t0 = now_s();
    hostfn_seal();
    double dt = now_s() - t0;
    RtDispatchStats s = rt_dispatch_stats();
    printf("dispatch: %d modules linked, table covers %#llx-%#llx: %llu slots, %.1f MiB reserved, built in %.0f ms\n",
           n, (unsigned long long)s.lo, (unsigned long long)s.hi, (unsigned long long)s.slots,
           (double)s.table_bytes / (1 << 20), dt * 1e3);
    check_modules(mods, n);
    CHECK(s.functions > 0, "no functions linked");
    Cpu *c = plat_aligned_alloc(sizeof(Cpu), 64);
    memset(c, 0, sizeof *c);
    uint64_t r = rt_call(c, probe, 1, (uint64_t)7);
    CHECK(rt_dispatch_lookup(probe) && r == 42 && host_probe_hits == 1 && c->x[30] == 0,
          "a registered host function does not dispatch through rt_call");
    // Slots past the registered ones are reserved for modules loaded later (hostfn.c LATE_SLOTS) and do dispatch; an
    // address between slots never does.
    CHECK(!rt_dispatch_lookup(probe + 8), "an address between host-function slots dispatches");
    CHECK(rt_dispatch_lookup(RT_RET_HOST), "the rt_call return sentinel is not registered");
    plat_aligned_free(c);
    bench(mods, n);

    void *k1 = mem_kernel_alloc(0x200, 16), *k2 = mem_kernel_alloc(0x2000, 0x1000);
    CHECK((uintptr_t)k1 - RT_KERNEL_BASE < RT_KERNEL_SIZE && !((uintptr_t)k2 & 0xFFF) && k1 != k2,
          "kernel-region allocation");
    mem_kernel_free(k1, 0x200);
    CHECK(mem_kernel_alloc(0x200, 16) == k1, "a freed kernel-region block is not reused");
    check_memory();

    float used, total, proc;
    plat_mem_info(&used, &total, &proc);
    if (proc >= 0) printf("process: working set %.0f MiB\n", proc);
    printf("selftest: %s (%d failures)\n", failures ? "FAILED" : "passed", failures);
    return failures ? 1 : 0;
}

// --probe-crash-call and --probe-crash-null crash on purpose, to check the report of a fault outside this executable.
// call: strlen in the C runtime library (ucrtbase.dll, libc.so.6) reads address 8, the way a driver faults inside a
// call the host made; the report names the library and the host frames that called it. null: a call through a null
// function pointer, which leaves rip at 0, outside every module. Both end with exit code 71 and a FATAL line in the
// log.
static size_t (*volatile probe_strlen)(const char *) = strlen;
static void (*volatile probe_null)(void);

static int probe_crash(int null) {
    if (null) probe_null();
    else printf("%zu\n", probe_strlen((const char *)(uintptr_t)8));
    printf("probe-crash: still running, the crash did not happen\n");
    return 1;
}

// A default content path the glue wrote relative (an installed folder: recomp/glue.py --portable) is taken from the
// game folder (cfg_game_dir: RecompLauncher's {data}, else the program's), so the folder can be moved; an absolute one
// (a developer build) is used as it is.
static const char *in_game_dir(const char *path) {
    if (!path || !*path || path[0] == '/' || path[0] == '\\' || path[1] == ':') return path;
    static char buf[3][PLAT_PATH_MAX];
    static int next;
    char *b = buf[next++ % 3];
    if (snprintf(b, PLAT_PATH_MAX, "%s/%s", cfg_game_dir(), path) >= PLAT_PATH_MAX) return path;
    return b;
}

static int usage(const char *argv0) {
    fprintf(stderr, "usage: %s [--exefs DIR] [--romfs DIR] [--profile DIR] [--selftest | --probe-loader | "
                    "--probe-crash-call | --probe-crash-null | --capture-nro | --boot]\n", argv0);
    return 2;
}

// The start screen (ui/launcher/launcher.cpp) comes first on a plain start: no argument, or --launcher. Play runs the
// process again with MTF_LAUNCHED=1, so the game claims its address space in a fresh process (and the window's
// libraries are gone). MTF_NO_LAUNCHER=1, --play or any mode go straight to the game. Before game_host_load: a folder
// not set up yet has no mtf-game.dll.
// Steam launch options `"...\\Mtf-together.exe" %command%` on a Steam game (docs/remote-play.md: RetroArch's, the App ID
// of Remote Play Together) start the program as that game, with its overlay and Steam Input, and append the game's own
// program: with SteamAppId set (Steam started us), an argument that is not an option and names an existing file is
// that program, and is left out. From MKW Together (sinedgiveaways/mkw-remote-together 6d11f17, main.c, MIT).
static int steam_command_arg(const char *arg) {
    const char *app = getenv("SteamAppId");
    return app && *app && strncmp(arg, "--", 2) && plat_file_exists(arg);
}

static int want_launcher(int argc, char **argv) {
    const char *done = getenv("MTF_LAUNCHED"), *off = getenv("MTF_NO_LAUNCHER");
    if ((done && *done) || (off && !strcmp(off, "1"))) return 0;
    for (int i = 1; i < argc; i++)
        if (strcmp(argv[i], "--launcher") && !steam_command_arg(argv[i])) return 0;
    return 1;
}

static int run_launcher(void) {
    cfg_init();   // mtf.ini: the menu language
    // the players (Profiles page) live in the profile folder the game will use: MTF_PROFILE_DIR, else profile/ of the
    // game folder, as the glue's relative default (no mtf-game.dll is loaded here to ask)
    static char profile[PLAT_PATH_MAX * 3 + 16];
    const char *dir = cfg_get("MTF_PROFILE_DIR");
    if (dir && *dir) snprintf(profile, sizeof profile, "%s", dir);
    else snprintf(profile, sizeof profile, "%s/profile", cfg_game_dir());
    launcher_set_profile(profile);
    log_open_as(1, "mtf-together-launcher-");
    rt_log("version: Mario Tennis Fever Together %s (start screen)", rt_port_version);
    if (launcher_run() != LAUNCHER_PLAY) return 0;
    plat_setenv("MTF_LAUNCHED", "1");
    plat_reexec();
}

int main(int argc, char **argv) {
    // the start screen's elevated process for the firewall rule (ui/launcher/launcher_firewall.cpp)
    if (argc == 2 && !strcmp(argv[1], "--add-firewall-rule")) return firewall_add_rule_main();
    if (want_launcher(argc, argv)) return run_launcher();
    game_host_load();
    mem_init();   // first: claim the guest address space before anything else can land there; reads mtf.ini
    rt_log("version: Mario Tennis Fever Together %s, game 1.1.1", rt_port_version);
    // what a « the menu is in English » report needs first: what Windows says and what each side chose
    rt_log("lang: Windows %s; game %s (MTF_LANG %s); menu %s (MTF_MENU_LANG '%s', empty follows Windows)",
           *plat_user_locale() ? plat_user_locale() : "(none)", ov_language(), cfg_value("MTF_LANG"), menu_lang(),
           cfg_value("MTF_MENU_LANG") ? cfg_value("MTF_MENU_LANG") : "");
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);
    plat_crash_hook(crash_handler);
    parse_trace();
    // Timed guest waits (kernel.c block_inner) sleep in whole milliseconds; at the default 15.6 ms tick a 1 ms wait
    // costs a full tick. MTF_TIMER_1MS=0 keeps the default for comparison.
    if (cfg_bool("MTF_TIMER_1MS")) plat_timer_1ms();
    rt_log("power: %s", plat_power_full() ? "OS power throttling off (EcoQoS, timer resolution in the background)"
                                          : "OS power throttling: the opt-out was refused");
#ifdef _WIN32
    const char *def_profile = in_game_dir(rt_default_profile);
#else
    const char *def_profile = rt_default_profile[0] && rt_default_profile[1] == ':'
                                  ? in_game_dir("profile")
                                  : in_game_dir(rt_default_profile);
#endif
    cfg = (RtConfig){.exefs = in_game_dir(rt_default_exefs), .romfs = in_game_dir(rt_default_romfs),
                     .profile = def_profile,
                     .gpu = cfg_get("MTF_GPU")};
    if (cfg_get("MTF_EXEFS")) cfg.exefs = cfg_get("MTF_EXEFS");
    if (cfg_get("MTF_ROMFS")) cfg.romfs = cfg_get("MTF_ROMFS");
    if (cfg_get("MTF_PROFILE_DIR")) cfg.profile = cfg_get("MTF_PROFILE_DIR");
    const char *mode = NULL;
    for (int i = 1; i < argc; i++) {
        const char **path = !strcmp(argv[i], "--exefs") ? &cfg.exefs : !strcmp(argv[i], "--romfs") ? &cfg.romfs
                          : !strcmp(argv[i], "--profile") ? &cfg.profile : NULL;
        if (path) {
            if (++i == argc) return usage(argv[0]);
            *path = argv[i];
        } else if (!strcmp(argv[i], "--play") || !strcmp(argv[i], "--launcher")) {   // want_launcher's: the game
        } else if (steam_command_arg(argv[i])) {
            rt_log("boot: started by Steam's %%command%%: %s left out", argv[i]);
        } else if (!mode && !strncmp(argv[i], "--", 2)) {
            mode = argv[i];
        } else {
            return usage(argv[0]);
        }
    }
    log_open(!mode);
    if (!mode) {
        // the player the start screen's Profiles page picked (players.h): its account, nickname and save
        static char player_profile[PLAT_PATH_MAX * 3];
        player_active_dir(cfg.profile, player_profile, sizeof player_profile);
        cfg.profile = player_profile;
        rt_log("players: profile folder %s", cfg.profile);
        // Remote Play Together (MTF_STEAM_APPID): before the boot creates the Vulkan device (the overlay) and scans
        // the gamepads (Steam's virtual ones); a game run only, not the probes or the start screen
        steam_rpt_start();
        rt_boot();
        return 0;
    }
    if (!strcmp(mode, "--selftest")) return selftest();
    if (!strcmp(mode, "--probe-loader")) return probe_loader();
    if (!strcmp(mode, "--probe-crash-call")) return probe_crash(0);
    if (!strcmp(mode, "--probe-crash-null")) return probe_crash(1);
    if (!strcmp(mode, "--boot")) { cfg.boot = 1; rt_boot(); return 0; }
    if (!strcmp(mode, "--capture-nro")) { cfg.capture_nro = 1; cfg.boot = 1; rt_boot(); return 0; }
    return usage(argv[0]);
}
