#ifndef __TYPE_SCHEMA_H__
#define __TYPE_SCHEMA_H__

typedef struct schema {
	int major, minor;
	char *name;

	char *source;
	char *columns;
	char *polices;
} schema_t;

#endif
