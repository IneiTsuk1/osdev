#include "tcp.h"
#include "e1000e.h"
#include "lock.h"
#include "print.h"
#include "random.h"
#include "string.h"
#include "thread.h"
#include "timer.h"

/* ---- Connections ---------------------------------------------------------------- */

enum tcp_state {
    TCP_FREE,                       /* slot not in use                          */
    TCP_SYN_RECEIVED,               /* they sent SYN, we answered SYN+ACK       */
    TCP_ESTABLISHED,                /* both ways open                           */
    TCP_CLOSE_WAIT,                 /* they sent FIN; we may still send         */
    TCP_FIN_WAIT_1,                 /* we sent FIN, not yet acknowledged        */
    TCP_FIN_WAIT_2,                 /* our FIN acknowledged; waiting for theirs */
    TCP_CLOSING,                    /* both sent FIN; ours not yet acknowledged */
    TCP_LAST_ACK,                   /* they closed, then we did; waiting for ack */
    TCP_CLOSED,                     /* over; waits for tcp_close to free it     */
};

static const char *state_names[] = {
    "FREE", "SYN_RECEIVED", "ESTABLISHED", "CLOSE_WAIT", "FIN_WAIT_1",
    "FIN_WAIT_2", "CLOSING", "LAST_ACK", "CLOSED",
};

#define MAX_CONNECTIONS 8
#define RECEIVE_BUFFER 4096         /* also the most we let them send unread */
#define OUR_MSS 1460                /* 1500 - 20 (IPv4) - 20 (TCP)           */

struct tcp_connection {
    enum tcp_state state;
    bool accepted;                  /* tcp_accept has handed it out          */
    bool reset;                     /* they sent RST                         */
    bool peer_closed;               /* their FIN came: no more data          */
    ip_addr remote;
    uint16_t remote_port, local_port;
    /* Sending. Bytes before snd_una are acknowledged; snd_una up to
       snd_nxt are sent and not yet acknowledged. */
    uint32_t snd_una, snd_nxt;
    uint32_t peer_window;           /* how much they will take               */
    uint16_t peer_mss;              /* the biggest segment they want         */
    /* Receiving: rcv_nxt is the next byte we expect. */
    uint32_t irs, rcv_nxt;
    uint8_t buffer[RECEIVE_BUFFER];
    size_t buffer_start, buffer_count;
    uint64_t born;                  /* tick, to drop half-open connections  */
};

static struct tcp_connection connections[MAX_CONNECTIONS];
static uint16_t listening[4];
static struct lock tcp_lock;        /* guards everything above */

/* Sequence numbers wrap around at 2^32, so compare them by difference. */
static bool seq_after(uint32_t a, uint32_t b) { return (int32_t)(a - b) > 0; }

static uint16_t window_of(const struct tcp_connection *c) {
    return (uint16_t)(RECEIVE_BUFFER - c->buffer_count);
}

bool tcp_listen(uint16_t port) {
    bool ok = false;
    lock_acquire(&tcp_lock);
    for (int i = 0; i < 4 && !ok; i++) {
        if (listening[i] == 0) {
            listening[i] = port;
            ok = true;
        }
    }
    lock_release(&tcp_lock);
    return ok;
}

static bool is_listening(uint16_t port) {
    for (int i = 0; i < 4; i++) {
        if (listening[i] == port) return true;
    }
    return false;
}

/* ---- Sending one segment ---------------------------------------------------------- */

/* What to send, worked out with tcp_lock held and sent after it is
   released: ip_send may have to wait for the card or for ARP. */
struct segment {
    ip_addr to;
    uint16_t from_port, to_port;
    uint32_t seq, ack;
    uint8_t flags;
    uint16_t window;
    const uint8_t *data;
    size_t length;
};

static bool transmit(const struct segment *s) {
    uint8_t frame[FRAME_MAX];
    struct tcp_header *h = (struct tcp_header *)(frame + IP_PAYLOAD_OFFSET);
    size_t header = TCP_HEADER;
    if (s->flags & TCP_SYN) {
        /* Option 2 (MSS), 4 bytes: the biggest segment we take. */
        uint8_t *option = (uint8_t *)(h + 1);
        option[0] = 2;
        option[1] = 4;
        option[2] = OUR_MSS >> 8;
        option[3] = OUR_MSS & 0xFF;
        header += 4;
    }
    if (header + s->length > IP_PAYLOAD_MAX) return false;
    h->source_port = htons(s->from_port);
    h->destination_port = htons(s->to_port);
    h->seq = htonl(s->seq);
    h->ack = htonl(s->ack);
    h->data_offset = (uint8_t)((header / 4) << 4);
    h->flags = s->flags;
    h->window = htons(s->window);
    h->checksum = 0;
    h->urgent = 0;
    if (s->length > 0) memcpy((uint8_t *)h + header, s->data, s->length);
    size_t total = header + s->length;
    /* Like UDP's, the checksum covers a pseudo-header too. */
    uint32_t pseudo = (net.address >> 16) + (net.address & 0xFFFF) + (s->to >> 16) +
                      (s->to & 0xFFFF) + IP_PROTOCOL_TCP + (uint32_t)total;
    h->checksum = ip_checksum(h, total, pseudo);
    return ip_send(s->to, IP_PROTOCOL_TCP, frame, total);
}

/* A bare segment for connection `c`: an ACK, FIN or SYN with no data. */
static struct segment control(const struct tcp_connection *c, uint32_t seq, uint8_t flags) {
    struct segment s = {
        .to = c->remote, .from_port = c->local_port, .to_port = c->remote_port,
        .seq = seq, .ack = c->rcv_nxt, .flags = flags, .window = window_of(c),
    };
    return s;
}

/* ---- Receiving (on the net thread) ------------------------------------------------- */

static struct tcp_connection *find(ip_addr remote, uint16_t remote_port, uint16_t local_port) {
    for (int i = 0; i < MAX_CONNECTIONS; i++) {
        struct tcp_connection *c = &connections[i];
        if (c->state != TCP_FREE && c->remote == remote && c->remote_port == remote_port &&
            c->local_port == local_port) {
            return c;
        }
    }
    return NULL;
}

/* A free slot. A half-open connection older than 5 seconds counts as
   free: its SYN+ACK was never answered. */
static struct tcp_connection *new_connection(void) {
    for (int i = 0; i < MAX_CONNECTIONS; i++) {
        struct tcp_connection *c = &connections[i];
        if (c->state == TCP_FREE ||
            (c->state == TCP_SYN_RECEIVED && timer_ticks() - c->born > 500)) {
            return c;
        }
    }
    return NULL;
}

/* The MSS option in a SYN, or TCP's default of 536 if it has none. */
static uint16_t peer_mss(const uint8_t *options, size_t length) {
    size_t i = 0;
    while (i < length && options[i] != 0) {            /* 0: end of options */
        if (options[i] == 1) { i++; continue; }         /* 1: padding        */
        if (i + 1 >= length || options[i + 1] < 2 || i + options[i + 1] > length) break;
        if (options[i] == 2 && options[i + 1] == 4) {
            uint16_t mss = (uint16_t)(options[i + 2] << 8 | options[i + 3]);
            return mss < OUR_MSS ? mss : OUR_MSS;
        }
        i += options[i + 1];
    }
    return 536;
}

void tcp_receive(ip_addr from, ip_addr to, const uint8_t *data, size_t length) {
    if (length < TCP_HEADER) return;
    const struct tcp_header *h = (const struct tcp_header *)data;
    size_t header = (size_t)(h->data_offset >> 4) * 4;
    if (header < TCP_HEADER || header > length) return;
    uint32_t pseudo = (from >> 16) + (from & 0xFFFF) + (to >> 16) + (to & 0xFFFF) +
                      IP_PROTOCOL_TCP + (uint32_t)length;
    if (ip_checksum(data, length, pseudo) != 0) return;     /* damaged */

    uint16_t remote_port = ntohs(h->source_port), local_port = ntohs(h->destination_port);
    uint32_t seq = ntohl(h->seq), ack = ntohl(h->ack);
    uint8_t flags = h->flags;
    const uint8_t *payload = data + header;
    size_t payload_length = length - header;

    struct segment reply;
    bool send_reply = false;
    lock_acquire(&tcp_lock);
    struct tcp_connection *c = find(from, remote_port, local_port);

    if (c == NULL) {
        if ((flags & (TCP_SYN | TCP_ACK | TCP_RST)) == TCP_SYN && is_listening(local_port) &&
            (c = new_connection()) != NULL) {
            /* Someone wants to connect: remember them, answer SYN+ACK. */
            memset(c, 0, sizeof(*c));
            c->state = TCP_SYN_RECEIVED;
            c->remote = from;
            c->remote_port = remote_port;
            c->local_port = local_port;
            c->irs = seq;
            c->rcv_nxt = seq + 1;                   /* a SYN counts as one byte */
            /* Our first sequence number is random, so that nobody can guess
               it and slip forged segments into the connection. */
            c->snd_una = (uint32_t)random_u64();
            c->snd_nxt = c->snd_una + 1;
            c->peer_window = ntohs(h->window);
            c->peer_mss = peer_mss(data + TCP_HEADER, header - TCP_HEADER);
            c->born = timer_ticks();
            reply = control(c, c->snd_una, TCP_SYN | TCP_ACK);
            send_reply = true;
        } else if (!(flags & TCP_RST)) {
            /* Nobody here: say so with RST, as the standard asks. */
            struct segment s = { .to = from, .from_port = local_port, .to_port = remote_port };
            if (flags & TCP_ACK) {
                s.seq = ack;
                s.flags = TCP_RST;
            } else {
                s.ack = seq + (uint32_t)payload_length + ((flags & TCP_SYN) ? 1 : 0) +
                        ((flags & TCP_FIN) ? 1 : 0);
                s.flags = TCP_RST | TCP_ACK;
            }
            reply = s;
            send_reply = true;
        }
        lock_release(&tcp_lock);
        if (send_reply) transmit(&reply);
        return;
    }

    if (flags & TCP_RST) {
        /* Only believe an RST that fits where we are in their stream. */
        if (seq == c->rcv_nxt) {
            c->reset = true;
            c->state = c->accepted ? TCP_CLOSED : TCP_FREE;
        }
        lock_release(&tcp_lock);
        return;
    }

    if (flags & TCP_SYN) {
        /* Their SYN again: our SYN+ACK was lost. Send it again. */
        if (c->state == TCP_SYN_RECEIVED && seq == c->irs) {
            reply = control(c, c->snd_una, TCP_SYN | TCP_ACK);
            send_reply = true;
        }
        lock_release(&tcp_lock);
        if (send_reply) transmit(&reply);
        return;
    }

    if (flags & TCP_ACK) {
        if (c->state == TCP_SYN_RECEIVED) {
            if (ack != c->snd_nxt) {
                lock_release(&tcp_lock);
                return;
            }
            c->state = TCP_ESTABLISHED;             /* the handshake is done */
        }
        /* Bytes up to `ack` arrived: move snd_una on. */
        if (seq_after(ack, c->snd_una) && !seq_after(ack, c->snd_nxt)) c->snd_una = ack;
        c->peer_window = ntohs(h->window);
        if (c->snd_una == c->snd_nxt) {             /* everything, our FIN too */
            if (c->state == TCP_FIN_WAIT_1) c->state = TCP_FIN_WAIT_2;
            else if (c->state == TCP_CLOSING || c->state == TCP_LAST_ACK) c->state = TCP_CLOSED;
        }
    }

    bool can_receive = c->state == TCP_ESTABLISHED || c->state == TCP_FIN_WAIT_1 ||
                       c->state == TCP_FIN_WAIT_2;
    if (payload_length > 0 && can_receive) {
        if (seq == c->rcv_nxt) {
            /* The next bytes in order: keep as many as fit. */
            size_t room = RECEIVE_BUFFER - c->buffer_count;
            size_t take = payload_length < room ? payload_length : room;
            for (size_t i = 0; i < take; i++) {
                c->buffer[(c->buffer_start + c->buffer_count + i) % RECEIVE_BUFFER] = payload[i];
            }
            c->buffer_count += take;
            c->rcv_nxt += (uint32_t)take;
        }
        /* Out of order or not: acknowledge what we have. If bytes went
           missing, this tells them where to start again. */
        reply = control(c, c->snd_nxt, TCP_ACK);
        send_reply = true;
    }

    /* Their FIN, if it comes right after the data we have. */
    if ((flags & TCP_FIN) && seq + (uint32_t)payload_length == c->rcv_nxt && !c->peer_closed &&
        c->state != TCP_SYN_RECEIVED) {
        c->rcv_nxt++;                               /* a FIN counts as one byte too */
        c->peer_closed = true;
        if (c->state == TCP_ESTABLISHED) c->state = TCP_CLOSE_WAIT;
        else if (c->state == TCP_FIN_WAIT_1) c->state = TCP_CLOSING;
        else if (c->state == TCP_FIN_WAIT_2) c->state = TCP_CLOSED;
        reply = control(c, c->snd_nxt, TCP_ACK);
        send_reply = true;
    }
    lock_release(&tcp_lock);
    if (send_reply) transmit(&reply);
}

/* ---- The calls a server makes (on its own thread) ----------------------------------- */

struct tcp_connection *tcp_accept(uint16_t port) {
    for (;;) {
        lock_acquire(&tcp_lock);
        for (int i = 0; i < MAX_CONNECTIONS; i++) {
            struct tcp_connection *c = &connections[i];
            if (c->local_port == port && !c->accepted && c->state != TCP_FREE &&
                c->state != TCP_SYN_RECEIVED) {
                c->accepted = true;
                lock_release(&tcp_lock);
                return c;
            }
        }
        lock_release(&tcp_lock);
        /* A real kernel puts the thread on a wait queue that the net
           thread wakes. Like arp_resolve, we look again every 10 ms. */
        thread_sleep(10);
    }
}

int64_t tcp_read(struct tcp_connection *c, void *buffer, size_t size, uint64_t ms) {
    uint64_t give_up = timer_ticks() + ms / 10;
    for (;;) {
        lock_acquire(&tcp_lock);
        if (c->buffer_count > 0) {
            bool was_full = window_of(c) < c->peer_mss;
            size_t n = c->buffer_count < size ? c->buffer_count : size;
            for (size_t i = 0; i < n; i++) {
                ((uint8_t *)buffer)[i] = c->buffer[(c->buffer_start + i) % RECEIVE_BUFFER];
            }
            c->buffer_start = (c->buffer_start + n) % RECEIVE_BUFFER;
            c->buffer_count -= n;
            /* If we had told them to stop, tell them there is room again. */
            struct segment update = control(c, c->snd_nxt, TCP_ACK);
            lock_release(&tcp_lock);
            if (was_full) transmit(&update);
            return (int64_t)n;
        }
        bool over = c->reset || c->peer_closed || c->state == TCP_CLOSED;
        bool reset = c->reset;
        lock_release(&tcp_lock);
        if (over) return reset ? -1 : 0;
        if (timer_ticks() >= give_up) return -1;
        thread_sleep(10);
    }
}

/* Wait until everything sent is acknowledged, up to `ticks`. */
static bool wait_for_ack(struct tcp_connection *c, uint64_t ticks) {
    uint64_t give_up = timer_ticks() + ticks;
    while (timer_ticks() < give_up) {
        lock_acquire(&tcp_lock);
        bool done = c->snd_una == c->snd_nxt, reset = c->reset;
        lock_release(&tcp_lock);
        if (reset) return false;
        if (done) return true;
        thread_sleep(10);
    }
    return false;
}

/* Their buffer is full (window 0): wait up to 10 s for an ACK that opens
   it. A real TCP also sends "window probes", in case that ACK is lost. */
static bool wait_for_window(struct tcp_connection *c) {
    uint64_t give_up = timer_ticks() + 1000;
    while (timer_ticks() < give_up) {
        lock_acquire(&tcp_lock);
        bool open = c->peer_window > 0, reset = c->reset;
        lock_release(&tcp_lock);
        if (reset) return false;
        if (open) return true;
        thread_sleep(10);
    }
    return false;
}

bool tcp_write(struct tcp_connection *c, const void *data, size_t length) {
    const uint8_t *bytes = data;
    size_t done = 0;
    while (done < length) {
        lock_acquire(&tcp_lock);
        bool open = !c->reset && (c->state == TCP_ESTABLISHED || c->state == TCP_CLOSE_WAIT);
        uint32_t start = c->snd_nxt;
        size_t chunk = length - done;
        if (chunk > c->peer_window) chunk = c->peer_window;    /* no more than they take */
        c->snd_nxt = start + (uint32_t)chunk;
        lock_release(&tcp_lock);
        if (!open) return false;
        if (chunk == 0) {
            /* Their buffer is full. Wait for the ACK that opens it. */
            if (!wait_for_window(c)) return false;
            continue;
        }
        /* Send the chunk in segments of at most peer_mss bytes, then wait
           for the ACK. No ACK in time: send again what is still missing,
           waiting twice as long each time (0.2 s, 0.4 s, ... 3.2 s). */
        bool acknowledged = false;
        for (uint64_t timeout = 20; timeout <= 320 && !acknowledged; timeout *= 2) {
            lock_acquire(&tcp_lock);
            uint32_t from = c->snd_una;
            struct segment s = control(c, 0, TCP_ACK);
            uint16_t mss = c->peer_mss;
            lock_release(&tcp_lock);
            for (uint32_t offset = from - start; offset < chunk; offset += mss) {
                size_t piece = chunk - offset < mss ? chunk - offset : mss;
                s.seq = start + offset;
                s.data = bytes + done + offset;
                s.length = piece;
                s.flags = offset + piece == chunk ? TCP_ACK | TCP_PSH : TCP_ACK;
                transmit(&s);
            }
            acknowledged = wait_for_ack(c, timeout);
            lock_acquire(&tcp_lock);
            bool reset = c->reset;
            lock_release(&tcp_lock);
            if (reset) return false;
        }
        if (!acknowledged) return false;          /* they stopped answering */
        done += chunk;
    }
    return true;
}

void tcp_close(struct tcp_connection *c) {
    lock_acquire(&tcp_lock);
    bool send_fin = !c->reset && (c->state == TCP_ESTABLISHED || c->state == TCP_CLOSE_WAIT);
    struct segment fin;
    if (send_fin) {
        c->state = c->state == TCP_ESTABLISHED ? TCP_FIN_WAIT_1 : TCP_LAST_ACK;
        fin = control(c, c->snd_nxt, TCP_FIN | TCP_ACK);
        c->snd_nxt++;                               /* our FIN counts as one byte */
    }
    lock_release(&tcp_lock);
    if (send_fin) {
        /* Send FIN until it is acknowledged (or we give up), then wait up to
           2 s for theirs. Waiting is polite, not needed: we free the slot
           either way. A real TCP then stays in TIME_WAIT for a while, to
           catch late copies of old segments; we skip that. */
        for (uint64_t timeout = 20; timeout <= 320; timeout *= 2) {
            transmit(&fin);
            if (wait_for_ack(c, timeout)) break;
        }
        uint64_t give_up = timer_ticks() + 200;
        while (timer_ticks() < give_up) {
            lock_acquire(&tcp_lock);
            bool done = c->state == TCP_CLOSED || c->reset;
            lock_release(&tcp_lock);
            if (done) break;
            thread_sleep(10);
        }
    }
    lock_acquire(&tcp_lock);
    c->state = TCP_FREE;
    lock_release(&tcp_lock);
}

void tcp_list(void) {
    char a[16], b[16];
    bool any = false;
    /* Copy what we print, so we don't print with the lock held. */
    struct { enum tcp_state state; ip_addr remote; uint16_t local_port, remote_port; } copy[MAX_CONNECTIONS];
    lock_acquire(&tcp_lock);
    for (int i = 0; i < MAX_CONNECTIONS; i++) {
        copy[i].state = connections[i].state;
        copy[i].remote = connections[i].remote;
        copy[i].local_port = connections[i].local_port;
        copy[i].remote_port = connections[i].remote_port;
    }
    uint16_t ports[4];
    memcpy(ports, listening, sizeof(ports));
    lock_release(&tcp_lock);
    for (int i = 0; i < 4; i++) {
        if (ports[i] != 0) {
            kprintf("tcp  %s:%u  *:*  LISTEN\n", ip_text(net.address, a), ports[i]);
            any = true;
        }
    }
    for (int i = 0; i < MAX_CONNECTIONS; i++) {
        if (copy[i].state == TCP_FREE) continue;
        kprintf("tcp  %s:%u  %s:%u  %s\n", ip_text(net.address, a), copy[i].local_port,
                ip_text(copy[i].remote, b), copy[i].remote_port, state_names[copy[i].state]);
        any = true;
    }
    if (!any) kprintf("no TCP connections\n");
}
