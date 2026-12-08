#ifndef __TYPE_OPTION_H__
#define __TYPE_OPTION_H__

#include <stdlib.h>

/* Params State
 * N - Not need parameter
 * O - optionlal parameter
 * M - Must parameter
 * P - optional multi-parameter
 * Q - must multi-parameter
 * */
enum {
	#define N                     0x00  /* not need parameter */
	need_param,
	#define O (N | (1UL << need_param)) /* optional parameter */
	must_param,
	#define M (O | (1UL << must_param)) /* must parameter */
	mult_param,
	#define P (O | (1UL << mult_param)) /* optional multi-parameter */
	#define Q (M | (1UL << mult_param)) /* must multi-parameter */
	priv_param,
};

typedef struct option {
	struct option *list, *next;
	int index;

	char state;
	char c, *s;
	char *_default;
	char *_comment;

	const char *values;
	size_t length;
} option_t;

typedef struct options {
	option_t *tables;
	size_t length;

	option_t *option;
	option_t *params;
	size_t count, param;

	size_t _argc;
	const char **_argv;
} options_t;

options_t * service_option (int argc, const char *argv[]);
options_t * schema_option (int argc, const char *argv[]);

#endif /* __TYPE_OPTION_H__ */
