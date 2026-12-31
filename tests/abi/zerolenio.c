// SPDX-License-Identifier: GPL-3.0-or-later

// A read or write of length 0 does not look at the buffer. The descriptor is still
// checked. The pointer below is unmapped, and is not itself recorded.

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/uio.h>
#include <unistd.h>

#include "abi.h"

static void record(const char* key, ssize_t r) {
  REC(key, "r=%zd errno=%d", r, r < 0 ? errno : 0);
}

int main(void) {
  char name[] = "/tmp/zerolenio.XXXXXX";
  int fd = mkstemp(name);
  if (fd < 0 || unlink(name)) return 1;
  if (write(fd, "ab", 2) != 2 || lseek(fd, 0, SEEK_SET) != 0) return 1;

  void* page = mmap(NULL, 4096, PROT_NONE, MAP_PRIVATE | MAP_ANON, -1, 0);
  if (page == MAP_FAILED || munmap(page, 4096)) return 1;

  record("write 0", write(fd, page, 0));
  record("pwrite 0", pwrite(fd, page, 0, 1));
  record("read 0", read(fd, page, 0));
  record("pread 0", pread(fd, page, 0, 0));

  struct iovec one = {page, 0};
  record("writev 0", writev(fd, &one, 1));
  record("readv 0", readv(fd, &one, 1));
  record("pwritev 0", pwritev(fd, &one, 1, 0));
  record("preadv 0", preadv(fd, &one, 1, 0));

  record("write 0 bad fd", write(-1, page, 0));
  record("read 0 bad fd", read(-1, page, 0));
  record("write 1", write(fd, page, 1));
  record("read 1", read(fd, page, 1));

  char buf[4] = {0};
  record("file", pread(fd, buf, sizeof buf - 1, 0));
  REC("content", "%s", buf);
  REC("offset", "%lld", (long long)lseek(fd, 0, SEEK_CUR));
  close(fd);
  ABI_END();
  return 0;
}
