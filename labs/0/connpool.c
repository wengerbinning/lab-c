/* connpool.c — fixed-size connection table (O(1) alloc/free) */
#include "connpool.h"

#include <stdlib.h>
#include <string.h>

int connpool_init(struct connpool *p, long max_conns, size_t buf_bytes)
{
    long i;

    memset(p, 0, sizeof(*p));
    p->cap = max_conns;
    p->slots = calloc((size_t)max_conns, sizeof(*p->slots));
    if (!p->slots)
        return -1;

    /* Only the tiny conn structs are preallocated; data buffers are
     * allocated lazily in connpool_alloc() so 1M idle connections don't
     * consume gigabytes up front. */
    for (i = 0; i < max_conns; i++) {
        struct conn *c = calloc(1, sizeof(*c));
        if (!c)
            return -1;
        c->fd      = -1;
        c->idx     = (int)i;
        c->next    = p->free;
        p->free = c;
    }
    (void)buf_bytes;
    return 0;
}

struct conn *connpool_alloc(struct connpool *p, int fd, size_t buf_bytes)
{
    struct conn *c = p->free;

    if (!c)
        return NULL;
    p->free = c->next;
    c->fd = fd;
    c->want_out = 0;
    c->closing = 0;
    c->eof = 0;
    c->out_off = 0;
    c->out_len = 0;
    c->in_len = 0;
    c->next = NULL;
    if (!c->in) {
        c->in = malloc(buf_bytes);
        if (c->in)
            c->in_cap = buf_bytes;
    }
    if (!c->out) {
        c->out = malloc(buf_bytes);
        if (c->out)
            c->out_cap = buf_bytes;
    }
    if (!c->in || !c->out)
        return NULL; /* caller must release */
    p->used++;
    return c;
}

void connpool_release(struct connpool *p, struct conn *c)
{
    if (c->fd >= 0) {
        p->slots[c->fd] = NULL;
        c->fd = -1;
    }
    c->next = p->free;
    p->free = c;
    p->used--;
}

void connpool_free(struct connpool *p)
{
    long i;

    for (i = 0; i < p->cap; i++)
        if (p->slots[i])
            connpool_release(p, p->slots[i]);
    /* walk the free list */
    while (p->free) {
        struct conn *c = p->free;
        p->free = c->next;
        free(c->out);
        free(c->in);
        free(c);
    }
    free(p->slots);
    memset(p, 0, sizeof(*p));
}
