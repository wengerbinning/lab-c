#include "common.h"
// #include "database/sqlite.h"
#include "option.h"

#include <errno.h>

int main (int argc, const char *argv[]) {

	char * path = "data";
	char * file = "service.db";
	char dbfile[256];
	char err[256];
	options_t *options;

	if (!(options = service_option(argc, argv)))
		return -1;

	option_dump(options);



	return 0;
}
