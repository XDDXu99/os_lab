#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"

// 从路径中提取文件名
char *fmtname(char *path)
{
    char *p;
    // 找到路径中最后一个'/'之后的位置
    for (p = path + strlen(path); p >= path && *p != '/'; p--)
        ;
    p++;
    return p;
}

void find(char *path, char *filename)
{
    char buf[512], *p;
    int fd;
    struct dirent de;
    struct stat st;

    if ((fd = open(path, 0)) < 0)
    {
        fprintf(2, "find: cannot open %s\n", path);
        return;
    }

    if (fstat(fd, &st) < 0)
    {
        fprintf(2, "find: cannot stat %s\n", path);
        close(fd);
        return;
    }

    // fstat() 只能判断当前 path 的类型。我们需要遍历目录，然后对每个条目进行判断。
    // 因此，这里的逻辑需要调整。find 函数应该总是假设 path 是一个目录。
    // main 函数应该首先检查初始路径。但为了简化，我们直接在 find 中处理。

    if (st.type != T_DIR)
    {
        // 如果初始路径不是目录，只检查它本身是否匹配
        if (strcmp(fmtname(path), filename) == 0)
        {
            printf("%s\n", path);
        }
        close(fd);
        return;
    }

    // 如果是目录，则遍历
    if (strlen(path) + 1 + DIRSIZ + 1 > sizeof buf)
    {
        printf("find: path too long\n");
        close(fd);
        return;
    }
    strcpy(buf, path);
    p = buf + strlen(buf);
    *p++ = '/';

    while (read(fd, &de, sizeof(de)) == sizeof(de))
    {
        if (de.inum == 0 || strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0)
            continue;

        // 构造新路径
        memmove(p, de.name, DIRSIZ);
        p[DIRSIZ] = 0; // 确保字符串结尾

        // 对新路径获取状态
        int temp_fd;
        if ((temp_fd = open(buf, 0)) < 0)
        {
            // 有些文件可能无法打开，比如正在被操作的
            continue;
        }

        if (fstat(temp_fd, &st) < 0)
        {
            close(temp_fd);
            continue;
        }
        close(temp_fd); // fstat 之后就可以关闭了

        if (st.type == T_DIR)
        {
            // 如果是目录，递归
            find(buf, filename);
        }
        else if (st.type == T_FILE)
        {
            // 如果是文件，比较名字
            if (strcmp(de.name, filename) == 0)
            {
                printf("%s\n", buf);
            }
        }
    }
    close(fd);
}

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        fprintf(2, "Usage: find <path> <filename>\n");
        exit(1);
    }
    find(argv[1], argv[2]);
    exit(0);
}