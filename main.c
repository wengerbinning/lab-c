#include "common.h"
// #include "database/sqlite.h"
#include "config.h"
#include "option.h"

#include <errno.h>





config_t config;

int main (int argc, const char *argv[]) {
	int ret;
	char * path = "data";
	char * file = "service.db";
	char dbfile[256];
	char err[256];
	config_t *conf = &config;

	if ((ret = service_option(conf, argc, argv)) < 0)
		return -1;


	return 0;
}
