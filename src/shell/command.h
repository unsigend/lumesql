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

#ifndef LUMESQL_COMMAND_H
#define LUMESQL_COMMAND_H

#include <shell/shell.h>

enum lumesql_command_return {
    LUMESQL_COMMAND_CONTINUE,
    LUMESQL_COMMAND_EXIT,
};

/* A command that starts with a dot. argv holds exactly nargs arguments, without
 * the command name. */

struct lumesql_meta_command {
    const char *name;
    const char *usage; /* name and arguments, without the dot */
    const char *help;
    int nargs;
    enum lumesql_command_return (*func)(struct lumesql_shell *shell,
                                        char **argv);
};

extern const struct lumesql_meta_command *
lumesql_meta_command_find(const char *name);

#endif /* LUMESQL_COMMAND_H */
