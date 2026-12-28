// Test harness for runtime/players.c (tests/players/run.py): players.c built for the host (Linux) with the platform
// calls it makes and cfg_get from the environment. One action a run, its answer on stdout as key=value lines.
//
//   <exe> BASE list                 the players: n=, then id<i>= and name<i>=
//   <exe> BASE create NAME          a new player: ok=, id=
//   <exe> BASE rename ID NAME       ok=
//   <exe> BASE remove ID            ok=
//   <exe> BASE active               the folder MTF_PLAYER names: dir=
//   <exe> BASE clean NAME           player_name_clean: name=
#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "platform/platform.h"
#include "players.h"

const char *cfg_get(const char *name) {
    const char *v = getenv(name);
    return v && *v ? v : NULL;
}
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
int plat_dir_exists(const char *path) {
    struct stat st;
    return !stat(path, &st) && S_ISDIR(st.st_mode);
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
int plat_file_write_atomic(const char *path, const void *data, size_t n) {
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    int ok = fwrite(data, 1, n, f) == n;
    return fclose(f) == 0 && ok;
}
static int last_error;
int plat_fs_os_error(void) { return last_error; }
int plat_fs_rename(const char *from, const char *to, int durable) {
    (void)durable;
    if (!rename(from, to)) return PLAT_FS_OK;
    last_error = errno;
    return PLAT_FS_ERROR;
}
int plat_fs_list(const char *dir, int (*cb)(const char *name, int kind, uint64_t size, void *ctx), void *ctx) {
    DIR *d = opendir(dir);
    if (!d) return PLAT_FS_NOT_FOUND;
    for (struct dirent *e; (e = readdir(d));) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        char p[4096];
        snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
        if (!cb(e->d_name, plat_dir_exists(p) ? PLAT_FS_DIR : PLAT_FS_FILE, 0, ctx)) break;
    }
    closedir(d);
    return PLAT_FS_OK;
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    const char *base = argv[1], *what = argv[2];
    char out[4096];
    if (!strcmp(what, "list")) {
        Player p[PLAYERS_MAX];
        int n = players_list(base, p, PLAYERS_MAX);
        printf("n=%d\n", n);
        for (int i = 0; i < n; i++) printf("id%d=%s\nname%d=%s\n", i, p[i].id, i, p[i].name);
    } else if (!strcmp(what, "create") && argc == 4) {
        int ok = player_create(base, argv[3], out, sizeof out);
        printf("ok=%d\nid=%s\n", ok, ok ? out : "");
    } else if (!strcmp(what, "rename") && argc == 5) {
        printf("ok=%d\n", player_rename(base, argv[3], argv[4]));
    } else if (!strcmp(what, "remove") && argc == 4) {
        printf("ok=%d\n", player_remove(base, argv[3]));
    } else if (!strcmp(what, "active")) {
        player_active_dir(base, out, sizeof out);
        printf("dir=%s\n", out);
    } else if (!strcmp(what, "clean") && argc == 4) {
        char name[PLAYER_NAME_BYTES];
        player_name_clean(argv[3], name);
        printf("name=%s\n", name);
    } else {
        return 2;
    }
    return 0;
}
