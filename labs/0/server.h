/* server.h — shared definitions for the echo server (TCP + UDP, epoll based) */
#ifndef SERVER_H
#define SERVER_H

#include <netinet/in.h>
#include <stdbool.h>
#include <stdint.h>

#define DEFAULT_PORT    7000
#define DEFAULT_WORKERS 4

/* Single fd upper bound (protects against fd leaks / runaway accepts). */
#define FD_LIMIT        1048600

/* Default buffers: tuned for many concurrent connections with low per-conn memory.
 * Must stay < 64 KiB so reads fit into a 64 KiB UDP datagram budget. */
#define DEF_BUF         16384   /* read buffer bytes per side (TCP) */
#define MAX_UDP_DGM     65536   /* max UDP datagram size we handle  */

/* ---- RES prefix protocol ------------------------------------------------
 * Every inbound payload is answered with:
 *     "RES " + <4-byte little-endian inbound length> + " " + <inbound payload>
 * The 4-byte length lets TCP streams be framed reliably on the client side.
 * ------------------------------------------------------------------------ */
#define RES_HDR_MAX     10      /* "RES " + digits + " " worst case     */
#define RES_OVERHEAD    (RES_HDR_MAX + 4)

#define RES_LISTEN_BACKLOG 1024

enum loop_kind {
    LOOP_TCP,
    LOOP_UDP,
};

struct config {
    uint16_t port;      /* TCP listen port; UDP binds port+1            */
    int workers;        /* SO_REUSEPORT worker processes                */
    long max_conns;     /* hard cap on simultaneously live connections  */
    int rbuf;           /* TCP read buffer bytes per connection         */
};

/* server.c */
int server_main(const struct config *cfg);

#endif /* SERVER_H */
