#include "common.h"
#include "engine.h"

void engine_dump (void) {
	engine_foreach(default, e) {
		printf("engine[%p]: %s\n", (void *)e, e->name);
	}
}

engine_t *engine_find(const char *pattern) {
	int i = 0;
	engine_t *eng = NULL;

	engine_foreach(default, e) {
		if (!e->pattern) {
			eng = e;
			continue;
		}
		if (regex_match(e->pattern, pattern)) {
			eng = e;
			break;
		}
	}

	return eng;
}
