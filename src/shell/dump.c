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

#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <shell/dump.h>

#define LINE 16

/* Print up to LINE bytes. A shorter line is padded, so the text aligns. */
static void dump_line(const uint8_t *data, size_t len, size_t offset)
{
    printf("%08zx ", offset);

    for (size_t i = 0; i < LINE; i++) {
        if (i % 8 == 0)
            putchar(' ');
        if (i < len)
            printf("%02x ", data[i]);
        else
            printf("   ");
    }

    printf(" |");
    for (size_t i = 0; i < len; i++)
        putchar(isprint(data[i]) ? data[i] : '.');
    printf("|\n");
}

void lumesql_dump(const uint8_t *data, size_t size)
{
    bool repeated = false;

    for (size_t offset = 0; offset < size; offset += LINE) {
        const uint8_t *line = data + offset;
        size_t len = size - offset < LINE ? size - offset : LINE;

        if (offset > 0 && len == LINE && memcmp(line, line - LINE, LINE) == 0) {
            if (!repeated)
                printf("*\n");
            repeated = true;
            continue;
        }

        repeated = false;
        dump_line(line, len, offset);
    }

    printf("%08zx\n", size);
}
