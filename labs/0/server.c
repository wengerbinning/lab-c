/* server.c — epoll based TCP+UDP echo server, adds "RES " prefix on replies.
 *
 * Design:
 *   - TCP: length-prefixed frames. Request = 4-byte LE length + payload.
 *     Response = "RES " + 4-byte LE length + ' ' + payload.
 *   - UDP: one datagram = one request, one datagram reply, same RES framing.
 *   - Fixed-size conn pool: no malloc/free per connection, O(1) lookup by fd.
 *   - Edge-triggered epoll + non-blocking IO. One event loop per worker
 *     process (fork + SO_REUSEPORT), sharding the accept load.
 */
#define _GNU_SOURCE
#include "server.h"
#include "connpool.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/tcp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile sig_atomic_t g_stop = 0;

struct worker {
    const struct config *cfg;
    int   epfd;
    int   lfd;   /* TCP listener  */
    int   ufd;   /* UDP socket    */
    struct connpool pool;
    long  nconns;
};

static void arm_write(struct worker *w, struct conn *c, int on);

static void on_sigint(int sig)
{
    (void)sig;
    g_stop = 1;
}

static void set_sockopts(int fd)
{
    int one = 1;

    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
#ifdef SO_REUSEPORT
    setsockopt(fd, SOL_SOCKET, SO_REUSEPORT, &one, sizeof(one));
#endif
    /* grow socket buffers so a burst of inbound frames doesn't stall the
     * peer while our event loop is busy */
    int sz = 1 << 20;
    setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &sz, sizeof(sz));
    setsockopt(fd, SOL_SOCKET, SO_SNDBUF, &sz, sizeof(sz));
}

static int make_listener(uint16_t port)
{
    int fd = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
    struct sockaddr_in sa;
    int one = 1;

    if (fd < 0) {
        perror("socket");
        return -1;
    }
    set_sockopts(fd);
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));

    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = htonl(INADDR_ANY);
    sa.sin_port = htons(port);
    if (bind(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
        perror("bind");
        close(fd);
        return -1;
    }
    if (listen(fd, RES_LISTEN_BACKLOG) < 0) {
        perror("listen");
        close(fd);
        return -1;
    }
    return fd;
}

static int make_udp(uint16_t port)
{
    int fd = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0);
    struct sockaddr_in sa;
    int one = 1;

    if (fd < 0) {
        perror("udp socket");
        return -1;
    }
    set_sockopts(fd);
    /* Required to know which local address a datagram arrived on, so replies
     * are sent from the same address on a multi-homed host (INADDR_ANY bind
     * otherwise answers from the primary route address, which breaks clients
     * that dialed a secondary address). */
    setsockopt(fd, IPPROTO_IP, IP_PKTINFO, &one, sizeof(one));

    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = htonl(INADDR_ANY);
    sa.sin_port = htons(port);
    if (bind(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
        perror("udp bind");
        close(fd);
        return -1;
    }
    return fd;
}

/* ---- RES reply framing --------------------------------------------------- */

/* Build "RES <u32 len> <payload>" into out; returns total bytes or 0 if the
 * reply does not fit (caller must grow or drop). */
static size_t build_reply(char *out, size_t cap, const char *payload, size_t plen)
{
    uint32_t n = (uint32_t)plen;
    int hdrlen = snprintf(out, cap, "RES %u ", (unsigned)n);

    if (hdrlen < 0 || (size_t)hdrlen + plen > cap)
        return 0;
    memcpy(out + hdrlen, payload, plen);
    return (size_t)hdrlen + plen;
}

/* ---- TCP connection handling --------------------------------------------- */

static void conn_close(struct worker *w, struct conn *c)
{
    epoll_ctl(w->epfd, EPOLL_CTL_DEL, c->fd, NULL);
    close(c->fd);
    connpool_release(&w->pool, c);
    w->nconns--;
}

/* Flush pending out buffer. Returns -1 on fatal error (caller closes). */
static int conn_flush(struct worker *w, struct conn *c)
{
    while (c->out_off < c->out_len) {
        ssize_t n = send(c->fd, c->out + c->out_off, c->out_len - c->out_off,
                         MSG_NOSIGNAL);
        if (n > 0) {
            c->out_off += (size_t)n;
            continue;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            if (!c->want_out) {
                c->want_out = 1;
                arm_write(w, c, 1);
            }
            return 0;
        }
        if (n < 0 && errno == EINTR)
            continue;
        return -1;
    }
    /* fully drained */
    c->out_off = c->out_len = 0;
    if (c->want_out) {
        c->want_out = 0;
        arm_write(w, c, 0);
    }
    return 0;
}

/* Pending unsent bytes in the out buffer. */
static size_t conn_out_pending(const struct conn *c)
{
    return c->out_len - c->out_off;
}

/* Append one reply frame. We never overwrite pending data: if the buffer is
 * full, input processing simply stalls and we resume when EPOLLOUT fires.
 * Returns bytes appended, or 0 if there was no room (caller retries later). */
static size_t conn_queue(struct conn *c, const char *payload, size_t plen)
{
    size_t hdrlen, total;

    /* Compact: if the already-sent prefix is large, move the remainder down so
     * the buffer can be reused without growing. */
    if (c->out_off > 0 && c->out_off == c->out_len) {
        c->out_off = c->out_len = 0;   /* everything sent */
    } else if (c->out_off > 0 && c->out_off >= c->out_cap / 2) {
        size_t rem = c->out_len - c->out_off;

        memmove(c->out, c->out + c->out_off, rem);
        c->out_off = 0;
        c->out_len = rem;
    }

    if (c->out_cap - c->out_len < RES_OVERHEAD)
        return 0;
    /* exact header length to know the frame size before writing */
    hdrlen = (size_t)snprintf(c->out + c->out_len, c->out_cap - c->out_len,
                              "RES %u ", (unsigned)plen);
    total = hdrlen + plen;
    if (total > c->out_cap - c->out_len) {
        /* restore: snprintf already advanced nothing, but header was written;
         * it's harmless to leave it, next attempt overwrites at out_len. */
        return 0;
    }
    memcpy(c->out + c->out_len + hdrlen, payload, plen);
    c->out_len += total;
    return total;
}

/* Try to parse and answer as many whole frames as the input buffer holds.
 * Returns 1 if stalled because the output buffer is full (caller stops reading
 * and resumes from EPOLLOUT), 0 on progress/need-more-data, -1 on protocol
 * violation. Unprocessed bytes stay in c->in. */
static int conn_process_input(struct worker *w, struct conn *c)
{
    for (;;) {
        uint32_t flen;
        size_t need;

        if (c->in_len < sizeof(flen))
            return 0;              /* wait for more input */
        memcpy(&flen, c->in, sizeof(flen));
        if (flen > c->in_cap - RES_OVERHEAD) { /* guard absurd sizes */
            fprintf(stderr, "[tcp] frame too large: %u\n", (unsigned)flen);
            return -1;
        }
        need = sizeof(flen) + flen;
        if (c->in_len < need)
            return 0;              /* wait for the rest of the frame */

        if (conn_queue(c, c->in + sizeof(flen), flen) == 0) {
            /* output full: try to drain and make room */
            if (conn_flush(w, c) < 0)
                return -1;
            if (conn_queue(c, c->in + sizeof(flen), flen) == 0)
                return 1;          /* still no room: stall until EPOLLOUT */
        }
        memmove(c->in, c->in + need, c->in_len - need);
        c->in_len -= need;

        if (conn_out_pending(c) > 0 && conn_flush(w, c) < 0)
            return -1;
    }
}

/* Peer half-closed: close once every queued reply is flushed. */
static void conn_try_close(struct conn *c)
{
    if (c->eof && conn_out_pending(c) == 0)
        c->closing = 1;
}

static void tcp_on_readable(struct worker *w, struct conn *c)
{
    for (;;) {
        ssize_t n;
        int pr;

        if (c->in_len == c->in_cap) {
            /* buffer full with no complete frame: oversized/garbage input */
            fprintf(stderr, "[tcp] peer %d overflowed input buffer\n", c->fd);
            c->closing = 1;
            return;
        }
        n = recv(c->fd, c->in + c->in_len, c->in_cap - c->in_len, 0);
        if (n > 0) {
            c->in_len += (size_t)n;
            pr = conn_process_input(w, c);
            if (pr < 0) {
                c->closing = 1;
                return;
            }
            if (pr == 1)
                return;            /* backpressure: resume on EPOLLOUT */
            continue;
        }
        if (n == 0) {              /* peer half-closed (FIN) */
            c->eof = 1;
            if (conn_process_input(w, c) < 0)
                c->closing = 1;
            else
                conn_try_close(c);
            return;
        }
        if (errno == EAGAIN || errno == EWOULDBLOCK)
            return;
        if (errno == EINTR)
            continue;
        c->closing = 1;
        return;
    }
}

static void tcp_on_writable(struct worker *w, struct conn *c)
{
    if (conn_flush(w, c) < 0) {
        c->closing = 1;
        return;
    }
    /* output drained: resume parsing any input we had to stall on */
    if (c->in_len > 0) {
        int pr = conn_process_input(w, c);
        if (pr < 0) {
            c->closing = 1;
            return;
        }
    }
    conn_try_close(c);
}

static void tcp_on_accept(struct worker *w)
{
    for (;;) {
        struct sockaddr_in peer;
        socklen_t plen = sizeof(peer);
        int fd = accept4(w->lfd, (struct sockaddr *)&peer, &plen,
                         SOCK_NONBLOCK);
        struct conn *c;

        if (fd < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                return;
            if (errno == EINTR)
                continue;
            perror("accept4");
            return;
        }
        if (w->nconns >= w->cfg->max_conns) {
            close(fd); /* pool exhausted */
            continue;
        }
        c = connpool_alloc(&w->pool, fd, (size_t)w->cfg->rbuf);
        if (!c) {
            close(fd);
            continue;
        }
        w->pool.slots[fd] = c;
        w->nconns++;

        int one = 1;
        setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));

        struct epoll_event ev = {
            .events = EPOLLIN | EPOLLET | EPOLLRDHUP,
            .data.ptr = c,
        };
        if (epoll_ctl(w->epfd, EPOLL_CTL_ADD, fd, &ev) < 0) {
            perror("epoll_ctl add");
            conn_close(w, c);
        }
    }
}

/* ---- UDP handling -------------------------------------------------------- */

static void udp_on_readable(struct worker *w)
{
    static char buf[MAX_UDP_DGM];
    static char reply[MAX_UDP_DGM];
    static char cbuf[256];   /* control buffer for IP_PKTINFO + address */
    static char payload[MAX_UDP_DGM];

    for (;;) {
        struct sockaddr_in peer;
        struct iovec iov;
        struct msghdr mh;
        struct cmsghdr *cm;
        struct in_pktinfo *pktinfo = NULL;
        ssize_t n;
        uint32_t flen;
        size_t paylen;
        size_t rl;
        struct iovec riov;
        struct msghdr rmh;
        char rcbuf[256];

        memset(&mh, 0, sizeof(mh));
        iov.iov_base = buf;
        iov.iov_len = sizeof(buf);
        mh.msg_name = &peer;
        mh.msg_namelen = sizeof(peer);
        mh.msg_iov = &iov;
        mh.msg_iovlen = 1;
        mh.msg_control = cbuf;
        mh.msg_controllen = sizeof(cbuf);

        n = recvmsg(w->ufd, &mh, 0);
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                return;
            if (errno == EINTR)
                continue;
            perror("recvmsg");
            return;
        }
        for (cm = CMSG_FIRSTHDR(&mh); cm; cm = CMSG_NXTHDR(&mh, cm)) {
            if (cm->cmsg_level == IPPROTO_IP && cm->cmsg_type == IP_PKTINFO)
                pktinfo = (struct in_pktinfo *)CMSG_DATA(cm);
        }

        /* Datagrams carry a 4-byte LE length prefix (same framing as TCP).
         * If the prefix doesn't match the datagram size, treat the whole
         * datagram as a raw payload so ad-hoc clients still get a reply. */
        paylen = (size_t)n;
        if (n < (ssize_t)sizeof(flen)) {
            memcpy(payload, buf, paylen);
        } else {
            memcpy(&flen, buf, sizeof(flen));
            if (flen == (uint32_t)(n - (ssize_t)sizeof(flen))) {
                memcpy(payload, buf + sizeof(flen),
                       (size_t)n - sizeof(flen));
                paylen = (size_t)n - sizeof(flen);
            } else {
                memcpy(payload, buf, (size_t)n);
            }
        }

        rl = build_reply(reply, sizeof(reply), payload, paylen);
        if (rl == 0)
            continue; /* reply would exceed one datagram: drop */

        memset(&rmh, 0, sizeof(rmh));
        riov.iov_base = reply;
        riov.iov_len = rl;
        rmh.msg_name = &peer;
        rmh.msg_namelen = mh.msg_namelen;
        rmh.msg_iov = &riov;
        rmh.msg_iovlen = 1;
        if (pktinfo) {
            /* reply from the exact local address the request arrived on */
            rmh.msg_control = rcbuf;
            rmh.msg_controllen = CMSG_SPACE(sizeof(struct in_pktinfo));
            memset(rcbuf, 0, CMSG_SPACE(sizeof(struct in_pktinfo)));
            cm = CMSG_FIRSTHDR(&rmh);
            cm->cmsg_level = IPPROTO_IP;
            cm->cmsg_type = IP_PKTINFO;
            cm->cmsg_len = CMSG_LEN(sizeof(struct in_pktinfo));
            memcpy(CMSG_DATA(cm), pktinfo, sizeof(struct in_pktinfo));
        }
        (void)sendmsg(w->ufd, &rmh, 0);
    }
}

/* ---- Event loop helpers --------------------------------------------------- */

static void arm_write(struct worker *w, struct conn *c, int on)
{
    struct epoll_event ev = {
        .events = EPOLLIN | EPOLLET | EPOLLRDHUP | (on ? EPOLLOUT : 0),
        .data.ptr = c,
    };
    epoll_ctl(w->epfd, EPOLL_CTL_MOD, c->fd, &ev);
}

static int worker_init(struct worker *w, const struct config *cfg)
{
    memset(w, 0, sizeof(*w));
    w->cfg = cfg;

    w->epfd = epoll_create1(EPOLL_CLOEXEC);
    if (w->epfd < 0) {
        perror("epoll_create1");
        return -1;
    }
    w->lfd = make_listener(cfg->port);
    if (w->lfd < 0)
        return -1;
    w->ufd = make_udp(cfg->port + 1);
    if (w->ufd < 0)
        return -1;
    if (connpool_init(&w->pool, cfg->max_conns, (size_t)cfg->rbuf) < 0) {
        fprintf(stderr, "connpool_init failed\n");
        return -1;
    }

    struct epoll_event ev;

    ev.events = EPOLLIN | EPOLLET;
    ev.data.ptr = NULL; /* NULL == listener */
    if (epoll_ctl(w->epfd, EPOLL_CTL_ADD, w->lfd, &ev) < 0) {
        perror("epoll_ctl listener");
        return -1;
    }
    ev.events = EPOLLIN | EPOLLET;
    ev.data.ptr = (void *)(intptr_t)-1; /* -1 == udp socket */
    if (epoll_ctl(w->epfd, EPOLL_CTL_ADD, w->ufd, &ev) < 0) {
        perror("epoll_ctl udp");
        return -1;
    }
    return 0;
}

static void worker_run(struct worker *w)
{
    struct epoll_event evs[256];

    while (!g_stop) {
        int n = epoll_wait(w->epfd, evs, (int)(sizeof(evs) / sizeof(evs[0])), -1);
        int i;

        if (n < 0) {
            if (errno == EINTR)
                continue;
            perror("epoll_wait");
            break;
        }

        for (i = 0; i < n; i++) {
            void *ptr = evs[i].data.ptr;

            if (ptr == NULL) {           /* TCP listener */
                tcp_on_accept(w);
                continue;
            }
            if (ptr == (void *)(intptr_t)-1) { /* UDP */
                udp_on_readable(w);
                continue;
            }

            struct conn *c = ptr;
            uint32_t e = evs[i].events;

            if (e & EPOLLERR) {
                c->closing = 1;
                continue;
            }
            if (e & EPOLLOUT)
                tcp_on_writable(w, c);
            if (!c->closing && (e & EPOLLIN))
                tcp_on_readable(w, c);
            if (e & EPOLLHUP) {
                /* both directions gone: nothing more to flush */
                c->closing = 1;
            } else if (e & EPOLLRDHUP) {
                /* peer half-closed: drain remaining input, flush replies,
                 * then close (handled in tcp_on_readable / conn_try_close) */
                if (!c->closing && !c->eof) {
                    c->eof = 1;
                    if (c->in_len > 0 && conn_process_input(w, c) < 0)
                        c->closing = 1;
                    conn_try_close(c);
                }
            }
        }

        /* deferred close pass (safe: conn_close only touches pool/epoll) */
        for (i = 0; i < n; i++) {
            struct conn *c = evs[i].data.ptr;

            if (c && c != (void *)(intptr_t)-1 && c->closing)
                conn_close(w, c);
        }
    }
}

/* ---- Parent process: fork workers, set rlimits --------------------------- */

int server_main(const struct config *cfg)
{
    struct rlimit rl = { FD_LIMIT, FD_LIMIT };
    pid_t *kids;
    int i;

    signal(SIGPIPE, SIG_IGN);
    signal(SIGINT, on_sigint);
    signal(SIGTERM, on_sigint);

    if (setrlimit(RLIMIT_NOFILE, &rl) < 0)
        perror("setrlimit (run as root or raise ulimit -n for 1M conns)");

    kids = calloc((size_t)cfg->workers, sizeof(*kids));
    if (!kids)
        return 1;

    for (i = 0; i < cfg->workers; i++) {
        pid_t pid = fork();

        if (pid < 0) {
            perror("fork");
            break;
        }
        if (pid == 0) {
            struct worker w;

            if (worker_init(&w, cfg) < 0)
                _exit(1);
            fprintf(stderr, "[worker %d] pid=%d tcp=%d udp=%d\n",
                    i, getpid(), cfg->port, cfg->port + 1);
            worker_run(&w);
            _exit(0);
        }
        kids[i] = pid;
    }

    fprintf(stderr, "serving tcp://0.0.0.0:%d udp://0.0.0.0:%d  (%d workers)\n",
            cfg->port, cfg->port + 1, cfg->workers);

    /* parent just waits; workers exit on SIGINT/SIGTERM */
    for (i = 0; i < cfg->workers; i++) {
        int status;

        if (kids[i] > 0)
            waitpid(kids[i], &status, 0);
    }
    free(kids);
    return 0;
}
