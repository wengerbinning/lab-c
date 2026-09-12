#include <string.h>
#include <stdlib.h>
#include "common.h"
#include "option.h"

#define X(a, b, o, p, q) \
	{ .c = a, .s = b, .state = o, ._default = p, ._comment = q },
static option_t _schema_options[] = {
	#include "schema.x"
	// X(' ', NULL,  M,  "DRIVER",  "database driver (sqlite/mysql/pg)")
	#undef X
};
static options_t schema_options = {
	.tables = _schema_options,
	.length = array_size(_schema_options),
};



void *schema_option(int argc, const char *argv[]) {
	bool params = false;
	options_t *options = &schema_options;

	if (!options)
		return NULL;

	options->argc = argc;
	options->argv = argv;
	for (size_t i = 0; i< argc; i++) {
		const char *o = argv[i];
		int ret;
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
				if ((ret = option_add(options, option)) < 0) {
					printf("error @l %2u %s\n", i, o);
					return NULL;
				}
				i += ret;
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
				if ((ret = option_add(options, option)) < 0) {
					printf("error s1 %2u %s\n", i, c);
					return NULL;
				}
				i += ret;
			}
			continue;
		}

		printf("#%2u %s\n", i, o);
	}

	return options;
}
