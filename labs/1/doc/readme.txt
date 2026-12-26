connect
server
client

sing
plex



== 文件 / 通用 fd ==

* read/write         通用 fd，flags 恒为 0
* readv/writev       向量读写，iovec 数组（文件、socket、管道都能用）
* pread/pwrite       带偏移，不改文件偏移（socket 用会 ESPIPE）
* preadv/pwritev     向量 + 偏移
* preadv2/pwritev2   再加 flags（RWF_NOWAIT / RWF_APPEND / RWF_DSYNC）

== socket ==

* recv/send          在 read/write 上多了 flags
* recvfrom/sendto    带对端地址；无连接 UDP 用，或用 addr=NULL
* recvmsg/sendmsg    msghdr：iovec + 地址 + cmsg 控制信息（前三者的超集）
* recvmmsg/sendmmsg  一次系统调用收发多个报文（UDP 批量）

== 等价关系 ==

read(fd, buf, n)          == recv(fd, buf, n, 0)
write(fd, buf, n)         == send(fd, buf, n, 0)
send(fd, buf, n, 0)       == sendto(fd, buf, n, 0, NULL, 0)   （已连接的 TCP）
recvmsg / sendmsg 能构造出上面全部调用


== 零拷贝 ==

* sendfile(out, in, off, len)   文件 -> socket，不过用户空间
* splice(in, out, len, flags)   两 fd 间搬运，至少一端是管道
* tee(in, out, len, flags)      管道间复制，不消耗输入
* vmsplice(fd, iov, nr, flags)  用户内存 -> 管道
* copy_file_range               文件 -> 文件，内核内复制
* send(..., MSG_ZEROCOPY)       TCP 发送零拷贝（配 SO_ZEROCOPY）
* mmap                          文件/共享内存直接当缓冲区


== 异步 / 事件 ==

* io_uring          Linux 5.1+ 统一异步 I/O（首选）
* aio_read/aio_write         POSIX AIO（glibc 线程模拟）
* io_setup/io_submit/io_getevents   Linux native AIO（基本只对 O_DIRECT）
* epoll_wait / poll / select  只通知可读可写，之后仍要自己 read/write
* ioctl(FIONREAD) / SIOCINQ   查询可读字节数

== flags 速查 ==

* MSG_PEEK        读到数据不移除
* MSG_WAITALL     读满请求字节才返回（read/recv 默认可能提前返回）
* MSG_TRUNC       UDP 返回报文真实长度（判断是否被截断）
* MSG_OOB         TCP 带外数据
* MSG_NOSIGNAL    对端已关闭时返回 EPIPE，不触发 SIGPIPE
* MSG_DONTWAIT    本次调用非阻塞
* MSG_MORE        TCP 攒包，先不发
* MSG_CONFIRM     邻居探测确认（ARP）


== 用户态封装 ==

* fread/fwrite/fgets/printf + fdopen(fd, "r+")   把 socket 当 FILE*（自带缓冲，勿与 read 混用）
* getline                                        行读取
* shutdown(SHUT_WR)                              半关闭，只发 FIN

== 注意 ==

- 返回值 ssize_t：>0 字节数，-1 看 errno，0 对流 socket 表示对端关闭
- 流式 socket 会部分读写 -> 循环直到写完/读够
- EINTR 需重试；写已关闭对端触发 SIGPIPE
- 收到的数据不保证 '\0' 结尾，printf 前自己补
- UDP 过长的报文被截断丢弃，buffer 要 >= 对方最大报文
- sendto 报文 > MTU 直接 EMSGSIZE
