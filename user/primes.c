// user/primes.c
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

// 递归函数的声明，__attribute__((noreturn)) 提示编译器此函数不会返回
void sieve(int p_read) __attribute__((noreturn));

void sieve(int p_read)
{
    int prime;

    if (read(p_read, &prime, sizeof(int)) != sizeof(int))
    {
        // 上游管道关闭或无数据，递归结束
        exit(0);
    }

    printf("prime %d\n", prime);

    int p_next[2];
    pipe(p_next);

    if (fork() == 0)
    {
        // 子进程（下一个筛子）
        close(p_next[1]); // 关闭新管道的写端
        close(p_read);    // 不再需要旧管道的读端
        sieve(p_next[0]);
    }
    else
    {
        // 父进程（当前筛子）
        close(p_next[0]); // 关闭新管道的读端

        int num;
        while (read(p_read, &num, sizeof(int)) == sizeof(int))
        {
            if (num % prime != 0)
            {
                if (write(p_next[1], &num, sizeof(int)) != sizeof(int))
                {
                    fprintf(2, "write error\n");
                    exit(1);
                }
            }
        }

        // 关闭所有剩下的文件描述符
        close(p_read);
        close(p_next[1]);

        // 等待子进程（右邻居）结束
        wait(0);
    }

    exit(0);
}

int main(int argc, char *argv[])
{
    int p[2];
    pipe(p);

    if (fork() == 0)
    {
        // 第一个子进程
        close(p[1]); // 关闭第一个管道的写端
        sieve(p[0]);
    }
    else
    {
        // 主进程
        close(p[0]); // 关闭第一个管道的读端
        for (int i = 2; i <= 280; i++)
        {
            if (write(p[1], &i, sizeof(int)) != sizeof(int))
            {
                fprintf(2, "write error\n");
                exit(1);
            }
        }
        close(p[1]); // 数据传输完毕，关闭管道
        wait(0);     // 等待直接子进程结束
    }

    exit(0);
}