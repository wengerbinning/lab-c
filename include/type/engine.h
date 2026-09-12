#ifndef __TYPE_ENGINE_H__
#define __TYPE_ENGINE_H__

#include <stddef.h>

typedef struct engine_status {
	unsigned int state;
	size_t offset, length;
} engine_status_t;

typedef struct engine {
	const char *name, *pattern;
	engine_status_t status[4], *pre, *cur;
	struct /* engine_handle */ {
		int  (*init) (struct engine *eng);
		int  (*exec) (struct engine *eng, const char *buf, size_t len);
		void (*exit) (struct engine *eng);
		void (*dump) (struct engine *eng);
	};
} engine_t;

#define engine_state(e)  ((e)->cur->state)

#define __engine(name) __attribute__((section("__engine_" name "_table")))
#define default_engine(name, addr) __engine("default") engine_t *name = (addr)

#endif /* __TYPE_ENGINE_H__ */
