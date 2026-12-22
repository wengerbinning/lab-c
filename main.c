#include "common.h"

int main (int argc, const char *argv[]) {

	if (service_option(NULL, argc, argv) < 0)
		return -1;

	return 0;
}
