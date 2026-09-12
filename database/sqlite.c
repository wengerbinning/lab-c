#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#include "sqlite.h"

/* SQLite 文件头: "SQLite format 3\000" */
#define SQLITE_MAGIC      "SQLite format 3"
#define SQLITE_MAGIC_SIZE 16
#define SQLITE_HEAD_SIZE  100	/* 文件头最小长度 */

const char * sqlite_db_state_name (sqlite_db_state_t state) {
	switch (state) {
	case SQLITE_DB_ABSENT:  return "absent";
	case SQLITE_DB_EMPTY:   return "empty";
	case SQLITE_DB_VALID:   return "valid";
	case SQLITE_DB_INVALID: return "invalid";
	case SQLITE_DB_ERROR:   return "error";
	}
	return "unknown";
}

static void set_error (char *err, size_t errlen, const char *fmt, const char *arg) {
	if (!err || !errlen)
		return;

	snprintf(err, errlen, fmt, arg ? arg : "");
}

/*
 * 读一次 user_version, 让 SQLite 真正完成对文件头的解析
 * 能拿到 SQLITE_ROW 才算通过
 */
static int sqlite_probe (sqlite3 *db, char *err, size_t errlen) {
	sqlite3_stmt *stmt;
	int rc;

	if (SQLITE_OK != sqlite3_prepare_v2(db, "PRAGMA user_version", -1, &stmt, NULL))
		goto fail;

	rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (SQLITE_ROW == rc || SQLITE_DONE == rc)
		return 0;

fail:
	set_error(err, errlen, "%s", sqlite3_errmsg(db));
	return -1;
}

/*
 * 文件头检查: SQLite 数据库一律以固定的 16 字节魔数开头,
 * 短于 100 字节 (文件头大小) 的文件不可能是有效数据库
 */
static int sqlite_magic_check (const char *path, char *err, size_t errlen) {
	unsigned char buf[SQLITE_HEAD_SIZE];
	ssize_t n;
	int fd;

	if ((fd = open(path, O_RDONLY)) < 0) {
		set_error(err, errlen, "%s", strerror(errno));
		return -1;
	}

	n = read(fd, buf, sizeof(buf));
	close(fd);

	if (n < 0) {
		set_error(err, errlen, "%s", strerror(errno));
		return -1;
	}

	if (n < SQLITE_HEAD_SIZE) {
		set_error(err, errlen, "%s", "file too short");
		return -1;
	}

	if (memcmp(buf, SQLITE_MAGIC, SQLITE_MAGIC_SIZE - 1)) {
		set_error(err, errlen, "%s", "bad magic");
		return -1;
	}

	return 0;
}

sqlite_db_state_t sqlite_db_check (const char *path, char *err, size_t errlen) {
	sqlite3 *db = NULL;
	struct stat st;
	sqlite_db_state_t state;

	if (err && errlen)
		err[0] = '\0';

	if (!path || !*path) {
		set_error(err, errlen, "%s", "empty path");
		return SQLITE_DB_ERROR;
	}

	if (0 != stat(path, &st)) {
		if (ENOENT == errno)
			return SQLITE_DB_ABSENT;

		set_error(err, errlen, "%s", strerror(errno));
		return SQLITE_DB_ERROR;
	}

	if (!S_ISREG(st.st_mode)) {
		set_error(err, errlen, "%s", "not a regular file");
		return SQLITE_DB_ERROR;
	}

	/* 0 字节: 存在但尚未初始化, 可当作空库 */
	if (0 == st.st_size)
		return SQLITE_DB_EMPTY;

	/* 1) 先看文件头魔数, 便宜且能挡住绝大多数误判 */
	if (sqlite_magic_check(path, err, errlen))
		return SQLITE_DB_INVALID;

	/* 2) 再交给 SQLite 真正解析一次 (只读, 不会改动文件) */
	if (SQLITE_OK != sqlite3_open_v2(path, &db, SQLITE_OPEN_READONLY, NULL)) {
		set_error(err, errlen, "%s", db ? sqlite3_errmsg(db) : "open failed");
		if (db)
			sqlite3_close(db);
		return SQLITE_DB_INVALID;
	}

	state = (0 == sqlite_probe(db, err, errlen))
		? SQLITE_DB_VALID : SQLITE_DB_INVALID;

	sqlite3_close(db);
	return state;
}

sqlite3 * sqlite_db_open (const char *path, bool create, char *err, size_t errlen) {
	sqlite3 *db = NULL;
	int flags = SQLITE_OPEN_READWRITE;
	int rc;

	if (err && errlen)
		err[0] = '\0';

	if (!path || !*path) {
		set_error(err, errlen, "%s", "empty path");
		return NULL;
	}

	if (create)
		flags |= SQLITE_OPEN_CREATE;

	rc = sqlite3_open_v2(path, &db, flags, NULL);
	if (SQLITE_OK != rc) {
		set_error(err, errlen, "%s", db ? sqlite3_errmsg(db) : "open failed");
		if (db)
			sqlite3_close(db);
		return NULL;
	}

	/*
	 * sqlite3_open 成功不代表文件就是数据库: 校验被延迟到第一次读写,
	 * 所以这里主动探测一次
	 */
	if (!create && sqlite_probe(db, err, errlen)) {
		sqlite3_close(db);
		return NULL;
	}

	return db;
}
