#ifndef __BITS_H__
#define __BITS_H__





typedef unsigned int bitmap_t;
#define bitmap(name) bitmap_ ## name

#define bitmap_chunk (8 * sizeof(bitmap_t))
#define bitmap_size(n) (((n) + (bitmap_chunk - 1)) / bitmap_chunk)
#define BITMAP_INIT(name, size) bitmap_t bitmap(name) [bitmap_size(size)] = { 0 }


#define bitmap_set(name, n, v) bitmap(name)[(n)/bitmap_chunk] |
#define bitmap_get(name, n)

#define bitmap_flush(name)
#define bitmap_count(name) (sizeof(bitmap(name)) * 8)

#endif /* __BITS_H__ */
