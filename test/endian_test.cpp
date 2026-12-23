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

#include "endian.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <span>

namespace
{

using lumesql::read_u32;
using lumesql::write_u32;

using four_bytes = std::array<std::byte, 4>;

constexpr four_bytes written(std::uint32_t value)
{
    four_bytes bytes{};
    write_u32(bytes, value);
    return bytes;
}

// Both work at compile time.
static_assert(read_u32(written(0x01020304)) == 0x01020304);

// A round trip alone would pass with the wrong byte order on both sides.
TEST(endian, write_puts_the_low_byte_first)
{
    const four_bytes expected{std::byte{0x04}, std::byte{0x03}, std::byte{0x02}, std::byte{0x01}};
    EXPECT_EQ(written(0x01020304), expected);
}

TEST(endian, read_takes_the_low_byte_first)
{
    const four_bytes bytes{std::byte{0x04}, std::byte{0x03}, std::byte{0x02}, std::byte{0x01}};
    EXPECT_EQ(read_u32(bytes), 0x01020304U);
}

TEST(endian, round_trip)
{
    for (const std::uint32_t value : {0U, 1U, 0x80U, 0xFFU, 0x100U, 0x80000000U, 0xFFFFFFFFU})
        EXPECT_EQ(read_u32(written(value)), value);
}

TEST(endian, works_at_any_offset_and_changes_only_four_bytes)
{
    std::array<std::byte, 8> buf{};
    buf.fill(std::byte{0xAA});
    const std::span out{buf};
    write_u32(out.subspan<1, 4>(), 0x01020304);

    const std::array<std::byte, 8> expected{std::byte{0xAA}, std::byte{0x04}, std::byte{0x03},
                                            std::byte{0x02}, std::byte{0x01}, std::byte{0xAA},
                                            std::byte{0xAA}, std::byte{0xAA}};
    EXPECT_EQ(buf, expected);
    EXPECT_EQ(read_u32(out.subspan(1).first<4>()), 0x01020304U);
}

} // namespace
