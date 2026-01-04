#ifndef __PRIV_COMMON_H__
#define __PRIV_COMMON_H__

#include <errno.h>
#include <regex.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include <sys/stat.h>

#define MACRO_STR(s) #s
#define MACRO_VAL(s) MACRO_STR(s)

#define min(a, b) ((a) < (b) ? (a) : (b))
#define array_size(a) (sizeof(a) / sizeof(a[0]))

#endif /* __PRIV_COMMON_H__ */
