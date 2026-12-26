#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "kernel/fs.h"
#include "user/user.h"

enum { BLOCKS = NDIRECT + 2 * NINDIRECT + 3 };

static char buffer[BSIZE];

static void
fail(const char *reason, int block)
{
  printf("fsisolation: FAIL: %s at block %d\n", reason, block);
  exit(1);
}

static uchar
value(int seed, int block, int offset)
{
  return (uchar)(seed + block * 29 + (block >> 8) * 7 + offset * 11);
}

static int
create(const char *name)
{
  int fd = open(name, O_RDONLY);
  if(fd >= 0){
    close(fd);
    fail("test file already exists", 0);
  }
  fd = open(name, O_CREATE | O_RDWR | O_TRUNC);
  if(fd < 0)
    fail("create", 0);
  return fd;
}

static void
writeblock(int fd, int seed, int block)
{
  for(int i = 0; i < BSIZE; i++)
    buffer[i] = value(seed, block, i);

  if(write(fd, buffer, BSIZE) != BSIZE)
    fail("write", block);
}

static void
verify(int fd, int seed)
{
  struct stat st;
  if(fstat(fd, &st) < 0 || st.size != (uint64)BLOCKS * BSIZE)
    fail("file size", 0);

  for(int b = 0; b < BLOCKS; b++){
    if(read(fd, buffer, BSIZE) != BSIZE)
      fail("read", b);
    for(int i = 0; i < BSIZE; i++)
      if((uchar)buffer[i] != value(seed, b, i))
        fail("data mismatch", b);
  }

  if(read(fd, buffer, 1) != 0)
    fail("expected EOF", BLOCKS);
}

static int
reopen(const char *name)
{
  int fd = open(name, O_RDONLY);
  if(fd < 0)
    fail("reopen", 0);
  return fd;
}

int
main(void)
{
  const char *a = "fsiso-a.tmp";
  const char *b = "fsiso-b.tmp";
  const char *c = "fsiso-c.tmp";

  int fa = create(a);
  int fb = create(b);

  for(int i = 0; i < BLOCKS; i++){
    writeblock(fa, 17, i);
    writeblock(fb, 91, i);
  }
  close(fa);
  close(fb);

  fa = reopen(a);
  fb = reopen(b);
  verify(fa, 17);
  verify(fb, 91);
  close(fa);
  close(fb);
  printf("fsisolation: interleaved large files OK\n");

  fa = reopen(a);
  if(unlink(a) < 0)
    fail("unlink first file", 0);
  int missing = open(a, O_RDONLY);
  if(missing >= 0){
    close(missing);
    fail("unlinked name remains accessible", 0);
  }

  int fc = create(c);
  for(int i = 0; i < BLOCKS; i++)
    writeblock(fc, 143, i);
  close(fc);

  verify(fa, 17);
  close(fa);

  fb = reopen(b);
  fc = reopen(c);
  verify(fb, 91);
  verify(fc, 143);
  close(fb);
  close(fc);

  if(unlink(b) < 0 || unlink(c) < 0)
    fail("cleanup", 0);

  printf("fsisolation: unlink and file isolation OK\n");
  printf("fsisolation: OK\n");
  exit(0);
}
