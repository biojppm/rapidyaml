#ifndef C4_YML_DETAIL_SWAR_HPP_
#define C4_YML_DETAIL_SWAR_HPP_

/** @file swar.hpp Tests on all the bytes of a machine word at once
 * (SIMD within a register), used to skip the bytes of a scalar that
 * need no closer look, and to count the bytes that start a node in
 * estimate_tree_capacity(). A word has C4_WORDSIZE bytes: 8 on
 * 64-bit platforms, 4 on 32-bit ones. */

#include <cstdint>
#include <cstring>

#ifndef C4_MEMORY_UTIL_HPP_
#include "c4/memory_util.hpp"
#endif
#ifndef C4_YML_COMMON_HPP_
#include "c4/yml/common.hpp"
#endif
#ifndef C4_YML_ERROR_HPP_
#include "c4/yml/error.hpp"
#endif

// The byte order tells which end of a word comes first in memory.
// Prefer the one reported by the compiler: c4core goes by the
// architecture, so C4_BYTE_ORDER is mixed (C4EM_) for PowerPC, and
// big-endian also for little-endian SPARC.
#if defined(__BYTE_ORDER__) \
    && defined(__ORDER_LITTLE_ENDIAN__) && defined(__ORDER_BIG_ENDIAN__)
#   define RYML_SWAR_BYTE_ORDER_ __BYTE_ORDER__
#else
#   define RYML_SWAR_BYTE_ORDER_ C4_BYTE_ORDER
#endif
#if RYML_SWAR_BYTE_ORDER_ == C4EL_
#   define RYML_SWAR_LITTLE_ENDIAN_ 1
#elif RYML_SWAR_BYTE_ORDER_ == C4EB_
#   define RYML_SWAR_LITTLE_ENDIAN_ 0
#else
#   error "unknown endianness"
#endif

namespace c4 {
namespace yml {
namespace detail {

#if C4_WORDSIZE == 8
using swar_word = uint64_t;
#else
using swar_word = uint32_t;
#endif
static_assert(sizeof(swar_word) == C4_WORDSIZE, "a word has C4_WORDSIZE bytes");

enum : size_t { // NOLINT
    /** the number of bytes in a word */
    swar_size_ = sizeof(swar_word),
    /** scalars shorter than this are checked one byte at a time,
     * which is faster for them: see RYML_SWAR_MIN_LEN */
    swar_min_len_ = RYML_SWAR_MIN_LEN,
};

enum : swar_word { // NOLINT
    /** 0x01 in each byte */
    swar_ones_ = ~static_cast<swar_word>(0) / static_cast<swar_word>(0xff),
    /** 0x80 in each byte: only the highest bit (0b1000'0000) */
    swar_high_ = swar_ones_ * 0x80u,
    /** 0x7f in each byte: all the bits but the highest (0b0111'1111) */
    swar_lo7_ = swar_ones_ * 0x7fu,
    /** 0x0001 in each 16-bit lane */
    swar_lanes_ = ~static_cast<swar_word>(0) / static_cast<swar_word>(0xffff),
    /** 0x00ff in each 16-bit lane: the low byte of the lane */
    swar_lo8_ = swar_lanes_ * 0xffu,
};

C4_ALWAYS_INLINE swar_word swar_load_(const char *s) noexcept
{
    swar_word w;
    std::memcpy(&w, s, sizeof(w));
    return w;
}

// The functions below test all the bytes of a word at once, and give
// the result for each byte in its highest bit:
//  - marks are exact: 0x80 for a match, 0 otherwise.
//  - flags may have false positives, due to borrows, but no false
//    negatives. Only their high bits matter.
//  - a mask is flags & swar_high_: each byte is 0x80 or 0.

/** marks the bytes of w equal to b. Any w and any b.
 *
 * How: x = w ^ (swar_ones_ * b) has a zero byte where w has b. In
 * each byte, (x & 0x7f) + 0x7f sets the high bit if one of the low 7
 * bits is set, and it cannot carry into the next byte. OR-ing x also
 * sets the high bit when the high bit of x is set. So the high bit is
 * clear only for a zero byte of x. OR-ing 0x7f and inverting keeps
 * only that high bit. */
C4_ALWAYS_INLINE swar_word swar_eq_marks_(swar_word w, uint8_t b) noexcept
{
    const swar_word x = w ^ (swar_ones_ * b);
    return ~(((x & swar_lo7_) + swar_lo7_) | x | swar_lo7_);
}

/** adds up the bytes of w, as numbers from 0 to 255. The sum is at
 * most 8*255, so it fits in the 16-bit lane that the multiply fills */
C4_ALWAYS_INLINE swar_word swar_sum_bytes_(swar_word w) noexcept
{
    const swar_word pairs = (w & swar_lo8_) + ((w >> 8u) & swar_lo8_); // 16-bit lanes, each <= 510
    // the multiply adds all the 16-bit lanes into the top lane
    return (pairs * swar_lanes_) >> ((8u * swar_size_) - 16u);
}

// flags the bytes of w equal to b
C4_ALWAYS_INLINE swar_word swar_eq_flags_(swar_word w, uint8_t b) noexcept
{
    const swar_word x = w ^ (swar_ones_ * b);
    return (x - swar_ones_) & ~x;
}

// like swar_eq_flags_(), for b less than 0x80, but flags also some bytes
// of w above 0x7f. Clear these with & ~w. This can be done only once
// when testing several b, so it is faster.
C4_ALWAYS_INLINE swar_word swar_eq_ascii_flags_(swar_word w, uint8_t b) noexcept
{
    return (w ^ (swar_ones_ * b)) - swar_ones_;
}

// flags the bytes of w which are less than 0x20, or equal to 0x7F,
// 0xC2 or 0xEF: the C0 controls (TAB and LF included), DEL, and the
// lead bytes of the C1 controls and of U+FFFE and U+FFFF
C4_ALWAYS_INLINE swar_word swar_nonprint_flags_(swar_word w) noexcept
{
    return ((w - (swar_ones_ * 0x20u)) & ~w)
        | swar_eq_flags_(w, UINT8_C(0x7f))
        | swar_eq_flags_(w, UINT8_C(0xc2))
        | swar_eq_flags_(w, UINT8_C(0xef));
}

// flags, among the bytes of the word starting at s, those which need
// a closer look in scalar_style_query_squo()
C4_ALWAYS_INLINE swar_word swar_squo_mask_(const char *s) noexcept
{
    return swar_nonprint_flags_(swar_load_(s)) & swar_high_;
}

// flags, among the bytes of the word starting at s, those which may
// need an escape in a double-quoted scalar
C4_ALWAYS_INLINE swar_word swar_dquo_mask_(const char *s) noexcept
{
    const swar_word w = swar_load_(s);
    return (swar_nonprint_flags_(w) | swar_eq_flags_(w, '"') | swar_eq_flags_(w, '\\')) & swar_high_;
}

// the index, in memory order, of the first nonzero byte of w
C4_ALWAYS_INLINE size_t swar_first_nzbyte_(swar_word w) noexcept
{
    RYML_ASSERT_BASIC_(w);
#if RYML_SWAR_LITTLE_ENDIAN_
    return lsb(w) >> 3u;
#else
    return swar_size_ - 1u - (msb(w) >> 3u);
#endif
}

// whether w has a single bit set
C4_ALWAYS_INLINE bool swar_single_bit_(swar_word w) noexcept
{
    RYML_ASSERT_BASIC_(w);
    return !(w & (w - 1u));
}

// clears the first nonzero byte of a mask, and returns its index in
// memory order. That byte is 0x80, so clearing one bit is enough.
C4_ALWAYS_INLINE size_t swar_pop_first_(swar_word &mask) noexcept
{
    RYML_ASSERT_BASIC_(mask);
    RYML_ASSERT_BASIC_(!(mask & ~swar_high_));
    const size_t i = swar_first_nzbyte_(mask);
#if RYML_SWAR_LITTLE_ENDIAN_
    mask &= mask - 1u;
#else
    mask &= ~(static_cast<swar_word>(1) << msb(mask));
#endif
    return i;
}

} // namespace detail
} // namespace yml
} // namespace c4

#endif // C4_YML_DETAIL_SWAR_HPP_
