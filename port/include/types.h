#pragma once

#include <kazarov/types.hpp>

#include <cstddef>
#include <cstdint>

/**
 * @file
 * Defines the fixed-width integer aliases and basic C types used by the game.
 */

/** Unsigned 8-bit integer. */
using u8 = std::uint8_t;
/** Unsigned 16-bit integer. */
using u16 = std::uint16_t;
/** Unsigned 32-bit integer. */
using u32 = std::uint32_t;
/** Unsigned 64-bit integer. */
using u64 = std::uint64_t;

/** Signed 8-bit integer. */
using s8 = std::int8_t;
/** Signed 16-bit integer. */
using s16 = std::int16_t;
/** Signed 32-bit integer. */
using s32 = std::int32_t;
/** Signed 64-bit integer. */
using s64 = std::int64_t;

/** SDK spelling for an unsigned byte. */
using u_char = u8;
/** SDK spelling for an unsigned halfword. */
using u_short = u16;
/** SDK spelling for an unsigned word. */
using u_int = u32;
/** SDK spelling for an unsigned long. */
using u_long = u64;
/** SDK spelling for an unsigned quadword. */
#if defined(__SIZEOF_INT128__)
using u_long128 = unsigned __int128;
#else
/**
 * A PS2 quadword on hosts with no 128-bit integer (32-bit ARM, the PS Vita); from sycorange's Chronicle Vita port.
 * The game mostly holds these as pointers into 16-byte-aligned buffers, so size, alignment and pointer arithmetic
 * are what matter; the few values built from integers (GIF tags) keep their low and high halves.
 */
struct alignas(16) u_long128 {
    u64 lo, hi; // no initializers: the type stays trivial, so retail unions can hold it
    constexpr u_long128() = default;
    constexpr u_long128(u64 low) : lo(low) {}
    constexpr u_long128(u64 low, u64 high) : lo(low), hi(high) {}
    constexpr explicit operator u64() const { return lo; }
    constexpr explicit operator bool() const { return lo || hi; }
    friend constexpr u_long128 operator|(u_long128 a, u_long128 b) { return {a.lo | b.lo, a.hi | b.hi}; }
    friend constexpr u_long128 operator&(u_long128 a, u_long128 b) { return {a.lo & b.lo, a.hi & b.hi}; }
    friend constexpr bool operator==(u_long128 a, u_long128 b) { return a.lo == b.lo && a.hi == b.hi; }
    friend constexpr u_long128 operator<<(u_long128 a, int n) {
        if (n <= 0) return a;
        if (n >= 128) return {};
        if (n >= 64) return {0, a.lo << (n - 64)};
        return {a.lo << n, (a.hi << n) | (a.lo >> (64 - n))};
    }
    friend constexpr u_long128 operator>>(u_long128 a, int n) {
        if (n <= 0) return a;
        if (n >= 128) return {};
        if (n >= 64) return {a.hi >> (n - 64), 0};
        return {(a.lo >> n) | (a.hi << (64 - n)), a.hi >> n};
    }
    constexpr u_long128 &operator|=(u_long128 b) { return *this = *this | b; }
    constexpr u_long128 &operator&=(u_long128 b) { return *this = *this & b; }
    constexpr u_long128 &operator<<=(int n) { return *this = *this << n; }
    constexpr u_long128 &operator>>=(int n) { return *this = *this >> n; }
};
static_assert(sizeof(u_long128) == 16 && alignof(u_long128) == 16);
#endif

/** An address held in an unsigned native integer. */
using uptr = kz::uptr;
/** An address offset held in a signed native integer. */
using sptr = kz::sptr;
