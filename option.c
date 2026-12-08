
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

int option_add(options_t *options, option_t *option) {
	printf("option[%02d] %p: (%u)%-8s | %s\n",
		option->index, options, option->state, option->s, option->_comment);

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

	return 0;
}

int option_add_param(options_t *options, int index, const char *param) {
	printf("param %s\n", param);

	return 0;
}

// void schema_version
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
	return;
}
