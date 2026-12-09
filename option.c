
#include <stdio.h>
#include <string.h>

#include "option.h"

option_t * option_search (options_t *options, const char *s) {
	if (!options || !s)
		return NULL;

	for (size_t i = 0; i < options->length; i++) {
		option_t *o;

		if (!(o = &options->tables[i]))
			return NULL;

		if (!o->s)
			continue;

		if (0 != strcmp(o->s, s))
			continue;

		return o;
	}

	return NULL;
}

option_t *option_find (options_t *options, const char c) {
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

option_t *option_next_param (options_t *options) {
	if (!options)
		return NULL;


	return NULL;
}

int option_add(options_t *options, option_t *option) {

	if (!options)
		return -1;

	if (!options->option) {
		options->option = option;
	} else {
		option_t *o = options->option;

		while (o->next)
			o = o->next;

		o->next = option;
	}

	if (!option->state)
		return 0;

	for (int i = option->index; i < options->_argc; i++) {}



	return 0;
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

	option_foreach(options, o) {
		printf("option[%02d] %p: (%u)%-8s | %s\n",
			o->index, options, o->state, o->s, o->_comment);
	}

	params_foreach(options, o) {
		printf("params[%02d] %p: (%u) | %s\n"
			"\tvalues: %s\n",
			o->index, options, o->state, o->_comment, o->value);
	}
	return;
}

int option_engine (options_t *options, int argc, const char *argv[]) {
	bool params = false;

	if (!options)
		return -1;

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
					return -1;
				}

				option->index = i;
				if ((pos = option_add(options, option)) < 0) {
					printf("error @l %2u %s\n", i, o);
					return -1;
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
						return -1;
					}
					if (option->state == M) {
						printf("error s0 %2u %c\n", i, c);
						return -1;
					}

					option->index = i;
					if (option_add(options, option) < 0) {
						printf("error s0 %2u %s\n", i, c);
						return -1;
					}
				}

				c = o[0];
				if (!(option = option_find(options, c))) {
					printf("error s1 %2u %c\n", i, c);
					return -1;
				}

				option->index = i;
				if ((pos = option_add(options, option)) < 0) {
					printf("error s1 %2u %s\n", i, c);
					return -1;
				}
				i += pos;
			}

			continue;
		}

		option_add_param(options, i, o);
	}

	return 0;
}
