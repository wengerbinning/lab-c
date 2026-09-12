#include "type/engine.h"

#include <stdio.h>


#define message(fmt, ...) printf(fmt"\n", ## __VA_ARGS__)

#define x(i, e, n, c) e = i,
typedef enum engine_state {
	#include "engine.x"
} engine_state_t;
#undef x

#define x(i, e, n, c) [i] = n,
static const char *engine_state_name[] = {
	#include "engine.x"
};
#undef x

static int engine_set_state(engine_t *eng, unsigned int state) {
	if (!eng || !eng->cur)
		return -1;

	if (!eng->pre)
		eng->pre = eng->cur;

	if (eng->pre == eng->cur)
		eng->cur = &eng->status[1];

	eng->cur->state = state;
	return 0;
}

static size_t engine_cache(engine_t *eng, const char *buf, size_t len) {
	if (!eng || !eng->cur)
		return 0;

	eng->cur->offset += len;
	return len;
}

static size_t engine_write(engine_t *eng, const char *buf, size_t len) {
	if (!eng || !eng->cur)
		return 0;

	return len;
}

static size_t engine_flush(engine_t *eng, const char *buf, size_t len) {
	if (!eng || !eng->cur)
		return 0;

	return len;
}

//

static int engine_init (engine_t *eng) {
	if (!eng)
		return -1;

	if (!eng->pre)
		eng->pre = &eng->status[0];

	eng->cur = &eng->status[0];
	engine_set_state(eng, init);
	return 0;
}

static int engine_exec (engine_t *eng, const char *buf, size_t len) {
	size_t offset = 0, length = len;

	if (!eng || !eng->cur)
		return -1;

	for (size_t idx = 0; idx < len; idx++) {
		char c = buf[idx];

		switch (engine_state(eng)) {
			case init:
				offset = idx; length = len - idx;
				engine_set_state(eng, exec);
			case exec:
				engine_cache(eng, buf + idx, 1);
			case exit:
				engine_write(eng, buf + offset, length);
				break;
			default:
		}
	}
	if (0 < length) {
		engine_cache(eng, buf + offset, length);
		engine_write(eng, buf + offset, length);
	}

	return len;
}

static void engine_exit (engine_t *eng) {
	return;
}

static void engine_dump (engine_t *eng) {
	if (!eng || !eng->cur)
		return;

	if (eng->pre)
		message("engine state 0: %x(%s) %4lu/%04lu",
			eng->pre->state, engine_state_name[eng->pre->state],
			eng->pre->offset, eng->pre->length );

	message("engine state 1: %x(%s) %4lu/%04lu", eng->cur->state, engine_state_name[eng->cur->state],
		eng->cur->offset, eng->cur->length );
}

static engine_t default_engine = {
	.name = "Default Engine",
	.init = engine_init,
	.exec = engine_exec,
	.dump = engine_dump,
	.exit = engine_exit,
};

default_engine(eng_default2, &default_engine);
default_engine(eng_default1, &default_engine);
