#include "kernel/types.h"
#include "user/user.h"

int main() {
    int p1[2], p2[2];  // 两个管道: p1 父→子, p2 子→父
    char buf[1];       // 传输一个字节的缓冲区
    int pid;

    // 创建两个管道
    pipe(p1);
    pipe(p2);

    pid = fork();  // 创建子进程

    if (pid == 0) {
        // ========== 子进程 ==========
        // 关闭子进程不需要的管道端
        close(p1[1]);  // 关闭 p1 的写端（子进程不需要写）
        close(p2[0]);  // 关闭 p2 的读端（子进程不需要读）

        // 从 p1 读一个字节（等待父进程发送）
        read(p1[0], buf, 1);
        // 打印收到的消息
        printf("%d: received ping\n", getpid());

        // 向 p2 写一个字节（回复父进程）
        write(p2[1], "p", 1);

        // 关闭剩余的管道端
        close(p1[0]);
        close(p2[1]);

        exit(0);  // 子进程退出
    } else {
        // ========== 父进程 ==========
        // 关闭父进程不需要的管道端
        close(p1[0]);  // 关闭 p1 的读端（父进程不需要读）
        close(p2[1]);  // 关闭 p2 的写端（父进程不需要写）

        // 向 p1 写一个字节（发送给子进程）
        write(p1[1], "p", 1);

        // 从 p2 读一个字节（等待子进程回复）
        read(p2[0], buf, 1);
        // 打印收到的消息
        printf("%d: received pong\n", getpid());

        // 关闭剩余的管道端
        close(p1[1]);
        close(p2[0]);

        // 等待子进程退出
        wait(0);

        exit(0);  // 父进程退出
    }
}
