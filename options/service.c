#include <string.h>
#include <stdlib.h>
#include "common.h"
#include "option.h"


static option_t _service_options[] = {
	#define X(a, b, o, p, q) \
		{ .c = a, .s = b, .state = o, ._default = p, ._comment = q },
	#include "common.x"
	// X(' ', NULL,  M,  "DRIVER",  "database driver (sqlite/mysql/pg)")
	#undef X
};

static options_t service_options = {
	.tables = _service_options,
	.length = array_size(_service_options),
};

options_t * service_option (int argc, const char *argv[]) {
	bool params = false;
	options_t *options = &service_options;

	if (!options)
		return NULL;

	options->_argc = argc;
	options->_argv = argv;
	for (int i = 0; i < argc; i++) {
		const char *o = argv[i];
		int pos;

		if (i == 0)
			continue;

		if (2 == strlen(o) && (o[0] == '-' && o[1] == '-')) {
			params = true;
			continue;
		}
		if (!params && 2 <= strlen(o) && o[0] == '-') {
			option_t *option = NULL;

			if (o[1] == '-') {
				o += 2;
				if (!(option = option_search(options, o))) {
					printf("error @l %2u %s\n", i, o);
					return NULL;
				}

				option->index = i;
				if ((pos = option_add(options, option)) < 0) {
					printf("error @l %2u %s\n", i, o);
					return NULL;
				}
				i += pos;
			} else {
				char c;

				o += 1;
				while(1 < strlen(o)) {
					c = o[0];
					o += 1;
					if (!(option = option_find(options, c))) {
						printf("error s0 %2u %c\n", i, c);
						return NULL;
					}
					if (option->state == M) {
						printf("error s0 %2u %c\n", i, c);
						return NULL;
					}

					option->index = i;
					if (option_add(options, option) < 0) {
						printf("error s0 %2u %s\n", i, c);
						return NULL;
					}
				}

				c = o[0];
				if (!(option = option_find(options, c))) {
					printf("error s1 %2u %c\n", i, c);
					return NULL;
				}

				option->index = i;
				if ((pos = option_add(options, option)) < 0) {
					printf("error s1 %2u %s\n", i, c);
					return NULL;
				}
				i += pos;
			}

			continue;
		}

		option_add_param(options, i, o);
	}

	return options;
}
