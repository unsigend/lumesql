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

#include "file.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <fcntl.h>
#include <filesystem>
#include <format>
#include <fstream>
#include <gtest/gtest.h>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <unistd.h>
#include <utility>

namespace
{

using lumesql::error;
using lumesql::file;

std::span<const std::byte> bytes(std::string_view text)
{
    return std::as_bytes(std::span{text});
}

// Reads `count` bytes at `offset`, or fails the test and returns an empty string.
std::string read_text(file& f, std::size_t count, std::uint64_t offset)
{
    std::string text(count, '?');
    const auto result = f.read_at(std::as_writable_bytes(std::span{text}), offset);
    EXPECT_TRUE(result.has_value());
    return result ? text : std::string{};
}

// The lowest free descriptor. It changes if an earlier one leaked.
int next_descriptor()
{
    const int fd = ::open("/dev/null", O_RDONLY);
    ::close(fd);
    return fd;
}

// Each test gets its own empty directory.
class file_test : public testing::Test
{
protected:
    void SetUp() override
    {
        const auto* info = testing::UnitTest::GetInstance()->current_test_info();
        dir_ = std::filesystem::path{testing::TempDir()} /
               std::format("lumesql_{}_{}", ::getpid(), info->name());
        std::filesystem::create_directories(dir_);
        path_ = dir_ / "test.db";
    }

    void TearDown() override { std::filesystem::remove_all(dir_); }

    std::filesystem::path dir_;
    std::filesystem::path path_;
};

// open

TEST_F(file_test, open_creates_missing_file)
{
    const auto f = file::open(path_);
    ASSERT_TRUE(f.has_value());
    EXPECT_TRUE(std::filesystem::exists(path_));
    EXPECT_EQ(f->size(), 0U);
}

TEST_F(file_test, open_keeps_existing_content)
{
    std::ofstream{path_} << "hello";
    auto f = file::open(path_);
    ASSERT_TRUE(f.has_value());
    EXPECT_EQ(f->size(), 5U);
    EXPECT_EQ(read_text(*f, 5, 0), "hello");
}

TEST_F(file_test, open_fails_in_missing_directory)
{
    const auto f = file::open(dir_ / "missing" / "test.db");
    ASSERT_FALSE(f.has_value());
    EXPECT_EQ(f.error(), error::cannot_open);
}

TEST_F(file_test, open_fails_on_directory)
{
    const auto f = file::open(dir_);
    ASSERT_FALSE(f.has_value());
    EXPECT_EQ(f.error(), error::cannot_open);
}

// read_at, write_at

TEST_F(file_test, reads_back_what_was_written)
{
    auto f = file::open(path_);
    ASSERT_TRUE(f.has_value());
    ASSERT_TRUE(f->write_at(bytes("hello world"), 0).has_value());
    EXPECT_EQ(read_text(*f, 11, 0), "hello world");
    EXPECT_EQ(read_text(*f, 5, 6), "world");
}

TEST_F(file_test, write_changes_only_its_range)
{
    auto f = file::open(path_);
    ASSERT_TRUE(f.has_value());
    ASSERT_TRUE(f->write_at(bytes("aaaaaaaa"), 0).has_value());
    ASSERT_TRUE(f->write_at(bytes("bb"), 3).has_value());
    EXPECT_EQ(read_text(*f, 8, 0), "aaabbaaa");
    EXPECT_EQ(f->size(), 8U);
}

TEST_F(file_test, write_past_end_fills_gap_with_zeros)
{
    auto f = file::open(path_);
    ASSERT_TRUE(f.has_value());
    ASSERT_TRUE(f->write_at(bytes("x"), 4).has_value());
    EXPECT_EQ(f->size(), 5U);
    EXPECT_EQ(read_text(*f, 5, 0), std::string("\0\0\0\0x", 5));
}

TEST_F(file_test, read_across_end_is_partial)
{
    auto f = file::open(path_);
    ASSERT_TRUE(f.has_value());
    ASSERT_TRUE(f->write_at(bytes("hello"), 0).has_value());
    std::array<std::byte, 8> buf{};
    const auto result = f->read_at(buf, 0);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), error::partial_read);
}

TEST_F(file_test, read_at_end_is_partial)
{
    auto f = file::open(path_);
    ASSERT_TRUE(f.has_value());
    std::array<std::byte, 1> buf{};
    const auto result = f->read_at(buf, 0);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), error::partial_read);
}

TEST_F(file_test, empty_buffers_do_nothing)
{
    auto f = file::open(path_);
    ASSERT_TRUE(f.has_value());
    EXPECT_TRUE(f->read_at({}, 0).has_value());
    EXPECT_TRUE(f->write_at({}, 100).has_value());
    EXPECT_EQ(f->size(), 0U);
}

// The file is sparse: it takes almost no disk space.
TEST_F(file_test, offsets_above_4_gib_work)
{
    constexpr std::uint64_t offset = 5ULL << 30U;
    auto f = file::open(path_);
    ASSERT_TRUE(f.has_value());
    ASSERT_TRUE(f->write_at(bytes("far"), offset).has_value());
    EXPECT_EQ(f->size(), offset + 3);
    EXPECT_EQ(read_text(*f, 3, offset), "far");
}

TEST_F(file_test, data_survives_reopen)
{
    {
        auto f = file::open(path_);
        ASSERT_TRUE(f.has_value());
        ASSERT_TRUE(f->write_at(bytes("saved"), 0).has_value());
        EXPECT_TRUE(f->sync().has_value());
    }
    auto f = file::open(path_);
    ASSERT_TRUE(f.has_value());
    EXPECT_EQ(read_text(*f, 5, 0), "saved");
}

// Ownership

TEST_F(file_test, moves_but_does_not_copy)
{
    EXPECT_FALSE(std::is_copy_constructible_v<file>);
    EXPECT_FALSE(std::is_copy_assignable_v<file>);
    EXPECT_TRUE(std::is_nothrow_move_constructible_v<file>);
    EXPECT_TRUE(std::is_nothrow_move_assignable_v<file>);
}

TEST_F(file_test, destructor_closes_descriptor)
{
    const int before = next_descriptor();
    {
        const auto f = file::open(path_);
        ASSERT_TRUE(f.has_value());
        EXPECT_NE(next_descriptor(), before);
    }
    EXPECT_EQ(next_descriptor(), before);
}

TEST_F(file_test, moved_to_file_outlives_source)
{
    std::optional<file> target;
    {
        auto source = file::open(path_);
        ASSERT_TRUE(source.has_value());
        ASSERT_TRUE(source->write_at(bytes("hello"), 0).has_value());
        target.emplace(std::move(*source));
    }
    EXPECT_EQ(read_text(*target, 5, 0), "hello");
}

TEST_F(file_test, move_assignment_closes_old_file)
{
    const int before = next_descriptor();
    {
        auto first = file::open(path_);
        auto second = file::open(dir_ / "second.db");
        ASSERT_TRUE(first.has_value());
        ASSERT_TRUE(second.has_value());
        ASSERT_TRUE(second->write_at(bytes("second"), 0).has_value());
        *first = std::move(*second);
        EXPECT_EQ(read_text(*first, 6, 0), "second");
    }
    EXPECT_EQ(next_descriptor(), before);
}

} // namespace
