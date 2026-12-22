#include "common.h"
#include "option.h"

enum {
	#define X(a, b, o, m, d) b,
	#include "common.x"
	#include "service.x"
	#undef X
};

static option_t service_options[] = {
	#define X(a, b, o, m, d) { .id = b, .c = a, \
		.s = MACRO_STR(b), .state = o, .max = m, .comment = d },
	#include "common.x"
	#include "service.x"
	#undef X
};

static int service_add_option(void *priv, option_t *option);
static params_t service_params = {
	.tables = service_options,
	.length = array_size(service_options),
	.add = service_add_option,
};

static int service_add_option(void *priv, option_t *option) {
	switch(option->id) {
	case help:
		return -255;
	default:
		if (option->c == 0x0)
			printf("params %u: %s", option->index, option->s);
		else
			printf("option %u: %s", option->index, option->s);

		if (option->v) {
			printf(" { %s }", option->v);
		} else if (option->argv) {
			printf(" { ");
			for (int i = 0; i< option->argc; i++) {
				printf("%s ", option->argv[i]);
			}
			printf("}");
		}
		printf("\n");
	}

	return 0;
}

int service_option (void *priv, int argc, const char *argv[]) {
	int ret;
	params_t *params = &service_params;

	params->priv = priv;
	if ((ret = option_engine(params, argc, argv)) < 0) {
		fprintf(stderr, "engine eror (errno: %d)!\n", ret);
		return -1;
	}

	option_dump(params);
	return 0;
}
