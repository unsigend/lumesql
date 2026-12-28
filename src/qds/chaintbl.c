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

#include <errno.h>
#include <string.h>

#include <qds/chaintbl.h>
#include <qds/common.h>
#include <qds/math.h>

/* Maximum load factor (len / nbuckets), as the ratio NUM / DEN. */
#define LOAD_FACTOR_NUM 1
#define LOAD_FACTOR_DEN 1

/* Bucket index of a hash. nbuckets must be a power of two. */
#define BUCKET_IDX(hash, nbuckets) ((size_t)((hash) & ((nbuckets) - 1)))

/* Whether inserting one more element requires a rehash. */
static inline int need_rehash(const struct qds_chaintbl *tbl)
{
    return (tbl->len + 1) * LOAD_FACTOR_DEN > tbl->nbuckets * LOAD_FACTOR_NUM;
}

static inline struct qds_chaintbl_node *
allocate_node(struct qds_chaintbl *tbl, void *key, void *val, uint64_t hash)
{
    struct qds_chaintbl_node *node;
    node = tbl->allocator->alloc(tbl->allocator->ctx, sizeof(*node));
    if (node == NULL)
        return NULL;

    node->hash = hash;

    /* clone the key if needed */
    if (tbl->ops->key_dup) {
        node->key = tbl->ops->key_dup(key);
        if (node->key == NULL) {
            tbl->allocator->free(tbl->allocator->ctx, node);
            return NULL;
        }
    } else
        node->key = key;

    /* clone the val if needed */
    if (tbl->ops->val_dup) {
        node->val = tbl->ops->val_dup(val);
        if (node->val == NULL) {
            if (tbl->ops->key_dup && tbl->ops->key_free)
                tbl->ops->key_free(node->key);
            tbl->allocator->free(tbl->allocator->ctx, node);
            return NULL;
        }
    } else
        node->val = val;

    return node;
}

/* Release an unlinked node. The value goes to store if it is not NULL. */
static void free_node(struct qds_chaintbl *tbl, struct qds_chaintbl_node *node,
                      void **store)
{
    if (store)
        *store = node->val;
    else if (tbl->ops->val_free)
        tbl->ops->val_free(node->val);

    if (tbl->ops->key_free)
        tbl->ops->key_free(node->key);
    tbl->allocator->free(tbl->allocator->ctx, node);
}

static struct qds_chaintbl_node *find(const struct qds_chaintbl *tbl,
                                      const void *key, uint64_t hash)
{
    size_t idx;
    struct qds_chaintbl_node *node;

    if (qds_chaintbl_empty(tbl))
        return NULL;

    idx = BUCKET_IDX(hash, tbl->nbuckets);
    for (node = tbl->buckets[idx]; node; node = node->next) {
        if (node->hash == hash && tbl->ops->eq(key, node->key))
            return node;
    }

    return NULL;
}

/* First node in the buckets from idx on, or NULL. */
static struct qds_chaintbl_node *first_from(const struct qds_chaintbl *tbl,
                                            size_t idx)
{
    for (; idx < tbl->nbuckets; idx++) {
        if (tbl->buckets[idx])
            return tbl->buckets[idx];
    }

    return NULL;
}

/* Move every node to a new array of new_nbuckets (a power of two) buckets. */
static int rehash(struct qds_chaintbl *tbl, size_t new_nbuckets)
{
    struct qds_chaintbl_node **new_buckets;

    new_buckets = tbl->allocator->alloc(tbl->allocator->ctx,
                                        new_nbuckets * sizeof(*new_buckets));
    if (new_buckets == NULL)
        return -ENOMEM;

    memset(new_buckets, 0, new_nbuckets * sizeof(*new_buckets));

    for (size_t i = 0; i < tbl->nbuckets; i++) {
        struct qds_chaintbl_node *node = tbl->buckets[i];
        while (node) {
            struct qds_chaintbl_node *next = node->next;
            size_t idx = BUCKET_IDX(node->hash, new_nbuckets);
            node->next = new_buckets[idx];
            new_buckets[idx] = node;
            node = next;
        }
    }

    tbl->allocator->free(tbl->allocator->ctx, tbl->buckets);
    tbl->buckets = new_buckets;
    tbl->nbuckets = new_nbuckets;

    return 0;
}

int qds_chaintbl_init(struct qds_chaintbl *tbl,
                      const struct qds_chaintbl_ops *ops, uint64_t seed,
                      const struct qds_allocator *allocator)
{
    if (!ops || !ops->hash || !ops->eq)
        return -EINVAL;

    if (allocator == NULL)
        allocator = &qds_allocator_libc;

    memset(tbl, 0, sizeof(*tbl));
    tbl->ops = ops;
    tbl->seed = seed;
    tbl->allocator = allocator;

    return 0;
}

void qds_chaintbl_free(struct qds_chaintbl *tbl)
{
    if (tbl == NULL)
        return;

    qds_chaintbl_clear(tbl);
    tbl->allocator->free(tbl->allocator->ctx, tbl->buckets);
    memset(tbl, 0, sizeof(*tbl));
}

void qds_chaintbl_clear(struct qds_chaintbl *tbl)
{
    if (qds_chaintbl_empty(tbl))
        return;

    for (size_t i = 0; i < tbl->nbuckets; i++) {
        struct qds_chaintbl_node *node = tbl->buckets[i];
        while (node) {
            struct qds_chaintbl_node *next = node->next;
            free_node(tbl, node, NULL);
            node = next;
        }
        tbl->buckets[i] = NULL;
    }

    tbl->len = 0;
}

int qds_chaintbl_reserve(struct qds_chaintbl *tbl, size_t n)
{
    if (n <= tbl->nbuckets)
        return 0;

    return rehash(tbl, qds_round_up_pow2(n));
}

struct qds_chaintbl_node *qds_chaintbl_begin(const struct qds_chaintbl *tbl)
{
    return first_from(tbl, 0);
}

struct qds_chaintbl_node *
qds_chaintbl_next(const struct qds_chaintbl *tbl,
                  const struct qds_chaintbl_node *node)
{
    if (node->next)
        return node->next;

    return first_from(tbl, BUCKET_IDX(node->hash, tbl->nbuckets) + 1);
}

struct qds_chaintbl_node *qds_chaintbl_find(const struct qds_chaintbl *tbl,
                                            const void *key)
{
    return find(tbl, key, tbl->ops->hash(key, tbl->seed));
}

int qds_chaintbl_insert(struct qds_chaintbl *tbl, void *key, void *val)
{
    struct qds_chaintbl_node *node;
    size_t idx;
    int err = 0;
    uint64_t hash;

    hash = tbl->ops->hash(key, tbl->seed);

    node = find(tbl, key, hash);
    if (node)
        return -EEXIST;

    if (need_rehash(tbl))
        err = rehash(tbl, qds_round_up_pow2(tbl->len + 1));
    if (err)
        return err;

    node = allocate_node(tbl, key, val, hash);
    if (node == NULL)
        return -ENOMEM;

    idx = BUCKET_IDX(hash, tbl->nbuckets);
    node->next = tbl->buckets[idx];
    tbl->buckets[idx] = node;
    tbl->len++;

    return 0;
}

int qds_chaintbl_replace(struct qds_chaintbl *tbl, const void *key, void *val)
{
    struct qds_chaintbl_node *node;

    node = qds_chaintbl_find(tbl, key);
    if (node == NULL)
        return -ENOENT;

    if (tbl->ops->val_dup) {
        val = tbl->ops->val_dup(val);
        if (val == NULL)
            return -ENOMEM;
    }

    if (tbl->ops->val_free)
        tbl->ops->val_free(node->val);
    node->val = val;

    return 0;
}

void qds_chaintbl_del(struct qds_chaintbl *tbl, struct qds_chaintbl_node *node,
                      void **store)
{
    struct qds_chaintbl_node **link;

    link = &tbl->buckets[BUCKET_IDX(node->hash, tbl->nbuckets)];
    while (*link != node)
        link = &(*link)->next;

    *link = node->next;
    free_node(tbl, node, store);
    tbl->len--;
}

int qds_chaintbl_del_key(struct qds_chaintbl *tbl, const void *key,
                         void **store)
{
    struct qds_chaintbl_node *node;

    node = qds_chaintbl_find(tbl, key);
    if (node == NULL)
        return -ENOENT;

    qds_chaintbl_del(tbl, node, store);
    return 0;
}

size_t qds_chaintbl_del_if(struct qds_chaintbl *tbl,
                           int (*pred)(const void *key, const void *val,
                                       void *ctx),
                           void *ctx)
{
    size_t cnt = 0;

    for (size_t i = 0; i < tbl->nbuckets; i++) {
        struct qds_chaintbl_node **link = &tbl->buckets[i];
        while (*link) {
            struct qds_chaintbl_node *node = *link;
            if (pred(node->key, node->val, ctx)) {
                *link = node->next;
                free_node(tbl, node, NULL);
                cnt++;
            } else
                link = &node->next;
        }
    }

    tbl->len -= cnt;
    return cnt;
}
