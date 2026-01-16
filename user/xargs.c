#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/param.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if(argc < 2){
    fprintf(2, "usage: xargs command [args...]\n");
    exit(1);
  }

  char *base[MAXARG];
  int basec = 0;
  for(int i = 1; i < argc; i++){
    base[basec++] = argv[i];
  }

  char buf[512];
  int n = 0;
  char c;
  while(read(0, &c, 1) == 1){
    if(c == '\n'){
      buf[n] = 0;
      if(n > 0){
        char *args[MAXARG];
        int argc2 = 0;
        for(int i = 0; i < basec; i++){
          args[argc2++] = base[i];
        }
        char *p = buf;
        while(*p){
          while(*p == ' ' || *p == '\t'){
            p++;
          }
          if(*p == 0){
            break;
          }
          if(argc2 >= MAXARG - 1){
            fprintf(2, "xargs: too many arguments\n");
            exit(1);
          }
          args[argc2++] = p;
          while(*p && *p != ' ' && *p != '\t'){
            p++;
          }
          if(*p){
            *p = 0;
            p++;
          }
        }
        args[argc2] = 0;

        int pid = fork();
        if(pid < 0){
          fprintf(2, "xargs: fork failed\n");
          exit(1);
        }
        if(pid == 0){
          exec(args[0], args);
          fprintf(2, "xargs: exec %s failed\n", args[0]);
          exit(1);
        }
        wait(0);
      }
      n = 0;
    } else {
      if(n + 1 >= sizeof(buf)){
        fprintf(2, "xargs: line too long\n");
        exit(1);
      }
      buf[n++] = c;
    }
  }

  if(n > 0){
    buf[n] = 0;
    char *args[MAXARG];
    int argc2 = 0;
    for(int i = 0; i < basec; i++){
      args[argc2++] = base[i];
    }
    char *p = buf;
    while(*p){
      while(*p == ' ' || *p == '\t'){
        p++;
      }
      if(*p == 0){
        break;
      }
      if(argc2 >= MAXARG - 1){
        fprintf(2, "xargs: too many arguments\n");
        exit(1);
      }
      args[argc2++] = p;
      while(*p && *p != ' ' && *p != '\t'){
        p++;
      }
      if(*p){
        *p = 0;
        p++;
      }
    }
    args[argc2] = 0;

    int pid = fork();
    if(pid < 0){
      fprintf(2, "xargs: fork failed\n");
      exit(1);
    }
    if(pid == 0){
      exec(args[0], args);
      fprintf(2, "xargs: exec %s failed\n", args[0]);
      exit(1);
    }
    wait(0);
  }

  exit(0);
}
