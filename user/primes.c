#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

static void sieve(int fd) __attribute__((noreturn));

static void
sieve(int fd)
{
  int prime;
  if(read(fd, &prime, sizeof(prime)) != sizeof(prime)){
    close(fd);
    exit(0);
  }

  printf("prime %d\n", prime);

  int p[2];
  if(pipe(p) < 0){
    fprintf(2, "primes: pipe failed\n");
    exit(1);
  }

  int pid = fork();
  if(pid < 0){
    fprintf(2, "primes: fork failed\n");
    exit(1);
  }

  if(pid == 0){
    close(p[1]);
    close(fd);
    sieve(p[0]);
  }

  close(p[0]);
  int n;
  while(read(fd, &n, sizeof(n)) == sizeof(n)){
    if(n % prime != 0){
      if(write(p[1], &n, sizeof(n)) != sizeof(n)){
        fprintf(2, "primes: write failed\n");
        exit(1);
      }
    }
  }
  close(fd);
  close(p[1]);
  wait(0);
  exit(0);
}

int
main(void)
{
  int p[2];
  if(pipe(p) < 0){
    fprintf(2, "primes: pipe failed\n");
    exit(1);
  }

  int pid = fork();
  if(pid < 0){
    fprintf(2, "primes: fork failed\n");
    exit(1);
  }

  if(pid == 0){
    close(p[1]);
    sieve(p[0]);
  }

  close(p[0]);
  for(int i = 2; i <= 280; i++){
    if(write(p[1], &i, sizeof(i)) != sizeof(i)){
      fprintf(2, "primes: write failed\n");
      exit(1);
    }
  }
  close(p[1]);
  wait(0);
  exit(0);
}
