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

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <lumesql/error.h>
#include <shell/fatal.h>

/* Messages for the codes strerror does not know. */
static const struct {
    int code;
    const char *message;
} messages[] = {
    {LUMESQL_ESHORTREAD, "Unexpected end of file"},
    {LUMESQL_ENOTDB, "Not a lumesql database"},
    {LUMESQL_ECORRUPT, "Database is corrupt"},
    {LUMESQL_EFULL, "Database is full"},
};

static const size_t messages_count = sizeof(messages) / sizeof(messages[0]);

const char *lumesql_error_message(int err)
{
    int code = abs(err);

    for (size_t i = 0; i < messages_count; i++)
        if (messages[i].code == code)
            return messages[i].message;

    return strerror(code);
}

void lumesql_fatal(int err) { lumesql_die("%s", lumesql_error_message(err)); }

void lumesql_die(const char *fmt, ...)
{
    va_list args;

    fputs("lumesql: ", stderr);
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fputc('\n', stderr);

    exit(EXIT_FAILURE);
}
