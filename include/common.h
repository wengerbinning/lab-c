#ifndef __COMMON_H__
#define __COMMON_H__

#include "_bare/common.h"

bool regex_match (const char *pattern, const char *string);

/*
 * 检查目录是否存在, 不存在则递归创建 (类似 mkdir -p)
 * 返回: 0 成功 (已存在或创建成功), -1 失败 (errno 被设置)
 */
int mkdir_p (const char *path, mode_t mode);

int service_option (void *priv, int argc, const char *argv[]);

#endif /* __COMMON_H__ */
