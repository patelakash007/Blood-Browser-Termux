// Bionic API 28 + Termux compatibility shim for unmodified
// context-dot-dev/blood-browser cross-compiled for aarch64-linux-android28.
//
// Link flags:
//   -Wl,--wrap=open -Wl,--wrap=openat -Wl,--wrap=lstat -Wl,--wrap=fstatat
//   -Wl,--wrap=mkdir -Wl,--wrap=mkdirat -Wl,--wrap=unlink -Wl,--wrap=unlinkat
//   -Wl,--wrap=rmdir -Wl,--wrap=renameat -Wl,--wrap=readlink
//   -Wl,--wrap=faccessat
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <unistd.h>

extern int __real_open(const char *path, int flags, ...);
extern int __real_openat(int dirfd, const char *path, int flags, ...);
extern int __real_lstat(const char *path, struct stat *buf);
extern int __real_fstatat(int dirfd, const char *path, struct stat *buf, int flags);
extern int __real_mkdir(const char *path, mode_t mode);
extern int __real_mkdirat(int dirfd, const char *path, mode_t mode);
extern int __real_unlink(const char *path);
extern int __real_unlinkat(int dirfd, const char *path, int flags);
extern int __real_rmdir(const char *path);
extern int __real_renameat(int olddirfd, const char *oldpath, int newdirfd, const char *newpath);
extern ssize_t __real_readlink(const char *path, char *buf, size_t bufsiz);
extern int __real_faccessat(int dirfd, const char *path, int mode, int flags);

static const char *get_prefix(void) {
    const char *prefix = getenv("PREFIX");
    return (prefix && prefix[0] == '/') ? prefix : "/data/data/com.termux/files/usr";
}

static const char *get_tmpdir(void) {
    const char *tmp = getenv("TMPDIR");
    return (tmp && tmp[0] == '/') ? tmp : "/data/data/com.termux/files/usr/tmp";
}

// Joins base + mid + rest into buf, stripping trailing slashes from base.
// Returns NULL with errno = ENAMETOOLONG if the result does not fit in bufsz.
static const char *join3(const char *base, const char *mid, const char *rest,
                         char *buf, size_t bufsz) {
    size_t blen = strlen(base);
    while (blen > 1 && base[blen - 1] == '/') blen--;
    if (blen == 1 && base[0] == '/' && (mid[0] == '/' || (!mid[0] && rest[0] == '/'))) {
        blen = 0;
    }
    size_t mlen = strlen(mid);
    size_t rlen = strlen(rest);
    if (blen > bufsz || mlen > bufsz - blen || rlen >= bufsz - blen - mlen) {
        errno = ENAMETOOLONG;
        return NULL;
    }
    if (blen > 0) memcpy(buf, base, blen);
    if (mlen > 0) memcpy(buf + blen, mid, mlen);
    memcpy(buf + blen + mlen, rest, rlen + 1);
    return buf;
}

static int matches_prefix(const char *path, const char *match, size_t mlen) {
    return strncmp(path, match, mlen) == 0 && (path[mlen] == '\0' || path[mlen] == '/');
}

// Remap Linux-only paths to their Android/Termux equivalents:
//   - "/etc/resolv.conf"       -> $PREFIX/etc/resolv.conf
//   - "/etc/hosts"             -> $PREFIX/etc/hosts (fallback: /system/etc/hosts)
//   - "/etc/fonts[/...]"       -> $PREFIX/etc/fonts[/...]
//   - "/usr/share/fonts[/...]" -> /system/fonts[/...]
//   - "/usr/share/zoneinfo[/...]" -> $PREFIX/share/zoneinfo[/...]
//   - "/tmp[/...]"             -> $TMPDIR[/...]
// Returns NULL with errno = ENAMETOOLONG if the remapped path exceeds PATH_MAX.
static const char *remap_path(const char *path, char *buf, size_t bufsz) {
    if (!path) return path;

    if (strcmp(path, "/etc/resolv.conf") == 0) {
        return join3(get_prefix(), "/etc/resolv.conf", "", buf, bufsz);
    }
    if (strcmp(path, "/etc/hosts") == 0) {
        const char *mapped = join3(get_prefix(), "/etc/hosts", "", buf, bufsz);
        if (!mapped) return NULL;
        int saved_errno = errno;
        if (__real_faccessat(AT_FDCWD, mapped, F_OK, 0) == 0) {
            errno = saved_errno;
            return mapped;
        }
        errno = saved_errno;
        return "/system/etc/hosts";
    }
    if (matches_prefix(path, "/etc/fonts", 10)) {
        return join3(get_prefix(), "/etc/fonts", path + 10, buf, bufsz);
    }
    if (matches_prefix(path, "/usr/share/fonts", 16)) {
        return join3("/system/fonts", "", path + 16, buf, bufsz);
    }
    if (matches_prefix(path, "/usr/share/zoneinfo", 19)) {
        return join3(get_prefix(), "/share/zoneinfo", path + 19, buf, bufsz);
    }
    if (matches_prefix(path, "/tmp", 4)) {
        return join3(get_tmpdir(), "", path + 4, buf, bufsz);
    }
    return path;
}

static const char *remap_at(int dirfd, const char *path, char *buf, size_t bufsz) {
    return (dirfd == AT_FDCWD || (path && path[0] == '/'))
        ? remap_path(path, buf, bufsz)
        : path;
}

static int needs_mode(int flags) {
    return (flags & O_CREAT) != 0
#ifdef O_TMPFILE
        || (flags & O_TMPFILE) == O_TMPFILE
#endif
        ;
}

int __wrap_open(const char *path, int flags, ...) {
    mode_t mode = 0;
    int has_mode = needs_mode(flags);
    if (has_mode) {
        va_list ap;
        va_start(ap, flags);
        mode = (mode_t)va_arg(ap, int);
        va_end(ap);
    }
    char buf[PATH_MAX];
    const char *p = remap_path(path, buf, sizeof(buf));
    if (path && !p) return -1;
    int fd = has_mode ? __real_open(p, flags, mode) : __real_open(p, flags);
    if (fd < 0 && errno == EACCES && (flags & O_DIRECTORY) != 0 && (flags & O_ACCMODE) == O_RDONLY) {
        int saved_errno = errno;
        int path_flags = (flags & ~O_ACCMODE) | O_PATH;
        fd = __real_open(p, path_flags);
        if (fd < 0) errno = saved_errno;
    }
    return fd;
}

int __wrap_openat(int dirfd, const char *path, int flags, ...) {
    mode_t mode = 0;
    int has_mode = needs_mode(flags);
    if (has_mode) {
        va_list ap;
        va_start(ap, flags);
        mode = (mode_t)va_arg(ap, int);
        va_end(ap);
    }
    char buf[PATH_MAX];
    const char *p = remap_at(dirfd, path, buf, sizeof(buf));
    if (path && !p) return -1;
    int fd = has_mode ? __real_openat(dirfd, p, flags, mode) : __real_openat(dirfd, p, flags);
    if (fd < 0 && errno == EACCES && (flags & O_DIRECTORY) != 0 && (flags & O_ACCMODE) == O_RDONLY) {
        int saved_errno = errno;
        int path_flags = (flags & ~O_ACCMODE) | O_PATH;
        fd = __real_openat(dirfd, p, path_flags);
        if (fd < 0) errno = saved_errno;
    }
    return fd;
}

int __wrap_lstat(const char *path, struct stat *st) {
    char buf[PATH_MAX];
    const char *p = remap_path(path, buf, sizeof(buf));
    if (path && !p) return -1;
    return __real_lstat(p, st);
}

int __wrap_fstatat(int dirfd, const char *path, struct stat *st, int flags) {
    char buf[PATH_MAX];
    const char *p = remap_at(dirfd, path, buf, sizeof(buf));
    if (path && !p) return -1;
    return __real_fstatat(dirfd, p, st, flags);
}

int __wrap_mkdir(const char *path, mode_t mode) {
    char buf[PATH_MAX];
    const char *p = remap_path(path, buf, sizeof(buf));
    if (path && !p) return -1;
    return __real_mkdir(p, mode);
}

int __wrap_mkdirat(int dirfd, const char *path, mode_t mode) {
    char buf[PATH_MAX];
    const char *p = remap_at(dirfd, path, buf, sizeof(buf));
    if (path && !p) return -1;
    return __real_mkdirat(dirfd, p, mode);
}

int __wrap_unlink(const char *path) {
    char buf[PATH_MAX];
    const char *p = remap_path(path, buf, sizeof(buf));
    if (path && !p) return -1;
    return __real_unlink(p);
}

int __wrap_unlinkat(int dirfd, const char *path, int flags) {
    char buf[PATH_MAX];
    const char *p = remap_at(dirfd, path, buf, sizeof(buf));
    if (path && !p) return -1;
    return __real_unlinkat(dirfd, p, flags);
}

int __wrap_rmdir(const char *path) {
    char buf[PATH_MAX];
    const char *p = remap_path(path, buf, sizeof(buf));
    if (path && !p) return -1;
    return __real_rmdir(p);
}

int __wrap_renameat(int olddirfd, const char *oldpath, int newdirfd, const char *newpath) {
    char oldbuf[PATH_MAX];
    char newbuf[PATH_MAX];
    const char *oldp = remap_at(olddirfd, oldpath, oldbuf, sizeof(oldbuf));
    if (oldpath && !oldp) return -1;
    const char *newp = remap_at(newdirfd, newpath, newbuf, sizeof(newbuf));
    if (newpath && !newp) return -1;
    return __real_renameat(olddirfd, oldp, newdirfd, newp);
}

ssize_t __wrap_readlink(const char *path, char *outbuf, size_t bufsiz) {
    char buf[PATH_MAX];
    const char *p = remap_path(path, buf, sizeof(buf));
    if (path && !p) return -1;
    return __real_readlink(p, outbuf, bufsiz);
}

int __wrap_faccessat(int dirfd, const char *path, int mode, int flags) {
    char buf[PATH_MAX];
    const char *p = remap_at(dirfd, path, buf, sizeof(buf));
    if (path && !p) return -1;
    int rc = __real_faccessat(dirfd, p, mode, flags);
    if (rc != 0 && (errno == EINVAL || errno == EOPNOTSUPP || errno == ENOSYS)) {
        // Bionic's <linux/fcntl.h> defines AT_EACCESS as 0, so include glibc's
        // raw 0x200 bit when stripping unsupported flags while keeping other
        // flags (e.g. AT_EMPTY_PATH) intact.
        int eaccess_mask = AT_EACCESS | 0x200;
        int unsupported_mask = AT_EACCESS | AT_SYMLINK_NOFOLLOW | 0x200;
        if ((flags & eaccess_mask) != 0 && (flags & AT_SYMLINK_NOFOLLOW) != 0) {
            rc = __real_faccessat(dirfd, p, mode, flags & ~eaccess_mask);
            if (rc == 0 || (errno != EINVAL && errno != EOPNOTSUPP && errno != ENOSYS)) {
                return rc;
            }
        }
        // Final fallback intentionally drops AT_SYMLINK_NOFOLLOW on kernels/Bionic
        // that reject it (this follows symlinks, including dangling ones).
        if ((flags & unsupported_mask) != 0) {
            rc = __real_faccessat(dirfd, p, mode, flags & ~unsupported_mask);
        }
    }
    return rc;
}

#if !defined(__ANDROID_API__) || __ANDROID_API__ < 34
ssize_t copy_file_range(int fd_in, off64_t *off_in,
                        int fd_out, off64_t *off_out,
                        size_t len, unsigned int flags) {
#ifdef __NR_copy_file_range
    return syscall(__NR_copy_file_range, fd_in, off_in, fd_out, off_out, len, flags);
#else
    (void)fd_in;
    (void)off_in;
    (void)fd_out;
    (void)off_out;
    (void)len;
    (void)flags;
    errno = ENOSYS;
    return -1;
#endif
}
#endif

#if !defined(__ANDROID_API__) || __ANDROID_API__ < 29
int getloadavg(double loadavg[], int nelem) {
    (void)loadavg;
    (void)nelem;
    errno = ENOSYS;
    return -1;
}
#endif

// Bionic does not ship dlinfo(3); RTLD_DI_LINKMAP backs off if a future API adds it.
#if !defined(RTLD_DI_LINKMAP)
int dlinfo(void *handle, int request, void *info) {
    (void)handle;
    (void)request;
    (void)info;
    errno = ENOSYS;
    return -1;
}
#endif

#if !defined(__ANDROID_API__) || __ANDROID_API__ < 30
int memfd_create(const char *name, unsigned int flags) {
#ifdef __NR_memfd_create
    return (int)syscall(__NR_memfd_create, name, flags);
#else
    (void)name;
    (void)flags;
    errno = ENOSYS;
    return -1;
#endif
}
#endif
