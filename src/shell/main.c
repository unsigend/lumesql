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

#include <stdio.h>

#include <lumesql/version.h>
#include <shell/fatal.h>
#include <shell/shell.h>

static void welcome(void)
{
    printf("lumesql version %s\n", LUMESQL_VERSION);
    printf("Enter \".help\" for usage help.\n");
}

int main(int argc, char *argv[])
{
    struct lumesql_shell shell;
    int err;

    if (argc > 2)
        lumesql_die("usage: lumesql [file]");

    lumesql_shell_init(&shell);

    if (argc == 2) {
        err = lumesql_shell_open(&shell, argv[1]);
        if (err)
            lumesql_die("%s: %s", argv[1], lumesql_error_message(err));
    }

    welcome();
    lumesql_shell_run(&shell);
    lumesql_shell_free(&shell);

    return 0;
}
