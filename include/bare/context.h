#ifndef __PRIV_CONTEXT_H__
#define __PRIV_CONTEXT_H__

//
typedef unsigned int type_t;
typedef enum context_type {
	service,
	user,
} context_type_t;


//
struct service;

//
typedef struct context {
	type_t type;
	union {
		struct service *srv;
	};
} context_t;

#endif /* __PRIV_CONTEXT_H__ */
