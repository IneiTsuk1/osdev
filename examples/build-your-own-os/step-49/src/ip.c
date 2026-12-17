#include "ip.h"
#include "e1000e.h"
#include "udp.h"
#include "tcp.h"
#include "thread.h"
#include "timer.h"
#include "string.h"
#include "lock.h"

/* ---- IPv4 ---------------------------------------------------------------------- */

uint16_t ip_checksum(const void *data, size_t length, uint32_t start) {
    const uint8_t *p = data;
    uint32_t sum = start;
    for (size_t i = 0; i + 1 < length; i += 2) sum += (uint32_t)(p[i] << 8 | p[i + 1]);
    if (length & 1) sum += (uint32_t)p[length - 1] << 8;   /* pad the last byte */
    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);   /* fold the carries back in */
    return htons((uint16_t)~sum);
}

static uint16_t next_id;

bool ip_send(ip_addr to, uint8_t protocol, uint8_t *frame, size_t length) {
    if (length > IP_PAYLOAD_MAX) return false;
    /* On our network we can reach `to` directly; anything else goes to
       the gateway, which passes it on. */
    bool local = (to & net.netmask) == (net.address & net.netmask);
    uint8_t mac[6];
    if (to == 0xFFFFFFFF) {
        memcpy(mac, broadcast_mac, 6);          /* everyone (DHCP, step 48) */
    } else if (!arp_resolve(local ? to : net.gateway, mac, 1000)) {
        return false;
    }
    struct ipv4_header *h = (struct ipv4_header *)(frame + ETHERNET_HEADER);
    h->version_length = 0x45;
    h->tos = 0;
    h->total_length = htons(IP_HEADER + length);
    h->id = htons(__atomic_fetch_add(&next_id, 1, __ATOMIC_RELAXED));
    h->fragment = htons(0x4000);                /* "don't fragment" */
    h->ttl = 64;
    h->protocol = protocol;
    h->checksum = 0;
    h->source = htonl(net.address);
    h->destination = htonl(to);
    h->checksum = ip_checksum(h, IP_HEADER, 0);
    return ethernet_send(mac, ETHERTYPE_IPV4, frame, IP_HEADER + length);
}

static void icmp_receive(ip_addr from, const struct ipv4_header *h, const uint8_t *data, size_t length);

void ip_receive(const uint8_t source_mac[6], const uint8_t *data, size_t length) {
    if (length < IP_HEADER) return;
    const struct ipv4_header *h = (const struct ipv4_header *)data;
    size_t header = (h->version_length & 0x0F) * 4;
    size_t total = ntohs(h->total_length);
    if ((h->version_length >> 4) != 4 || header < IP_HEADER || total < header || total > length) return;
    if (ip_checksum(h, header, 0) != 0) return;     /* a correct header sums to 0 */
    /* Pieces of a fragmented packet: "more fragments" set, or an offset.
       We do not put them back together. */
    if (ntohs(h->fragment) & 0x3FFF) return;
    ip_addr from = ntohl(h->source), to = ntohl(h->destination);
    /* Not for us? While we have no address yet (DHCP, step 48), we take
       everything: the server's offer is for an address we don't have. */
    if (net.address != 0 && to != net.address && to != 0xFFFFFFFF) return;
    /* A neighbour on our network sent this: remember its MAC, so that the
       answer needs no ARP. */
    if (net.address != 0 && (from & net.netmask) == (net.address & net.netmask)) {
        arp_remember(from, source_mac);
    }
    const uint8_t *payload = data + header;
    size_t payload_length = total - header;
    switch (h->protocol) {
    case IP_PROTOCOL_ICMP: icmp_receive(from, h, payload, payload_length); break;
    case IP_PROTOCOL_UDP: udp_receive(from, to, payload, payload_length); break;   /* step 48 */
    case IP_PROTOCOL_TCP: tcp_receive(from, to, payload, payload_length); break;   /* step 49 */
    default: break;
    }
}

/* ---- ICMP: echo requests and replies (ping) ------------------------------------ */

struct icmp_echo {
    uint8_t type;                   /* 8: echo request, 0: echo reply */
    uint8_t code;
    uint16_t checksum;
    uint16_t id;
    uint16_t sequence;
} __attribute__((packed));

#define ICMP_ECHO_REPLY   0
#define ICMP_ECHO_REQUEST 8
#define PING_ID 0x4f53              /* "OS": tells our pings from anyone else's */
#define PING_DATA 32                /* bytes of payload, like Windows' ping */

static uint64_t answered;

/* The one ping we are waiting for. */
static struct {
    volatile bool waiting, replied;
    uint16_t sequence;
    ip_addr to;
    uint8_t ttl;
} pending;

static void icmp_receive(ip_addr from, const struct ipv4_header *h, const uint8_t *data, size_t length) {
    if (length < sizeof(struct icmp_echo) || ip_checksum(data, length, 0) != 0) return;
    const struct icmp_echo *e = (const struct icmp_echo *)data;
    if (e->type == ICMP_ECHO_REQUEST && e->code == 0) {
        /* Send the same message back, with the type changed. */
        uint8_t frame[FRAME_MAX];
        uint8_t *reply = frame + IP_PAYLOAD_OFFSET;
        memcpy(reply, data, length);
        struct icmp_echo *r = (struct icmp_echo *)reply;
        r->type = ICMP_ECHO_REPLY;
        r->checksum = 0;
        r->checksum = ip_checksum(reply, length, 0);
        if (ip_send(from, IP_PROTOCOL_ICMP, frame, length)) answered++;
    } else if (e->type == ICMP_ECHO_REPLY && ntohs(e->id) == PING_ID) {
        if (pending.waiting && from == pending.to && ntohs(e->sequence) == pending.sequence) {
            pending.ttl = h->ttl;
            __atomic_store_n(&pending.replied, true, __ATOMIC_RELEASE);
        }
    }
}

uint64_t icmp_answered(void) {
    return answered;
}

/* Time-stamp counter ticks per microsecond, measured once against the timer. */
static uint64_t tsc_per_us;

static uint64_t rdtsc(void) {
    uint32_t low, high;
    __asm__ volatile ("rdtsc" : "=a"(low), "=d"(high));
    return ((uint64_t)high << 32) | low;
}

int64_t icmp_ping(ip_addr to, uint16_t sequence, uint64_t ms, uint8_t *ttl) {
    if (tsc_per_us == 0) {
        uint64_t start = rdtsc();
        thread_sleep(100);
        tsc_per_us = (rdtsc() - start) / 100000;
        if (tsc_per_us == 0) tsc_per_us = 1;
    }
    uint8_t frame[FRAME_MAX];
    uint8_t *data = frame + IP_PAYLOAD_OFFSET;
    struct icmp_echo *e = (struct icmp_echo *)data;
    size_t length = sizeof(*e) + PING_DATA;
    e->type = ICMP_ECHO_REQUEST;
    e->code = 0;
    e->checksum = 0;
    e->id = htons(PING_ID);
    e->sequence = htons(sequence);
    for (int i = 0; i < PING_DATA; i++) data[sizeof(*e) + i] = 'a' + i % 26;
    e->checksum = ip_checksum(data, length, 0);

    pending.to = to;
    pending.sequence = sequence;
    pending.replied = false;
    pending.waiting = true;
    uint64_t start = rdtsc();
    int64_t result = -1;
    if (ip_send(to, IP_PROTOCOL_ICMP, frame, length)) {
        uint64_t give_up = timer_ticks() + ms / 10;
        /* Watch closely for the first 50 ms: a near reply comes far
           quicker than one 10 ms timer tick, and sleeping would add up to
           a tick to the time we measure. After that, sleep between looks. */
        while (!__atomic_load_n(&pending.replied, __ATOMIC_ACQUIRE) && timer_ticks() < give_up) {
            if (rdtsc() - start < 50000 * tsc_per_us) __builtin_ia32_pause();
            else thread_sleep(10);
        }
        if (pending.replied) {
            result = (int64_t)((rdtsc() - start) / tsc_per_us);
            *ttl = pending.ttl;
        }
    }
    pending.waiting = false;
    return result;
}
