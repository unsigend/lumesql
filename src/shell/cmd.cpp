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

#include <algorithm>
#include <array>
#include <print>

namespace lumesql::shell
{

namespace
{
cmd_result help_cmd(std::span<const std::string_view>);
cmd_result exit_cmd(std::span<const std::string_view>);

constexpr std::array commands = {
    meta_cmd{"exit", "", "Exit the shell", exit_cmd},
    meta_cmd{"help", "", "Show this help message", help_cmd},
};

cmd_result help_cmd(std::span<const std::string_view>)
{
    for (const auto& cmd : commands)
        std::println(".{:<8} {}", cmd.usage.empty() ? cmd.name : cmd.usage, cmd.help);
    return cmd_result::keep_running;
}

cmd_result exit_cmd(std::span<const std::string_view>)
{
    return cmd_result::exit;
}
} // namespace

const meta_cmd* find_cmd(std::string_view name) noexcept
{
    auto it = std::ranges::find(commands, name, &meta_cmd::name);
    return it == commands.end() ? nullptr : &*it;
}

} // namespace lumesql::shell
