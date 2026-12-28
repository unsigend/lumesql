/* qds - A minimal, modern data structure library in C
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

/* qds_hash is a port of rapidhashNano V3, based on wyhash by Wang Yi.
 * https://github.com/Nicoshev/rapidhash. Original license:
 *
 * Copyright (C) 2025 Nicolas De Carli
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include <string.h>

#include <qds/hash.h>

static const uint64_t secret[4] = {
    0x2d358dccaa6c78a5ULL,
    0x8bb84b93962eacc9ULL,
    0x4b33a62ed433d4a3ULL,
    0xaaaaaaaaaaaaaaaaULL,
};

/* 64 x 64 -> 128 bit multiply. a gets the low half, b the high half. */
static inline void mul128(uint64_t *a, uint64_t *b)
{
#ifdef __SIZEOF_INT128__
    __uint128_t r = (__uint128_t)*a * *b;

    *a = (uint64_t)r;
    *b = (uint64_t)(r >> 64);
#else
    uint64_t a_hi = *a >> 32, a_lo = (uint32_t)*a;
    uint64_t b_hi = *b >> 32, b_lo = (uint32_t)*b;
    uint64_t lo = a_lo * b_lo;
    uint64_t mid = a_hi * b_lo + (lo >> 32);
    uint64_t mid2 = a_lo * b_hi + (uint32_t)mid;

    *a = (mid2 << 32) | (uint32_t)lo;
    *b = a_hi * b_hi + (mid >> 32) + (mid2 >> 32);
#endif
}

static inline uint64_t mix(uint64_t a, uint64_t b)
{
    mul128(&a, &b);
    return a ^ b;
}

/* Little-endian loads, so the hash is the same on every platform. */
static inline uint64_t load64(const unsigned char *p)
{
    uint64_t v;

    memcpy(&v, p, sizeof(v));
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    v = __builtin_bswap64(v);
#endif
    return v;
}

static inline uint64_t load32(const unsigned char *p)
{
    uint32_t v;

    memcpy(&v, p, sizeof(v));
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    v = __builtin_bswap32(v);
#endif
    return v;
}

uint64_t qds_hash(const void *data, size_t len, uint64_t seed)
{
    const unsigned char *p = data;
    uint64_t a = 0, b = 0;
    uint64_t seed1, seed2;
    size_t left = len;

    seed ^= mix(seed ^ secret[2], secret[1]);

    if (len <= 16) {
        /* The two loads overlap to cover every length. */
        if (len >= 8) {
            seed ^= len;
            a = load64(p);
            b = load64(p + len - 8);
        } else if (len >= 4) {
            seed ^= len;
            a = load32(p);
            b = load32(p + len - 4);
        } else if (len > 0) {
            a = ((uint64_t)p[0] << 45) | p[len - 1];
            b = p[len >> 1];
        }
    } else {
        if (left > 48) {
            seed1 = seed;
            seed2 = seed;
            do {
                seed = mix(load64(p) ^ secret[0], load64(p + 8) ^ seed);
                seed1 = mix(load64(p + 16) ^ secret[1], load64(p + 24) ^ seed1);
                seed2 = mix(load64(p + 32) ^ secret[2], load64(p + 40) ^ seed2);
                p += 48;
                left -= 48;
            } while (left > 48);
            seed ^= seed1 ^ seed2;
        }
        if (left > 16)
            seed = mix(load64(p) ^ secret[2], load64(p + 8) ^ seed);
        if (left > 32)
            seed = mix(load64(p + 16) ^ secret[2], load64(p + 24) ^ seed);

        /* The last 16 bytes, may overlap bytes already mixed. */
        a = load64(p + left - 16) ^ left;
        b = load64(p + left - 8);
    }

    a ^= secret[1];
    b ^= seed;
    mul128(&a, &b);
    return mix(a ^ secret[3], b ^ secret[1] ^ left);
}

uint64_t qds_hash_u64(uint64_t x, uint64_t seed)
{
    uint64_t a = x ^ secret[0];
    uint64_t b = seed ^ secret[1];

    mul128(&a, &b);
    /* x again, so no seed can cancel it. */
    return mix(a ^ secret[3], b ^ secret[1] ^ x);
}
