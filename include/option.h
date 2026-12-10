#ifndef __OPTION_H__
#define __OPTION_H__

#include <stdbool.h>
#include "type/option.h"

#include "option/schema.h"
// #include "option/service.h"

#define array_size(a) (sizeof(a) / sizeof(a[0]))

void option_help(options_t *options);
void option_dump(options_t *options);
int option_engine (options_t *options, int argc, const char *argv[]);

#define option_foreach(options, o) \
    for (option_t *p = NULL, *o = options->option; o && (!p || p->next != options->option); p = o, o = o->next)
#define params_foreach(options, o) \
    for (option_t *p = NULL, *o = options->params; o && (!p || o->next != options->params); p = o, o = o->next)

#endif /* __OPTION_H__ */
