/* main.c — CLI entry: res-echo [-p port] [-w workers] [-c maxconns] [-b bytes] */
#include "server.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(const char *prog)
{
    fprintf(stderr,
        "usage: %s [-p port] [-w workers] [-c max_conns] [-b buf_bytes]\n"
        "  -p port       TCP listen port (UDP binds port+1), default %d\n"
        "  -w workers    worker processes with SO_REUSEPORT, default %d\n"
        "  -c maxconns   per-worker connection cap, default 1000000\n"
        "  -b bytes      per-connection TCP read/write buffer, default %d\n",
        prog, DEFAULT_PORT, DEFAULT_WORKERS, DEF_BUF);
    exit(2);
}

int main(int argc, char **argv)
{
    struct config cfg = {
        .port      = DEFAULT_PORT,
        .workers   = DEFAULT_WORKERS,
        .max_conns = 1000000,
        .rbuf      = DEF_BUF,
    };
    int i;

    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-p") && i + 1 < argc)
            cfg.port = (uint16_t)atoi(argv[++i]);
        else if (!strcmp(argv[i], "-w") && i + 1 < argc)
            cfg.workers = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-c") && i + 1 < argc)
            cfg.max_conns = atol(argv[++i]);
        else if (!strcmp(argv[i], "-b") && i + 1 < argc)
            cfg.rbuf = atoi(argv[++i]);
        else
            usage(argv[0]);
    }

    if (cfg.rbuf < 256 || cfg.rbuf > MAX_UDP_DGM - RES_OVERHEAD) {
        fprintf(stderr, "invalid -b (must be 256..%d)\n",
                MAX_UDP_DGM - RES_OVERHEAD);
        return 2;
    }
    if (cfg.workers < 1 || cfg.workers > 256) {
        fprintf(stderr, "invalid -w (1..256)\n");
        return 2;
    }

    return server_main(&cfg);
}
