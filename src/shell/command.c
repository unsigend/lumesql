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

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include <shell/command.h>

static enum lumesql_command_return cmd_help(int argc, char **argv);
static enum lumesql_command_return cmd_exit(int argc, char **argv);

static const struct lumesql_meta_command commands[] = {
    {"help", NULL, "Show this help message", cmd_help},
    {"exit", NULL, "Exit the shell", cmd_exit},
};

static const size_t commands_count = sizeof(commands) / sizeof(commands[0]);

const struct lumesql_meta_command *lumesql_meta_command_find(const char *name)
{
    for (size_t i = 0; i < commands_count; i++)
        if (strcmp(name, commands[i].name) == 0)
            return &commands[i];

    return NULL;
}

static enum lumesql_command_return cmd_help(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    for (size_t i = 0; i < commands_count; i++) {
        const struct lumesql_meta_command *command = &commands[i];

        printf(".%-23s %s\n", command->usage ? command->usage : command->name,
               command->help);
    }

    fflush(stdout);

    return LUMESQL_COMMAND_CONTINUE;
}

static enum lumesql_command_return cmd_exit(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    return LUMESQL_COMMAND_EXIT;
}