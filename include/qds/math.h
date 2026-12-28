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


#ifndef QDS_MATH_H
#define QDS_MATH_H

#include <limits.h>
#include <stddef.h>

/* Integer rounding and alignment. */

static inline int qds_is_pow2(size_t n)
{
    return n != 0 && (n & (n - 1)) == 0;
}

static inline size_t qds_round_up_pow2(size_t n)
{
    if (n <= 1)
        return 1;

    return (size_t)1 << (sizeof(unsigned long long) * CHAR_BIT -
                         (size_t)__builtin_clzll(n - 1));
}

static inline size_t qds_round_down_pow2(size_t n)
{
    if (n == 0)
        return 0;

    return (size_t)1 << (sizeof(unsigned long long) * CHAR_BIT - 1 -
                         (size_t)__builtin_clzll(n));
}

static inline size_t qds_align_up(size_t n, size_t align)
{
    return (n + (align - 1)) & ~(align - 1);
}

static inline size_t qds_align_down(size_t n, size_t align)
{
    return n & ~(align - 1);
}

#endif /* QDS_MATH_H */
