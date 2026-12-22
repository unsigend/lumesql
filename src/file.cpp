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

#include <cassert>
#include <cerrno>
#include <expected>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>

namespace lumesql
{

namespace
{
constexpr int default_permissions = 0666;
constexpr int default_flags = O_RDWR | O_CREAT | O_CLOEXEC;
} // namespace

std::expected<file, error> file::open(const std::filesystem::path& path)
{
    int fd = -1;
    do {
        fd = ::open(path.c_str(), default_flags, default_permissions);
    } while (fd == -1 && errno == EINTR);

    if (fd == -1)
        return std::unexpected(error::cannot_open);

    return file(fd);
}

std::expected<void, error> file::read_at(std::span<std::byte> buf, std::uint64_t offset)
{
    assert(fd_ != -1);

    while (!buf.empty()) {
        const ssize_t n = ::pread(fd_, buf.data(), buf.size(), static_cast<off_t>(offset));

        if (n == -1) {
            if (errno == EINTR)
                continue;
            return std::unexpected(error::io);
        }

        if (n == 0)
            return std::unexpected(error::partial_read);

        offset += static_cast<std::uint64_t>(n);
        buf = buf.subspan(static_cast<std::size_t>(n));
    }

    return {};
}

std::expected<void, error> file::write_at(std::span<const std::byte> buf, std::uint64_t offset)
{
    assert(fd_ != -1);

    while (!buf.empty()) {
        const ssize_t n = ::pwrite(fd_, buf.data(), buf.size(), static_cast<off_t>(offset));

        if (n == -1) {
            if (errno == EINTR)
                continue;
            return std::unexpected(error::io);
        }

        offset += static_cast<std::uint64_t>(n);
        buf = buf.subspan(static_cast<std::size_t>(n));
    }

    return {};
}

std::expected<void, error> file::sync()
{
    assert(fd_ != -1);

    int result = -1;

    do {
#if defined(__APPLE__)
        /* On macOS, we need to use F_FULLFSYNC to ensure that the file is written to disk. */
        result = ::fcntl(fd_, F_FULLFSYNC);
#else
        result = ::fsync(fd_);
#endif
    } while (result == -1 && errno == EINTR);

    if (result == -1)
        return std::unexpected(error::io);

    return {};
}

std::expected<std::uint64_t, error> file::size() const
{
    struct stat st{};

    assert(fd_ != -1);

    if (::fstat(fd_, &st) == -1)
        return std::unexpected(error::io);

    return static_cast<std::uint64_t>(st.st_size);
}

file::file(file&& other) noexcept : fd_(std::exchange(other.fd_, -1))
{
}

file& file::operator=(file&& other) noexcept
{
    if (this != &other) {
        if (fd_ != -1)
            ::close(fd_);
        fd_ = std::exchange(other.fd_, -1);
    }

    return *this;
}

file::~file()
{
    if (fd_ != -1)
        ::close(fd_);
}

} // namespace lumesql