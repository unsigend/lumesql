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

#include <stdint.h>
#include <string.h>

#include <byteorder.h>
#include <file.h>
#include <lumesql/error.h>
#include <pager.h>
#include <pcache.h>

#define CACHE_MAX 500

#define MAGIC "lumesql\0"
#define MAGIC_LEN 8
#define FORMAT 1

#define FORMAT_OFFSET MAGIC_LEN
#define PAGESIZE_OFFSET (FORMAT_OFFSET + sizeof(uint32_t))
#define NPAGE_OFFSET (PAGESIZE_OFFSET + sizeof(uint32_t))

/* In 64 bits: a 32-bit product wraps at 4 GiB. */
static uint64_t page_offset(uint32_t pgno)
{
    return (uint64_t)pgno * LUMESQL_PAGE_SIZE;
}

static int read_header(struct lumesql_pager *pager, uint64_t filesz,
                       const uint8_t *buf)
{
    uint32_t page_count;

    if (memcmp(buf, MAGIC, MAGIC_LEN) != 0)
        return -LUMESQL_ENOTDB;
    if (lumesql_read_u32(buf + FORMAT_OFFSET) != FORMAT)
        return -LUMESQL_ENOTDB;
    if (lumesql_read_u32(buf + PAGESIZE_OFFSET) != LUMESQL_PAGE_SIZE)
        return -LUMESQL_ENOTDB;

    page_count = lumesql_read_u32(buf + NPAGE_OFFSET);
    if (page_count == 0 || filesz < page_offset(page_count))
        return -LUMESQL_ECORRUPT;

    pager->npages = page_count;
    return 0;
}

static int write_header(struct lumesql_pager *pager)
{
    int err;
    uint8_t buf[LUMESQL_PAGE_SIZE];

    memset(buf, 0, LUMESQL_PAGE_SIZE);

    memcpy(buf, MAGIC, MAGIC_LEN);
    lumesql_write_u32(buf + FORMAT_OFFSET, FORMAT);
    lumesql_write_u32(buf + PAGESIZE_OFFSET, LUMESQL_PAGE_SIZE);
    lumesql_write_u32(buf + NPAGE_OFFSET, pager->npages);

    if ((err = lumesql_file_write(&pager->file, buf, LUMESQL_PAGE_SIZE, 0)))
        return err;
    return 0;
}

int lumesql_pager_open(struct lumesql_pager *pager, const char *path)
{
    int err;
    uint64_t filesz;
    uint8_t buf[LUMESQL_PAGE_SIZE];

    if ((err = lumesql_pcache_init(&pager->cache, CACHE_MAX)))
        return err;

    if ((err = lumesql_file_open(&pager->file, path)))
        goto fail_cache;

    if ((err = lumesql_file_size(&pager->file, &filesz)))
        goto fail_file;

    if (filesz == 0) /* new database file */
    {
        pager->npages = 1;
        return 0;
    }

    if (filesz < LUMESQL_PAGE_SIZE) {
        err = -LUMESQL_ENOTDB;
        goto fail_file;
    }

    if ((err = lumesql_file_read(&pager->file, buf, LUMESQL_PAGE_SIZE, 0)))
        goto fail_file;

    if ((err = read_header(pager, filesz, buf)))
        goto fail_file;

    return 0;

fail_file:
    lumesql_file_close(&pager->file);
fail_cache:
    lumesql_pcache_free(&pager->cache);
    return err;
}

void lumesql_pager_close(struct lumesql_pager *pager)
{
    if (!pager)
        return;

    lumesql_pcache_free(&pager->cache);
    lumesql_file_close(&pager->file);
}

int lumesql_pager_get(struct lumesql_pager *pager, uint32_t pgno,
                      struct lumesql_page **page)
{
    struct lumesql_page *p;
    int err;

    if (pgno == 0 || pgno >= pager->npages)
        return -LUMESQL_ECORRUPT;

    p = lumesql_pcache_find(&pager->cache, pgno);

    if (p) /* cache hit */
    {
        *page = p;
        return 0;
    } else /* cache miss */
    {
        if ((err = lumesql_pcache_add(&pager->cache, pgno, &p)))
            return err;

        if ((err = lumesql_file_read(&pager->file, p->data, LUMESQL_PAGE_SIZE,
                                     page_offset(pgno)))) {
            lumesql_pcache_del(&pager->cache, p);
            return err;
        }

        *page = p;
        return 0;
    }
}

int lumesql_pager_alloc(struct lumesql_pager *pager, struct lumesql_page **page)
{
    int err;
    struct lumesql_page *p;

    if (pager->npages == UINT32_MAX)
        return -LUMESQL_EFULL;

    if ((err = lumesql_pcache_add(&pager->cache, pager->npages, &p)))
        return err;

    p->dirty = true;
    pager->npages++;
    *page = p;

    return 0;
}

void lumesql_pager_release(struct lumesql_pager *pager,
                           struct lumesql_page *page)
{
    lumesql_pcache_release(&pager->cache, page);
}

int lumesql_pager_mark_dirty(struct lumesql_pager *pager,
                             struct lumesql_page *page)
{
    (void)pager;
    page->dirty = true;
    return 0;
}

int lumesql_pager_flush(struct lumesql_pager *pager)
{
    int err;
    struct lumesql_page *page;

    /* write dirty pages */
    for (page = lumesql_pcache_next_dirty(&pager->cache, NULL); page;
         page = lumesql_pcache_next_dirty(&pager->cache, page)) {
        if ((err =
                 lumesql_file_write(&pager->file, page->data, LUMESQL_PAGE_SIZE,
                                    page_offset(page->pgno))))
            return err;
    }

    /* write header */
    if ((err = write_header(pager)))
        return err;

    /* sync file */
    if ((err = lumesql_file_sync(&pager->file)))
        return err;

    /* clear dirty pages */
    for (page = lumesql_pcache_next_dirty(&pager->cache, NULL); page;
         page = lumesql_pcache_next_dirty(&pager->cache, page))
        lumesql_pcache_clean(&pager->cache, page);

    return 0;
}
