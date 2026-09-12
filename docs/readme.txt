通过固定格式生成代码

* 根据 schema文件初始化 数据库
* 根据schema文件匹配数据库版本













数据库 -> 引擎 -> 服务





schema
object
policy

migrate



redo
sudo


srv
usr


Columns - column - col - c
Polices - police - pol - p


数据模型(DM, Data Model)
数据引擎(DE, Data Engine)
数据迁移(DM, Data Migrate)
数据服务(DS, Data Service)

root
first
active
origin
mirror




region
demain
service
network

* 用户管理



给入一个数据引擎， 将数据模型同步到数据引擎中





schema



引擎
* 准备(init)/清理(exit)
* 显示(dump)/处理(exec)



* 解析版本
* 读取文件
* 解析内容
* 导出结果

C Include APIs
--------------

stddef.h
* size_t



策略(policy)
数据(data)
模型(model)
服务(service)
接口(interface)




服务
用户
范围
能力



* 服务索引
* 服务节点
* 服务能力
* 服务区域(zone)


* 用户索引
* 用户名称
* 用户密码
* 超级用户
* 激活用户
* 创建时间* 更新时间
* 激活时间
* 失效时间
* 用户区域(zone)
* 用户权限
* 用户标签


local




* 第一次注册为超级用户，之后注册为普通用户。
* 超级用户不可删除， 但可以转移，转移后可以删除。
* 注册超级用户自动激活， 注册普通用户默认需要超级用户激活。
