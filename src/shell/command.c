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
#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <pager.h>
#include <shell/command.h>
#include <shell/dump.h>
#include <shell/fatal.h>
#include <shell/shell.h>

static enum lumesql_command_return cmd_help(struct lumesql_shell *, char **);
static enum lumesql_command_return cmd_open(struct lumesql_shell *, char **);
static enum lumesql_command_return cmd_dbinfo(struct lumesql_shell *, char **);
static enum lumesql_command_return cmd_page(struct lumesql_shell *, char **);
static enum lumesql_command_return cmd_exit(struct lumesql_shell *, char **);

static const struct lumesql_meta_command commands[] = {
    {"help", "help", "Show this help message", 0, cmd_help},
    {"open", "open <file>", "Open a database, create it if missing", 1,
     cmd_open},
    {"dbinfo", "dbinfo", "Show the page size and page count", 0, cmd_dbinfo},
    {"page", "page <n>", "Show the bytes of page n", 1, cmd_page},
    {"exit", "exit", "Exit the shell", 0, cmd_exit},
};

static const size_t commands_count = sizeof(commands) / sizeof(commands[0]);

const struct lumesql_meta_command *lumesql_meta_command_find(const char *name)
{
    for (size_t i = 0; i < commands_count; i++)
        if (strcmp(name, commands[i].name) == 0)
            return &commands[i];

    return NULL;
}

/* Parse a decimal page number. Digits only: strtoul accepts signs and spaces.
 */
static bool parse_pgno(const char *text, uint32_t *pgno)
{
    unsigned long long value;
    char *end;

    if (!isdigit((unsigned char)text[0]))
        return false;

    errno = 0;
    value = strtoull(text, &end, 10);
    if (errno || *end != '\0' || value > UINT32_MAX)
        return false;

    *pgno = (uint32_t)value;
    return true;
}

/* The open database, or NULL after printing an error. */
static struct lumesql_pager *need_pager(const struct lumesql_shell *shell)
{
    if (!shell->pager)
        printf("ERROR: no database is open, use .open <file>\n");

    return shell->pager;
}

static enum lumesql_command_return cmd_help(struct lumesql_shell *shell,
                                            char **argv)
{
    (void)shell;
    (void)argv;

    for (size_t i = 0; i < commands_count; i++)
        printf(".%-23s %s\n", commands[i].usage, commands[i].help);

    return LUMESQL_COMMAND_CONTINUE;
}

static enum lumesql_command_return cmd_open(struct lumesql_shell *shell,
                                            char **argv)
{
    int err;

    err = lumesql_shell_open(shell, argv[0]);
    if (err)
        printf("ERROR: %s: %s\n", argv[0], lumesql_error_message(err));

    return LUMESQL_COMMAND_CONTINUE;
}

static enum lumesql_command_return cmd_dbinfo(struct lumesql_shell *shell,
                                              char **argv)
{
    const struct lumesql_pager *pager = need_pager(shell);

    (void)argv;

    if (!pager)
        return LUMESQL_COMMAND_CONTINUE;

    printf("page size:  %d\n", LUMESQL_PAGE_SIZE);
    printf("page count: %" PRIu32 "\n", pager->npages);

    return LUMESQL_COMMAND_CONTINUE;
}

static enum lumesql_command_return cmd_page(struct lumesql_shell *shell,
                                            char **argv)
{
    struct lumesql_pager *pager = need_pager(shell);
    struct lumesql_page *page;
    uint32_t pgno;
    int err;

    if (!pager)
        return LUMESQL_COMMAND_CONTINUE;

    if (!parse_pgno(argv[0], &pgno)) {
        printf("ERROR: not a page number: \"%s\"\n", argv[0]);
        return LUMESQL_COMMAND_CONTINUE;
    }

    if (pgno == 0) {
        printf("ERROR: page 0 is the file header, use .dbinfo\n");
        return LUMESQL_COMMAND_CONTINUE;
    }

    if (pgno >= pager->npages) {
        printf("ERROR: no page %" PRIu32 ", the page count is %" PRIu32 "\n",
               pgno, pager->npages);
        return LUMESQL_COMMAND_CONTINUE;
    }

    err = lumesql_pager_get(pager, pgno, &page);
    if (err) {
        printf("ERROR: page %" PRIu32 ": %s\n", pgno,
               lumesql_error_message(err));
        return LUMESQL_COMMAND_CONTINUE;
    }

    lumesql_dump(page->data, LUMESQL_PAGE_SIZE);
    lumesql_pager_release(pager, page);

    return LUMESQL_COMMAND_CONTINUE;
}

static enum lumesql_command_return cmd_exit(struct lumesql_shell *shell,
                                            char **argv)
{
    (void)shell;
    (void)argv;

    return LUMESQL_COMMAND_EXIT;
}
