#ifndef __TYPE_OPTION_H__
#define __TYPE_OPTION_H__

#include <stdlib.h>

/** ostate_t - Option State
 * @N: not need parameter
 * @O: optional parameter
 * @M: must parameter
 * @P: optional multi parameter
 * @Q: must multi parameter
 * */
typedef enum ostate {
	#define N                     0x00  /* not need parameter */
	need_param,
	#define O (N | (1UL << need_param)) /* optional parameter */
	must_param,
	#define M (O | (1UL << must_param)) /* must parameter */
	mult_param,
	#define P (O | (1UL << mult_param)) /* optional multi-parameter */
	#define Q (M | (1UL << mult_param)) /* must multi-parameter */
	priv_param,
} ostate_t;

/** option_t - Option Object
 * @id:
 * @c:
 * @s:
 * @max: max arg count
 * @state:
 * @comment:

 * @next:

 * @v:
 * @cont:
 * @argc:
 * @argv:
 * @index:
 * */
typedef struct option {
	int id, cont, index;
	struct option *next;

	int max;
	const char c, state;
	const char *v, *s;
	const char *comment;

	size_t argc;
	const char **argv;
} option_t;

/** params_t - Option Table
 * @tables:
 * @length:

 * @opts:
 * @args:

 * @argi:
 * @argc:
 * @argv:

 * @priv:
 * @add:
 * */
typedef int (*option_cb) (void *priv, option_t *option);
typedef struct params {
	size_t    length;
	option_t *tables;

	size_t argo, argc;
	const char **argv;

	option_t *opts;
	option_t *args;

	void *priv;
	option_cb add;
} params_t;


#endif /* __TYPE_OPTION_H__ */
