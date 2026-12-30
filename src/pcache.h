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

#ifndef LUMESQL_PCACHE_H
#define LUMESQL_PCACHE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <qds/chaintbl.h>
#include <qds/ilist.h>

#define LUMESQL_PAGE_SIZE 4096

/* A page in memory. pgno must not change while the page is cached. Borrowers
 * set dirty, only lumesql_pcache_clean clears it. */

struct lumesql_page {
    uint32_t pgno;
    uint32_t refs; /* borrowers */
    bool dirty;
    struct qds_ilist_node lru; /* linked only if unused and clean */
    uint8_t data[LUMESQL_PAGE_SIZE];
};

/* The pages in memory, found by page number. Owns and evicts them, never does
 * I/O. find and add lend a page, release gives it back. */

struct lumesql_pcache {
    struct qds_chaintbl pages; /* &page->pgno to page */
    struct qds_ilist lru;      /* unused clean pages, newest first */
    size_t max;                /* pages to keep, a soft limit */
};

extern int lumesql_pcache_init(struct lumesql_pcache *cache, size_t max);
extern void lumesql_pcache_free(struct lumesql_pcache *cache);

extern struct lumesql_page *lumesql_pcache_find(struct lumesql_pcache *cache,
                                                uint32_t pgno);
extern int lumesql_pcache_add(struct lumesql_pcache *cache, uint32_t pgno,
                              struct lumesql_page **page);
extern void lumesql_pcache_release(struct lumesql_pcache *cache,
                                   struct lumesql_page *page);
extern void lumesql_pcache_clean(struct lumesql_pcache *cache,
                                 struct lumesql_page *page);
extern void lumesql_pcache_del(struct lumesql_pcache *cache,
                               struct lumesql_page *page);
extern struct lumesql_page *
lumesql_pcache_next_dirty(const struct lumesql_pcache *cache,
                          const struct lumesql_page *prev);

#endif /* LUMESQL_PCACHE_H */
