#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int main(int argc, char *argv[])
{
    int p_to_c[2]; // Pipe: parent -> child
    int c_to_p[2]; // Pipe: child -> parent

    // 创建两个管道
    if (pipe(p_to_c) < 0 || pipe(c_to_p) < 0)
    {
        fprintf(2, "pipe() failed\n");
        exit(1);
    }

    int pid = fork();

    if (pid < 0)
    {
        fprintf(2, "fork() failed\n");
        exit(1);
    }

    if (pid == 0)
    {
        // 子进程逻辑
        close(p_to_c[1]); // 关闭 p_to_c 的写端
        close(c_to_p[0]); // 关闭 c_to_p 的读端

        char buf[1];
        if (read(p_to_c[0], buf, sizeof(buf)) != sizeof(buf))
        {
            fprintf(2, "child: read failed\n");
            exit(1);
        }

        printf("%d: received ping\n", getpid());

        if (write(c_to_p[1], buf, sizeof(buf)) != sizeof(buf))
        {
            fprintf(2, "child: write failed\n");
            exit(1);
        }

        close(p_to_c[0]);
        close(c_to_p[1]);
        exit(0);
    }
    else
    {
        // 父进程逻辑
        close(p_to_c[0]); // 关闭 p_to_c 的读端
        close(c_to_p[1]); // 关闭 c_to_p 的写端

        char buf[1] = {'B'}; // 'B' for Byte, 内容不重要
        if (write(p_to_c[1], buf, sizeof(buf)) != sizeof(buf))
        {
            fprintf(2, "parent: write failed\n");
            exit(1);
        }

        if (read(c_to_p[0], buf, sizeof(buf)) != sizeof(buf))
        {
            fprintf(2, "parent: read failed\n");
            exit(1);
        }

        printf("%d: received pong\n", getpid());

        close(p_to_c[1]);
        close(c_to_p[0]);

        wait(0); // 等待子进程退出
    }

    exit(0);
}