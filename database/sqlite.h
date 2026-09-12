#ifndef __SQLITE_H__
#define __SQLITE_H__

#include <stdbool.h>
#include <stddef.h>

#include <sqlite3.h>

/*
 * 数据库文件状态
 */
typedef enum sqlite_db_state {
	SQLITE_DB_ABSENT,	/* 文件不存在 */
	SQLITE_DB_EMPTY,	/* 文件存在, 但大小为 0 (可当作空库使用) */
	SQLITE_DB_VALID,	/* 文件存在, 且是合法的 SQLite 数据库 */
	SQLITE_DB_INVALID,	/* 文件存在, 但不是 SQLite 数据库 */
	SQLITE_DB_ERROR,	/* 无法检查 (权限/路径等) */
} sqlite_db_state_t;

/* 状态名, 便于打印 */
const char * sqlite_db_state_name (sqlite_db_state_t state);

/*
 * 检查文件是否存在, 是否是 SQLite 数据库
 * 只读检查, 不会创建或修改文件
 * err (可为 NULL) 用于返回失败原因
 */
sqlite_db_state_t sqlite_db_check (const char *path, char *err, size_t errlen);

/*
 * 打开数据库
 * create 为真时, 文件不存在则创建
 * 失败返回 NULL, err 中带有原因
 */
sqlite3 * sqlite_db_open (const char *path, bool create, char *err, size_t errlen);

#endif /* __SQLITE_H__ */
