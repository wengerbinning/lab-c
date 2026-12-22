#ifndef __OPTION_H__
#define __OPTION_H__

#include "_bare/common.h"
#include "_type/option.h"

#define option_foreach(option, o) for \
	(option_t *p = NULL, *o = option; \
	 o && (!p || p->next != option);  \
	 p = o, o = o->next)

#define params_opt_foreach(params, o) option_foreach(params->opts, o)
#define params_arg_foreach(params, o) option_foreach(params->args, o)

#define option_is_valid(option) (option /* && option->s */)
#define params_is_valid(params) (params)

void option_help (params_t *params);
void option_dump (params_t *params);
int  option_engine (params_t *params, int argc, const char *argv[]);

#define upchar(c) ('A' <= (c) && (c) <= 'Z')
#define lochar(c) ('a' <= (c) && (c) <= 'z')
#define numbic(c) ('0' <= (c) && (c) <= '9')

#endif /* __OPTION_H__ */
