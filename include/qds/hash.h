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

#ifndef QDS_HASH_H
#define QDS_HASH_H

#include <stddef.h>
#include <stdint.h>

#include <qds/macros.h>

QDS_API extern uint64_t qds_hash(const void *data, size_t len, uint64_t seed);
QDS_API extern uint64_t qds_hash_u64(uint64_t x, uint64_t seed);

#endif /* QDS_HASH_H */
