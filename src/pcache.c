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
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <pcache.h>
#include <qds/chaintbl.h>
#include <qds/hash.h>

static uint64_t pcache_hash(const void *key, uint64_t seed)
{
    return qds_hash_u64(*(const uint32_t *)key, seed);
}

static int pcache_eq(const void *a, const void *b)
{
    return *(const uint32_t *)a == *(const uint32_t *)b;
}

static const struct qds_chaintbl_ops pcache_ops = {
    .hash = pcache_hash,
    .eq = pcache_eq,
    .key_dup = NULL,
    .key_free = NULL,
    .val_dup = NULL,
    .val_free = free,
};

/* Frees unused clean pages, oldest first, until the cache is within max. */
static void evict(struct lumesql_pcache *cache)
{
    struct lumesql_page *page, *tmp;

    qds_ilist_foreach_entry_reverse_safe(page, tmp, &cache->lru, lru)
    {
        if (qds_chaintbl_size(&cache->pages) <= cache->max)
            break;
        lumesql_pcache_del(cache, page);
    }
}

int lumesql_pcache_init(struct lumesql_pcache *cache, size_t max)
{
    cache->max = max;
    qds_ilist_init(&cache->lru);

    return qds_chaintbl_init(&cache->pages, &pcache_ops, 0, NULL);
}

void lumesql_pcache_free(struct lumesql_pcache *cache)
{
    qds_chaintbl_free(&cache->pages);
}

struct lumesql_page *lumesql_pcache_find(struct lumesql_pcache *cache,
                                         uint32_t pgno)
{
    struct qds_chaintbl_node *node;
    struct lumesql_page *page;

    node = qds_chaintbl_find(&cache->pages, &pgno);
    page = node ? node->val : NULL;
    if (!page)
        return NULL;

    page->refs++;
    qds_ilist_del(&page->lru);
    return page;
}

int lumesql_pcache_add(struct lumesql_pcache *cache, uint32_t pgno,
                       struct lumesql_page **page)
{
    struct lumesql_page *new_page;
    int err;

    new_page = malloc(sizeof(struct lumesql_page));
    if (new_page == NULL)
        return -ENOMEM;

    memset(new_page, 0, sizeof(struct lumesql_page));
    new_page->pgno = pgno;
    new_page->refs = 1;
    qds_ilist_node_init(&new_page->lru);

    err = qds_chaintbl_insert(&cache->pages, &new_page->pgno, new_page);
    if (err) {
        free(new_page);
        return err;
    }

    *page = new_page;
    evict(cache);

    return 0;
}

void lumesql_pcache_release(struct lumesql_pcache *cache,
                            struct lumesql_page *page)
{
    if (page->refs == 0)
        return;

    page->refs--;
    if (page->refs == 0 && !page->dirty)
        qds_ilist_push_front(&cache->lru, &page->lru);
}

void lumesql_pcache_clean(struct lumesql_pcache *cache,
                          struct lumesql_page *page)
{
    if (!page->dirty)
        return;

    page->dirty = false;
    if (page->refs == 0)
        qds_ilist_push_front(&cache->lru, &page->lru);
}

void lumesql_pcache_del(struct lumesql_pcache *cache, struct lumesql_page *page)
{
    qds_ilist_del(&page->lru);
    qds_chaintbl_del_key(&cache->pages, &page->pgno, NULL);
}

struct lumesql_page *
lumesql_pcache_next_dirty(const struct lumesql_pcache *cache,
                          const struct lumesql_page *prev)
{
    struct qds_chaintbl_node *node;
    struct lumesql_page *page;

    if (prev) {
        node = qds_chaintbl_find(&cache->pages, &prev->pgno);
        node = qds_chaintbl_next(&cache->pages, node);
    } else
        node = qds_chaintbl_begin(&cache->pages);

    while (node) {
        page = node->val;
        if (page->dirty)
            return page;
        node = qds_chaintbl_next(&cache->pages, node);
    }

    return NULL;
}
