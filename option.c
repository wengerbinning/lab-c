
#include <stdio.h>
#include <string.h>

#include "common.h"
#include "option.h"

static option_t *option_next_arg (options_t *options) {
	if (!options)
		return NULL;

	for (size_t i = options->argi; i < options->length; i++) {
		option_t *o;

		if (!(o = &options->tables[i]))
			return NULL;

		if (!o->c) {
			options->argi = i + 1;
			return o;
		}

	}

	return NULL;
}

static option_t * option_search (options_t *options, const char *s) {
	if (!options || !s)
		return NULL;

	for (size_t i = 0; i < options->length; i++) {
		option_t *o;

		if (!(o = &options->tables[i]))
			return NULL;

		if (0 != strcmp(o->s, s))
			continue;

		return o;
	}

	return NULL;
}

static option_t *option_find (options_t *options, const char c) {
	if (!options)
		return NULL;

	for (size_t i = 0; i < options->length; i++) {
		option_t *o;

		if (!(o = &options->tables[i]))
			return NULL;

		if (o->c != c)
			continue;

		return o;
	}

	return NULL;
}

static int _option_add(options_t *options, option_t *option, bool param) {
	int pos = 0;

	if (options->add) {
		option->argv = options->argv;
		option->argc = options->argc;
		if ((pos = options->add(options->priv, option)) < 0) {
			return -1;
		}
	}

	switch (option->state) {
		case M:
			pos = 1;
			break;
		case O:
		case P:
			break;
		case Q:
			if (pos < 1) {
				return -1;
			}
			break;
		default:
			pos = 0;
	}

	if (pos && options->argc <= pos) {
		fprintf(stderr, "%s option miss parameter!\n", option->s);
		return -1;
	}

	if (!(param ? options->params : options->option)) {
		if (param)
			options->params = option;
		else
			options->option = option;
	} else {
		option_t *o = param ? options->params : options->option;

		while (o->next) {
			if (o == option)
				return pos;

			o = o->next;
		}
		o->next = option;
	}

	return pos;
}

static int add_option(options_t *options, option_t *option) {
	if (!options)
		return -1;

	if (1 < options->argc) {
		options->argv++;
		options->argc--;
	}
	return _option_add(options, option, false);
}

static int add_params(options_t *options, int index, const char *arg) {
	option_t *option;

	if (!options)
		return -1;

	if (!(option = option_next_arg(options))) {
		fprintf(stderr, "unvaild argument: %s\n", arg);
		return -1;
	}
	option->index = index;

	return _option_add(options, option, true);
}

void option_help(options_t *options) {

	if (!options)
		return;

	for (size_t i = 0; i < options->length; i++) {
		option_t *o;

		if (!(o = &options->tables[i]))
			break;

		if (!o->s)
			continue;

		switch (o->c) {
		case 0x20:
		case 0x00:
			printf("%2u --%-20s\t%s\n", i, o->s, o->_comment);
			break;
		default:
			printf("%2u -%c, --%-16s\t%s\n", i, o->c, o->s, o->_comment);
		}
	}
}

void option_dump(options_t *options) {

	for (size_t i = 0; i < options->length; i++) {
		option_t *o = &options->tables[i];
		printf("[%02u] %p:[%x] 0x%02x, %-8s - %s\n",
			o->id, o, o->state, o->c, o->s, o->_comment);
	}
	return;

	if (options->option) {
		printf("option:\n");
		option_foreach(options, o) {
			printf("  [%02d] %p: %s", o->index, o, o->s);
			if (o->state && o->argv) {
				printf(" { ");
				for (int i = 0; i < o->argc; i++) {
					printf("%s ", o->argv[i]);
				}
				printf("}");
			}
			printf("\n");
		}

	}
	if (options->params) {
		printf("params:\n");
		params_foreach(options, o) {
			printf("  [%02d] %p: %s", o->index, o, o->s);
			if (o->argv) {
				printf(" { ");
				for (int i = 0; i < o->argc; i++) {
					printf("%s ", o->argv[i]);
				}
				printf("}");
			}
			printf("\n");
		}
	}
	return;
}

int option_engine (options_t *options, int argc, const char *argv[]) {
	bool disabled = false;

	if (!options || !argv)
		return -1;

	for (int i = 0; i < argc; i++) {
		const char *a = argv[i];
		int pos;

		options->argc = argc - i;
		options->argv = argv + i;
		if (i == 0)
			continue;


		if (2 == strlen(a) && (a[0] == '-' && a[1] == '-')) {
			disabled = true;
			continue;
		}
		if (!disabled && 2 <= strlen(a) && a[0] == '-') {
			const char *o;
			option_t *option = NULL;

			if (a[1] == '-') {
				o = a + 2;
				if (!(option = option_search(options, o))) {
					fprintf(stderr, "unknwon long option: %s\n", o);
					return -1;
				}

				option->index = i;
				if ((pos = add_option(options, option)) < 0) {
					return -1;
				}
				i += pos;
			} else {
				char c;

				o = a + 1;
				while(1 < strlen(o)) {
					c = o[0]; o += 1;
					if (!(option = option_find(options, c))) {
						fprintf(stderr, "unknwon short option: %c\n", c);
						return -1;
					}
					if (option->state != N) {
						fprintf(stderr, "short option(%c) need param!\n", c);
						return -1;
					}
					option->index = i;
					if (add_option(options, option) < 0) {
						return -1;
					}
				}

				c = o[0];
				if (!(option = option_find(options, c))) {
					fprintf(stderr, "unknwon short option: %c\n", c);
					return -1;
				}

				option->index = i;
				if ((pos = add_option(options, option)) < 0) {
					return -1;
				}
				i += pos;
			}

			continue;
		}

		if ((pos = add_params(options, i, a)) < 0) {
			return -1;
		}
		i += pos;
	}

	return 0;
}
