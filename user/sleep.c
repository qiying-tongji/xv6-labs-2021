#include "kernel/types.h"
#include "user/user.h"

int main(int argc, char *argv[]) {
    // 检查参数个数
    if (argc < 2) {
        printf("usage: sleep <ticks>\n");
        exit(1);  // 错误退出
    }
    
    // 把字符串转成整数
    int ticks = atoi(argv[1]);
    
    // 调用系统调用 sleep
    sleep(ticks);
    
    // 正常退出
    exit(0);
}
