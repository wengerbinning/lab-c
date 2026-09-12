#include "common.h"
#include "db/sqlite.h"

#include <errno.h>

int main (int argc, const char *argv[]) {

	char * path = "data";
	char * file = "service.db";
	char dbfile[256];
	char err[256];

	ctx = service_init(conf);


	ctx = service_exit(ctx);

	return 0;
}
