
#include "common.h"
#include "option.h"

static option_t * params_search (params_t *params, const char *s) {
	const char *v;
	size_t len = 0;

	if (!(params_is_valid(params)) || !s)
		return NULL;

	len = strlen(s);
	if ((v = strchr(s, '='))) {
		len = v - s;
	}

	for (size_t i = 0; i < params->length; i++) {
		option_t *o= &params->tables[i];

		if (!option_is_valid(o))
			continue;

		if (len != strlen(o->s))
			continue;

		if (o->state && v) {
			if (0 != strncmp(o->s, s, len))
				continue;
			o->v = v + 1;
		} else {
			if (0 != strcmp(o->s, s)) {
				if (v && 0 == strncmp(o->s, s, len)) {
					fprintf(stderr, "%s not need param!\n", o->s);
				}
				continue;
			}

		}
		return o;
	}

	return NULL;
}

static option_t * params_find (params_t *params, const char c) {
	if (!params_is_valid(params))
		return NULL;

	for (size_t i = 0; i < params->length; i++) {
		option_t *o= &params->tables[i];

		if (!option_is_valid(o))
			continue;

		if (o->c != c)
			continue;

		return o;
	}

	return NULL;
}

static option_t * params_next (params_t *params) {
	if (!params_is_valid(params))
		return NULL;

	for (size_t i = params->argo; i < params->length; i++) {
		option_t *o= &params->tables[i];

		if (!option_is_valid(o))
			continue;

		if (o->c)
			continue;

		params->argo = i + 1;
		return o;
	}

	return NULL;
}

static int _option_add (params_t *params, option_t *option, bool arg) {
	int pos = 0;

	if (params->add && (pos = params->add(params->priv, option)) < 0) {
		return pos;
	}

	if (pos < option->argc)
		pos = option->argc - (arg ? 1: 0);

	if (!arg && pos && params->argc <= pos) {
		fprintf(stderr, "%s option miss parameter!\n", option->s);
		return -1;
	}

	option->cont ++;
	if (!(arg ? params->args : params->opts)) {
		if (arg)
			params->args = option;
		else
			params->opts = option;
	} else {
		option_t *o = arg ? params->args : params->opts;

		while (o->next) {
			if (o == option)
				return pos;

			o = o->next;
		}
		o->next = option;
	}

	return pos;
}

static int params_add_opt(params_t *params, option_t *option) {
	int pos = 0;

	if (!params_is_valid(params))
		return -1;

	switch (option->state) {
	case N:
		pos = 0;
		break;
	case O:
	case M:
		pos = 1;
		break;
	default:
		pos = (0 < option->argc) ? option->argc : -1;
	}

	if (!option->v && 0 < pos) {
		int cont = (params->argc - (option->index + 1));
		if (params->argv && 0 < cont) {
			option->argv = params->argv + (option->index + 1);
			option->argc = min(pos, cont);
		}
	}

	return _option_add(params, option, false);
}

static int params_add_arg(params_t *params, int index, const char *arg) {
	int pos = 0;
	option_t *option;

	if (!params_is_valid(params))
		return -1;

	if (!(option = params_next(params))) {
		fprintf(stderr, "unvaild argument: %s\n", arg);
		return -1;
	}

	option->index = index;
	option->v = arg;

	switch (option->state) {
	case N:
		pos = 0;
		break;
	case O:
	case M:
		pos = 1;
		break;
	default:
		pos = (0 < option->max) ? option->max - 1 : -1;
	}

	if (!option->v && 0 < pos) {
		int cont = (params->argc - (option->index + 1));
		if (params->argv && 0 < cont) {
			option->argv = params->argv + (option->index + 1);
			option->argc = min(pos, cont);
		}
	}

	return _option_add(params, option, true);
}

void option_help(params_t *params) {
	if (!params_is_valid(params))
		return;

	for (size_t i = 0; i < params->length; i++) {
		option_t *o = &params->tables[i];

		if (!option_is_valid(o))
			continue;

		switch (o->c) {
		case 0x00:
			printf("[%2u] %-24s\t%s\n", i, o->s, o->comment);
			break;
		case 0x20:
			printf("[%2u] --%-20s\t%s\n", i, o->s, o->comment);
			break;
		default:
			printf("[%2u] -%c, --%-16s\t%s\n", i, o->c, o->s, o->comment);
		}
	}
}

void option_dump(params_t *params) {
	if (!params_is_valid(params))
		return;

	printf("params:\n");
	for (size_t i = 0; i < params->length; i++) {
		option_t *o = &params->tables[i];

		if (!option_is_valid(o))
			continue;

		switch (o->c) {
		case 0x00:
			printf(" %2u] %-24s\t%s\n", i, o->s, o->comment);
			break;
		case 0x20:
			printf(" %2u] --%-20s\t%s\n", i, o->s, o->comment);
			break;
		default:
			printf(" %2u] -%c, --%-16s\t%s\n", i, o->c, o->s, o->comment);
		}
	}
	if (params->opts) {
		printf("opts:\n");
		params_opt_foreach(params, o) {
			printf("  [%02d] %p: %s", o->index, o, o->s);
			if (o->v) {
				printf(" { %s }", o->v);
			} else if (o->state && o->argv) {
				printf(" { ");
				for (int i = 0; i < o->argc; i++) {
					printf("%s ", o->argv[i]);
				}
				printf("}");
			}
			printf("\n");
		}
	}
	if (params->args) {
		printf("args:\n");
		params_arg_foreach(params, o) {
			printf("  [%02d] %p: %s", o->index, o, o->s);
			if (o->v) {
				printf(" { %s }", o->v);
			} else if (o->argv) {
				printf(" { ");
				for (int i = 0; i < o->argc; i++) {
					printf("%s ", o->argv[i]);
				}
				printf("}");
			}
			printf("\n");
		}
	}
}

int option_engine (params_t *params, int argc, const char *argv[]) {
	bool disabled = false;

	if (!params || !argv)
		return -1;

	params->argc = argc;
	params->argv = argv;
	for (int i = 0; i < argc; i++) {
		const char *a = argv[i];
		int pos;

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
				if (!(option = params_search(params, o))) {
					fprintf(stderr, "unknwon long option: %s\n", o);
					return -1;
				}

				option->index = i;
				if ((pos = params_add_opt(params, option)) < 0) {
					return pos;
				}
				i += pos;
			} else {
				char c;

				o = a + 1;
				while(1 < strlen(o)) {
					c = o[0];
					if (!(option = params_find(params, c))) {
						fprintf(stderr, "unknwon short option: %c\n", c);
						return -1;
					}
					if (option->state == M) {
						break;
					} else if (option->state != N) {
						fprintf(stderr, "short option(%c) need param!\n", c);
						return -1;
					}
					option->index = i;
					if (params_add_opt(params, option) < 0) {
						return pos;
					}
					o += 1;
				}

				c = o[0];
				if (!(option = params_find(params, c))) {
					fprintf(stderr, "unknwon short option: %c\n", c);
					return -1;
				}
				if (option->state == M && o[1]) {
					option->v = o + 1;
				}
				option->index = i;
				if ((pos = params_add_opt(params, option)) < 0) {
					return pos;
				}
				i += pos;
			}

			continue;
		}

		if ((pos = params_add_arg(params, i, a)) < 0) {
			return pos;
		}
		i += pos;
	}

	return 0;
}
