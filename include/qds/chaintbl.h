/* qds - A minimal, modern data structure library in C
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


#ifndef QDS_CHAINTBL_H
#define QDS_CHAINTBL_H

#include <stddef.h>
#include <stdint.h>

#include <qds/common.h>
#include <qds/macros.h>

/* A hash table with separate chaining that owns its keys and values. */

struct qds_chaintbl_ops {
    uint64_t (*hash)(const void *key, uint64_t seed);
    int (*eq)(const void *lhs, const void *rhs);
    void *(*key_dup)(const void *key);
    void (*key_free)(void *key);
    void *(*val_dup)(const void *val);
    void (*val_free)(void *val);
};

struct qds_chaintbl_node {
    struct qds_chaintbl_node *next;
    uint64_t hash;
    void *key;
    void *val;
};

struct qds_chaintbl {
    struct qds_chaintbl_node **buckets;
    size_t nbuckets;
    size_t len;
    uint64_t seed;
    const struct qds_chaintbl_ops *ops;
    const struct qds_allocator *allocator;
};

#define qds_chaintbl_size(tbl) ((tbl)->len)
#define qds_chaintbl_empty(tbl) ((tbl)->len == 0)
#define qds_chaintbl_bucket_count(tbl) ((tbl)->nbuckets)
#define qds_chaintbl_allocator(tbl) ((tbl)->allocator)
#define qds_chaintbl_key(node) ((const void *)(node)->key)
#define qds_chaintbl_val(node) ((node)->val)
#define qds_chaintbl_contains(tbl, key)                                        \
    (qds_chaintbl_find((tbl), (key)) != NULL)
#define qds_chaintbl_foreach(node, tbl)                                        \
    for ((node) = qds_chaintbl_begin(tbl); (node) != NULL;                     \
         (node) = qds_chaintbl_next((tbl), (node)))

QDS_API extern int qds_chaintbl_init(struct qds_chaintbl *tbl,
                                     const struct qds_chaintbl_ops *ops,
                                     uint64_t seed,
                                     const struct qds_allocator *allocator);
QDS_API extern void qds_chaintbl_free(struct qds_chaintbl *tbl);
QDS_API extern void qds_chaintbl_clear(struct qds_chaintbl *tbl);
QDS_API extern int qds_chaintbl_reserve(struct qds_chaintbl *tbl, size_t n);
QDS_API extern struct qds_chaintbl_node *
qds_chaintbl_begin(const struct qds_chaintbl *tbl);
QDS_API extern struct qds_chaintbl_node *
qds_chaintbl_next(const struct qds_chaintbl *tbl,
                  const struct qds_chaintbl_node *node);
QDS_API extern struct qds_chaintbl_node *
qds_chaintbl_find(const struct qds_chaintbl *tbl, const void *key);
QDS_API extern int qds_chaintbl_insert(struct qds_chaintbl *tbl, void *key,
                                       void *val);
QDS_API extern int qds_chaintbl_replace(struct qds_chaintbl *tbl,
                                        const void *key, void *val);
QDS_API extern void qds_chaintbl_del(struct qds_chaintbl *tbl,
                                     struct qds_chaintbl_node *node,
                                     void **store);
QDS_API extern int qds_chaintbl_del_key(struct qds_chaintbl *tbl,
                                        const void *key, void **store);
QDS_API extern size_t
qds_chaintbl_del_if(struct qds_chaintbl *tbl,
                    int (*pred)(const void *key, const void *val, void *ctx),
                    void *ctx);

#endif /* QDS_CHAINTBL_H */
