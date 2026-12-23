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

#include "error.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <span>

namespace lumesql
{

class file
{
public:
    [[nodiscard]] static std::expected<file, error> open(const std::filesystem::path& path);

    file(file&& other) noexcept;
    file& operator=(file&& other) noexcept;
    ~file();

    [[nodiscard]] std::expected<void, error> read_at(std::span<std::byte> buf,
                                                     std::uint64_t offset);
    [[nodiscard]] std::expected<void, error> write_at(std::span<const std::byte> buf,
                                                      std::uint64_t offset);
    [[nodiscard]] std::expected<void, error> sync();
    [[nodiscard]] std::expected<std::uint64_t, error> size() const;

private:
    explicit file(int fd) : fd_(fd) {}
    int fd_;
};

} // namespace lumesql