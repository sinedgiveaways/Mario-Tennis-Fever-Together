// Test harness for runtime/cfg.c's game folder (tests/recomplauncher/run.py): cfg.c built for the host (Linux) with
// the few platform calls it makes, the program's path given on the command line. One action a run, its answer on
// stdout as key=value lines.
//
//   <exe> dir                    the game folder (cfg_game_dir)
//   <exe> cache NAME             cfg_cache_path(NAME)
//   <exe> get KEY                mtf.ini's KEY (cfg_init reads the game folder's)
//   <exe> save KEY VALUE         cfg_set then cfg_save: where mtf.ini is written
//   <exe> meta KEY               what the menu accepts for KEY and its default (the manifest's settings are checked
//                                against it)
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "cfg.h"
#include "platform/platform.h"

static const char *g_exe;

int plat_exe_path(char *out, size_t cap) { return snprintf(out, cap, "%s", g_exe) < (int)cap ? (int)strlen(out) : 0; }
size_t plat_getenv(const char *name, char *out, size_t cap) {
    const char *v = getenv(name);
    if (!v || !*v || strlen(v) >= cap) return 0;
    strcpy(out, v);
    return strlen(v);
}
void plat_once(PlatOnce *o, void (*fn)(void *arg), void *arg) {
    if (!o->state) o->state = 1, fn(arg);
}
void plat_file_mkdir_p(const char *path) {
    char p[4096];
    snprintf(p, sizeof p, "%s", path);
    for (char *s = p + 1; *s; s++)
        if (*s == '/') *s = 0, mkdir(p, 0755), *s = '/';
    mkdir(p, 0755);
}
uint8_t *plat_file_read(const char *path, uint64_t *size) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *b = malloc((size_t)n + 1);
    if (fread(b, 1, (size_t)n, f) != (size_t)n) n = 0;
    fclose(f);
    b[n] = 0;
    *size = (uint64_t)n;
    return b;
}
int plat_file_replace(const char *from, const char *to) { return rename(from, to) == 0; }
void rt_log(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "log: ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
}
__attribute__((noreturn)) void rt_fatal(const char *fmt, ...) {
    fprintf(stderr, "rt_fatal: %s\n", fmt);
    exit(3);
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    g_exe = argv[1];
    const char *what = argv[2];
    if (!strcmp(what, "dir")) {
        printf("dir=%s\n", cfg_game_dir());
    } else if (!strcmp(what, "cache") && argc == 4) {
        char p[4096];
        int ok = cfg_cache_path(argv[3], p, sizeof p);
        printf("ok=%d\npath=%s\n", ok, ok ? p : "");
    } else if (!strcmp(what, "get") && argc == 4) {
        cfg_init();
        const char *v = cfg_get(argv[3]);
        printf("value=%s\n", v ? v : "");
    } else if (!strcmp(what, "save") && argc == 5) {
        cfg_init();
        cfg_set(argv[3], argv[4]);
        printf("saved=%d\n", cfg_save());
    } else if (!strcmp(what, "meta") && argc == 4) {
        const CfgMeta *m = cfg_meta(argv[3]);
        char name[128];
        snprintf(name, sizeof name, "MTF_%s", argv[3]);
        const char *def = m && m->def ? m->def : cfg_value(name);   // a menu row's own default, else the table's
        printf("known=%d\nvalues=%s\ndefault=%s\n", m != NULL, m && m->values ? m->values : "", def);
    } else {
        return 2;
    }
    return 0;
}
