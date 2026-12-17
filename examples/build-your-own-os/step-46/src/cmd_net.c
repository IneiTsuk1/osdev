#include "shell.h"
#include "net.h"
#include "e1000e.h"
#include "print.h"

/* Commands for the network (steps 46 to 49). */

/* ifconfig: our addresses, and how many frames went each way. */
static void cmd_ifconfig(int argc, char **argv) {
    (void)argc;
    (void)argv;
    if (!e1000e_present()) {
        shell_error("ifconfig: no network card\n");
        return;
    }
    char a[16], b[16], c[16], m[18];
    uint64_t sent, received, dropped;
    e1000e_counts(&sent, &received, &dropped);
    kprintf("eth0  MAC %s\n", mac_text(net.mac, m));
    kprintf("      IP %s  netmask %s  gateway %s\n", ip_text(net.address, a),
            ip_text(net.netmask, b), ip_text(net.gateway, c));
    kprintf("      %lu frames sent, %lu received, %lu dropped\n", sent, received, dropped);
}

/* arp [IP]: show the ARP table, or find one address's MAC. */
static void cmd_arp(int argc, char **argv) {
    if (argc == 1) {
        arp_list();
        return;
    }
    ip_addr ip;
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

const struct command net_commands[] = {
    { "ifconfig", "ifconfig",        "show the network card and our addresses",  NEEDS_NOTHING, cmd_ifconfig },
    { "arp",    "arp [IP]",          "show the ARP table, or look up an address", NEEDS_NOTHING, cmd_arp },
    { NULL, NULL, NULL, NEEDS_NOTHING, NULL },
};
