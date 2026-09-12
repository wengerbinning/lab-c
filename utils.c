
#include "bare/common.h"
#include "common.h"
#include <regex.h>
#include <errno.h>
#include <sys/stat.h>

/* 创建单级目录: 已存在且是目录算成功, 已存在但不是目录算失败 */
static int mkdir_one (const char *path, mode_t mode) {
	struct stat st;

	if (0 == mkdir(path, mode))
		return 0;

	if (EEXIST != errno)
		return -1;

	/* 已存在: 必须是目录 */
	if (0 == stat(path, &st) && S_ISDIR(st.st_mode))
		return 0;

	errno = ENOTDIR;
	return -1;
}

int mkdir_p (const char *path, mode_t mode) {
	struct stat st;
	char *copy, *p;
	int ret = -1;

	if (!path || !*path) {
		errno = EINVAL;
		return -1;
	}

	/* 已存在: 必须是目录 */
	if (0 == stat(path, &st)) {
		if (S_ISDIR(st.st_mode))
			return 0;
		errno = ENOTDIR;
		return -1;
	}

	if (!(copy = strdup(path)))
		return -1;

	/* 从第二个字符开始, 遇到 '/' 就切断并创建一级 */
	for (p = copy + 1; *p; p++) {
		if (*p != '/')
			continue;

		*p = '\0';
		if (mkdir_one(copy, mode)) {
			free(copy);
			return -1;
		}
		*p = '/';
	}

	/* 最后一级 (含尾随 '/' 的情况) */
	ret = mkdir_one(copy, mode);

	free(copy);
	return ret;
}

bool regex_match (const char *pattern, const char *string) {
	regex_t regex;
	bool match = false;

	if (!pattern || !string)
		return false;

	if (0 == regcomp(&regex, pattern, REG_EXTENDED)) {
		if (0 == regexec(&regex, string, 0, NULL, 0))
			match = true;
		regfree(&regex);
	}

	return match;
}
