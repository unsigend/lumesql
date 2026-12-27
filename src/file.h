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

#ifndef LUMESQL_FILE_H
#define LUMESQL_FILE_H

#include <stddef.h>
#include <stdint.h>

/* An open file, read and written at any byte offset. */

struct lumesql_file {
    int fd; /* -1 if closed */
};

extern int lumesql_file_open(struct lumesql_file *file, const char *path);
extern void lumesql_file_close(struct lumesql_file *file);

extern int lumesql_file_read(const struct lumesql_file *file, void *buf,
                             size_t size, uint64_t offset);
extern int lumesql_file_write(const struct lumesql_file *file, const void *buf,
                              size_t size, uint64_t offset);
extern int lumesql_file_sync(const struct lumesql_file *file);
extern int lumesql_file_size(const struct lumesql_file *file, uint64_t *size);

#endif /* LUMESQL_FILE_H */
