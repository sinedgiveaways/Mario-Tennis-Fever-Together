// Clean-room Horizon OS nn::ldn (Link Play) & nn::socket UDP HLE over Winsock2.
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ---- nn::ldn ABI constants & structs (Horizon OS)
enum {
    LDN_STATE_NONE = 0,
    LDN_STATE_INITIALIZED = 1,
    LDN_STATE_ACCESS_POINT_OPENED = 2,
    LDN_STATE_ACCESS_POINT_CREATED = 3,
    LDN_STATE_STATION_OPENED = 4,
    LDN_STATE_STATION_CONNECTED = 5,
    LDN_STATE_ERROR = 6,
};

// nn::ldn's Results are of module 203 (0xCB): Result = description << 9 | module. MTF Recomp's had module 162 (0xA2);
// the game tells "no network yet" apart from a real failure by the module and description: right after
// GetNetworkInfo (nro+0x80e45c) it masks the Result with 0x3fffff & ~0x1e00 and goes on only for 0x40cb (description
// 32, invalid state), else shows the error 0x2 0x90e 0x8 0x7 and leaves Jeu en local (the maintainer's TRACE = host
// log, 27/12/2026). Invalid state takes the description the game checks (MTF Recomp's was 16); the other two keep
// MTF Recomp's descriptions under the right module (not checked against the game yet).
enum {
    LDN_RES_OK = 0,
    LDN_RES_UNAVAILABLE = 0x2CBu,          // description 1
    LDN_RES_INVALID_STATE = 0x40CBu,       // description 32
    LDN_RES_CONNECTION_FAILED = 0x2CCBu,   // description 22
};

#pragma pack(push, 1)
typedef struct {
    uint8_t raw[16]; // IntentId (16 bytes)
    uint8_t session_id[16];
} LdnNetworkId;

typedef struct {
    uint8_t bssid[6];
    uint8_t ssid_len;
    char ssid[33];
    int16_t channel;
    int8_t link_level;
    uint8_t network_type;
    uint8_t reserved[4];
} LdnCommonNetworkInfo;

typedef struct {
    uint32_t ipv4_addr;   // host byte order (e.g. 0x0A720001 = 10.114.0.1)
    uint8_t mac[6];
    int8_t node_id;
    uint8_t is_connected;
    char user_name[33];
    uint8_t reserved1[1];
    int16_t local_comm_version;
    uint8_t reserved2[16];
} LdnNodeInfo;

// The game's own reads place it (offsets in NetworkInfo, which starts this part at 0x50): the node count max at 0x66
// (nro+0x80cc04, nro+0x80d2f8), the advertise data's size at 0x26a (nro+0x812540). MTF Recomp's order put the counts
// first: the game read the wrong bytes and closed the game it had just created (27/12/2026).
typedef struct {
    uint8_t security_param[16];    // 0x00
    uint16_t security_mode;        // 0x10
    uint8_t accept_policy;         // 0x12
    uint8_t unknown1;              // 0x13
    uint8_t reserved1[2];          // 0x14
    uint8_t node_count_max;        // 0x16
    uint8_t node_count;            // 0x17
    LdnNodeInfo nodes[8];          // 0x18
    uint8_t reserved2[2];          // 0x218
    uint16_t advertise_data_size;  // 0x21a
    uint8_t advertise_data[384];   // 0x21c
    uint8_t reserved3[140];        // 0x39c
    uint64_t authentication_id;    // 0x428
} LdnSpecificNetworkInfo;

typedef struct {
    LdnNetworkId network_id;
    LdnCommonNetworkInfo common;
    LdnSpecificNetworkInfo ldn;
} LdnNetworkInfo; // 0x480 bytes (1152 bytes)

typedef struct {
    uint8_t intent_id[16];
    int16_t channel;
    uint8_t node_count_max;
    uint8_t reserved1;
    uint16_t local_comm_version;
    uint8_t reserved2[10];
} LdnNetworkConfig;

typedef struct {
    uint16_t security_mode;
    uint16_t passphrase_size;
    uint8_t passphrase[64];
} LdnSecurityConfig;

typedef struct {
    char user_name[33];
    uint8_t reserved[15];
} LdnUserConfig;

typedef struct {
    LdnNetworkId network_id;
    uint32_t network_type;
    uint8_t bssid[6];
    uint8_t ssid_len;
    char ssid[33];
    uint8_t reserved[16];
    uint32_t flag;
} LdnScanFilter;
#pragma pack(pop)

_Static_assert(sizeof(LdnNodeInfo) == 0x40, "LdnNodeInfo size");
_Static_assert(sizeof(LdnNetworkInfo) == 0x480, "LdnNetworkInfo size");
_Static_assert(__builtin_offsetof(LdnNetworkInfo, ldn.node_count_max) == 0x66, "node count max where the game reads it");
_Static_assert(__builtin_offsetof(LdnNetworkInfo, ldn.advertise_data_size) == 0x26a, "advertise size where the game reads it");

int ldn_enabled(void);

// nn::ldn lifecycle & state
uint32_t ldn_initialize(void);
void ldn_finalize(void);
uint32_t ldn_get_state(void);
void ldn_attach_state_event(uint64_t event_addr);

uint32_t ldn_open_access_point(void);
uint32_t ldn_close_access_point(void);
uint32_t ldn_open_station(void);
uint32_t ldn_close_station(void);

uint32_t ldn_create_network(const LdnNetworkConfig *nc, const LdnSecurityConfig *sc, const LdnUserConfig *uc);
uint32_t ldn_destroy_network(void);
uint32_t ldn_set_advertise_data(const void *data, uint64_t size);

uint32_t ldn_scan(LdnNetworkInfo *out, int32_t *count, int32_t max_count, const LdnScanFilter *filter);
uint32_t ldn_connect(const LdnNetworkInfo *info, const LdnSecurityConfig *sc, const LdnUserConfig *uc);
uint32_t ldn_disconnect(void);

uint32_t ldn_get_network_info(LdnNetworkInfo *out);
uint32_t ldn_get_ipv4_address(uint32_t *addr_out, uint32_t *mask_out);
uint32_t ldn_get_security_parameter(uint8_t out[32]);

// nn::nifm helpers when LDN is active
int ldn_nifm_available(void);
uint32_t ldn_nifm_ip_info(uint32_t *ip, uint32_t *mask, uint32_t *gw, uint32_t *dns1, uint32_t *dns2);

// nn::socket UDP backend
int ldn_sock_socket(int family, int type, int proto);
int ldn_sock_bind(int fd, const void *addr, uint32_t addrlen);
int ldn_sock_setsockopt(int fd, int level, int optname, const void *optval, uint32_t optlen);
int64_t ldn_sock_sendto(int fd, const void *buf, uint64_t len, int flags, const void *addr, uint32_t addrlen);
int64_t ldn_sock_recvfrom(int fd, void *buf, uint64_t len, int flags, void *addr, uint32_t *addrlen);
int ldn_sock_close(int fd);
int ldn_sock_shutdown(int fd, int how);
int ldn_sock_is_fd(int fd);
int ldn_sock_poll_ready(int fd, int16_t events, int16_t *revents);
int ldn_sock_last_errno(void);

#ifdef __cplusplus
}
#endif
