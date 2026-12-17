#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "ip.h"

/* TCP (steps 49 and 50): reliable byte streams. Step 49 accepted
   connections and sent one batch at a time; step 50 keeps many segments
   in flight, controls congestion, measures round trips, keeps segments
   that arrive early, lingers in TIME_WAIT, and opens connections too. */

struct tcp_header {
    uint16_t source_port;
    uint16_t destination_port;
    uint32_t seq;                   /* the number of our first data byte here */
    uint32_t ack;                   /* the next byte we expect from them      */
    uint8_t data_offset;            /* header length in 4-byte words, << 4    */
    uint8_t flags;
    uint16_t window;                /* how many more bytes they may send us   */
    uint16_t checksum;
    uint16_t urgent;
} __attribute__((packed));

#define TCP_HEADER sizeof(struct tcp_header)
#define TCP_FIN 0x01                /* no more data from me     */
#define TCP_SYN 0x02                /* let's start; my first seq */
#define TCP_RST 0x04                /* this connection is over  */
#define TCP_PSH 0x08                /* hand the data on now     */
#define TCP_ACK 0x10                /* the ack field is valid    */

struct tcp_connection;

/* Accept connections to `port` from now on. */
bool tcp_listen(uint16_t port);

/* Wait for the next connection to `port`. */
struct tcp_connection *tcp_accept(uint16_t port);

/* Open a connection to `to`:`port`, waiting up to `ms` for the handshake.
   NULL if they refused (RST) or did not answer. Step 50. */
struct tcp_connection *tcp_connect(ip_addr to, uint16_t port, uint64_t ms);

/* Start the timer thread that resends lost segments, sends delayed ACKs
   and ends TIME_WAIT. Call once, after net_init. Step 50. */
void tcp_init(void);

/* Wait up to `ms` for data. Returns how many bytes were read, 0 when the
   other side has closed and everything is read, or -1 on a reset or
   when the time runs out. */
int64_t tcp_read(struct tcp_connection *c, void *buffer, size_t size, uint64_t ms);

/* Queue all `length` bytes for sending, waiting while the send buffer is
   full. False if the connection was reset or they stopped answering. */
bool tcp_write(struct tcp_connection *c, const void *data, size_t length);

/* Say we are done. The rest of the data and our FIN go out afterwards;
   `c` must not be used again. Never waits. */
void tcp_close(struct tcp_connection *c);

/* A segment from ip_receive. */
void tcp_receive(ip_addr from, ip_addr to, const uint8_t *data, size_t length);

/* Print every connection, like netstat. */
void tcp_list(void);
