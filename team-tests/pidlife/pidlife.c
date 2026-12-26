#include "kernel/types.h"
#include "kernel/riscv.h"
#include "kernel/memlayout.h"
#include "user/user.h"

#define CHILDREN 6

struct report {
  int pid;
  uint64 pa;
};

static void
fail(const char *reason)
{
  printf("pidlife: FAIL: %s\n", reason);
  exit(1);
}

static uint64
checkpid(void)
{
  if(getpid() != ugetpid())
    fail("shared PID mismatch");

  uint64 pte = pgpte((void *)USYSCALL);
  uint64 mask = PTE_V | PTE_R | PTE_W | PTE_X | PTE_U;

  if((pte & mask) != (PTE_V | PTE_R | PTE_U))
    fail("invalid USYSCALL permissions");

  return PTE2PA(pte);
}

static void
readreport(int fd, struct report *r)
{
  char *p = (char *)r;
  int left = sizeof(*r);

  while(left > 0){
    int n = read(fd, p, left);

    if(n <= 0)
      fail("missing child report");

    p += n;
    left -= n;
  }
}

static void
checkchildren(void)
{
  int reports[2], gate[2], children[CHILDREN];
  int seen[CHILDREN] = {0};
  uint64 pages[CHILDREN];
  uint64 parentpage = checkpid();

  if(pipe(reports) < 0 || pipe(gate) < 0)
    fail("pipe");

  for(int i = 0; i < CHILDREN; i++){
    int pid = fork();

    if(pid < 0)
      fail("fork");

    if(pid == 0){
      close(reports[0]);
      close(gate[1]);

      struct report r;
      r.pid = getpid();
      r.pa = checkpid();

      if(write(reports[1], &r, sizeof(r)) != sizeof(r))
        fail("child report write");

      close(reports[1]);

      char c;

      if(read(gate[0], &c, 1) != 0)
        fail("child synchronization");

      close(gate[0]);
      checkpid();
      exit(0);
    }

    children[i] = pid;
  }

  close(reports[1]);
  close(gate[0]);

  for(int i = 0; i < CHILDREN; i++){
    struct report r;
    readreport(reports[0], &r);

    int index = -1;

    for(int j = 0; j < CHILDREN; j++)
      if(children[j] == r.pid)
        index = j;

    if(index < 0 || seen[index])
      fail("unexpected child PID");

    seen[index] = 1;

    if(r.pa == parentpage)
      fail("child shares parent's PID page");

    for(int j = 0; j < i; j++)
      if(pages[j] == r.pa)
        fail("children share a PID page");

    pages[i] = r.pa;
  }

  close(reports[0]);
  close(gate[1]);

  for(int i = 0; i < CHILDREN; i++){
    int status;

    if(wait(&status) < 0 || status != 0)
      fail("child exit");
  }

  if(checkpid() != parentpage)
    fail("parent PID mapping changed");

  printf("pidlife: concurrent children OK\n");
}

static void
pidstring(int pid, char *s)
{
  char reversed[16];
  int len = 0;

  do {
    reversed[len++] = '0' + pid % 10;
    pid /= 10;
  } while(pid > 0);

  for(int i = 0; i < len; i++)
    s[i] = reversed[len - i - 1];

  s[len] = 0;
}

int
main(int argc, char **argv)
{
  if(argc == 3 && strcmp(argv[1], "afterexec") == 0){
    if(atoi(argv[2]) != getpid())
      fail("PID changed across exec");

    checkpid();
    exit(0);
  }

  checkchildren();

  int pid = fork();

  if(pid < 0)
    fail("exec fork");

  if(pid == 0){
    char expected[16];
    pidstring(getpid(), expected);

    char *args[] = {"pidlife", "afterexec", expected, 0};

    checkpid();
    exec("/pidlife", args);
    fail("exec");
  }

  int status;

  if(wait(&status) != pid || status != 0)
    fail("exec child failed");

  printf("pidlife: exec preserves PID OK\n");
  printf("pidlife: OK\n");

  exit(0);
}