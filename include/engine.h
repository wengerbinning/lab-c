#ifndef __MOD_ENGINE_H__
#define __MOD_ENGINE_H__

#include "type/engine.h"



// int engine_init(engine_t *eng);
// int engine_exec(engine_t *eng, const char *buf, size_t len);

// void engine_exit(engine_t *eng);
// void engine_dump(engine_t *eng);

void engine_dump (void);

engine_t *engine_find (const char *pattern);




extern engine_t *__engine_default_table_head[];
extern engine_t *__engine_default_table_foot[];

#define default_engine_head __engine_default_table_head
#define default_engine_foot __engine_default_table_foot

#define __e0(s) s ## _engine_head
#define __e1(s) s ## _engine_foot
#define engine_foreach(s, e) for \
	(engine_t **p = __e0(s), *e = p ? *p : NULL; e && p < __e1(s); p++, e = *p)

#endif /* __MOD_ENGINE_H__ */
