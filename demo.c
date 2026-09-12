#include <stdio.h>

#define _STR(s) #s
#define STR(s) _STR(s)

#define ALL 0

#define _VER_MASK(v, mask) ((v) & (mask))
#define _VER_COMP(v0, v1) \
	(_VER_MASK(v0, 0xFF00FFFF) < _VER_MASK(v1, 0xFF00FFFF))


int main (int agrc, const char *argv[]) {
    unsigned int a = 0x01020304;
    unsigned int b = 0x01000304;

    printf("%08X ? %08X = %d \n", a, b, _VER_COMP(a, b));
    return 0;
}
