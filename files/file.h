
#include <stdbool.h>
#include "list.h"

#define FS_SHOW
#define FS_HIDE

typedef struct path {
	struct list_head list;
	struct list_head head;
	struct list_head sort;
	char *name;
	int type;
	bool hidden;
} path_t;

typedef struct path_scan {
	size_t count;
	struct list_head files;
	struct list_head sfile;
	struct list_head sdire;
	struct list_head hfile;
	struct list_head hdire;
} path_scan_t;
