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

#pragma once

#include <span>
#include <string_view>

namespace lumesql::shell
{

enum class cmd_result { keep_running, exit };

struct meta_cmd {
    std::string_view name;
    std::string_view usage;
    std::string_view help;

    cmd_result (*run)(std::span<const std::string_view> args);
};

const meta_cmd* find_cmd(std::string_view name) noexcept;

} // namespace lumesql::shell