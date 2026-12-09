/**
 * @file    syscalls.c
 * @brief   newlib hooks so printf() goes out over the UART.
 *
 * There is no filesystem: the file calls below exist only so printf links
 * without newlib's "not implemented" warnings. _sbrk comes from nosys.specs.
 */
#include <errno.h>
#include <sys/stat.h>

#include "uart.h"

/* Prototypes for the newlib hooks, which no header declares. */
int _write(int fd, const char *buf, int len);
int _read(int fd, char *buf, int len);
int _close(int fd);
int _fstat(int fd, struct stat *st);
int _isatty(int fd);
int _lseek(int fd, int offset, int whence);

/** @brief newlib write hook: stdout and stderr go to LPUART1. */
int _write(int fd, const char *buf, int len)
{
    if (fd != 1 && fd != 2) {
        errno = EBADF;
        return -1;
    }
    uart_write(buf, (size_t)len);
    return len;
}

/** @brief No input yet: every read reports end of file. */
/* NOLINTNEXTLINE(readability-non-const-parameter): signature is fixed by newlib. */
int _read(int fd, char *buf, int len)
{
    (void)fd;
    (void)buf;
    (void)len;
    return 0;
}

int _close(int fd)
{
    (void)fd;
    errno = EBADF;
    return -1;
}

/** @brief Report every stream as a character device, so newlib line-buffers stdout. */
int _fstat(int fd, struct stat *st)
{
    (void)fd;
    st->st_mode = S_IFCHR;
    return 0;
}

int _isatty(int fd)
{
    (void)fd;
    return 1;
}

int _lseek(int fd, int offset, int whence)
{
    (void)fd;
    (void)offset;
    (void)whence;
    return 0;
}
