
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

	for (size_t i = options->param; i < options->length; i++) {
		option_t *o;

		if (!(o = &options->tables[i]))
			return NULL;

		if (o->s)
			continue;

		if (o->state != M && o->state != Q)
			continue;

		return o;
	}

	return NULL;
}

int option_add(options_t *options, option_t *option) {
	// printf("option[%02d] %p: (%u)%-8s | %s\n",
	// 	option->index, options, option->state, option->s, option->_comment);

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

	option_t *o = option_next_param(options);

	if (!o) {
		printf("error p0 %2u %s\n", index, param);
		return -1;
	}

	o->values = param;

	options->param += 1;


	if (!options->params) {
		options->params = o;
	} else {
		option_t *p = options->params;

		while (p->next)
			p = p->next;

		p->next = o;
	}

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

	option_foreach(options, o) {
		printf("option[%02d] %p: (%u)%-8s | %s\n",
			o->index, options, o->state, o->s, o->_comment);
	}

	params_foreach(options, o) {
		printf("params[%02d] %p: (%u) | %s\n"
			"\tvalues: %s\n",
			o->index, options, o->state, o->_comment, o->values);
	}
	return;
}
