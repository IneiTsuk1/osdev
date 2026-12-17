#include "dns.h"
#include "udp.h"
#include "e1000e.h"
#include "random.h"
#include "string.h"
#include "thread.h"
#include "timer.h"
#include "vfs.h"

/* A DNS message (RFC 1035): a 12-byte header, then questions and answers.
   All numbers are big-endian. */
struct dns_header {
    uint16_t id;                    /* ours, copied into the answer      */
    uint16_t flags;                 /* bit 15: answer; bits 0-3: result  */
    uint16_t questions;
    uint16_t answers;
    uint16_t authorities;
    uint16_t additionals;
} __attribute__((packed));

#define DNS_PORT 53
#define OUR_PORT 40053
#define FLAG_RESPONSE 0x8000
#define FLAG_RECURSION_DESIRED 0x0100   /* "find it for me", not just "what do you know?" */
#define TYPE_A 1                        /* an IPv4 address */
#define CLASS_IN 1                      /* the Internet    */

/* The answer we wait for. The net thread copies it here (got_answer). */
static struct {
    uint16_t id;
    volatile bool arrived;
    size_t length;
    uint8_t data[512];              /* answers over UDP are at most 512 bytes */
} answer;
static volatile bool busy;          /* one lookup at a time */
static const char *last_error = "no error";

const char *dns_error(void) {
    return last_error;
}

static void got_answer(void *context, ip_addr from, uint16_t from_port,
                       const uint8_t *data, size_t length) {
    (void)context;
    if (from != net.dns || from_port != DNS_PORT || length < sizeof(struct dns_header) ||
        length > sizeof(answer.data) || answer.arrived) {
        return;
    }
    const struct dns_header *h = (const struct dns_header *)data;
    if (ntohs(h->id) != answer.id) return;     /* an answer to some other question */
    memcpy(answer.data, data, length);
    answer.length = length;
    __atomic_store_n(&answer.arrived, true, __ATOMIC_RELEASE);
}

/* Write `name` as DNS labels: "github.com" becomes 6 g i t h u b 3 c o m 0.
   Returns the bytes written, or 0 if the name is not valid. */
static size_t put_name(uint8_t *out, const char *name) {
    size_t length = strlen(name), written = 0;
    if (length == 0 || length > 253) return 0;
    const char *part = name;
    while (*part != '\0') {
        const char *dot = part;
        while (*dot != '.' && *dot != '\0') dot++;
        size_t size = (size_t)(dot - part);
        if (size == 0 || size > 63) return 0;   /* empty label, or too long */
        out[written++] = (uint8_t)size;
        memcpy(out + written, part, size);
        written += size;
        part = *dot == '.' ? dot + 1 : dot;
    }
    out[written++] = 0;                         /* the empty label ends the name */
    return written;
}

/* Step over a name in a message: labels, or a 2-byte pointer to a name
   elsewhere (top two bits set), which answers use to avoid repeating it.
   Returns the offset after it, or 0 if it runs off the end. */
static size_t skip_name(const uint8_t *m, size_t length, size_t at) {
    while (at < length) {
        uint8_t size = m[at];
        if (size == 0) return at + 1;
        if ((size & 0xC0) == 0xC0) return at + 2 <= length ? at + 2 : 0;
        at += 1 + size;
    }
    return 0;
}

static uint16_t get16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }

/* Find the first IPv4 address among the answers. */
static bool read_answer(ip_addr *out) {
    const uint8_t *m = answer.data;
    size_t length = answer.length;
    const struct dns_header *h = (const struct dns_header *)m;
    uint16_t flags = ntohs(h->flags);
    if (!(flags & FLAG_RESPONSE)) {
        last_error = "not an answer";
        return false;
    }
    if ((flags & 0xF) == 3) {
        last_error = "no such name";
        return false;
    }
    if ((flags & 0xF) != 0) {
        last_error = "the server could not answer";
        return false;
    }
    size_t at = sizeof(struct dns_header);
    for (int i = 0; i < ntohs(h->questions); i++) {    /* our question, repeated */
        at = skip_name(m, length, at);
        if (at == 0) break;
        at += 4;                                        /* type and class */
    }
    for (int i = 0; at != 0 && i < ntohs(h->answers); i++) {
        at = skip_name(m, length, at);
        if (at == 0 || at + 10 > length) break;
        uint16_t type = get16(m + at), class = get16(m + at + 2);
        uint16_t size = get16(m + at + 8);              /* after a 4-byte TTL */
        at += 10;
        if (at + size > length) break;
        /* An answer can also be a CNAME ("that name is another name for
           this one"); the server then adds the other name's A record. */
        if (type == TYPE_A && class == CLASS_IN && size == 4) {
            const uint8_t *a = m + at;
            *out = IP(a[0], a[1], a[2], a[3]);
            return true;
        }
        at += size;
    }
    last_error = "no IPv4 address for that name";
    return false;
}

bool dns_lookup(const char *name, ip_addr *out) {
    if (net.dns == 0) {
        last_error = "no DNS server (DHCP did not give one)";
        return false;
    }
    if (__atomic_exchange_n(&busy, true, __ATOMIC_ACQUIRE)) {
        last_error = "another lookup is running";
        return false;
    }
    uint8_t frame[FRAME_MAX];
    uint8_t *m = frame + UDP_PAYLOAD_OFFSET;
    struct dns_header *h = (struct dns_header *)m;
    size_t name_length = put_name(m + sizeof(*h), name);
    bool found = false;
    last_error = "no answer";
    if (name_length == 0) {
        last_error = "not a valid name";
    } else if (udp_bind(OUR_PORT, got_answer, NULL)) {
        uint8_t *q = m + sizeof(*h) + name_length;
        q[0] = 0; q[1] = TYPE_A;                        /* what we want: an IPv4 address */
        q[2] = 0; q[3] = CLASS_IN;
        size_t length = sizeof(*h) + name_length + 4;
        for (int attempt = 0; attempt < 2 && !found; attempt++) {
            answer.id = (uint16_t)random_u64();         /* random, so it is hard to fake */
            __atomic_store_n(&answer.arrived, false, __ATOMIC_RELEASE);
            h->id = htons(answer.id);
            h->flags = htons(FLAG_RECURSION_DESIRED);
            h->questions = htons(1);
            h->answers = h->authorities = h->additionals = 0;
            if (!udp_send(net.dns, OUR_PORT, DNS_PORT, frame, length)) break;
            uint64_t give_up = timer_ticks() + 200;     /* 2 seconds */
            while (timer_ticks() < give_up && !__atomic_load_n(&answer.arrived, __ATOMIC_ACQUIRE)) {
                thread_sleep(10);
            }
            if (answer.arrived) {
                found = read_answer(out);
                if (!found) break;                      /* an answer, just not a good one */
            }
        }
        udp_unbind(OUR_PORT);
    }
    __atomic_store_n(&busy, false, __ATOMIC_RELEASE);
    return found;
}

bool dns_save_config(void) {
    if (net.dns == 0) return false;
    char line[32] = "nameserver ";
    ip_text(net.dns, line + strlen(line));
    memcpy(line + strlen(line), "\n", 2);
    struct vfs_node node;
    if (!vfs_find("/etc", &node) && !vfs_create("/etc", true, &node)) return false;
    bool ok = vfs_find("/etc/resolv.conf", &node) ? vfs_truncate(&node)
                                                  : vfs_create("/etc/resolv.conf", false, &node);
    return ok && vfs_write(&node, 0, line, strlen(line)) == (int64_t)strlen(line);
}
