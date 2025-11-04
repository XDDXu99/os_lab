#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/param.h"

int main(int argc, char *argv[])
{
    char *new_argv[MAXARG];
    int base_argc = 0;

    // 1. 存储基础命令和参数
    for (int i = 1; i < argc; i++)
    {
        new_argv[base_argc++] = argv[i];
    }

    char line_buf[512];
    int char_index = 0;

    // 2. 主循环：从标准输入读取
    while (read(0, &line_buf[char_index], 1) > 0)
    {
        if (line_buf[char_index] == '\n')
        {
            line_buf[char_index] = 0; // 行结束

            int current_argc = base_argc;
            new_argv[current_argc] = line_buf; // 指向行缓冲区的开头
            current_argc++;

            // 分割行内的参数
            for (int i = 0; i < char_index; i++)
            {
                if (line_buf[i] == ' ')
                {
                    line_buf[i] = 0; // 用 NULL 分隔单词
                    new_argv[current_argc] = &line_buf[i + 1];
                    current_argc++;
                }
            }

            new_argv[current_argc] = 0; // 参数列表以 NULL 结尾

            if (fork() == 0)
            {
                // 3. 子进程执行
                exec(new_argv[0], new_argv);
                fprintf(2, "exec %s failed\n", new_argv[0]);
                exit(1);
            }
            else
            {
                // 4. 父进程等待
                wait(0);
            }

            // 重置索引，准备读取下一行
            char_index = 0;
        }
        else
        {
            char_index++;
        }
    }

    exit(0);
}