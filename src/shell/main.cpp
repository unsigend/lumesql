/* lumesql - A minimal SQL database engine in modern C++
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

#include "cmd.hpp"
#include "lumesql/version.hpp"

#include <iostream>
#include <print>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <vector>

constexpr std::string_view prompt = "lumesql> ";

namespace
{
std::vector<std::string_view> split_line(std::string_view line)
{
    std::vector<std::string_view> args;

    for (auto arg : std::views::split(line, ' '))
        if (!arg.empty())
            args.emplace_back(arg.begin(), arg.end());

    return args;
}

} // namespace

int main()
{
    std::string line;

    std::println("lumesql version {}", lumesql::version);
    std::println("Enter \".help\" for help.");

    while (true) {
        std::print("{}", prompt);

        if (!std::getline(std::cin, line))
            break;

        if (line.starts_with('.')) /* Meta-command */
        {
            auto words = split_line(line);
            auto name = words[0].substr(1);
            auto args = std::span{words}.subspan(1);

            if (auto cmd = lumesql::shell::find_cmd(name)) {
                if (cmd->run(args) == lumesql::shell::cmd_result::exit)
                    break;
            } else
                std::println("Error: unknown command or invalid arguments: .{}", name);

        } else /* Statement */
        {
            /* for now just skip the statement */
            continue;
        }
    }
}