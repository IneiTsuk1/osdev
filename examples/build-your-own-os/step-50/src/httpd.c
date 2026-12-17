#include "httpd.h"
#include "tcp.h"
#include "e1000e.h"
#include "heap.h"
#include "print.h"
#include "string.h"
#include "thread.h"
#include "timer.h"
#include "vfs.h"

static uint64_t requests;

uint64_t httpd_requests(void) {
    return requests;
}

static bool ends_with(const char *text, const char *end) {
    size_t a = strlen(text), b = strlen(end);
    return a >= b && strcmp(text + a - b, end) == 0;
}

static const char *content_type(const char *path) {
    if (ends_with(path, ".html")) return "text/html; charset=utf-8";
    if (ends_with(path, ".css")) return "text/css";
    if (ends_with(path, ".txt")) return "text/plain; charset=utf-8";
    return "application/octet-stream";
}

/* The status line and headers. HTTP/1.0 with "Connection: close": one
   request per connection, and closing it marks the end of the body. */
static bool send_head(struct tcp_connection *c, const char *status, const char *type,
                      uint64_t length) {
    struct captured head = { 0 };
    print_capture_start(&head, NULL);       /* kprintf into memory (step 30) */
    kprintf("HTTP/1.0 %s\r\nServer: myos\r\nContent-Type: %s\r\nContent-Length: %lu\r\n"
            "Connection: close\r\n\r\n", status, type, length);
    print_capture_stop();
    bool ok = head.data != NULL && tcp_write(c, head.data, head.length);
    kfree(head.data);
    return ok;
}

static void send_text(struct tcp_connection *c, const char *status, const char *text) {
    if (send_head(c, status, "text/plain; charset=utf-8", strlen(text))) {
        tcp_write(c, text, strlen(text));
    }
}

/* GET /status: made fresh for each request. */
static void send_status(struct tcp_connection *c) {
    struct captured page = { 0 };
    uint64_t t = timer_ticks(), sent, received, dropped;
    e1000e_counts(&sent, &received, &dropped);
    print_capture_start(&page, NULL);
    kprintf("<!DOCTYPE html>\n<title>myos status</title>\n<h1>myos is up</h1>\n<ul>\n");
    kprintf("<li>Up for %lu.%02lu seconds</li>\n", t / 100, t % 100);
    kprintf("<li>%lu requests served</li>\n", requests);
    kprintf("<li>%lu frames sent, %lu received</li>\n</ul>\n", sent, received);
    print_capture_stop();
    if (page.data != NULL && send_head(c, "200 OK", "text/html; charset=utf-8", page.length)) {
        tcp_write(c, page.data, page.length);
    }
    kfree(page.data);
}

/* GET /path: the file /www/path. A path ending in / means its index.html. */
static void send_file(struct tcp_connection *c, const char *path) {
    char full[160] = "/www";
    if (strlen(path) > 140) {
        send_text(c, "414 URI Too Long", "That path is too long.\n");
        return;
    }
    memcpy(full + 4, path, strlen(path) + 1);
    if (ends_with(full, "/")) memcpy(full + strlen(full), "index.html", 11);
    struct vfs_node file;
    if (!vfs_find(full, &file) || file.is_directory) {
        send_text(c, "404 Not Found", "No such page.\n");
        return;
    }
    if (!send_head(c, "200 OK", content_type(full), file.size)) return;
    uint8_t buffer[1024];
    for (uint64_t offset = 0; offset < file.size;) {
        int64_t n = vfs_read(&file, offset, buffer, sizeof(buffer));
        if (n <= 0 || !tcp_write(c, buffer, (size_t)n)) return;
        offset += (uint64_t)n;
    }
}

static void serve(struct tcp_connection *c) {
    /* Read until the blank line that ends the request's headers. */
    char request[1024];
    size_t length = 0;
    bool complete = false;
    while (!complete && length < sizeof(request) - 1) {
        int64_t n = tcp_read(c, request + length, sizeof(request) - 1 - length, 5000);
        if (n <= 0) break;
        length += (size_t)n;
        request[length] = '\0';
        for (size_t i = 0; i + 3 < length; i++) {
            if (memcmp(request + i, "\r\n\r\n", 4) == 0) complete = true;
        }
    }
    if (!complete) {
        send_text(c, "400 Bad Request", "That was not a request I understand.\n");
        return;
    }
    requests++;
    /* The first line is "METHOD /path HTTP/1.1". */
    if (strncmp(request, "GET ", 4) != 0) {
        send_text(c, "501 Not Implemented", "Only GET works here.\n");
        return;
    }
    char *path = request + 4;
    char *space = path;
    while (*space != ' ' && *space != '\r' && *space != '\0') space++;
    *space = '\0';
    /* No ".." in paths: nobody gets out of /www. */
    for (char *p = path; *p != '\0'; p++) {
        if (p[0] == '.' && p[1] == '.') {
            send_text(c, "403 Forbidden", "No.\n");
            return;
        }
    }
    if (path[0] != '/') send_text(c, "400 Bad Request", "Paths start with /.\n");
    else if (strcmp(path, "/status") == 0) send_status(c);
    else send_file(c, path);
}

static void httpd_main(void *arg) {
    (void)arg;
    for (;;) {
        struct tcp_connection *c = tcp_accept(80);
        serve(c);
        tcp_close(c);
    }
}

void httpd_init(void) {
    if (tcp_listen(80)) thread_create("httpd", httpd_main, NULL);
}
