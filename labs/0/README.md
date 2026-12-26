# res-echo — C 语言 epoll 百万级 TCP/UDP 服务

收到数据后加上 `RES` 前缀返回。最小依赖（只用 libc + Linux epoll），单文件级模块化，编译无警告。

## 协议

统一成帧，TCP/UDP 一致：

```
请求:  <4 字节小端长度> <payload>
应答:  "RES " <4 字节小端长度十进制> ' ' <payload>
```

例：发送 `\x05\x00\x00\x00hello` ，收到 `RES 5 hello`。

UDP 兼容「无长度前缀的裸数据报」：若前 4 字节解出的长度与数据报长度不符，就把整个数据报当 payload（例：发 `world`，收 `RES 5 world`）。

## 目录

| 文件 | 作用 |
|---|---|
| `server.h` | 配置结构、协议常量、RES 头部常量 |
| `connpool.[ch]` | 固定连接表（fd → conn 的 O(1) 槽位 + 无锁 free list），**结构体预分配、缓冲区按需分配** |
| `server.c` | epoll 事件循环、TCP/UDP 收发、fork worker |
| `main.c` | 命令行解析 |
| `bench.c` | 压测/功能验证客户端（TCP/UDP，多目标 IP） |
| `Makefile` | `make` 产出 `res-echo` 与 `bench` |

## 编译与运行

```bash
make
./res-echo -p 7000 -w 4 -c 1000000 -b 16384
# TCP: 0.0.0.0:7000   UDP: 0.0.0.0:7001(port+1)
```

参数：

| flag | 含义 | 默认 |
|---|---|---|
| `-p` | TCP 监听端口（UDP 用 port+1） | 7000 |
| `-w` | worker 进程数（`fork` + `SO_REUSEPORT`） | 4 |
| `-c` | 单 worker 最大连接数 | 1000000 |
| `-b` | 每连接读写缓冲字节数 | 16384 |

## 架构要点

- **IO 复用**：每 worker 一个 `epoll`，**边缘触发 (EPOLLET) + 非阻塞**。每次事件必须读干净到 `EAGAIN`。
- **多进程扩展**：`fork` N 个 worker，各自 `SO_REUSEPORT` 监听同一端口，内核把 accept 分摊；
  进程独立，无锁无共享状态，天然用满多核。
- **无锁无共享内存**：所有状态仅在 worker 内。跨连接无任何共享。
- **O(1) 查找**：`pool.slots[fd]` 直接拿 `struct conn *`，事件里存指针，无哈希。
- **内存**：`struct conn` ~96B 预分配；收发缓冲**首次有流量才 malloc**，所以 100 万空闲连接
  只占 ~100MB 结构体 + fd 表，而不是 8GB。

## 验证

```bash
# 功能 + 协议
./bench -n 8 -m 3 -s 32            # TCP
./bench -u -n 8 -m 3 -s 256        # UDP

# 高并发
./bench -n 20000 -m 2 -s 64 -I 4   # TCP 20k 连接
./bench -u -n 10000 -m 5 -s 16 -I 4
```

`-I N`：把连接分散到 `127.0.0.1..127.0.0.N`。**这是必须的**：单目标 IP 的 TCP 连接数受
临时端口范围限制（`net.ipv4.ip_local_port_range` 默认 32768–60999 → 约 28232 条），
不是服务端限制。测试客户端加 `-I 4` 后 20 万连接才能全通。

实测（2 vCPU 容器）：TCP 100000 连接单轮 100% 成功；UDP 多 IP 全通；20k TCP 零失败。

## 百万连接调优清单（生产环境）

服务端已做：`setrlimit(RLIMIT_NOFILE)`、`SO_REUSEPORT`、`SO_REUSEADDR`、`TCP_NODELAY`、
1MB socket 缓冲、`IP_PKTINFO`（多网卡 UDP 正确回源地址）。

还需在系统层：

```bash
ulimit -n 1048576                        # 或 setrlimit 已处理，但 shell 也需
sysctl -w net.core.somaxconn=65535
sysctl -w net.ipv4.tcp_max_syn_backlog=65535
sysctl -w net.ipv4.ip_local_port_range="1024 65535"
sysctl -w net.ipv4.tcp_tw_reuse=1
sysctl -w net.core.rmem_max=268435456    # UDP 大缓冲
sysctl -w net.core.wmem_max=268435456
# 确认 fs.file-max 足够
```

内存估算（默认 `-b 16384`）：空闲连接 ~100MB/百万 + 有流量连接 2×16KB≈32KB/条。
要更省可减小 `-b`（最小 256）；UDP 大包场景可加大 `-b`。

## 已知边界

- UDP 无连接、无重传：突发丢包是协议本身特性，不是 bug。需要可靠传输请用 TCP。
- TCP 请求长度超过 `-b`（默认 16KB）会被拒绝并断开——这是防 OOM 的保护。要大消息调大 `-b`。
- 未实现 TLS、鉴权、限流；这是最小可用骨架，按需叠加。
