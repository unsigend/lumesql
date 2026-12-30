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

/* Unit tests for <pager.h>. Spec: docs/src/content/docs/internals/pager.md. */

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <byteorder.h>
#include <file.h>
#include <lumesql/error.h>
#include <pager.h>
#include <utest.h>

#define PAGE LUMESQL_PAGE_SIZE

/* Pages the cache keeps. */
#define CACHE_MAX 500

/* One temporary directory for the suite. Every case starts with fresh() or
 * put_file(), so a failed case leaves nothing behind for the next one. */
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

/* Opens a new, empty database. */
static int fresh(struct lumesql_pager *pager)
{
    unlink(db_path);
    return lumesql_pager_open(pager, db_path);
}

/* Creates db_path with a header and a length of size bytes, without the pager.
 * Page n starts with the number n, for the first few pages. */
static bool put_file(const char *magic, uint32_t version, uint32_t page_size,
                     uint32_t npages, uint64_t size)
{
    struct lumesql_file file;
    uint8_t buf[PAGE] = {0};
    bool ok;

    memcpy(buf, magic, 8);
    lumesql_write_u32(buf + 8, version);
    lumesql_write_u32(buf + 12, page_size);
    lumesql_write_u32(buf + 16, npages);

    unlink(db_path);
    if (lumesql_file_open(&file, db_path) != 0)
        return false;
    ok = lumesql_file_write(&file, buf, PAGE, 0) == 0;
    memset(buf, 0, PAGE);
    for (uint32_t pgno = 1; pgno < npages && pgno < 4; pgno++) {
        lumesql_write_u32(buf, pgno);
        ok = ok && lumesql_file_write(&file, buf, PAGE, pgno * PAGE) == 0;
    }
    ok = ok && ftruncate(file.fd, (off_t)size) == 0;
    lumesql_file_close(&file);
    return ok;
}

/* Reads one page of db_path without the pager. */
static bool read_raw(uint32_t pgno, uint8_t *buf)
{
    struct lumesql_file file;
    bool ok;

    if (lumesql_file_open(&file, db_path) != 0)
        return false;
    ok = lumesql_file_read(&file, buf, PAGE, (uint64_t)pgno * PAGE) == 0;
    lumesql_file_close(&file);
    return ok;
}

static uint64_t raw_size(void)
{
    struct lumesql_file file;
    uint64_t size = UINT64_MAX;

    if (lumesql_file_open(&file, db_path) != 0)
        return size;
    lumesql_file_size(&file, &size);
    lumesql_file_close(&file);
    return size;
}

/* Adds a page that starts with value, and releases it. */
static int add_value(struct lumesql_pager *pager, uint32_t value)
{
    struct lumesql_page *page = NULL;
    int err;

    err = lumesql_pager_alloc(pager, &page);
    if (err)
        return err;

    lumesql_write_u32(page->data, value);
    lumesql_pager_release(pager, page);
    return 0;
}

/* True if page pgno can be read and starts with value. */
static bool has_value(struct lumesql_pager *pager, uint32_t pgno,
                      uint32_t value)
{
    struct lumesql_page *page = NULL;
    bool ok;

    if (lumesql_pager_get(pager, pgno, &page) != 0)
        return false;
    ok = page->pgno == pgno && lumesql_read_u32(page->data) == value;
    lumesql_pager_release(pager, page);
    return ok;
}

UTEST_CASE(lumesql_pager_open)
{
    struct lumesql_pager pager;

    /* A new database. Opening writes nothing. */
    EXPECT_EQ_INT(fresh(&pager), 0);
    EXPECT_EQ_UINT(pager.npages, 1);
    lumesql_pager_close(&pager);
    EXPECT_EQ_UINT(raw_size(), 0);

    /* An existing one. Bytes after the last page are ignored. */
    EXPECT_TRUE(put_file("lumesql", 1, PAGE, 3, 3 * PAGE + 100));
    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), 0);
    EXPECT_EQ_UINT(pager.npages, 3);
    EXPECT_TRUE(has_value(&pager, 1, 1));
    EXPECT_TRUE(has_value(&pager, 2, 2));
    lumesql_pager_close(&pager);
}

/* A failed open closes the file again. ASan reports leaks on Linux. */
UTEST_CASE(open_errors)
{
    struct lumesql_pager pager;
    char path[700];

    snprintf(path, sizeof(path), "%s/missing/test.db", dir);
    EXPECT_EQ_INT(lumesql_pager_open(&pager, path), -ENOENT);

    /* Not a lumesql database. */
    EXPECT_TRUE(put_file("SQLite f", 1, PAGE, 1, PAGE));
    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), -LUMESQL_ENOTDB);
    EXPECT_EQ_INT(pager.file.fd, -1);
    EXPECT_TRUE(put_file("lumesql", 2, PAGE, 1, PAGE));
    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), -LUMESQL_ENOTDB);
    EXPECT_EQ_INT(pager.file.fd, -1);
    EXPECT_TRUE(put_file("lumesql", 1, 8192, 1, PAGE));
    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), -LUMESQL_ENOTDB);
    EXPECT_EQ_INT(pager.file.fd, -1);
    EXPECT_TRUE(put_file("lumesql", 1, PAGE, 1, 10));
    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), -LUMESQL_ENOTDB);
    EXPECT_EQ_INT(pager.file.fd, -1);

    /* Damaged: no pages, or fewer than the header says. */
    EXPECT_TRUE(put_file("lumesql", 1, PAGE, 0, PAGE));
    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), -LUMESQL_ECORRUPT);
    EXPECT_EQ_INT(pager.file.fd, -1);
    EXPECT_TRUE(put_file("lumesql", 1, PAGE, 3, 3 * PAGE - 1));
    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), -LUMESQL_ECORRUPT);
    EXPECT_EQ_INT(pager.file.fd, -1);
    EXPECT_TRUE(put_file("lumesql", 1, PAGE, UINT32_MAX, PAGE));
    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), -LUMESQL_ECORRUPT);
    EXPECT_EQ_INT(pager.file.fd, -1);
}

UTEST_CASE(lumesql_pager_get)
{
    struct lumesql_pager pager;
    struct lumesql_page *one = NULL, *again = NULL;

    EXPECT_TRUE(put_file("lumesql", 1, PAGE, 3, 3 * PAGE));
    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), 0);
    EXPECT_EQ_INT(lumesql_pager_get(&pager, 1, &one), 0);
    EXPECT_NOTNULL(one);
    EXPECT_EQ_UINT(one->pgno, 1);
    EXPECT_FALSE(one->dirty);
    EXPECT_EQ_UINT(lumesql_read_u32(one->data), 1);

    /* Two users share the page. */
    EXPECT_EQ_INT(lumesql_pager_get(&pager, 1, &again), 0);
    EXPECT_EQ_PTR(again, one);
    EXPECT_EQ_UINT(one->refs, 2);
    lumesql_pager_release(&pager, again);
    EXPECT_EQ_UINT(one->refs, 1);
    lumesql_pager_release(&pager, one);
    lumesql_pager_close(&pager);
}

UTEST_CASE(get_out_of_range)
{
    struct lumesql_pager pager;
    struct lumesql_page *page = NULL;

    EXPECT_TRUE(put_file("lumesql", 1, PAGE, 3, 3 * PAGE));
    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), 0);
    EXPECT_EQ_INT(lumesql_pager_get(&pager, 0, &page), -LUMESQL_ECORRUPT);
    EXPECT_EQ_INT(lumesql_pager_get(&pager, 3, &page), -LUMESQL_ECORRUPT);
    EXPECT_EQ_INT(lumesql_pager_get(&pager, UINT32_MAX, &page),
                  -LUMESQL_ECORRUPT);
    EXPECT_NULL(page); /* unchanged */
    lumesql_pager_close(&pager);
}

/* A page that could not be read is not kept as a blank one. */
UTEST_CASE(get_read_error)
{
    struct lumesql_pager pager;
    struct lumesql_page *page = NULL;

    EXPECT_TRUE(put_file("lumesql", 1, PAGE, 3, 3 * PAGE));
    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), 0);
    EXPECT_EQ_INT(truncate(db_path, 2 * PAGE), 0);
    EXPECT_EQ_INT(lumesql_pager_get(&pager, 2, &page), -LUMESQL_ESHORTREAD);
    EXPECT_EQ_INT(lumesql_pager_get(&pager, 2, &page), -LUMESQL_ESHORTREAD);
    EXPECT_NULL(page); /* unchanged */
    lumesql_pager_close(&pager);
}

/* Offsets past 4 GiB. The file is sparse. */
UTEST_CASE(large_offset)
{
    const uint32_t pgno = 0x100001; /* in 32 bits: the offset of page 1 */
    struct lumesql_pager pager;
    struct lumesql_page *page = NULL;

    EXPECT_TRUE(
        put_file("lumesql", 1, PAGE, pgno + 1, ((uint64_t)pgno + 1) * PAGE));
    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), 0);
    EXPECT_TRUE(has_value(&pager, pgno, 0));
    EXPECT_EQ_INT(lumesql_pager_get(&pager, pgno, &page), 0);
    EXPECT_EQ_INT(lumesql_pager_mark_dirty(&pager, page), 0);
    lumesql_write_u32(page->data, 42);
    lumesql_pager_release(&pager, page);
    EXPECT_EQ_INT(lumesql_pager_flush(&pager), 0);
    lumesql_pager_close(&pager);

    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), 0);
    EXPECT_TRUE(has_value(&pager, pgno, 42));
    EXPECT_TRUE(has_value(&pager, 1, 1));
    lumesql_pager_close(&pager);
    unlink(db_path);
}

UTEST_CASE(lumesql_pager_alloc)
{
    static const uint8_t zero[PAGE];
    struct lumesql_pager pager;
    struct lumesql_page *one = NULL, *two = NULL;

    EXPECT_EQ_INT(fresh(&pager), 0);
    EXPECT_EQ_INT(lumesql_pager_alloc(&pager, &one), 0);
    EXPECT_NOTNULL(one);
    EXPECT_EQ_UINT(one->pgno, 1);
    EXPECT_TRUE(one->dirty);
    EXPECT_EQ_INT(memcmp(one->data, zero, PAGE), 0);
    EXPECT_EQ_INT(lumesql_pager_alloc(&pager, &two), 0);
    EXPECT_EQ_UINT(two->pgno, 2);
    EXPECT_EQ_UINT(pager.npages, 3);

    /* Can be read before it is in the file. */
    lumesql_write_u32(one->data, 7);
    lumesql_pager_release(&pager, one);
    lumesql_pager_release(&pager, two);
    EXPECT_TRUE(has_value(&pager, 1, 7));
    lumesql_pager_close(&pager);
}

UTEST_CASE(alloc_full)
{
    struct lumesql_pager pager;
    struct lumesql_page *page = NULL;

    EXPECT_EQ_INT(fresh(&pager), 0);
    pager.npages = UINT32_MAX;
    EXPECT_EQ_INT(lumesql_pager_alloc(&pager, &page), -LUMESQL_EFULL);
    EXPECT_NULL(page);
    EXPECT_EQ_UINT(pager.npages, UINT32_MAX);
    lumesql_pager_close(&pager);
}

UTEST_CASE(lumesql_pager_mark_dirty)
{
    struct lumesql_pager pager;
    struct lumesql_page *page = NULL;

    EXPECT_TRUE(put_file("lumesql", 1, PAGE, 3, 3 * PAGE));
    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), 0);
    EXPECT_EQ_INT(lumesql_pager_get(&pager, 2, &page), 0);
    EXPECT_EQ_INT(lumesql_pager_mark_dirty(&pager, page), 0);
    EXPECT_TRUE(page->dirty);
    EXPECT_EQ_INT(lumesql_pager_mark_dirty(&pager, page), 0); /* no effect */
    lumesql_write_u32(page->data, 99);
    lumesql_pager_release(&pager, page);
    EXPECT_EQ_INT(lumesql_pager_flush(&pager), 0);
    lumesql_pager_close(&pager);

    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), 0);
    EXPECT_TRUE(has_value(&pager, 1, 1));
    EXPECT_TRUE(has_value(&pager, 2, 99));
    lumesql_pager_close(&pager);
}

UTEST_CASE(lumesql_pager_flush)
{
    struct lumesql_pager pager;
    struct lumesql_page *page = NULL;
    uint8_t buf[PAGE], want[PAGE] = "lumesql";

    lumesql_write_u32(want + 8, 1);
    lumesql_write_u32(want + 12, PAGE);
    lumesql_write_u32(want + 16, 2);

    EXPECT_EQ_INT(fresh(&pager), 0);
    EXPECT_EQ_INT(lumesql_pager_alloc(&pager, &page), 0);
    memset(page->data, 0xab, PAGE);
    EXPECT_EQ_UINT(raw_size(), 0); /* only a flush writes */
    EXPECT_EQ_INT(lumesql_pager_flush(&pager), 0);

    /* The header is exact, reserved bytes are zero. */
    EXPECT_EQ_UINT(raw_size(), 2 * PAGE);
    EXPECT_TRUE(read_raw(0, buf));
    EXPECT_EQ_INT(memcmp(buf, want, PAGE), 0);
    EXPECT_TRUE(read_raw(1, buf));
    EXPECT_EQ_INT(memcmp(buf, page->data, PAGE), 0);

    /* The page is clean, and still borrowed. */
    EXPECT_FALSE(page->dirty);
    EXPECT_EQ_UINT(page->refs, 1);
    lumesql_pager_release(&pager, page);
    EXPECT_EQ_INT(lumesql_pager_flush(&pager), 0); /* nothing to do */
    lumesql_pager_close(&pager);
}

/* A new database can be flushed before it has pages. */
UTEST_CASE(flush_empty)
{
    struct lumesql_pager pager;

    EXPECT_EQ_INT(fresh(&pager), 0);
    EXPECT_EQ_INT(lumesql_pager_flush(&pager), 0);
    lumesql_pager_close(&pager);
    EXPECT_EQ_UINT(raw_size(), PAGE);
    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), 0);
    EXPECT_EQ_UINT(pager.npages, 1);
    lumesql_pager_close(&pager);
}

/* After a failed flush the pages are still dirty, so it can be repeated. */
UTEST_CASE(flush_again_after_error)
{
    struct lumesql_pager pager;
    int fd, readonly;

    EXPECT_EQ_INT(fresh(&pager), 0);
    EXPECT_EQ_INT(add_value(&pager, 5), 0);

    fd = pager.file.fd;
    readonly = open(db_path, O_RDONLY);
    EXPECT_GE_INT(readonly, 0);
    pager.file.fd = readonly;
    EXPECT_EQ_INT(lumesql_pager_flush(&pager), -EBADF);
    pager.file.fd = fd;
    close(readonly);

    EXPECT_NOTNULL(lumesql_pcache_next_dirty(&pager.cache, NULL));
    EXPECT_EQ_INT(lumesql_pager_flush(&pager), 0);
    EXPECT_NULL(lumesql_pcache_next_dirty(&pager.cache, NULL));
    lumesql_pager_close(&pager);

    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), 0);
    EXPECT_TRUE(has_value(&pager, 1, 5));
    lumesql_pager_close(&pager);
}

/* Closing does not flush. */
UTEST_CASE(lumesql_pager_close)
{
    struct lumesql_pager pager;

    EXPECT_EQ_INT(fresh(&pager), 0);
    EXPECT_EQ_INT(add_value(&pager, 1), 0);
    EXPECT_EQ_INT(lumesql_pager_flush(&pager), 0);
    EXPECT_EQ_INT(add_value(&pager, 2), 0);
    lumesql_pager_close(&pager);

    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), 0);
    EXPECT_EQ_UINT(pager.npages, 2);
    EXPECT_TRUE(has_value(&pager, 1, 1));
    lumesql_pager_close(&pager);
}

/* More pages than the cache keeps: evicted ones are read again. */
UTEST_CASE(more_than_cache)
{
    enum { N = 3 * CACHE_MAX };
    struct lumesql_pager pager;

    EXPECT_EQ_INT(fresh(&pager), 0);
    for (uint32_t i = 1; i <= N; i++)
        EXPECT_EQ_INT(add_value(&pager, i * 10), 0);
    EXPECT_EQ_INT(lumesql_pager_flush(&pager), 0);
    lumesql_pager_close(&pager);

    EXPECT_EQ_INT(lumesql_pager_open(&pager, db_path), 0);

    for (int round = 0; round < 2; round++) {
        for (uint32_t i = 1; i <= N; i++)
            EXPECT_TRUE(has_value(&pager, i, i * 10));
        EXPECT_EQ_UINT(qds_chaintbl_size(&pager.cache.pages), CACHE_MAX);
    }
    lumesql_pager_close(&pager);
}

UTEST_SUITE(pager)
{
    setup();
    UTEST_RUNCASE(lumesql_pager_open);
    UTEST_RUNCASE(open_errors);
    UTEST_RUNCASE(lumesql_pager_get);
    UTEST_RUNCASE(get_out_of_range);
    UTEST_RUNCASE(get_read_error);
    UTEST_RUNCASE(large_offset);
    UTEST_RUNCASE(lumesql_pager_alloc);
    UTEST_RUNCASE(alloc_full);
    UTEST_RUNCASE(lumesql_pager_mark_dirty);
    UTEST_RUNCASE(lumesql_pager_flush);
    UTEST_RUNCASE(flush_empty);
    UTEST_RUNCASE(flush_again_after_error);
    UTEST_RUNCASE(lumesql_pager_close);
    UTEST_RUNCASE(more_than_cache);
    teardown();
}
