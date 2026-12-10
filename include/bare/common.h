#ifndef __PRIV_COMMON_H__
#define __PRIV_COMMON_H__

#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>


#define MACRO_STR(s) #s
#define MACRO_VAL(s) MACRO_STR(s)

#define min(a, b) ((a) < (b) ? (a) : (b))
#endif /* __PRIV_COMMON_H__ */
