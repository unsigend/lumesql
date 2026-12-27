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

/* Unit tests for <file.h>. Spec:
 * docs/src/content/docs/internals/os-interface.md. */

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <file.h>
#include <lumesql/error.h>
#include <utest.h>

/* One temporary directory for the suite. Cases share db_path and start with
 * fresh(), so a failed case leaves nothing behind for the next one. */
static char dir[512];
static char db_path[600];

static void setup(void)
{
    const char *tmp = getenv("TMPDIR");

    snprintf(dir, sizeof(dir), "%s/lumesql_XXXXXX", tmp ? tmp : "/tmp");
    if (!mkdtemp(dir)) {
        perror("mkdtemp");
        exit(EXIT_FAILURE);
    }
    snprintf(db_path, sizeof(db_path), "%s/test.db", dir);
}

static void teardown(void)
{
    unlink(db_path);
    rmdir(dir);
}

/* Open db_path as a new, empty file. */
static int fresh(struct lumesql_file *file)
{
    unlink(db_path);
    return lumesql_file_open(file, db_path);
}

/* True if the file is exactly size bytes long. */
static bool has_size(const struct lumesql_file *file, uint64_t size)
{
    uint64_t actual = UINT64_MAX;

    return lumesql_file_size(file, &actual) == 0 && actual == size;
}

/* True if the file holds exactly these bytes at offset. */
static bool holds(const struct lumesql_file *file, const void *want,
                  size_t size, uint64_t offset)
{
    char buf[64];

    memset(buf, '?', sizeof(buf));
    return size <= sizeof(buf) &&
           lumesql_file_read(file, buf, size, offset) == 0 &&
           memcmp(buf, want, size) == 0;
}

UTEST_CASE(lumesql_file_open)
{
    struct lumesql_file file;

    /* Creates a missing file. */
    EXPECT_EQ_INT(fresh(&file), 0);
    EXPECT_GE_INT(file.fd, 0);
    EXPECT_EQ_INT(access(db_path, F_OK), 0);
    EXPECT_TRUE(has_size(&file, 0));

    /* Not inherited by a program started with exec. */
    EXPECT_TRUE(fcntl(file.fd, F_GETFD) & FD_CLOEXEC);

    /* Keeps the content of an existing one. */
    EXPECT_EQ_INT(lumesql_file_write(&file, "hello", 5, 0), 0);
    lumesql_file_close(&file);
    EXPECT_EQ_INT(lumesql_file_open(&file, db_path), 0);
    EXPECT_TRUE(has_size(&file, 5));
    EXPECT_TRUE(holds(&file, "hello", 5, 0));
    lumesql_file_close(&file);
}

UTEST_CASE(open_errors)
{
    struct lumesql_file file = {.fd = 0};
    char path[700];

    snprintf(path, sizeof(path), "%s/missing/test.db", dir);
    EXPECT_EQ_INT(lumesql_file_open(&file, path), -ENOENT);
    EXPECT_EQ_INT(file.fd, -1);
    lumesql_file_close(&file); /* harmless */

    file.fd = 0;
    EXPECT_EQ_INT(lumesql_file_open(&file, dir), -EISDIR);
    EXPECT_EQ_INT(file.fd, -1);

    /* Root may open anything. */
    if (geteuid() != 0) {
        EXPECT_EQ_INT(fresh(&file), 0);
        lumesql_file_close(&file);
        EXPECT_EQ_INT(chmod(db_path, 0), 0);
        EXPECT_EQ_INT(lumesql_file_open(&file, db_path), -EACCES);
        EXPECT_EQ_INT(file.fd, -1);
    }
}

UTEST_CASE(lumesql_file_close)
{
    struct lumesql_file file;
    struct stat before, after;
    int fd;

    EXPECT_EQ_INT(fresh(&file), 0);
    fd = file.fd;
    EXPECT_EQ_INT(fstat(fd, &before), 0);
    lumesql_file_close(&file);
    EXPECT_EQ_INT(file.fd, -1);

    /* Another suite's thread may have reused the number for its own file. */
    EXPECT_TRUE(fstat(fd, &after) != 0 || after.st_ino != before.st_ino ||
                after.st_dev != before.st_dev);

    lumesql_file_close(&file); /* closing twice is harmless */
    EXPECT_EQ_INT(file.fd, -1);
}

UTEST_CASE(closed_file)
{
    struct lumesql_file file;
    uint64_t size = 42;
    char c = 'x';

    EXPECT_EQ_INT(fresh(&file), 0);
    lumesql_file_close(&file);

    EXPECT_EQ_INT(lumesql_file_read(&file, &c, 1, 0), -EBADF);
    EXPECT_EQ_INT(lumesql_file_write(&file, &c, 1, 0), -EBADF);
    EXPECT_EQ_INT(lumesql_file_sync(&file), -EBADF);
    EXPECT_EQ_INT(lumesql_file_size(&file, &size), -EBADF);
    EXPECT_EQ_UINT(size, 42); /* unchanged */
}

UTEST_CASE(lumesql_file_read)
{
    struct lumesql_file file;
    char buf[8];

    EXPECT_EQ_INT(fresh(&file), 0);
    EXPECT_EQ_INT(lumesql_file_write(&file, "hello world", 11, 0), 0);
    EXPECT_TRUE(holds(&file, "hello world", 11, 0));
    EXPECT_TRUE(holds(&file, "world", 5, 6)); /* up to the last byte */

    /* Writes only size bytes of the buffer. */
    memset(buf, '#', sizeof(buf));
    EXPECT_EQ_INT(lumesql_file_read(&file, buf, 5, 0), 0);
    EXPECT_EQ_INT(memcmp(buf, "hello###", 8), 0);
    lumesql_file_close(&file);
}

UTEST_CASE(short_read)
{
    struct lumesql_file file;
    char buf[8];

    EXPECT_EQ_INT(fresh(&file), 0);
    /* Empty file. */
    EXPECT_EQ_INT(lumesql_file_read(&file, buf, 1, 0), -LUMESQL_ESHORTREAD);

    EXPECT_EQ_INT(lumesql_file_write(&file, "hello", 5, 0), 0);
    /* Across the end, at the end, past the end. */
    EXPECT_EQ_INT(lumesql_file_read(&file, buf, 8, 0), -LUMESQL_ESHORTREAD);
    EXPECT_EQ_INT(lumesql_file_read(&file, buf, 1, 5), -LUMESQL_ESHORTREAD);
    EXPECT_EQ_INT(lumesql_file_read(&file, buf, 1, 99), -LUMESQL_ESHORTREAD);
    lumesql_file_close(&file);
}

UTEST_CASE(lumesql_file_write)
{
    struct lumesql_file file;

    EXPECT_EQ_INT(fresh(&file), 0);
    EXPECT_EQ_INT(lumesql_file_write(&file, "aaaaaaaa", 8, 0), 0);

    /* Changes only its range. */
    EXPECT_EQ_INT(lumesql_file_write(&file, "bb", 2, 3), 0);
    EXPECT_TRUE(has_size(&file, 8));
    EXPECT_TRUE(holds(&file, "aaabbaaa", 8, 0));

    /* Past the end: the gap reads as zeros. */
    EXPECT_EQ_INT(lumesql_file_write(&file, "x", 1, 12), 0);
    EXPECT_TRUE(has_size(&file, 13));
    EXPECT_TRUE(holds(&file, "aaabbaaa\0\0\0\0x", 13, 0));
    lumesql_file_close(&file);
}

/* With a file size limit, the system writes up to the limit and reports the
 * short count. Only the next call fails. Runs in a child: the limit is per
 * process. */
UTEST_CASE(short_write)
{
    struct lumesql_file file;
    int status = 0;
    pid_t pid;

    EXPECT_EQ_INT(fresh(&file), 0);
    pid = fork();
    if (pid == 0) {
        struct rlimit limit = {.rlim_cur = 10, .rlim_max = 10};

        signal(SIGXFSZ, SIG_IGN);
        if (setrlimit(RLIMIT_FSIZE, &limit) != 0)
            _exit(2);
        _exit(lumesql_file_write(&file, "0123456789abcdef", 16, 0) != -EFBIG);
    }
    EXPECT_GT_INT(pid, 0);
    EXPECT_EQ_INT(waitpid(pid, &status, 0), pid);
    EXPECT_TRUE(WIFEXITED(status));
    EXPECT_EQ_INT(WEXITSTATUS(status), 0);
    EXPECT_TRUE(has_size(&file, 10));
    EXPECT_TRUE(holds(&file, "0123456789", 10, 0));
    lumesql_file_close(&file);
}

UTEST_CASE(large_buffer)
{
    enum { SIZE = 3 * 1024 * 1024 + 7 };
    struct lumesql_file file;
    unsigned char *in = malloc(SIZE), *out = calloc(1, SIZE);
    bool same = false;
    int err = -1;

    if (in && out) {
        for (size_t i = 0; i < SIZE; i++)
            in[i] = (unsigned char)(i * 31 + i / 256);
        err = fresh(&file);
        if (err == 0) {
            err = lumesql_file_write(&file, in, SIZE, 5);
            if (err == 0)
                err = lumesql_file_read(&file, out, SIZE, 5);
            same = memcmp(in, out, SIZE) == 0;
            lumesql_file_close(&file);
        }
    }
    free(in);
    free(out);
    EXPECT_EQ_INT(err, 0);
    EXPECT_TRUE(same);
}

UTEST_CASE(empty_buffer)
{
    struct lumesql_file file;

    EXPECT_EQ_INT(fresh(&file), 0);
    EXPECT_EQ_INT(lumesql_file_read(&file, NULL, 0, 0), 0);
    EXPECT_EQ_INT(lumesql_file_read(&file, NULL, 0, 100), 0);
    EXPECT_EQ_INT(lumesql_file_write(&file, NULL, 0, 100), 0);
    EXPECT_TRUE(has_size(&file, 0));
    lumesql_file_close(&file);
}

/* The file is sparse: it takes almost no disk space. */
UTEST_CASE(offset_above_4_gib)
{
    const uint64_t offset = UINT64_C(5) << 30;
    struct lumesql_file file;

    EXPECT_EQ_INT(fresh(&file), 0);
    EXPECT_EQ_INT(lumesql_file_write(&file, "far", 3, offset), 0);
    EXPECT_TRUE(has_size(&file, offset + 3));
    EXPECT_TRUE(holds(&file, "far", 3, offset));
    lumesql_file_close(&file);
}

/* Surviving a power failure cannot be tested here. */
UTEST_CASE(lumesql_file_sync)
{
    struct lumesql_file file;

    EXPECT_EQ_INT(fresh(&file), 0);
    EXPECT_EQ_INT(lumesql_file_sync(&file), 0); /* nothing written */
    EXPECT_EQ_INT(lumesql_file_write(&file, "saved", 5, 0), 0);
    EXPECT_EQ_INT(lumesql_file_sync(&file), 0);
    lumesql_file_close(&file);

    EXPECT_EQ_INT(lumesql_file_open(&file, db_path), 0);
    EXPECT_TRUE(has_size(&file, 5));
    EXPECT_TRUE(holds(&file, "saved", 5, 0));
    lumesql_file_close(&file);
}

UTEST_SUITE(file)
{
    setup();
    UTEST_RUNCASE(lumesql_file_open);
    UTEST_RUNCASE(open_errors);
    UTEST_RUNCASE(lumesql_file_close);
    UTEST_RUNCASE(closed_file);
    UTEST_RUNCASE(lumesql_file_read);
    UTEST_RUNCASE(short_read);
    UTEST_RUNCASE(lumesql_file_write);
    UTEST_RUNCASE(short_write);
    UTEST_RUNCASE(large_buffer);
    UTEST_RUNCASE(empty_buffer);
    UTEST_RUNCASE(offset_above_4_gib);
    UTEST_RUNCASE(lumesql_file_sync);
    teardown();
}
