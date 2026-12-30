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

#ifndef LUMESQL_FATAL_H
#define LUMESQL_FATAL_H

/* Message for an error code, negated or not. */
extern const char *lumesql_error_message(int err);

/* Print "lumesql: <message>" to stderr and exit with EXIT_FAILURE. */

extern _Noreturn void lumesql_fatal(int err);
extern _Noreturn void lumesql_die(const char *fmt, ...)
    __attribute__((format(printf, 1, 2)));

#endif /* LUMESQL_FATAL_H */
