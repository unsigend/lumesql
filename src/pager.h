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

#ifndef LUMESQL_PAGER_H
#define LUMESQL_PAGER_H

#include <stdint.h>

#include <file.h>
#include <pcache.h>

/* A database file as numbered pages. Page 0 is the file header and belongs to
 * the pager, callers use pages from 1. get and alloc lend a page, release gives
 * it back. Only a flush writes to the file. */

struct lumesql_pager {
    struct lumesql_file file;
    struct lumesql_pcache cache;
    uint32_t npages; /* including page 0 */
};

extern int lumesql_pager_open(struct lumesql_pager *pager, const char *path);
extern void lumesql_pager_close(struct lumesql_pager *pager);

extern int lumesql_pager_get(struct lumesql_pager *pager, uint32_t pgno,
                             struct lumesql_page **page);
extern int lumesql_pager_alloc(struct lumesql_pager *pager,
                               struct lumesql_page **page);
extern void lumesql_pager_release(struct lumesql_pager *pager,
                                  struct lumesql_page *page);

extern int lumesql_pager_mark_dirty(struct lumesql_pager *pager,
                                    struct lumesql_page *page);
extern int lumesql_pager_flush(struct lumesql_pager *pager);

#endif /* LUMESQL_PAGER_H */
