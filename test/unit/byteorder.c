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

/* Unit tests for <byteorder.h>. */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <byteorder.h>
#include <utest.h>

/* A value and its bytes in the file. */
static const struct {
    uint32_t value;
    uint8_t bytes[4];
} samples[] = {
    {0, {0x00, 0x00, 0x00, 0x00}},
    {1, {0x01, 0x00, 0x00, 0x00}},
    {4096, {0x00, 0x10, 0x00, 0x00}},
    {0x12345678, {0x78, 0x56, 0x34, 0x12}},
    {0x80000000, {0x00, 0x00, 0x00, 0x80}},
    {UINT32_MAX, {0xff, 0xff, 0xff, 0xff}},
};

#define NSAMPLES (sizeof(samples) / sizeof(samples[0]))

UTEST_CASE(lumesql_read_u32)
{
    for (size_t i = 0; i < NSAMPLES; i++)
        EXPECT_TRUE(lumesql_read_u32(samples[i].bytes) == samples[i].value);
}

UTEST_CASE(lumesql_write_u32)
{
    for (size_t i = 0; i < NSAMPLES; i++) {
        uint8_t buf[6];

        /* Writes exactly 4 bytes: the ones around them stay. */
        memset(buf, 0xaa, sizeof(buf));
        lumesql_write_u32(buf + 1, samples[i].value);
        EXPECT_TRUE(memcmp(buf + 1, samples[i].bytes, 4) == 0);
        EXPECT_TRUE(buf[0] == 0xaa);
        EXPECT_TRUE(buf[5] == 0xaa);
    }
}

/* Any address works. UBSan reports a misaligned access. */
UTEST_CASE(unaligned)
{
    _Alignas(uint32_t) uint8_t buf[8];

    for (size_t offset = 0; offset < 4; offset++) {
        memset(buf, 0, sizeof(buf));
        lumesql_write_u32(buf + offset, 0x89abcdef);
        EXPECT_TRUE(lumesql_read_u32(buf + offset) == 0x89abcdef);
    }
}

UTEST_SUITE(byteorder)
{
    UTEST_RUNCASE(lumesql_read_u32);
    UTEST_RUNCASE(lumesql_write_u32);
    UTEST_RUNCASE(unaligned);
}
