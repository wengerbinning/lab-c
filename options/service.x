X(1, 'h', "help",    N, "",         "print this help message and exit")
X(1, 'd', "debug",   N, "",         "enable debug output")
X(1, 'v', "verbose", N, "",         "enable verbose output")
X(1, 'V', "version", N, "",         "print version and exit")



参数 > 配置 > 缺省(环境变量 > 编译宏)




config
	指定服务配置



# 服务
# ---

service <home>:<path>:<root>:<name>:<database>
	指定服务
service-name:
	指定服务名称
service-root:
	指定服务的超级用户
service-home:
	指定服务目录
service-path:
	指定服务路径:将从该路径下读取数据哭
service-scope:
	指定服务范围: 超出该范围将不同步信息
service-setting:
	指定服务设置:
service-database:
	指定服务数据引擎


# 用户
# ---

user <home>:<path>:<default>:
	指定用户
user-home:
	指定用户目录:
user-path:
	指定用户路径:
user-scope:
	指定用户范围:
user-default:
	指定缺省名称:
user-setting:
	指定用户配置:
user-database:
	指定用户数据引擎
