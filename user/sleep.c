#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(2, "Usage: sleep <ticks>\n");
        exit(1);
    }

    // 使用 atoi 将字符串参数 argv[1] 转换为整数
    int ticks = atoi(argv[1]);

    // 调用 sleep 系统调用，暂停指定的 ticks 数量
    sleep(ticks);

    // 暂停结束后，程序正常退出
    exit(0);
}