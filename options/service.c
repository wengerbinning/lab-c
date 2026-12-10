#include <string.h>
#include <stdlib.h>
#include "common.h"
#include "option.h"
#include "config.h"

enum {
	#define X(a, b, o, p, q) b,
	#include "common.x"
	#include "service.x"
	#undef X
};

static option_t _service_options[] = {
	#define X(a, b, o, p, q) \
		{ .id = b, .c = a, .s = MACRO_STR(b), .state = o, ._default = p, ._comment = q },
	#include "common.x"
	#include "service.x"
	#undef X
};

static int service_option_callback(void *priv, option_t *option);

static options_t service_options = {
	.tables = _service_options,
	.length = array_size(_service_options),
	.add = service_option_callback,
};


static int service_option_callback(void *priv, option_t *option) {
	config_t *conf = (config_t *)priv;

	switch(option->id) {
	case help:
		option_help(conf->priv);
		return -255;
	default:
		if (option->c == 0x0)
			printf("option %u: %s\n", option->index, option->s);
		else
			printf("params %u: %s\n", option->index, option->s);
		if (option->argv) {
			for (int i = 0; i< option->argc; i++) {
				printf(" - %s\n", option->argv[i]);
			}
		}
	}

	return 0;
}



int service_option (config_t *conf, int argc, const char *argv[]) {
	options_t *options = &service_options;

	conf->priv = options;
	options->priv = conf;

	if (option_engine(options, argc, argv) < 0)
		return -1;

	// option_dump(options);
	return 0;
}
