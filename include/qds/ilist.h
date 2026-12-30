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

#ifndef QDS_ILIST_H
#define QDS_ILIST_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>

/* An intrusive doubly linked list. Nodes live inside the elements. */

struct qds_ilist_node {
    struct qds_ilist_node *prev;
    struct qds_ilist_node *next;
};

struct qds_ilist {
    struct qds_ilist_node head;
};

#define QDS_ILIST_INIT(list) {{&(list).head, &(list).head}}
#define QDS_ILIST_NODE_INIT(node) {&(node), &(node)}

/* offsetof that also makes the compiler check the type of the member. */
#define qds__ilist_offset(type, member)                                        \
    (offsetof(type, member) +                                                  \
     0 * sizeof(1 ? &((type *)0)->member : (struct qds_ilist_node *)0))

/* Node of an entry. Never forms an lvalue of the entry type, which the end
 * position does not have. */
#define qds__ilist_node_of(pos, member)                                        \
    ((struct qds_ilist_node *)(void *)((char *)(pos) +                         \
                                       qds__ilist_offset(__typeof__(*(pos)),   \
                                                         member)))

static inline void *qds__ilist_container(const struct qds_ilist_node *node,
                                         size_t offset)
{
    return (char *)node - offset;
}

static inline void *
qds__ilist_container_or_null(const struct qds_ilist *list,
                             const struct qds_ilist_node *node, size_t offset)
{
    return node == &list->head ? NULL : qds__ilist_container(node, offset);
}

/* Positions */

#define qds_ilist_begin(list) ((list)->head.next)
#define qds_ilist_end(list) (&(list)->head)
#define qds_ilist_next(node) ((node)->next)
#define qds_ilist_prev(node) ((node)->prev)

/* Entries */

#define qds_ilist_entry(node, type, member)                                    \
    ((type *)qds__ilist_container((node), qds__ilist_offset(type, member)))
#define qds_ilist_first_entry(list, type, member)                              \
    qds_ilist_entry((list)->head.next, type, member)
#define qds_ilist_last_entry(list, type, member)                               \
    qds_ilist_entry((list)->head.prev, type, member)
#define qds_ilist_first_entry_or_null(list, type, member)                      \
    ((type *)qds__ilist_container_or_null((list), (list)->head.next,           \
                                          qds__ilist_offset(type, member)))
#define qds_ilist_last_entry_or_null(list, type, member)                       \
    ((type *)qds__ilist_container_or_null((list), (list)->head.prev,           \
                                          qds__ilist_offset(type, member)))
#define qds_ilist_next_entry(pos, member)                                      \
    qds_ilist_entry(qds__ilist_node_of(pos, member)->next,                     \
                    __typeof__(*(pos)), member)
#define qds_ilist_prev_entry(pos, member)                                      \
    qds_ilist_entry(qds__ilist_node_of(pos, member)->prev,                     \
                    __typeof__(*(pos)), member)
#define qds_ilist_entry_is_end(pos, list, member)                              \
    (qds__ilist_node_of(pos, member) == &(list)->head)

/* Iteration over nodes */

#define qds_ilist_foreach(node, list)                                          \
    for ((node) = (list)->head.next; (node) != &(list)->head;                  \
         (node) = (node)->next)
#define qds_ilist_foreach_reverse(node, list)                                  \
    for ((node) = (list)->head.prev; (node) != &(list)->head;                  \
         (node) = (node)->prev)
#define qds_ilist_foreach_safe(node, tmp, list)                                \
    for ((node) = (list)->head.next, (tmp) = (node)->next;                     \
         (node) != &(list)->head; (node) = (tmp), (tmp) = (node)->next)
#define qds_ilist_foreach_reverse_safe(node, tmp, list)                        \
    for ((node) = (list)->head.prev, (tmp) = (node)->prev;                     \
         (node) != &(list)->head; (node) = (tmp), (tmp) = (node)->prev)

/* Iteration over entries */

#define qds_ilist_foreach_entry_from(pos, list, member)                        \
    for (; !qds_ilist_entry_is_end(pos, list, member);                         \
         (pos) = qds_ilist_next_entry(pos, member))
#define qds_ilist_foreach_entry_from_reverse(pos, list, member)                \
    for (; !qds_ilist_entry_is_end(pos, list, member);                         \
         (pos) = qds_ilist_prev_entry(pos, member))
#define qds_ilist_foreach_entry(pos, list, member)                             \
    for ((pos) = qds_ilist_first_entry(list, __typeof__(*(pos)), member);      \
         !qds_ilist_entry_is_end(pos, list, member);                           \
         (pos) = qds_ilist_next_entry(pos, member))
#define qds_ilist_foreach_entry_reverse(pos, list, member)                     \
    for ((pos) = qds_ilist_last_entry(list, __typeof__(*(pos)), member);       \
         !qds_ilist_entry_is_end(pos, list, member);                           \
         (pos) = qds_ilist_prev_entry(pos, member))
#define qds_ilist_foreach_entry_continue(pos, list, member)                    \
    for ((pos) = qds_ilist_next_entry(pos, member);                            \
         !qds_ilist_entry_is_end(pos, list, member);                           \
         (pos) = qds_ilist_next_entry(pos, member))
#define qds_ilist_foreach_entry_continue_reverse(pos, list, member)            \
    for ((pos) = qds_ilist_prev_entry(pos, member);                            \
         !qds_ilist_entry_is_end(pos, list, member);                           \
         (pos) = qds_ilist_prev_entry(pos, member))
#define qds_ilist_foreach_entry_safe(pos, tmp, list, member)                   \
    for ((pos) = qds_ilist_first_entry(list, __typeof__(*(pos)), member),      \
        (tmp) = qds_ilist_next_entry(pos, member);                             \
         !qds_ilist_entry_is_end(pos, list, member);                           \
         (pos) = (tmp), (tmp) = qds_ilist_next_entry(pos, member))
#define qds_ilist_foreach_entry_reverse_safe(pos, tmp, list, member)           \
    for ((pos) = qds_ilist_last_entry(list, __typeof__(*(pos)), member),       \
        (tmp) = qds_ilist_prev_entry(pos, member);                             \
         !qds_ilist_entry_is_end(pos, list, member);                           \
         (pos) = (tmp), (tmp) = qds_ilist_prev_entry(pos, member))

/* Lifetime */

static inline void qds_ilist_node_init(struct qds_ilist_node *node)
{
    node->prev = node;
    node->next = node;
}

static inline void qds_ilist_init(struct qds_ilist *list)
{
    qds_ilist_node_init(&list->head);
}

/* Queries */

static inline int qds_ilist_empty(const struct qds_ilist *list)
{
    return list->head.next == &list->head;
}

static inline int qds_ilist_is_singular(const struct qds_ilist *list)
{
    return !qds_ilist_empty(list) && list->head.next == list->head.prev;
}

static inline size_t qds_ilist_size(const struct qds_ilist *list)
{
    const struct qds_ilist_node *node;
    size_t len = 0;

    qds_ilist_foreach(node, list)
        len++;
    return len;
}

static inline int qds_ilist_is_linked(const struct qds_ilist_node *node)
{
    return node->next != node;
}

static inline int qds_ilist_is_first(const struct qds_ilist *list,
                                     const struct qds_ilist_node *node)
{
    return node->prev == &list->head;
}

static inline int qds_ilist_is_last(const struct qds_ilist *list,
                                    const struct qds_ilist_node *node)
{
    return node->next == &list->head;
}

/* Insertion */

static inline void qds__ilist_link(struct qds_ilist_node *lhs,
                                   struct qds_ilist_node *rhs)
{
    lhs->next = rhs;
    rhs->prev = lhs;
}

static inline void qds_ilist_insert_before(struct qds_ilist_node *pos,
                                           struct qds_ilist_node *node)
{
    qds__ilist_link(pos->prev, node);
    qds__ilist_link(node, pos);
}

static inline void qds_ilist_insert_after(struct qds_ilist_node *pos,
                                          struct qds_ilist_node *node)
{
    qds_ilist_insert_before(pos->next, node);
}

static inline void qds_ilist_push_front(struct qds_ilist *list,
                                        struct qds_ilist_node *node)
{
    qds_ilist_insert_after(&list->head, node);
}

static inline void qds_ilist_push_back(struct qds_ilist *list,
                                       struct qds_ilist_node *node)
{
    qds_ilist_insert_before(&list->head, node);
}

/* Removal */

static inline void qds_ilist_del(struct qds_ilist_node *node)
{
    qds__ilist_link(node->prev, node->next);
    qds_ilist_node_init(node);
}

static inline int qds_ilist_pop_front(struct qds_ilist *list,
                                      struct qds_ilist_node **store)
{
    struct qds_ilist_node *node = list->head.next;

    if (qds_ilist_empty(list))
        return -ENOENT;
    qds_ilist_del(node);
    if (store)
        *store = node;
    return 0;
}

static inline int qds_ilist_pop_back(struct qds_ilist *list,
                                     struct qds_ilist_node **store)
{
    struct qds_ilist_node *node = list->head.prev;

    if (qds_ilist_empty(list))
        return -ENOENT;
    qds_ilist_del(node);
    if (store)
        *store = node;
    return 0;
}

/* Replacement */

static inline void qds_ilist_replace(struct qds_ilist_node *old_node,
                                     struct qds_ilist_node *new_node)
{
    if (old_node == new_node)
        return;
    qds_ilist_insert_before(old_node, new_node);
    qds_ilist_del(old_node);
}

static inline void qds_ilist_swap(struct qds_ilist_node *lhs,
                                  struct qds_ilist_node *rhs)
{
    struct qds_ilist_node hole;

    qds_ilist_replace(lhs, &hole);
    qds_ilist_replace(rhs, lhs);
    qds_ilist_replace(&hole, rhs);
}

/* Relinking */

static inline void qds_ilist_move_front(struct qds_ilist *list,
                                        struct qds_ilist_node *node)
{
    qds_ilist_del(node);
    qds_ilist_push_front(list, node);
}

static inline void qds_ilist_move_back(struct qds_ilist *list,
                                       struct qds_ilist_node *node)
{
    qds_ilist_del(node);
    qds_ilist_push_back(list, node);
}

static inline void qds_ilist_move_range(struct qds_ilist_node *pos,
                                        struct qds_ilist_node *first,
                                        struct qds_ilist_node *last)
{
    qds__ilist_link(first->prev, last->next);
    qds__ilist_link(pos->prev, first);
    qds__ilist_link(last, pos);
}

static inline void qds_ilist_splice(struct qds_ilist_node *pos,
                                    struct qds_ilist *other)
{
    if (!qds_ilist_empty(other))
        qds_ilist_move_range(pos, other->head.next, other->head.prev);
}

static inline void qds_ilist_splice_front(struct qds_ilist *list,
                                          struct qds_ilist *other)
{
    if (list != other)
        qds_ilist_splice(list->head.next, other);
}

static inline void qds_ilist_splice_back(struct qds_ilist *list,
                                         struct qds_ilist *other)
{
    if (list != other)
        qds_ilist_splice(&list->head, other);
}

static inline void qds_ilist_cut_before(struct qds_ilist *list,
                                        struct qds_ilist_node *pos,
                                        struct qds_ilist *front)
{
    qds_ilist_init(front);
    if (list->head.next != pos)
        qds_ilist_move_range(&front->head, list->head.next, pos->prev);
}

static inline void qds_ilist_rotate_left(struct qds_ilist *list)
{
    qds_ilist_move_back(list, list->head.next);
}

static inline void qds_ilist_rotate_right(struct qds_ilist *list)
{
    qds_ilist_move_front(list, list->head.prev);
}

static inline void qds_ilist_rotate_to_front(struct qds_ilist *list,
                                             struct qds_ilist_node *node)
{
    struct qds_ilist_node *head = &list->head;

    qds__ilist_link(head->prev, head->next);
    qds_ilist_insert_before(node, head);
}

/* Ordering */

static inline void qds_ilist_reverse(struct qds_ilist *list)
{
    struct qds_ilist_node *node = &list->head;

    do {
        struct qds_ilist_node *next = node->next;

        node->next = node->prev;
        node->prev = next;
        node = next;
    } while (node != &list->head);
}

static inline void
qds_ilist_merge(struct qds_ilist *list, struct qds_ilist *other,
                int (*cmp)(const struct qds_ilist_node *,
                           const struct qds_ilist_node *, void *ctx),
                void *ctx)
{
    struct qds_ilist_node *pos = list->head.next;

    if (list == other)
        return;
    while (pos != &list->head && !qds_ilist_empty(other)) {
        struct qds_ilist_node *node = other->head.next;

        if (cmp(pos, node, ctx) <= 0) {
            pos = pos->next;
        } else {
            qds_ilist_del(node);
            qds_ilist_insert_before(pos, node);
        }
    }
    qds_ilist_splice_back(list, other);
}

/* Stable merge of two non-empty runs, linked by next and NULL-terminated. */
static inline struct qds_ilist_node *
qds__ilist_merge_runs(struct qds_ilist_node *lhs, struct qds_ilist_node *rhs,
                      int (*cmp)(const struct qds_ilist_node *,
                                 const struct qds_ilist_node *, void *ctx),
                      void *ctx)
{
    struct qds_ilist_node *run;
    struct qds_ilist_node **tail = &run;

    while (lhs && rhs) {
        struct qds_ilist_node **min = cmp(lhs, rhs, ctx) <= 0 ? &lhs : &rhs;

        *tail = *min;
        tail = &(*min)->next;
        *min = (*min)->next;
    }
    *tail = lhs ? lhs : rhs;
    return run;
}

static inline void
qds_ilist_sort(struct qds_ilist *list,
               int (*cmp)(const struct qds_ilist_node *,
                          const struct qds_ilist_node *, void *ctx),
               void *ctx)
{
    /* runs[i] is NULL or a sorted run of 2^i nodes, older than runs[i - 1]. */
    struct qds_ilist_node *runs[sizeof(size_t) * CHAR_BIT] = {NULL};
    struct qds_ilist_node *node = list->head.next;
    struct qds_ilist_node *run = NULL;
    size_t nruns = 0;

    if (qds_ilist_empty(list) || qds_ilist_is_singular(list))
        return;

    list->head.prev->next = NULL;
    while (node) {
        size_t i = 0;

        run = node;
        node = node->next;
        run->next = NULL;
        for (; runs[i]; i++) {
            run = qds__ilist_merge_runs(runs[i], run, cmp, ctx);
            runs[i] = NULL;
        }
        runs[i] = run;
        if (i >= nruns)
            nruns = i + 1;
    }

    run = NULL;
    for (size_t i = 0; i < nruns; i++) {
        if (runs[i])
            run = run ? qds__ilist_merge_runs(runs[i], run, cmp, ctx) : runs[i];
    }

    qds_ilist_init(list);
    while (run) {
        node = run->next;
        qds_ilist_push_back(list, run);
        run = node;
    }
}

#endif /* QDS_ILIST_H */
