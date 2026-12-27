/* lumesql - A minimal SQL database engine in C
 * Copyright (C) 2026 - 2027 Yixiang Qiu. All rights reserved.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <file.h>
#include <lumesql/error.h>

int lumesql_file_open(struct lumesql_file *file, const char *path)
{
    do {
        file->fd = open(path, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    } while (file->fd == -1 && errno == EINTR);

    if (file->fd == -1)
        return -errno;

    return 0;
}

void lumesql_file_close(struct lumesql_file *file)
{
    if (file->fd == -1)
        return;

    close(file->fd);
    file->fd = -1;
}

int lumesql_file_read(const struct lumesql_file *file, void *buf, size_t size,
                      uint64_t offset)
{
    size_t total = 0;
    ssize_t n;

    while (total < size) {
        n = pread(file->fd, (char *)buf + total, size - total, offset + total);
        if (n == -1) {
            if (errno == EINTR)
                continue;
            return -errno;
        }

        if (n == 0)
            return -LUMESQL_ESHORTREAD;

        total += n;
    }

    return 0;
}

int lumesql_file_write(const struct lumesql_file *file, const void *buf,
                       size_t size, uint64_t offset)
{
    size_t total = 0;
    ssize_t n;

    while (total < size) {
        n = pwrite(file->fd, (const char *)buf + total, size - total,
                   offset + total);
        if (n == -1) {
            if (errno == EINTR)
                continue;
            return -errno;
        }

        total += n;
    }

    return 0;
}

int lumesql_file_sync(const struct lumesql_file *file)
{
    int err;

    do {
#ifdef __APPLE__
        err = fcntl(file->fd, F_FULLFSYNC, 0);
#else
        err = fsync(file->fd);
#endif /* __APPLE__ */
    } while (err == -1 && errno == EINTR);

    if (err == -1)
        return -errno;

    return 0;
}

int lumesql_file_size(const struct lumesql_file *file, uint64_t *size)
{
    struct stat st;

    if (fstat(file->fd, &st) == -1)
        return -errno;

    *size = st.st_size;

    return 0;
}
