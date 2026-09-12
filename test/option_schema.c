#include "common.h"
#include "engine.h"
#include "option.h"
#include "option/schema.h"


int main (int args, const char *argv[]) {
	options_t *schema_options;

	if (!(schema_options = schema_option(args, argv))){
		printf("Not found schema options\n");
	}
	option_help(schema_options);
	// schema_help();


	return 0;
}
