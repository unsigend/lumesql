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
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <pager.h>
#include <shell/command.h>
#include <shell/fatal.h>
#include <shell/shell.h>

#define PROMPT "lumesql> "
#define MAX_ARGS 16

void lumesql_shell_init(struct lumesql_shell *shell) { shell->pager = NULL; }

void lumesql_shell_free(struct lumesql_shell *shell)
{
    if (shell->pager) {
        lumesql_pager_close(shell->pager);
        free(shell->pager);
        shell->pager = NULL;
    }
}

int lumesql_shell_open(struct lumesql_shell *shell, const char *path)
{
    struct lumesql_pager *pager;
    int err;

    pager = malloc(sizeof(*pager));
    if (!pager)
        return -ENOMEM;

    err = lumesql_pager_open(pager, path);
    if (err) {
        free(pager);
        return err;
    }

    lumesql_shell_free(shell);
    shell->pager = pager;

    return 0;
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

/* Run a meta command. line is the text after the dot. */
static enum lumesql_command_return run_command(struct lumesql_shell *shell,
                                               char *line)
{
    const struct lumesql_meta_command *command;
    char *argv[MAX_ARGS + 1];
    int argc;

    argc = parse_args(line, argv);
    if (argc == -1) {
        printf("ERROR: too many arguments\n");
        return LUMESQL_COMMAND_CONTINUE;
    }

    command = argc > 0 ? lumesql_meta_command_find(argv[0]) : NULL;
    if (!command) {
        printf("ERROR: unknown command \".%s\"\n", argc > 0 ? argv[0] : "");
        return LUMESQL_COMMAND_CONTINUE;
    }

    if (argc - 1 != command->nargs) {
        printf("ERROR: usage: .%s\n", command->usage);
        return LUMESQL_COMMAND_CONTINUE;
    }

    return command->func(shell, argv + 1);
}

/* Run one line of input. */
static enum lumesql_command_return run_line(struct lumesql_shell *shell,
                                            char *line)
{
    if (line[0] == '.')
        return run_command(shell, line + 1);

    /* TODO: handle SQL statement later */
    return LUMESQL_COMMAND_CONTINUE;
}

void lumesql_shell_run(struct lumesql_shell *shell)
{
    char *line = NULL;
    size_t linecap = 0;
    ssize_t linelen;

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

        if (run_line(shell, line) == LUMESQL_COMMAND_EXIT)
            break;
    }

    free(line);
}
