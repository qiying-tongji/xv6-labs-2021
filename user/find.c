#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"

// 辅助函数：从一个路径中提取文件名
// 例如："/a/b" → "b"
char* fmtname(char *path) {
    static char buf[DIRSIZ+1];
    char *p;
    
    // 找到最后一个 '/'
    for (p = path + strlen(path); p >= path && *p != '/'; p--)
        ;
    p++;
    
    // 复制文件名到 buf
    memmove(buf, p, strlen(p));
    buf[strlen(p)] = 0;
    return buf;
}

void find(char *path, char *target) {
    int fd;
    struct stat st;
    struct dirent de;
    char buf[512];
    char *p;

    // 打开目录或文件
    if ((fd = open(path, 0)) < 0) {
        printf("find: cannot open %s\n", path);
        return;
    }

    // 获取文件状态
    if (fstat(fd, &st) < 0) {
        printf("find: cannot stat %s\n", path);
        close(fd);
        return;
    }

    // 判断文件类型
    switch (st.type) {
    case T_FILE:
        // 如果是普通文件，比较文件名是否匹配
        if (strcmp(fmtname(path), target) == 0) {
            printf("%s\n", path);
        }
        break;

    case T_DIR:
        // 如果是目录，遍历目录内容
        while (read(fd, &de, sizeof(de)) == sizeof(de)) {
            // 跳过空的目录项
            if (de.inum == 0) {
                continue;
            }

            // 跳过 "." 和 ".."（防止无限递归）
            if (strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0) {
                continue;
            }

            // 构建完整路径：path + "/" + de.name
            strcpy(buf, path);
            p = buf + strlen(buf);
            *p++ = '/';
            memmove(p, de.name, strlen(de.name));
            p += strlen(de.name);
            *p = 0;

            // 递归查找子目录
            find(buf, target);
        }
        break;
    }

    close(fd);
}

int main(int argc, char *argv[]) {
    // 检查参数：需要 3 个参数（程序名 + 目录 + 文件名）
    if (argc != 3) {
        printf("usage: find <directory> <filename>\n");
        exit(1);
    }

    // 调用 find 函数
    find(argv[1], argv[2]);
    exit(0);
}
