#include "kernel/types.h"
#include "user/user.h"
#include "kernel/param.h"

int readline(char *buf, int size) {
    int i = 0;
    char c;

    while (read(0, &c, 1) == 1) {
        if (c == '\n') {
            break;
        }
        if (i < size - 1) {
            buf[i++] = c;
        }
    }
    buf[i] = 0;
    return i;
}

int main(int argc, char *argv[]) {
    char buf[512];
    char *args[MAXARG];
    int i;

    if (argc < 2) {
        printf("usage: xargs <command> [args...]\n");
        exit(1);
    }

    for (i = 0; i < argc - 1; i++) {
        args[i] = argv[i + 1];
    }

    while (readline(buf, sizeof(buf)) > 0) {
        args[i] = buf;
        args[i + 1] = 0;

        if (fork() == 0) {
            exec(args[0], args);
            printf("xargs: exec failed\n");
            exit(1);
        } else {
            wait(0);
        }
    }

    exit(0);
} 
