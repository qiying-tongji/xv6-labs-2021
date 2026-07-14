#include "kernel/types.h"
#include "user/user.h"

// 递归函数：每个进程处理自己的素数
void primes(int read_fd) {
    int prime;
    int n;
    int p[2];
    
    // 读取第一个数字（这就是当前进程的素数）
    if (read(read_fd, &prime, sizeof(int)) == 0) {
        // 没有数据了，退出
        close(read_fd);
        exit(0);
    }
    
    // 打印素数
    printf("prime %d\n", prime);
    
    // 创建管道，用于连接下一个进程
    pipe(p);
    
    // 创建子进程（下一个阶段的进程）
    if (fork() == 0) {
        // 子进程：关闭写端，递归处理
        close(p[1]);          // 子进程只读，关闭写端
        primes(p[0]);         // 递归调用，处理剩余数字
        exit(0);
    } else {
        // 父进程（当前进程）：继续过滤数字
        close(p[0]);          // 父进程只写，关闭读端
        
        // 循环读取剩余数字
        while (read(read_fd, &n, sizeof(int)) == sizeof(int)) {
            // 如果数字不能被当前素数整除，传给下一个进程
            if (n % prime != 0) {
                write(p[1], &n, sizeof(int));
            }
        }
        
        // 关闭所有管道
        close(read_fd);
        close(p[1]);
        
        // 等待子进程结束（等待整个流水线结束）
        wait(0);
        exit(0);
    }
}

int main() {
    int p[2];
    
    // 创建管道
    pipe(p);
    
    // 创建第一个子进程
    if (fork() == 0) {
        // 子进程：关闭写端，开始处理
        close(p[1]);
        primes(p[0]);
        exit(0);
    } else {
        // 父进程：关闭读端，生成数字 2~35
        close(p[0]);
        
        // 向管道写入数字 2 到 35
        for (int i = 2; i <= 35; i++) {
            write(p[1], &i, sizeof(int));
        }
        
        // 关闭写端（告诉子进程：没有更多数据了）
        close(p[1]);
        
        // 等待第一个子进程结束（它会等待整个流水线结束）
        wait(0);
        exit(0);
    }
}
