---
title: Byte order
description: Reading and writing integers in a page.
sidebar:
  order: 10
---

Defined in `src/endian.hpp`.

Integers in the [database file](../file-format/) are little-endian on every machine. These functions convert between those bytes and an integer. Every layer that stores integers in a page uses them.

## Synopsis

```cpp
namespace lumesql
{

inline constexpr std::endian file_endian = std::endian::little;

constexpr std::uint32_t read_u32(std::span<const std::byte, 4> in);
constexpr void write_u32(std::span<std::byte, 4> out, std::uint32_t value);

} // namespace lumesql
```

`file_endian` is the byte order of the file.

## Functions

### `read_u32`

```cpp
constexpr std::uint32_t read_u32(std::span<const std::byte, 4> in);
```

Reads the integer stored in `in`. The bytes need no alignment.

**Returns:** the integer.

### `write_u32`

```cpp
constexpr void write_u32(std::span<std::byte, 4> out, std::uint32_t value);
```

Stores `value` in `out`. The bytes need no alignment.

**Returns:** nothing.

## Example

```cpp
std::array<std::byte, 8> buf{};
const std::span bytes{buf};

write_u32(bytes.subspan<4, 4>(), 7);                  // offset known at compile time

std::size_t offset = 4;
auto value = read_u32(bytes.subspan(offset).first<4>()); // offset known at run time
```

## Implementation

`std::bit_cast` converts between the integer and its bytes. `std::byteswap` is applied only on big-endian machines, so on all others both functions are plain copies.

## See also

- `test/endian_test.cpp`: the behavior above as tests.
- [File format](../file-format/).
