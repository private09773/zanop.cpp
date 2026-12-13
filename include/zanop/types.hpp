// Basic SDK types shared by all Zanop SDK headers.
#pragma once

#include <cstddef>
#include <cstdint>

namespace zanop {

using i8  = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;
using u8  = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;
using usize = std::size_t;

// Largest absolute path (including the terminating NUL) the Zanop
// filesystem can store (matches FS NAME_SIZE in the kernel).
constexpr usize PATH_LIMIT = 48;
constexpr usize NAME_LIMIT = 47;

// Standard file descriptors.
constexpr int FD_STDIN = 0;
constexpr int FD_STDOUT = 1;
constexpr int FD_STDERR = 2;

} // namespace zanop
