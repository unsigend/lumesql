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

#ifndef LUMESQL_SHELL_H
#define LUMESQL_SHELL_H

#include <pager.h>

/* State of the shell, passed to every command. */

struct lumesql_shell {
    struct lumesql_pager *pager; /* NULL if no database is open */
};

extern void lumesql_shell_init(struct lumesql_shell *shell);
extern void lumesql_shell_free(struct lumesql_shell *shell);

/* Switch to the database at path. On failure the current one stays open. */
extern int lumesql_shell_open(struct lumesql_shell *shell, const char *path);

/* Read and run lines from stdin until .exit or the end of the input. */
extern void lumesql_shell_run(struct lumesql_shell *shell);

#endif /* LUMESQL_SHELL_H */
