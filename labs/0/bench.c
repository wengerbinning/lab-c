/* bench.c — load generator + functional tester.
 *
 *   ./bench -h host -p port -n conns -m rounds [-u] [-s msgsize]
 *
 * TCP mode: opens `conns` connections, then on each of `m` rounds every
 * connection sends one length-prefixed frame and checks the "RES ..." reply.
 * UDP mode: same but with datagrams.
 */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <unistd.h>

static uint32_t g_seed = 0x12345678u;

static uint32_t rnd(void)
{
    g_seed = g_seed * 1103515245u + 12345u;
    return g_seed >> 8;
}

static int set_nonblock(int fd)
{
    int fl = fcntl(fd, F_GETFL, 0);
    return fl < 0 ? -1 : fcntl(fd, F_SETFL, fl | O_NONBLOCK);
}

struct slot {
    int    fd;
    int    state;   /* 0 idle, 1 sent, 2 replied */
    size_t want;    /* reply bytes expected      */
    size_t got;     /* reply bytes received      */
    char  *rbuf;
};

int main(int argc, char **argv)
{
    const char *host = "127.0.0.1";
    int port = 7000, conns = 100, rounds = 10, udp = 0, msgsize = 64;
    int dst_ips = 1;   /* spread over 127.0.0.1..127.0.0.N to defeat the
                        * ephemeral-port limit (each dst IP gets its own
                        * 4-tuple space) */
    int i, r, epfd;
    struct in_addr daddr[254];
    struct slot *slots;
    char *payload;
    long ok = 0, fail = 0;

    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-h") && i + 1 < argc) host = argv[++i];
        else if (!strcmp(argv[i], "-p") && i + 1 < argc) port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-n") && i + 1 < argc) conns = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-m") && i + 1 < argc) rounds = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-s") && i + 1 < argc) msgsize = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-I") && i + 1 < argc) dst_ips = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-u")) udp = 1;
        else { fprintf(stderr, "bad arg %s\n", argv[i]); return 2; }
    }
    if (dst_ips < 1 || dst_ips > 254)
        dst_ips = 1;

    /* base destination address */
    {
        struct in_addr base;

        if (inet_pton(AF_INET, host, &base) != 1) {
            fprintf(stderr, "bad host\n");
            return 2;
        }
        for (i = 0; i < dst_ips; i++) {
            uint32_t a = ntohl(base.s_addr);

            a = (a & 0xffffff00u) | (uint32_t)((a & 0xffu) + (unsigned)i);
            daddr[i].s_addr = htonl(a);
        }
    }

    payload = malloc((size_t)msgsize);
    if (!payload)
        return 1;
    for (i = 0; i < msgsize; i++)
        payload[i] = (char)('a' + rnd() % 26);

    slots = calloc((size_t)conns, sizeof(*slots));
    if (!slots)
        return 1;
    for (i = 0; i < conns; i++) {
        slots[i].rbuf = malloc(65536);
        slots[i].fd = -1;
        slots[i].state = 0;
    }

    epfd = epoll_create1(0);
    if (epfd < 0)
        return 1;

    /* open sockets; for TCP wait until every connection is established
     * (non-blocking connect + poll for POLLOUT) before sending anything. */
    for (i = 0; i < conns; i++) {
        struct sockaddr_in sa;
        int fd = socket(AF_INET, udp ? SOCK_DGRAM : SOCK_STREAM, 0);

        if (fd < 0) { fail++; continue; }
        if (!udp)
            set_nonblock(fd);

        memset(&sa, 0, sizeof(sa));
        sa.sin_family = AF_INET;
        sa.sin_port = htons((uint16_t)(udp ? port + 1 : port));
        sa.sin_addr = daddr[i % dst_ips];

        if (connect(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
            if (!udp && errno != EINPROGRESS) { close(fd); fail++; continue; }
        }
        slots[i].fd = fd;
    }

    if (!udp) {
        struct pollfd *pfds = malloc(sizeof(*pfds) * (size_t)conns);
        int pending = 0;

        if (!pfds)
            return 1;
        for (i = 0; i < conns; i++) {
            if (slots[i].fd >= 0) {
                int err = 0;
                socklen_t elen = sizeof(err);
                /* fast path: already connected? */
                if (getsockopt(slots[i].fd, SOL_SOCKET, SO_ERROR,
                               &err, &elen) == 0 && err == 0) {
                    struct pollfd p = { slots[i].fd, POLLOUT, 0 };
                    if (poll(&p, 1, 0) == 1 && (p.revents & POLLOUT))
                        continue;
                }
                pfds[pending].fd = slots[i].fd;
                pfds[pending].events = POLLOUT;
                pfds[pending].revents = 0;
                pending++;
            }
        }
        /* wait in chunks so huge counts don't exceed poll limits */
        {
            int done = 0;
            while (done < pending) {
                int chunk = pending - done > 512 ? 512 : pending - done;
                int k = poll(&pfds[done], (nfds_t)chunk, 10000);
                int j;

                if (k < 0) {
                    if (errno == EINTR)
                        continue;
                    break;
                }
                for (j = 0; j < chunk; j++) {
                    int fd = pfds[done + j].fd;
                    int err = 0;
                    socklen_t elen = sizeof(err);

                    if (pfds[done + j].revents & (POLLOUT | POLLERR)) {
                        getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &elen);
                        if (err != 0) {
                            /* find slot and mark dead */
                            int q;
                            for (q = 0; q < conns; q++) {
                                if (slots[q].fd == fd) {
                                    close(fd);
                                    slots[q].fd = -1;
                                    fail++;
                                    break;
                                }
                            }
                        }
                    }
                }
                done += chunk;
            }
        }
        free(pfds);
    }

    for (r = 0; r < rounds; r++) {
        /* arm one request per live socket */
        int inflight = 0;
        for (i = 0; i < conns; i++) {
            struct slot *s = &slots[i];
            char frame[65536];
            uint32_t flen = (uint32_t)msgsize;
            struct epoll_event ev;

            if (s->fd < 0)
                continue;
            memcpy(frame, &flen, 4);
            memcpy(frame + 4, payload, (size_t)msgsize);

            if (udp) {
                if (send(s->fd, frame, 4 + (size_t)msgsize, 0) < 0) {
                    fail++;
                    continue;
                }
            } else {
                size_t off = 0;
                while (off < 4 + (size_t)msgsize) {
                    ssize_t n = send(s->fd, frame + off,
                                     4 + (size_t)msgsize - off, 0);
                    if (n < 0) {
                        if (errno == EAGAIN || errno == EWOULDBLOCK) {
                            struct pollfd p = { s->fd, POLLOUT, 0 };
                            poll(&p, 1, 1000);
                            continue;
                        }
                        break;
                    }
                    off += (size_t)n;
                }
                if (off != 4 + (size_t)msgsize) { fail++; continue; }
            }

            s->state = 1;
            s->got = 0;
            s->want = 0; /* filled on first reply bytes */
            ev.events = EPOLLIN;
            ev.data.ptr = s;
            epoll_ctl(epfd, EPOLL_CTL_ADD, s->fd, &ev);
            inflight++;
        }

        /* collect replies */
        while (inflight > 0) {
            struct epoll_event evs[512];
            int n = epoll_wait(epfd, evs, 512, 5000);
            int j;

            if (n == 0) {   /* timeout: abandon this round */
                fail += inflight;
                inflight = 0;
                break;
            }
            for (j = 0; j < n; j++) {
                struct slot *s = evs[j].data.ptr;
                ssize_t k = recv(s->fd, s->rbuf + s->got,
                                 65536 - s->got, 0);

                if (k <= 0) { fail++; inflight--; continue; }
                s->got += (size_t)k;

                /* reply: "RES <u32> <payload>" */
                if (!s->want) {
                    char prefix[5];
                    unsigned len;
                    if (s->got < 5 || sscanf(s->rbuf, "RES %u ", &len) != 1) {
                        if (s->got < 5) continue;
                        fail++;
                        inflight--;
                        continue;
                    }
                    memcpy(prefix, "RES ", 4);
                    prefix[4] = 0;
                    (void)prefix;
                    {
                        const char *sp = strchr(s->rbuf, ' ');
                        const char *lp;
                        if (!sp) continue;
                        len = (unsigned)strtoul(sp + 1, (char **)&lp, 10);
                        if (*lp != ' ') continue;
                        s->want = (size_t)(lp - s->rbuf) + 1 + len;
                    }
                }
                if (s->got < s->want)
                    continue;

                /* verify */
                {
                    const char *body = strchr(s->rbuf, ' ');
                    unsigned len;
                    const char *lp;
                    (void)strtoul(body + 1, (char **)&lp, 10);
                    len = s->want - (size_t)(lp - s->rbuf) - 1;
                    if (len != (unsigned)msgsize ||
                        memcmp(lp + 1, payload, msgsize) != 0) {
                        fprintf(stderr, "round %d slot reply mismatch\n", r);
                        fail++;
                    } else {
                        ok++;
                    }
                }
                inflight--;
            }
        }

        /* disarm */
        for (i = 0; i < conns; i++) {
            if (slots[i].fd >= 0 && slots[i].state == 1)
                epoll_ctl(epfd, EPOLL_CTL_DEL, slots[i].fd, NULL);
            slots[i].state = 0;
        }
    }

    printf("%s: rounds=%d conns=%d msgsize=%d  ok=%ld fail=%ld\n",
           udp ? "UDP" : "TCP", rounds, conns, msgsize, ok, fail);

    for (i = 0; i < conns; i++) {
        if (slots[i].fd >= 0)
            close(slots[i].fd);
        free(slots[i].rbuf);
    }
    free(slots);
    free(payload);
    return fail ? 1 : 0;
}
