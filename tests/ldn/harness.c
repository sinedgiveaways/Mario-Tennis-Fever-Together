#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "ldn.h"
#include "platform/platform.h"

static pthread_mutex_t test_lock = PTHREAD_MUTEX_INITIALIZER;
static const char *role;

int __real_bind(int fd, const struct sockaddr *addr, socklen_t len);
ssize_t __real_sendto(int fd, const void *buf, size_t len, int flags,
                      const struct sockaddr *addr, socklen_t addrlen);

int __wrap_bind(int fd, const struct sockaddr *addr, socklen_t len) {
    if (addr && addr->sa_family == AF_INET) {
        const struct sockaddr_in *in = (const struct sockaddr_in *)addr;
        if (in->sin_addr.s_addr == htonl(INADDR_ANY)) {
            struct sockaddr_in copy = *in;
            const char *ip = getenv("MTF_LDN_BIND");
            copy.sin_addr.s_addr = ip ? inet_addr(ip) : htonl(INADDR_LOOPBACK);
            if (copy.sin_addr.s_addr != htonl(INADDR_LOOPBACK) &&
                copy.sin_addr.s_addr != inet_addr("127.0.0.2")) {
                copy.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            }
            return __real_bind(fd, (const struct sockaddr *)&copy, len);
        }
    }
    return __real_bind(fd, addr, len);
}

ssize_t __wrap_sendto(int fd, const void *buf, size_t len, int flags,
                      const struct sockaddr *addr, socklen_t addrlen) {
    if (addr && addr->sa_family == AF_INET) {
        const struct sockaddr_in *in = (const struct sockaddr_in *)addr;
        if (in->sin_addr.s_addr != htonl(INADDR_LOOPBACK) &&
            in->sin_addr.s_addr != inet_addr("127.0.0.2")) return (ssize_t)len;
    }
    return __real_sendto(fd, buf, len, flags, addr, addrlen);
}

typedef struct {
    PlatThreadFn fn;
    void *arg;
} ThreadStart;

static void *run_thread(void *p) {
    ThreadStart *start = p;
    PlatThreadFn fn = start->fn;
    void *arg = start->arg;
    free(start);
    fn(arg);
    return NULL;
}

int plat_thread_spawn(PlatThreadFn fn, void *arg, const char *name, size_t stack) {
    (void)name;
    (void)stack;
    ThreadStart *start = malloc(sizeof *start);
    if (!start) return 0;
    start->fn = fn;
    start->arg = arg;
    pthread_t thread;
    if (pthread_create(&thread, NULL, run_thread, start)) {
        free(start);
        return 0;
    }
    pthread_detach(thread);
    return 1;
}

uint64_t plat_now_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
}

void plat_wait_ns(uint64_t ns) {
    struct timespec t = {(time_t)(ns / 1000000000ull), (long)(ns % 1000000000ull)};
    nanosleep(&t, NULL);
}

void plat_mutex_lock(PlatMutex *m) {
    (void)m;
    pthread_mutex_lock(&test_lock);
}

void plat_mutex_unlock(PlatMutex *m) {
    (void)m;
    pthread_mutex_unlock(&test_lock);
}

int kern_core_away(void) { return 0; }
void kern_core_back(int *out) { (void)out; }
void kern_signal_system_event(uint64_t event_id) { (void)event_id; }

void rt_log(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "[%s] ", role ? role : "test");
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    va_end(ap);
}

const char *cfg_get(const char *name) {
    const char *value = getenv(name);
    return value && *value ? value : NULL;
}

const char *cfg_value(const char *name) {
    const char *value = getenv(name);
    return value ? value : "";
}

int cfg_int(const char *name) {
    const char *value = cfg_value(name);
    return value && *value ? atoi(value) : 0;
}

static uint16_t game_port(void) {
    const char *value = getenv("MTF_TEST_GAME_PORT");
    int port = value && *value ? atoi(value) : 16000;
    return port > 0 && port < 65535 ? (uint16_t)port : 16000;
}

static void make_addr(uint8_t out[16], uint32_t host_ip, uint16_t host_port) {
    memset(out, 0, 16);
    out[0] = 16;
    out[1] = 2;
    uint16_t port = htons(host_port);
    uint32_t ip = htonl(host_ip);
    memcpy(out + 2, &port, sizeof port);
    memcpy(out + 4, &ip, sizeof ip);
}

static int from_matches(const uint8_t from[16], uint32_t host_ip, uint16_t host_port) {
    uint32_t ip = (uint32_t)from[4] << 24 | (uint32_t)from[5] << 16 |
                  (uint32_t)from[6] << 8 | (uint32_t)from[7];
    uint16_t port = (uint16_t)(from[2] << 8 | from[3]);
    return ip == host_ip && port == host_port;
}

static int set_nonblocking(int fd) {
    uint32_t nonblock = 1;
    return ldn_sock_setsockopt(fd, 0xffff, 0x1022, &nonblock, sizeof nonblock);
}

static int wait_state(uint32_t wanted, int tries) {
    for (int i = 0; i < tries; i++) {
        if (ldn_get_state() == wanted) return 1;
        plat_wait_ns(20000000);
    }
    return ldn_get_state() == wanted;
}

static int host_main(void) {
    LdnNetworkConfig nc = {0};
    LdnUserConfig uc = {0};
    memset(nc.intent_id, 0x4d, sizeof nc.intent_id);
    nc.node_count_max = 4;
    nc.local_comm_version = 1;
    snprintf(uc.user_name, sizeof uc.user_name, "host");
    if (ldn_initialize() != LDN_RES_OK) return 10;
    if (ldn_open_access_point() != LDN_RES_OK) return 11;
    if (ldn_create_network(&nc, NULL, &uc) != LDN_RES_OK) return 12;
    int fd = ldn_sock_socket(2, 2, 0);
    if (fd < 0) return 13;
    if (set_nonblocking(fd)) return 15;
    uint8_t addr[16];
    make_addr(addr, 0x0a720001u, game_port());
    if (ldn_sock_bind(fd, addr, sizeof addr)) return 14;
    printf("HOST READY state=%u fd=%d\n", ldn_get_state(), fd);
    fflush(stdout);
    for (int i = 0; i < 400; i++) {
        char buf[256] = {0};
        uint8_t from[16] = {0};
        uint32_t fromlen = sizeof from;
        int64_t n = ldn_sock_recvfrom(fd, buf, sizeof buf - 1, 0, from, &fromlen);
        if (n > 0) {
            printf("HOST GOT '%s' from=%02x%02x%02x%02x:%u\n", buf,
                   from[4], from[5], from[6], from[7], (unsigned)(from[2] << 8 | from[3]));
            fflush(stdout);
            if (strcmp(buf, "station-to-host") || fromlen < sizeof from ||
                !from_matches(from, 0x0a720002u, game_port())) return 22;
            const char reply[] = "host-to-station";
            make_addr(addr, 0x0a720002u, game_port());
            return ldn_sock_sendto(fd, reply, sizeof reply, 0, addr, sizeof addr) == (int64_t)sizeof reply ? 0 : 21;
        }
        plat_wait_ns(20000000);
    }
    fprintf(stderr, "HOST TIMEOUT state=%u\n", ldn_get_state());
    return 20;
}

static int station_main(int private_connect) {
    LdnUserConfig uc = {0};
    snprintf(uc.user_name, sizeof uc.user_name, "station");
    if (ldn_initialize() != LDN_RES_OK) return 30;
    if (ldn_open_station() != LDN_RES_OK) return 31;
    int fd = ldn_sock_socket(2, 2, 0);
    if (fd < 0) return 32;
    if (set_nonblocking(fd)) return 38;
    uint8_t addr[16];
    make_addr(addr, 0x0a720002u, game_port());
    if (ldn_sock_bind(fd, addr, sizeof addr)) return 33;
    LdnNetworkInfo networks[4] = {0};
    int32_t count = 0;
    uint32_t r = ldn_scan(networks, &count, 4, NULL);
    printf("STATION SCAN r=%#x count=%d state=%u\n", r, count, ldn_get_state());
    fflush(stdout);
    if (r != LDN_RES_OK || count < 1) return 34;
    if (private_connect) {
        LdnNetworkConfig nc = {0};
        memset(nc.intent_id, 0x4d, sizeof nc.intent_id);
        r = ldn_connect_private(&nc, NULL, &uc);
    } else {
        r = ldn_connect(&networks[0], NULL, &uc);
    }
    if (r != LDN_RES_OK) return 35;
    if (!wait_state(LDN_STATE_STATION_CONNECTED, 100)) return 36;
    printf("STATION CONNECTED state=%u\n", ldn_get_state());
    fflush(stdout);
    const char msg[] = "station-to-host";
    make_addr(addr, 0x0a720001u, game_port());
    if (ldn_sock_sendto(fd, msg, sizeof msg, 0, addr, sizeof addr) != (int64_t)sizeof msg) return 37;
    for (int i = 0; i < 400; i++) {
        char buf[256] = {0};
        uint8_t from[16] = {0};
        uint32_t fromlen = sizeof from;
        int64_t n = ldn_sock_recvfrom(fd, buf, sizeof buf - 1, 0, from, &fromlen);
        if (n > 0) {
            printf("STATION GOT '%s' from=%02x%02x%02x%02x:%u\n", buf,
                   from[4], from[5], from[6], from[7], (unsigned)(from[2] << 8 | from[3]));
            fflush(stdout);
            if (strcmp(buf, "host-to-station") || fromlen < sizeof from ||
                !from_matches(from, 0x0a720001u, game_port())) return 41;
            return 0;
        }
        plat_wait_ns(20000000);
    }
    fprintf(stderr, "STATION TIMEOUT state=%u\n", ldn_get_state());
    return 40;
}

static int disabled_main(void) {
    if (ldn_initialize() != LDN_RES_UNAVAILABLE) return 1;
    if (ldn_sock_socket(2, 2, 0) >= 0) return 2;
    return 0;
}

static int timeout_main(void) {
    if (ldn_initialize() != LDN_RES_OK) return 50;
    if (ldn_open_station() != LDN_RES_OK) return 51;
    LdnNetworkInfo info = {0};
    if (ldn_connect(&info, NULL, NULL) != LDN_RES_CONNECTION_FAILED) return 52;
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    role = argv[1];
    if (!strcmp(role, "host")) return host_main();
    if (!strcmp(role, "station")) return station_main(0);
    if (!strcmp(role, "station-private")) return station_main(1);
    if (!strcmp(role, "disabled")) return disabled_main();
    if (!strcmp(role, "timeout")) return timeout_main();
    return 2;
}
