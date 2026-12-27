// Test harness for runtime/ldn.c (tests/ldn/run.py): ldn.c is included here, built for the host (Linux, its POSIX
// branch), with stubs for the runtime functions it calls, so the cases can hand its control thread packets as if they
// came from another PC and look at what it kept. The other PC is a socket on 127.0.0.2, an address of the loopback
// that is not 127.0.0.1.
// Usage: harness; prints "ok <case>" or "FAIL <case>: ..." per case and exits 0 or 1.
#define _GNU_SOURCE
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../../runtime/ldn.c"

static const char *g_case;
static int failed;

#define CHECK(cond, ...)                                                                                               \
    do {                                                                                                               \
        if (!(cond)) {                                                                                                 \
            printf("FAIL %s: line %d: ", g_case, __LINE__);                                                            \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
            failed = 1;                                                                                                \
        }                                                                                                              \
    } while (0)

// ---- stubs
static char logbuf[1 << 14], notices[1 << 12];
static size_t log_n, notice_n;
const char rt_port_version[] = "0.1.0+test";
void rt_log(const char *fmt, ...) {
    char line[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    log_n += (size_t)snprintf(logbuf + log_n, log_n < sizeof logbuf ? sizeof logbuf - log_n : 0, "%s\n", line);
    if (log_n > sizeof logbuf) log_n = sizeof logbuf;
}
void menu_notice(const char *text, int seconds) {
    (void)seconds;
    notice_n += (size_t)snprintf(notices + notice_n, notice_n < sizeof notices ? sizeof notices - notice_n : 0, "%s\n",
                                 text);
    if (notice_n > sizeof notices) notice_n = sizeof notices;
}
const char *cfg_get(const char *name) { return getenv(name); }
const char *cfg_value(const char *name) {
    const char *v = getenv(name);
    return v ? v : "";
}
int cfg_int(const char *name) { return atoi(cfg_value(name)); }
unsigned cfg_version(void) { return 1; }
const char *plat_user_locale(void) { return "en-US"; }
void kern_signal_system_event(uint64_t ev) { (void)ev; }
// internet play's helper (inet.h): a socket of the case on loopback stands for it
static int g_test_inet;
static uint16_t g_test_bridge_port;   // network order
static uint8_t g_test_token[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
int inet_active(void) { return g_test_inet; }
int plat_random(void *out, size_t n) { memset(out, 0x5a, n); return 1; }
int inet_bridge(uint16_t *port, uint8_t token[16]) {
    if (!g_test_inet) return 0;
    *port = g_test_bridge_port;
    memcpy(token, g_test_token, 16);
    return 1;
}
int kern_core_away(void) { return 0; }
void kern_core_back(int *away) { (void)away; }
static pthread_mutex_t plat_lock = PTHREAD_MUTEX_INITIALIZER;
void plat_mutex_lock(PlatMutex *m) { (void)m; pthread_mutex_lock(&plat_lock); }
void plat_mutex_unlock(PlatMutex *m) { (void)m; pthread_mutex_unlock(&plat_lock); }
int plat_thread_spawn(PlatThreadFn fn, void *arg, const char *name, size_t stack) {
    (void)fn, (void)arg, (void)name, (void)stack;   // no control thread: the cases hand it its packets
    return 0;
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

// ---- helpers
static struct sockaddr_in addr(const char *ip, uint16_t port) {
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    inet_pton(AF_INET, ip, &a.sin_addr);
    a.sin_port = htons(port);
    return a;
}
// A packet of the control protocol, handed to ldn.c as if it came from `from`
static void deliver(uint8_t type, int8_t node, uint16_t pa, uint16_t pb, const void *pl, uint16_t len,
                    struct sockaddr_in from) {
    static uint8_t buf[sizeof(PktHdr) + sizeof(SyncPayload)];
    PktHdr h = {LDN_MAGIC, type, node, pa, pb, len};
    memcpy(buf, &h, sizeof h);
    if (len) memcpy(buf + sizeof h, pl, len);
    handle_ctrl_packet(buf, (int)(sizeof h + len), &from);
}
// A Horizon sockaddr_in: len, family, port, address (network order)
static void hz_addr(uint8_t out[16], uint32_t ip_host, uint16_t port) {
    memset(out, 0, 16);
    out[0] = 16, out[1] = 2;
    *(uint16_t *)(out + 2) = htons(port);
    *(uint32_t *)(out + 4) = htonl(ip_host);
}

// ---- cases
// The other PC hosts the game at 127.0.0.2: the station joins it, sends a game packet to the host's virtual address
// 10.114.0.1, which must reach 127.0.0.2, and sees the host's answer as coming from 10.114.0.1. The host's sync lists
// the host at 127.0.0.1, its own view (the bug: the station sent the host's packets to itself).
static void case_two_pcs(void) {
    g_case = "two_pcs";
    SOCKET host_game = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in hg = addr("127.0.0.2", 0);
    CHECK(bind(host_game, (struct sockaddr *)&hg, sizeof hg) == 0, "the host's game socket does not bind");
    socklen_t hl = sizeof hg;
    getsockname(host_game, (struct sockaddr *)&hg, &hl);
    uint16_t host_real = ntohs(hg.sin_port), host_game_port = 41000;

    CHECK(ldn_initialize() == LDN_RES_OK && ldn_open_station() == LDN_RES_OK, "station not opened");
    // the host answers the scan with this build's version
    LdnNetworkInfo net = {0};
    net.network_id.raw[0] = 0x4d;
    net.ldn.node_count_max = 4;
    net.ldn.node_count = 1;
    net.ldn.nodes[0].is_connected = 1;
    net.ldn.nodes[0].ipv4_addr = LDN_SUBNET_BASE | 1u;
    struct sockaddr_in host_ctrl = addr("127.0.0.2", 7777);
    deliver(PKT_SCAN_RSP, 0, 7777, version_tag(), &net, sizeof net, host_ctrl);
    CHECK(g_scan_n == 1, "%d networks listed", g_scan_n);

    // its join answer: node 1, the host listed at 127.0.0.1 with its game port
    SyncPayload sp = {0};
    sp.net = net;
    sp.net.ldn.node_count = 2;
    sp.net.ldn.nodes[1].is_connected = 1;
    sp.peers[0] = (PeerEndpoint){htonl(INADDR_LOOPBACK), 7777, 1, 0};
    sp.peers[1] = (PeerEndpoint){inet_addr("127.0.0.1"), g_ctrl_port, 1, 0};
    sp.ports[0][0] = (PortMapping){host_game_port, host_real};
    g_host_ip = host_ctrl.sin_addr.s_addr, g_host_port = 7777;
    deliver(PKT_JOIN_RSP, 1, 0, 0, &sp, sizeof sp, host_ctrl);
    CHECK(ldn_get_state() == LDN_STATE_STATION_CONNECTED && g_my_node == 1, "state %u, node %d", ldn_get_state(),
          g_my_node);
    CHECK(g_peers[0].real_ip == host_ctrl.sin_addr.s_addr && g_peers[0].ctrl_port == 7777,
          "the host is kept at %08x:%u, not where its packets came from", ntohl(g_peers[0].real_ip),
          g_peers[0].ctrl_port);

    // a game packet to 10.114.0.1 reaches the host's game socket on 127.0.0.2
    int fd = ldn_sock_socket(2, 2, 0);
    uint8_t any[16], to[16];
    hz_addr(any, 0, 0);
    CHECK(fd >= 0 && ldn_sock_bind(fd, any, 16) == 0, "station's game socket");
    uint32_t one = 1;
    ldn_sock_setsockopt(fd, 0xffff, 0x1022, &one, 4);
    hz_addr(to, LDN_SUBNET_BASE | 1u, host_game_port);
    CHECK(ldn_sock_sendto(fd, "ping", 4, 0, to, 16) == 4, "sendto failed");
    struct timeval tv = {1, 0};
    setsockopt(host_game, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    char got[8] = {0};
    struct sockaddr_in from;
    socklen_t fl = sizeof from;
    int n = (int)recvfrom(host_game, got, sizeof got, 0, (struct sockaddr *)&from, &fl);
    CHECK(n == 4 && !memcmp(got, "ping", 4), "the host's game socket got %d bytes", n);

    // its answer reads as from 10.114.0.1, the host's game port
    if (n == 4) {
        sendto(host_game, "pong", 4, 0, (struct sockaddr *)&from, fl);
        uint8_t src[16];
        uint32_t sl = 16;
        int64_t r = -1;
        for (int i = 0; i < 100 && r < 0; i++) {
            r = ldn_sock_recvfrom(fd, got, sizeof got, 0, src, &sl);
            if (r < 0) plat_wait_ns(10000000);
        }
        uint32_t sip = ntohl(*(uint32_t *)(src + 4));
        uint16_t sport = ntohs(*(uint16_t *)(src + 2));
        CHECK(r == 4 && sip == (LDN_SUBNET_BASE | 1u) && sport == host_game_port,
              "the host's answer reads as from %08x:%u", sip, sport);
    }
    ldn_sock_close(fd);
    closesocket(host_game);
    ldn_disconnect();
    if (!failed) printf("ok %s\n", g_case);
}

// A host of another version answers the scan: not listed, one log line and one notice for it
static void case_other_version(void) {
    g_case = "other_version";
    int was = failed;
    failed = 0;
    g_scan_n = 0;
    LdnNetworkInfo net = {0};
    net.network_id.raw[0] = 0x55;
    struct sockaddr_in other = addr("127.0.0.3", 7777);
    uint16_t tag = (uint16_t)(version_tag() + 1);
    deliver(PKT_SCAN_RSP, 0, 7777, tag, &net, sizeof net, other);
    deliver(PKT_SCAN_RSP, 0, 7777, tag, &net, sizeof net, other);
    deliver(PKT_SCAN_RSP, 0, 7777, 0, &net, sizeof net, other);   // a build before the version tag
    CHECK(g_scan_n == 0, "%d networks of another version listed", g_scan_n);
    CHECK(strstr(logbuf, "ldn: a game of another version at 127.0.0.3, not listed (this one is 0.1.0+test)") != NULL,
          "no log line");
    const char *first = strstr(notices, "another version of Mario Tennis Fever Together");
    CHECK(first != NULL, "no notice");
    CHECK(!first || !strstr(first + 1, "another version"), "the notice came twice");
    if (!failed) printf("ok %s\n", g_case);
    failed |= was;
}

// Jeu en local asks GetNetworkInfo right after Initialize, before any network: the game goes on only when the Result,
// masked as at nro+0x80e45c, is nn::ldn's invalid state (0x40cb); anything else shows an error (27/12/2026)
static void case_info_before_network(void) {
    g_case = "info_before_network";
    int was = failed;
    failed = 0;
    ldn_finalize();
    CHECK(ldn_initialize() == LDN_RES_OK, "not initialized");
    LdnNetworkInfo net;
    uint32_t r = ldn_get_network_info(&net);
    CHECK(((r & 0x3fffffu) & 0xffffe1ffu) == 0x40cbu, "GetNetworkInfo -> %#x, the game wants invalid state 0x40cb", r);
    ldn_finalize();
    if (!failed) printf("ok %s\n", g_case);
    failed |= was;
}

// Jeu en local scans before it hosts: the control socket opened by OpenStation is on a port of the system's choice,
// and the network it creates next must still be on the control port the other PCs scan (27/12/2026: « network created
// on port 65132 »). The port comes from MTF_LDN_PORT, set by run.py to a free one.
static void case_host_after_scan(void) {
    g_case = "host_after_scan";
    int was = failed;
    failed = 0;
    uint16_t want = (uint16_t)atoi(getenv("MTF_LDN_PORT"));
    ldn_finalize();
    if (g_ctrl_sock != INVALID_SOCKET) closesocket(g_ctrl_sock), g_ctrl_sock = INVALID_SOCKET, g_ctrl_port = 0;
    CHECK(ldn_initialize() == LDN_RES_OK && ldn_open_station() == LDN_RES_OK, "station not opened");
    CHECK(g_ctrl_port != want, "the scan's socket is already on the control port %u", want);
    ldn_close_station();
    CHECK(ldn_open_access_point() == LDN_RES_OK, "access point not opened");
    LdnNetworkConfig nc = {0};
    nc.node_count_max = 4;
    CHECK(ldn_create_network(&nc, NULL, NULL) == LDN_RES_OK, "network not created");
    CHECK(g_ctrl_port == want, "the network is on port %u, the other PCs scan %u", g_ctrl_port, want);
    struct sockaddr_in sa;
    socklen_t sl = sizeof sa;
    CHECK(getsockname(g_ctrl_sock, (struct sockaddr *)&sa, &sl) == 0 && ntohs(sa.sin_port) == want,
          "the socket itself is not on port %u", want);
    ldn_finalize();
    if (!failed) printf("ok %s\n", g_case);
    failed |= was;
}

// The host of Jeu en local polls its game socket with RecvFrom(..., MSG_DONTWAIT): with nothing received it must come
// back at once with EAGAIN (11, nn::socket's errno is Linux's), not wait (27/12/2026: the game stayed on « Veuillez patienter... »). An alarm turns a
// receive that waits into a failure.
static void recv_waited(int sig) {
    (void)sig;
    static const char msg[] = "FAIL recv_dontwait: RecvFrom with MSG_DONTWAIT waited\n";
    if (write(1, msg, sizeof msg - 1) < 0) {}
    _exit(1);
}
static void case_recv_dontwait(void) {
    g_case = "recv_dontwait";
    int was = failed;
    failed = 0;
    CHECK(ldn_initialize() == LDN_RES_OK, "not initialized");
    int fd = ldn_sock_socket(2, 2, 17);
    uint8_t any[16];
    hz_addr(any, 0, 0);
    CHECK(fd >= 0 && ldn_sock_bind(fd, any, 16) == 0, "socket %d not bound", fd);
    char buf[64];
    uint8_t from[16];
    uint32_t fl = sizeof from;
    signal(SIGALRM, recv_waited);
    alarm(5);
    int64_t got = ldn_sock_recvfrom(fd, buf, sizeof buf, 0x80, from, &fl);
    alarm(0);
    CHECK(got == -1 && ldn_sock_last_errno() == 11, "RecvFrom -> %lld, errno %d", (long long)got, ldn_sock_last_errno());
    // a packet that is there is still received
    struct sockaddr_in me;
    socklen_t ml = sizeof me;
    getsockname(get_sock(fd)->s, (struct sockaddr *)&me, &ml);
    me.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    SOCKET tx = socket(AF_INET, SOCK_DGRAM, 0);
    sendto(tx, "hi", 2, 0, (struct sockaddr *)&me, sizeof me);
    plat_wait_ns(50000000);
    fl = sizeof from;
    got = ldn_sock_recvfrom(fd, buf, sizeof buf, 0x80, from, &fl);
    CHECK(got == 2, "the packet there was not received: %lld", (long long)got);
    closesocket(tx);
    ldn_sock_close(fd);
    ldn_finalize();
    if (!failed) printf("ok %s\n", g_case);
    failed |= was;
}

// The game sets its advertise data, then creates its network, and reads both back in the NetworkInfo at the offsets
// its code uses: the node count max at 0x66, the advertise size at 0x26a and its data after it (27/12/2026: it closed
// the game it had just created).
static void case_info_as_the_game_reads_it(void) {
    g_case = "info_as_the_game_reads_it";
    int was = failed;
    failed = 0;
    CHECK(ldn_initialize() == LDN_RES_OK && ldn_open_access_point() == LDN_RES_OK, "access point not opened");
    static const uint8_t adv[5] = {1, 2, 3, 4, 5};
    CHECK(ldn_set_advertise_data(adv, sizeof adv) == LDN_RES_OK, "advertise data refused");
    LdnNetworkConfig nc = {0};
    nc.node_count_max = 4;
    CHECK(ldn_create_network(&nc, NULL, NULL) == LDN_RES_OK, "network not created");
    uint8_t raw[0x480];
    CHECK(ldn_get_network_info((LdnNetworkInfo *)raw) == LDN_RES_OK, "no network info");
    CHECK(raw[0x66] == 4 && raw[0x67] == 1, "node count max %u and count %u at 0x66/0x67", raw[0x66], raw[0x67]);
    uint16_t n;
    memcpy(&n, raw + 0x26a, 2);
    CHECK(n == sizeof adv && !memcmp(raw + 0x26c, adv, sizeof adv), "advertise data of %u bytes at 0x26a", n);
    uint8_t sec[32];
    CHECK(ldn_get_security_parameter(sec) == LDN_RES_OK && !memcmp(sec + 16, raw + 16, 16),
          "the security parameter does not end with the session id");
    ldn_finalize();
    if (!failed) printf("ok %s\n", g_case);
    failed |= was;
}

// One frame the "helper" got, within 2 s: its type, virtual port, other end and bytes; the sender's address in from
static int helper_got(SOCKET b, uint8_t *type, uint16_t *lport, uint32_t *rip, uint16_t *rport, uint8_t *data,
                      struct sockaddr_in *from) {
    struct pollfd pf = {b, POLLIN, 0};
    if (poll(&pf, 1, 2000) <= 0) return -1;
    uint8_t f[2048];
    socklen_t fl = sizeof *from;
    int n = (int)recvfrom(b, f, sizeof f, 0, (struct sockaddr *)from, &fl);
    if (n < INET_HEADER || memcmp(f, "MKI1", 4) || memcmp(f + 4, g_test_token, 16)) return -1;
    *type = f[20];
    memcpy(lport, f + 21, 2), memcpy(rip, f + 23, 4), memcpy(rport, f + 27, 2);
    *lport = ntohs(*lport), *rip = ntohl(*rip), *rport = ntohs(*rport);
    memcpy(data, f + INET_HEADER, (size_t)(n - INET_HEADER));
    return n - INET_HEADER;
}

// Internet play: Jeu en local's sockets talk to the helper on loopback. The control socket registers the control port,
// a scan goes to the session's broadcast 10.77.0.255, a game socket registers its game port, a datagram to the host's
// game address 10.114.0.1 goes to the host's session address 10.77.0.1, and one from it reads as from 10.114.0.1.
static void case_internet(void) {
    g_case = "internet";
    int was = failed;
    failed = 0;
    ldn_finalize();
    if (g_ctrl_sock != INVALID_SOCKET) closesocket(g_ctrl_sock), g_ctrl_sock = INVALID_SOCKET, g_ctrl_port = 0;
    SOCKET b = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in ba = addr("127.0.0.1", 0);
    socklen_t bl = sizeof ba;
    CHECK(bind(b, (struct sockaddr *)&ba, sizeof ba) == 0 && getsockname(b, (struct sockaddr *)&ba, &bl) == 0,
          "no helper socket");
    g_test_bridge_port = ba.sin_port, g_test_inet = 1;
    uint8_t type = 0, data[2048];
    uint16_t lport = 0, rport = 0;
    uint32_t rip = 0;
    struct sockaddr_in ctrl_at, game_at;
    CHECK(ldn_initialize() == LDN_RES_OK && ldn_open_station() == LDN_RES_OK, "station not opened");
    uint16_t want = (uint16_t)atoi(getenv("MTF_LDN_PORT"));
    CHECK(helper_got(b, &type, &lport, &rip, &rport, data, &ctrl_at) == 0 && type == INET_REGISTER && lport == want,
          "control socket registered as type %u port %u (want %u)", type, lport, want);
    // the scan's request (the scan itself waits for answers: its send only, as ldn_scan makes it)
    send_ctrl_to(htonl(INET_BCAST), want, PKT_SCAN_REQ, -1, g_ctrl_port, 0, NULL, 0);
    int n = helper_got(b, &type, &lport, &rip, &rport, data, &ctrl_at);
    CHECK(n == (int)sizeof(PktHdr) && type == INET_DATA && lport == want && rip == INET_BCAST && rport == want,
          "scan sent as %d bytes, type %u, from %u to %08x:%u", n, type, lport, rip, rport);
    // the host's answer, framed by the helper: read from 10.77.0.1
    uint8_t f[64];
    struct sockaddr_in from;
    inet_frame(f, g_test_token, INET_DATA, htons(want), htonl(0x0A4D0001u), htons(want));
    memcpy(f + INET_HEADER, "hello", 5);
    sendto(b, f, INET_HEADER + 5, 0, (struct sockaddr *)&ctrl_at, sizeof ctrl_at);
    plat_wait_ns(50000000);
    char got[16] = {0};
    n = inet_recv(g_ctrl_sock, g_ctrl_port, got, sizeof got, &from);
    CHECK(n == 5 && !memcmp(got, "hello", 5) && from.sin_addr.s_addr == htonl(0x0A4D0001u) && ntohs(from.sin_port) == want,
          "control frame read as %d bytes from %08x:%u", n, ntohl(from.sin_addr.s_addr), ntohs(from.sin_port));
    // a game socket, joined as node 1 of a host at 10.77.0.1 whose game port 12345 is 12345 there too
    g_my_node = 1, g_state = LDN_STATE_STATION_CONNECTED;
    g_peers[0] = (PeerEndpoint){htonl(0x0A4D0001u), want, 1, 0};
    g_ports[0][0] = (PortMapping){12345, 12345};
    g_host_ip = htonl(0x0A4D0001u), g_host_port = want;
    int fd = ldn_sock_socket(2, 2, 17);
    uint8_t me[16];
    hz_addr(me, 0, 12345);
    CHECK(fd >= 0 && ldn_sock_bind(fd, me, 16) == 0, "game socket %d not bound", fd);
    CHECK(helper_got(b, &type, &lport, &rip, &rport, data, &game_at) == 0 && type == INET_REGISTER && lport == 12345,
          "game socket registered as type %u port %u", type, lport);
    while (helper_got(b, &type, &lport, &rip, &rport, data, &from) >= 0 && type == INET_DATA && lport == want) {}   // port maps
    uint8_t to[16];
    hz_addr(to, LDN_SUBNET_BASE | 1u, 12345);
    CHECK(ldn_sock_sendto(fd, "ping", 4, 0, to, 16) == 4, "sendto failed");
    n = helper_got(b, &type, &lport, &rip, &rport, data, &from);
    CHECK(n == 4 && type == INET_DATA && lport == 12345 && rip == 0x0A4D0001u && rport == 12345 && !memcmp(data, "ping", 4),
          "game datagram as %d bytes, type %u, from %u to %08x:%u", n, type, lport, rip, rport);
    inet_frame(f, g_test_token, INET_DATA, htons(12345), htonl(0x0A4D0001u), htons(12345));
    memcpy(f + INET_HEADER, "pong", 4);
    sendto(b, f, INET_HEADER + 4, 0, (struct sockaddr *)&game_at, sizeof game_at);
    uint8_t src[16];
    uint32_t sl = sizeof src;
    char buf[16] = {0};
    int64_t r = ldn_sock_recvfrom(fd, buf, sizeof buf, 0, src, &sl);
    uint32_t sip;
    uint16_t sport;
    memcpy(&sport, src + 2, 2), memcpy(&sip, src + 4, 4);
    CHECK(r == 4 && !memcmp(buf, "pong", 4) && ntohl(sip) == (LDN_SUBNET_BASE | 1u) && ntohs(sport) == 12345,
          "game datagram read as %lld bytes from %08x:%u", (long long)r, ntohl(sip), ntohs(sport));
    ldn_sock_close(fd);
    CHECK(helper_got(b, &type, &lport, &rip, &rport, data, &from) == 0 && type == INET_CLOSE && lport == 12345,
          "game socket closed as type %u port %u", type, lport);
    g_test_inet = 0;
    ldn_finalize();
    closesocket(g_ctrl_sock), g_ctrl_sock = INVALID_SOCKET, g_ctrl_port = 0;
    closesocket(b);
    if (!failed) printf("ok %s\n", g_case);
    failed |= was;
}

int main(void) {
    case_info_as_the_game_reads_it();
    case_recv_dontwait();
    case_info_before_network();
    case_host_after_scan();
    case_two_pcs();
    case_other_version();
    case_internet();
    return failed;
}
