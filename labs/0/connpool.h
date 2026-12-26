/* connpool.h — fixed-size connection table (O(1) alloc/free, no malloc per conn) */
#ifndef CONNPOOL_H
#define CONNPOOL_H

#include <stddef.h>

/* One TCP connection. Frame protocol:
 * client sends <4-byte LE len><payload>; server answers
 * "RES " <4-byte LE len> ' ' <payload>  (see server.h).
 * The struct itself is small (~96 B) and preallocated for max_conns so
 * alloc/free is O(1) with no per-connection malloc; the two data buffers
 * are allocated lazily on first traffic, keeping idle connections cheap
 * (1M idle conns ≈ 100 MB + fd slots). */
struct conn {
    int         fd;
    int         idx;        /* slot index (== position in slots[] mirror)     */
    unsigned    want_out:1; /* EPOLLOUT armed (out has unsent data)           */
    unsigned    closing:1;  /* marked for close at end of loop iteration      */
    unsigned    eof:1;      /* peer half-closed: finish replies then close    */
    unsigned    reserved:29;
    size_t      out_off;    /* bytes of out already sent                      */
    size_t      out_len;    /* bytes valid in out                             */
    size_t      out_cap;
    size_t      in_len;     /* bytes valid in in                              */
    size_t      in_cap;
    char       *out;        /* [out_cap] or NULL until first traffic          */
    char       *in;         /* [in_cap]  or NULL until first traffic          */
    struct conn *next;      /* free list link                                 */
};

struct connpool {
    struct conn **slots;    /* fd -> conn lookup                              */
    struct conn  *free;     /* singly linked free list                        */
    long          used;
    long          cap;
};

int  connpool_init(struct connpool *p, long max_conns, size_t buf_bytes);
struct conn *connpool_alloc(struct connpool *p, int fd, size_t buf_bytes);
void connpool_release(struct connpool *p, struct conn *c);
void connpool_free(struct connpool *p);

#endif /* CONNPOOL_H */
