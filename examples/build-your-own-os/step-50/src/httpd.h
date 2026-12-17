#pragma once
#include <stdint.h>

/* A tiny web server on TCP port 80 (step 49). It serves the files in /www
   and a /status page made on the spot. One request at a time. */
void httpd_init(void);
uint64_t httpd_requests(void);
