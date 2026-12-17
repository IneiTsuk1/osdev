#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "ip.h"

/* A small TCP (step 49): enough to be a server. It accepts connections,
   delivers bytes in order, resends what is lost, and closes cleanly. It
   cannot open connections itself, and it skips much of what a real TCP
   does to go fast (see the page). */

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

/* Wait up to `ms` for data. Returns how many bytes were read, 0 when the
   other side has closed and everything is read, or -1 on a reset or
   when the time runs out. */
int64_t tcp_read(struct tcp_connection *c, void *buffer, size_t size, uint64_t ms);

/* Send all `length` bytes and wait until the other side has them.
   False if the connection was reset or they stopped answering. */
bool tcp_write(struct tcp_connection *c, const void *data, size_t length);

/* Say we are done, wait (a little) for the other side to agree, and
   free the connection. */
void tcp_close(struct tcp_connection *c);

/* A segment from ip_receive. */
void tcp_receive(ip_addr from, ip_addr to, const uint8_t *data, size_t length);

/* Print every connection, like netstat. */
void tcp_list(void);
