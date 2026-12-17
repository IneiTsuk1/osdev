#include "shell.h"
#include "net.h"
#include "e1000e.h"
#include "print.h"
#include "ip.h"
#include "thread.h"
#include "string.h"
#include "keyboard.h"
#include "udp.h"
#include "dhcp.h"
#include "dns.h"
#include "tcp.h"
#include "httpd.h"

/* Commands for the network (steps 46 to 49). */

/* ifconfig: our addresses, and how many frames went each way.
   ifconfig IP: use another address on the same network (step 47). */
static void cmd_ifconfig(int argc, char **argv) {
    if (!e1000e_present()) {
        shell_error("ifconfig: no network card\n");
        return;
    }
    if (argc == 2) {
        ip_addr address;
        if (!ip_parse(argv[1], &address)) {
            shell_usage(argv[0]);
            return;
        }
        net.address = address;
        net.lease_seconds = 0;
    } else if (argc != 1) {
        shell_usage(argv[0]);
        return;
    }
    char a[16], b[16], c[16], m[18];
    uint64_t sent, received, dropped;
    e1000e_counts(&sent, &received, &dropped);
    kprintf("eth0  MAC %s\n", mac_text(net.mac, m));
    kprintf("      IP %s  netmask %s  gateway %s\n", ip_text(net.address, a),
            ip_text(net.netmask, b), ip_text(net.gateway, c));
    kprintf("      DNS %s  ", ip_text(net.dns, a));
    if (net.lease_seconds != 0) kprintf("lease %u s (from DHCP)\n", net.lease_seconds);
    else kprintf("(not from DHCP)\n");
    kprintf("      %lu frames sent, %lu received, %lu dropped\n", sent, received, dropped);
    kprintf("      %lu pings answered, %lu UDP echoes, %lu web requests\n", icmp_answered(),
            udp_echoed(), httpd_requests());
}

/* arp [IP]: show the ARP table, or find one address's MAC.
   arp -d IP: forget it (step 47). */
static void cmd_arp(int argc, char **argv) {
    if (argc == 1) {
        arp_list();
        return;
    }
    ip_addr ip;
    if (argc == 3 && strcmp(argv[1], "-d") == 0 && ip_parse(argv[2], &ip)) {
        arp_forget(ip);
        return;
    }
    if (argc != 2 || !ip_parse(argv[1], &ip)) {
        shell_usage(argv[0]);
        return;
    }
    uint8_t mac[6];
    char m[18];
    if (arp_resolve(ip, mac, 2000)) {
        kprintf("%s is at %s\n", argv[1], mac_text(mac, m));
    } else {
        shell_error("arp: no answer from %s\n", argv[1]);
    }
}

static bool parse_count(const char *text, uint32_t *out) {
    if (*text < '0' || *text > '9') return false;
    uint32_t value = 0;
    while (*text >= '0' && *text <= '9') value = value * 10 + (*text++ - '0');
    *out = value;
    return *text == '\0';
}

/* An address, or a name to look up with DNS (step 48). */
static bool find_address(const char *command, const char *text, ip_addr *out) {
    if (ip_parse(text, out)) return true;
    if (dns_lookup(text, out)) return true;
    shell_error("%s: %s: %s\n", command, text, dns_error());
    return false;
}

/* ping HOST [COUNT]: send echo requests, one a second (step 47). HOST can
   be a name since step 48. */
static void cmd_ping(int argc, char **argv) {
    ip_addr to;
    uint32_t count = 4;
    if (argc < 2 || argc > 3 || (argc == 3 && (!parse_count(argv[2], &count) || count == 0))) {
        shell_usage(argv[0]);
        return;
    }
    if (!find_address(argv[0], argv[1], &to)) return;
    char address[16];
    ip_text(to, address);
    keyboard_interrupted();                      /* forget an old Ctrl+C */
    kprintf("PING %s (%s): %d bytes of data\n", argv[1], address, 32);
    uint32_t sent = 0, received = 0;
    for (uint32_t i = 1; i <= count && !keyboard_interrupted(); i++) {
        uint8_t ttl = 0;
        sent++;
        int64_t us = icmp_ping(to, i, 1000, &ttl);
        if (us >= 0) {
            kprintf("reply from %s: seq=%u ttl=%u time=%lu.%03lu ms\n", address, i, ttl,
                    (uint64_t)us / 1000, (uint64_t)us % 1000);
            received++;
            if (i < count) thread_sleep(1000);
        } else {
            kprintf("no reply from %s: seq=%u\n", address, i);
        }
    }
    kprintf("%u sent, %u received\n", sent, received);
}

/* host NAME: look a name up with DNS (step 48). */
static void cmd_host(int argc, char **argv) {
    ip_addr address;
    if (argc != 2) {
        shell_usage(argv[0]);
        return;
    }
    if (!find_address(argv[0], argv[1], &address)) return;
    char a[16];
    kprintf("%s has address %s\n", argv[1], ip_text(address, a));
}

/* dhcp: ask for an address again (step 48). */
static void cmd_dhcp(int argc, char **argv) {
    (void)argv;
    if (argc != 1) {
        shell_usage("dhcp");
        return;
    }
    if (!e1000e_present() || !dhcp_configure()) shell_error("dhcp: failed\n");
}

/* udpsend HOST PORT WORDS...: send the words as one datagram (step 48). */
static void cmd_udpsend(int argc, char **argv) {
    ip_addr to;
    uint32_t port;
    if (argc < 4 || !parse_count(argv[2], &port) || port == 0 || port > 65535) {
        shell_usage(argv[0]);
        return;
    }
    if (!find_address(argv[0], argv[1], &to)) return;
    uint8_t frame[FRAME_MAX];
    char *text = (char *)frame + UDP_PAYLOAD_OFFSET;
    size_t length = 0;
    for (int i = 3; i < argc; i++) {
        size_t word = strlen(argv[i]);
        if (length + word + 1 > 512) break;           /* plenty for typing */
        memcpy(text + length, argv[i], word);
        length += word;
        text[length++] = i + 1 < argc ? ' ' : '\n';
    }
    /* Any free port above 1023 will do as ours; the other side answers to it. */
    if (!udp_send(to, 40000, (uint16_t)port, frame, length)) {
        shell_error("udpsend: could not reach %s\n", argv[1]);
        return;
    }
    kprintf("sent %lu bytes to %s port %u\n", length, argv[1], port);
}

/* netstat: every TCP connection and the state it is in (step 49). */
static void cmd_netstat(int argc, char **argv) {
    (void)argv;
    if (argc != 1) {
        shell_usage("netstat");
        return;
    }
    tcp_list();
}

const struct command net_commands[] = {
    { "ifconfig", "ifconfig [IP]",   "show the network card, or set our address", NEEDS_NOTHING, cmd_ifconfig },
    { "arp",    "arp [-d] [IP]",     "show the ARP table, look up or forget an address", NEEDS_NOTHING, cmd_arp },
    { "ping",   "ping HOST [COUNT]", "send echo requests and time the replies",  NEEDS_NOTHING, cmd_ping },
    { "host",   "host NAME",         "look a name up with DNS",                  NEEDS_NOTHING, cmd_host },
    { "dhcp",   "dhcp",              "ask the network for an address again",     NEEDS_NOTHING, cmd_dhcp },
    { "udpsend", "udpsend HOST PORT WORDS...", "send the words in one UDP datagram", NEEDS_NOTHING, cmd_udpsend },
    { "netstat", "netstat",          "list TCP connections and their states",    NEEDS_NOTHING, cmd_netstat },
    { NULL, NULL, NULL, NEEDS_NOTHING, NULL },
};
