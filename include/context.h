#ifndef __CONTEXT_H__
#define __CONTEXT_H__

#include "context/service.h"

typedef enum context_type {
	service,
} context_type_t;

//
typedef unsigned int type_t;
typedef struct context_meta {
	type_t type;
} context_meta_t;

//
typedef struct context {
	context_meta_t meta;
	union {
		struct service *srv;
	};
} context_t;

#endif /* __CONTEXT_H__ */
