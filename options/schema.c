#include <string.h>
#include <stdlib.h>
#include "common.h"
#include "option.h"

enum {
	#define X(a, b, o, p, q) b,
	#include "common.x"
	#include "schema.x"
	#undef X
};

static option_t _schema_options[] = {
	#define X(a, b, o, p, q) \
		{ .id = b, .c = a, .s = MACRO_STR(b), .state = o, ._default = p, ._comment = q },
	#include "common.x"
	#include "schema.x"
	#undef X
};

static options_t schema_options = {
	.tables = _schema_options,
	.length = array_size(_schema_options),
};

int schema_option(config_t *conf, int argc, const char *argv[]) {
	options_t *options = &schema_options;

	if (option_engine(options, argc, argv) < 0)
		return -1;

	return 0;
}
