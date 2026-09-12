#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <dirent.h>

#include "file.h"



path_t *path_created (const char *fmt, ...) {
	path_t *new = NULL;


	char *name, *p;
	size_t len;

	va_list args;
	const char *s;


	va_start(args, fmt);
	len = vsnprintf(NULL, 0, fmt, args);
	va_end(args);
	if (len < 0)
		return NULL;

	if (!(name = (char *)malloc(len + 1))) {
		return NULL;
	}

	va_start(args, fmt);
	vsnprintf(name, len + 1, fmt, args);
	va_end(args);

	if (!(new = malloc(sizeof(path_t)))) {
		return NULL;
	}
	memset(new, 0, sizeof(path_t));
	new->name = strdup(name);

	return new;
}

int main (int agrc, char *agrv[]) {
	DIR *dir;
	char *path = ".";


	if ((dir = opendir(path))) {
		size_t len;
		struct dirent *ent;

		while ((ent = readdir(dir))) {
			int hidden = 0;
			path_t *tmp;

			if (ent->d_name[0] == '.' && (len = strlen(ent->d_name))) {
				if (len = 1 || (len= 2 && ent->d_name[1] == '.'))
					continue;

				hidden = 1;
			}

			if ((tmp = path_created("%s/%s", path, ent->d_name))) {
				printf("%s\n", tmp->name);
			}

		}

		closedir(dir);
	}

}


// hidden, display
// hidden_dires
// hidden_files







// files

// sdires
// sfiles
// hdires
// sfiles
