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

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <span>

namespace lumesql
{

inline constexpr std::endian file_endian = std::endian::little;

constexpr std::uint32_t read_u32(std::span<const std::byte, 4> in)
{
    std::array<std::byte, 4> bytes;
    std::ranges::copy(in, bytes.begin());
    auto value = std::bit_cast<std::uint32_t>(bytes);
    if constexpr (file_endian != std::endian::native)
        value = std::byteswap(value);
    return value;
}

constexpr void write_u32(std::span<std::byte, 4> out, std::uint32_t value)
{
    if constexpr (file_endian != std::endian::native)
        value = std::byteswap(value);
    std::array<std::byte, 4> bytes = std::bit_cast<std::array<std::byte, 4>>(value);
    std::ranges::copy(bytes, out.begin());
}

} // namespace lumesql