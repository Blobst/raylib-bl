#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>

static void check(int ok, const char *operation)
{
    if (!ok) { perror(operation); exit(1); }
}

static void limit(int resource, rlim_t value)
{
    struct rlimit bounds = {value, value};
    check(setrlimit(resource, &bounds) == 0, "setrlimit");
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    check(mkfifo("pipe", 0600) == 0, "mkfifo");
    int fd = open("oversized", O_CREAT | O_EXCL | O_WRONLY, 0600);
    check(fd >= 0 && ftruncate(fd, 256*1024*1024 + 1) == 0, "oversized");
    check(close(fd) == 0, "close oversized");
    fd = open("sparse", O_CREAT | O_EXCL | O_WRONLY, 0600);
    const off_t start = ((off_t)1 << 32) + 5;
    const unsigned char first[] = {11, 99, 123, 22}, last[] = {241, 17, 81, 201};
    check(fd >= 0 && pwrite(fd, first, 4, start) == 4, "first pixel");
    check(pwrite(fd, last, 4, start + 256*256*4 - 4) == 4, "last pixel");
    check(close(fd) == 0, "close sparse");
    limit(RLIMIT_AS, 128*1024*1024);
    limit(RLIMIT_NOFILE, 32);
    limit(RLIMIT_CORE, 0);
    execl(argv[1], argv[1], (char *)NULL);
    perror(argv[1]);
    return 1;
}
