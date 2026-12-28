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

/* Unit tests for <pcache.h>. Spec:
 * docs/src/content/docs/internals/page-cache.md. */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <pcache.h>
#include <utest.h>

/* True if the page is clean and all its bytes are zero. */
static bool is_blank(const struct lumesql_page *page)
{
    for (size_t i = 0; i < LUMESQL_PAGE_SIZE; i++) {
        if (page->data[i] != 0)
            return false;
    }

    return !page->dirty;
}

/* Number of dirty pages the walk returns, or -1 if it returns a clean one or
 * more than max pages. */
static int count_dirty(const struct lumesql_pcache *cache, int max)
{
    struct lumesql_page *page = NULL;
    int n = 0;

    while ((page = lumesql_pcache_next_dirty(cache, page)) != NULL) {
        if (!page->dirty || ++n > max)
            return -1;
    }

    return n;
}

UTEST_CASE(lumesql_pcache_init)
{
    struct lumesql_pcache cache;

    /* Does not depend on what the memory held before. */
    memset(&cache, 0xff, sizeof(cache));
    EXPECT_EQ_INT(lumesql_pcache_init(&cache), 0);
    EXPECT_NULL(lumesql_pcache_find(&cache, 0));
    EXPECT_NULL(lumesql_pcache_find(&cache, 1));
    EXPECT_NULL(lumesql_pcache_next_dirty(&cache, NULL));
    lumesql_pcache_free(&cache);
}

/* Leaks are reported by ASan on Linux. */
UTEST_CASE(lumesql_pcache_free)
{
    struct lumesql_pcache cache;
    struct lumesql_page *page = NULL;

    /* Releases every page, dirty ones too. */
    EXPECT_EQ_INT(lumesql_pcache_init(&cache), 0);
    for (uint32_t pgno = 0; pgno < 10; pgno++) {
        EXPECT_EQ_INT(lumesql_pcache_add(&cache, pgno, &page), 0);
        page->dirty = pgno % 2 == 0;
    }
    lumesql_pcache_free(&cache);

    /* Can be set up again, and starts empty. */
    EXPECT_EQ_INT(lumesql_pcache_init(&cache), 0);
    EXPECT_NULL(lumesql_pcache_find(&cache, 1));
    lumesql_pcache_free(&cache);
}

UTEST_CASE(lumesql_pcache_find)
{
    struct lumesql_pcache cache;
    struct lumesql_page *one = NULL, *two = NULL;

    EXPECT_EQ_INT(lumesql_pcache_init(&cache), 0);
    EXPECT_EQ_INT(lumesql_pcache_add(&cache, 1, &one), 0);
    EXPECT_EQ_INT(lumesql_pcache_add(&cache, 2, &two), 0);

    /* Every caller gets the same page. */
    EXPECT_EQ_PTR(lumesql_pcache_find(&cache, 1), one);
    EXPECT_EQ_PTR(lumesql_pcache_find(&cache, 1), one);
    EXPECT_EQ_PTR(lumesql_pcache_find(&cache, 2), two);
    EXPECT_NULL(lumesql_pcache_find(&cache, 3));
    lumesql_pcache_free(&cache);
}

UTEST_CASE(lumesql_pcache_add)
{
    struct lumesql_pcache cache;
    struct lumesql_page *one = NULL, *two = NULL;

    EXPECT_EQ_INT(lumesql_pcache_init(&cache), 0);
    EXPECT_EQ_INT(lumesql_pcache_add(&cache, 1, &one), 0);
    EXPECT_NOTNULL(one);
    EXPECT_EQ_UINT(one->pgno, 1);
    EXPECT_TRUE(is_blank(one));

    /* Pages do not share bytes. */
    memset(one->data, 0xab, LUMESQL_PAGE_SIZE);
    EXPECT_EQ_INT(lumesql_pcache_add(&cache, 2, &two), 0);
    EXPECT_NE_PTR(two, one);
    EXPECT_EQ_UINT(two->pgno, 2);
    EXPECT_TRUE(is_blank(two));
    lumesql_pcache_free(&cache);
}

UTEST_CASE(add_existing)
{
    struct lumesql_pcache cache;
    struct lumesql_page *page = NULL, *other = NULL;

    EXPECT_EQ_INT(lumesql_pcache_init(&cache), 0);
    EXPECT_EQ_INT(lumesql_pcache_add(&cache, 7, &page), 0);
    page->data[0] = 42;
    page->dirty = true;

    EXPECT_EQ_INT(lumesql_pcache_add(&cache, 7, &other), -EEXIST);
    EXPECT_NULL(other); /* unchanged */
    EXPECT_EQ_PTR(lumesql_pcache_find(&cache, 7), page);
    EXPECT_EQ_UINT(page->data[0], 42);
    EXPECT_TRUE(page->dirty);
    lumesql_pcache_free(&cache);
}

/* All 32 bits of the number count. */
UTEST_CASE(page_number_range)
{
    static const uint32_t pgnos[] = {0,          1,          0x100,
                                     0x10000,    0x10001,    0x1000000,
                                     0x80000000, 0x80000001, UINT32_MAX};
    enum { N = sizeof(pgnos) / sizeof(pgnos[0]) };
    struct lumesql_pcache cache;
    struct lumesql_page *pages[N] = {NULL};

    EXPECT_EQ_INT(lumesql_pcache_init(&cache), 0);
    for (size_t i = 0; i < N; i++)
        EXPECT_EQ_INT(lumesql_pcache_add(&cache, pgnos[i], &pages[i]), 0);
    for (size_t i = 0; i < N; i++) {
        EXPECT_EQ_UINT(pages[i]->pgno, pgnos[i]);
        EXPECT_EQ_PTR(lumesql_pcache_find(&cache, pgnos[i]), pages[i]);
    }
    lumesql_pcache_free(&cache);
}

/* Pages stay where they are, with their content, while the cache grows. */
UTEST_CASE(stable_address)
{
    enum { N = 2000 };
    static struct lumesql_page *pages[N];
    struct lumesql_pcache cache;

    EXPECT_EQ_INT(lumesql_pcache_init(&cache), 0);
    for (uint32_t i = 0; i < N; i++) {
        EXPECT_EQ_INT(lumesql_pcache_add(&cache, i, &pages[i]), 0);
        memcpy(pages[i]->data, &i, sizeof(i));
    }
    for (uint32_t i = 0; i < N; i++) {
        EXPECT_EQ_PTR(lumesql_pcache_find(&cache, i), pages[i]);
        EXPECT_EQ_UINT(pages[i]->pgno, i);
        EXPECT_EQ_INT(memcmp(pages[i]->data, &i, sizeof(i)), 0);
    }
    lumesql_pcache_free(&cache);
}

UTEST_CASE(lumesql_pcache_del)
{
    struct lumesql_pcache cache;
    struct lumesql_page *one = NULL, *two = NULL;

    EXPECT_EQ_INT(lumesql_pcache_init(&cache), 0);
    EXPECT_EQ_INT(lumesql_pcache_add(&cache, 1, &one), 0);
    EXPECT_EQ_INT(lumesql_pcache_add(&cache, 2, &two), 0);
    memset(one->data, 0xab, LUMESQL_PAGE_SIZE);
    one->dirty = true;

    /* Removes only that page, even a dirty one. */
    lumesql_pcache_del(&cache, one);
    EXPECT_NULL(lumesql_pcache_find(&cache, 1));
    EXPECT_EQ_PTR(lumesql_pcache_find(&cache, 2), two);
    EXPECT_NULL(lumesql_pcache_next_dirty(&cache, NULL));

    /* The number can be used again, for a blank page. */
    EXPECT_EQ_INT(lumesql_pcache_add(&cache, 1, &one), 0);
    EXPECT_TRUE(is_blank(one));
    EXPECT_EQ_PTR(lumesql_pcache_find(&cache, 1), one);
    lumesql_pcache_free(&cache);
}

UTEST_CASE(lumesql_pcache_next_dirty)
{
    enum { N = 100 };
    struct lumesql_pcache cache;
    struct lumesql_page *page = NULL;
    bool seen[N] = {false};

    EXPECT_EQ_INT(lumesql_pcache_init(&cache), 0);
    for (uint32_t pgno = 0; pgno < N; pgno++)
        EXPECT_EQ_INT(lumesql_pcache_add(&cache, pgno, &page), 0);
    EXPECT_EQ_INT(count_dirty(&cache, N), 0);

    /* One dirty page. */
    lumesql_pcache_find(&cache, 42)->dirty = true;
    page = lumesql_pcache_next_dirty(&cache, NULL);
    EXPECT_NOTNULL(page);
    EXPECT_EQ_UINT(page->pgno, 42);
    EXPECT_NULL(lumesql_pcache_next_dirty(&cache, page));

    /* Every third page: each is returned once, in any order. */
    for (uint32_t pgno = 0; pgno < N; pgno++)
        lumesql_pcache_find(&cache, pgno)->dirty = pgno % 3 == 0;
    EXPECT_EQ_INT(count_dirty(&cache, N), 34);
    page = NULL;
    while ((page = lumesql_pcache_next_dirty(&cache, page)) != NULL) {
        EXPECT_LT_UINT(page->pgno, N);
        EXPECT_FALSE(seen[page->pgno]);
        seen[page->pgno] = true;
    }
    for (uint32_t pgno = 0; pgno < N; pgno++)
        EXPECT_EQ_INT(seen[pgno], pgno % 3 == 0);
    lumesql_pcache_free(&cache);
}

/* A flush clears the flags during the walk. */
UTEST_CASE(clear_while_walking)
{
    enum { N = 100 };
    struct lumesql_pcache cache;
    struct lumesql_page *page = NULL;
    int n = 0;

    EXPECT_EQ_INT(lumesql_pcache_init(&cache), 0);
    for (uint32_t pgno = 0; pgno < N; pgno++) {
        EXPECT_EQ_INT(lumesql_pcache_add(&cache, pgno, &page), 0);
        page->dirty = true;
    }

    page = NULL;
    while ((page = lumesql_pcache_next_dirty(&cache, page)) != NULL) {
        page->dirty = false;
        n++;
    }
    EXPECT_EQ_INT(n, N);
    EXPECT_EQ_INT(count_dirty(&cache, N), 0);
    lumesql_pcache_free(&cache);
}

UTEST_SUITE(pcache)
{
    UTEST_RUNCASE(lumesql_pcache_init);
    UTEST_RUNCASE(lumesql_pcache_free);
    UTEST_RUNCASE(lumesql_pcache_find);
    UTEST_RUNCASE(lumesql_pcache_add);
    UTEST_RUNCASE(add_existing);
    UTEST_RUNCASE(page_number_range);
    UTEST_RUNCASE(stable_address);
    UTEST_RUNCASE(lumesql_pcache_del);
    UTEST_RUNCASE(lumesql_pcache_next_dirty);
    UTEST_RUNCASE(clear_while_walking);
}
