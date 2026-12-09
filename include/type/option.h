#ifndef __TYPE_OPTION_H__
#define __TYPE_OPTION_H__

#include <stdlib.h>
#include "config.h"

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
	struct option  *next;
	int index;

	char state;
	char c, *s;
	char *_default;
	char *_comment;

	const char *value;
} option_t;

typedef int (*option_add_cb) (void *priv, int i, option_t *o);
typedef int (*option_add_param_cb) (void *priv, int i, const char *p);


typedef struct options {
	option_t *tables;
	size_t length;

	void *priv;
	option_t *option;
	option_t *params;

	size_t _argc;
	const char **_argv;

	option_add_cb add;
	option_add_param_cb add_param;
} options_t;

int service_option (config_t *conf, int argc, const char *argv[]);
options_t * schema_option (int argc, const char *argv[]);

#endif /* __TYPE_OPTION_H__ */
