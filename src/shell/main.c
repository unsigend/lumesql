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

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <lumesql/version.h>
#include <shell/command.h>
#include <shell/fatal.h>

#define PROMPT "lumesql> "
#define MAX_ARGS 16

static void welcome(void)
{
    printf("lumesql version %s\n", LUMESQL_VERSION);
    printf("Enter \".help\" for usage help.\n");
}

/* Split line into words, in place. argv points into line and ends with NULL.
 * Return the number of words, or -1 if there are more than MAX_ARGS. */
static int parse_args(char *line, char *argv[MAX_ARGS + 1])
{
    int argc = 0;
    char *save;

    for (char *word = strtok_r(line, " \t", &save); word;
         word = strtok_r(NULL, " \t", &save)) {
        if (argc == MAX_ARGS)
            return -1;
        argv[argc++] = word;
    }
    argv[argc] = NULL;

    return argc;
}

int main(void)
{
    char *line = NULL;
    size_t linecap = 0;
    ssize_t linelen;

    welcome();

    while (1) {
        printf(PROMPT);
        fflush(stdout);

        if ((linelen = getline(&line, &linecap, stdin)) == -1) {
            if (feof(stdin)) {
                puts("");
                break;
            }

            lumesql_fatal(errno);
        }

        if (line[linelen - 1] == '\n')
            line[linelen - 1] = '\0';

        if (line[0] == '.') /* Meta command */
        {
            char *argv[MAX_ARGS + 1];
            const struct lumesql_meta_command *command;
            int argc = parse_args(line + 1, argv);

            if (argc == -1) {
                printf("ERROR: too many arguments: \".%s\"\n", line + 1);
                continue;
            }

            command = argc > 0 ? lumesql_meta_command_find(argv[0]) : NULL;

            if (!command) {
                printf("ERROR: unknown command or invalid arguments: \".%s\"\n",
                       line + 1);
                continue;
            }

            enum lumesql_command_return ret = command->func(argc - 1, argv + 1);
            if (ret == LUMESQL_COMMAND_EXIT)
                break;
        } else /* SQL statement */
        {
            /* TODO: handle SQL statement later */
        }
    }

    free(line);
    return 0;
}
