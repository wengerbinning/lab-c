#include <string.h>
#include <stdlib.h>
#include "common.h"
#include "option.h"
#include "config.h"




enum {
	#define X(a, b, o, p, q) b,
	#include "common.x"
	#undef X
};

static option_t _service_options[] = {
	#define X(a, b, o, p, q) \
		{ .c = a, .s = STR(b), .state = o, ._default = p, ._comment = q },
	#include "common.x"
	#undef X
};

static options_t service_options = {
	.tables = _service_options,
	.length = array_size(_service_options),
};


int option(void *priv, options_t *s, option_t *o) {
	return 0;
}


int service_option (config_t *conf, int argc, const char *argv[]) {

	return 0;
}
