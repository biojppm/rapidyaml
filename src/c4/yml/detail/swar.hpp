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
    /** 0b1000'0000 */
    swar_flagged_byte_ = 0x80u,
    /** 0b1111'1111 */
    swar_full_byte_ = 0xffu,
    /** 0x80 in each byte: only the highest bit (0b1000'0000) */
    swar_high_ = swar_ones_ * 0x80u,
    /** 0x7f in each byte: all the bits but the highest (0b0111'1111) */
    swar_lo7_ = swar_ones_ * 0x7fu,
    /** 0x0001 in each 16-bit lane */
    swar_lanes_ = ~static_cast<swar_word>(0) / static_cast<swar_word>(0xffff),
    /** 0x00ff in each 16-bit lane: the low byte of the lane */
    swar_lo8_ = swar_lanes_ * 0xffu,
    // constants used below
    swar_0x02 = swar_ones_ * 0x02u,
    swar_0x0a = swar_ones_ * 0x0au,
    swar_0x20 = swar_ones_ * 0x20u,
    swar_0x22 = swar_ones_ * 0x22u,
    swar_0x27 = swar_ones_ * 0x27u,
    swar_0x5c = swar_ones_ * 0x5cu,
    swar_0x5f = swar_ones_ * 0x5fu,
    swar_0x60 = swar_ones_ * 0x60u,
    swar_0xff = swar_ones_ * 0xffu,
};

C4_HOT C4_ALWAYS_INLINE swar_word swar_load_(const char *C4_RESTRICT s) noexcept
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
C4_ALWAYS_INLINE swar_word swar_squo_mask_(const char *C4_RESTRICT s) noexcept
{
    return swar_nonprint_flags_(swar_load_(s)) & swar_high_;
}
// flags, among the bytes of the word starting at s, those which need
// a closer look in emit_scalar_squo_()
C4_ALWAYS_INLINE swar_word swar_squo_mask_emitter_(const char *C4_RESTRICT s) noexcept
{
    const swar_word w = swar_load_(s);
    const swar_word low7 = w & swar_lo7_; // clear the high-bit
    // When a byte equals 0x0a (\n), low7 ^ 0x0a is 0x00, and
    // 0x00 + 0x7f = 0x7f leaves bit 7 = 0. Any other 7-bit byte
    // produces 0x01..0x7f, which overflows into bit 7
    // (0x80..0xfe) when 0x7f is added. So this does not
    // overflow to the high-bit:
    const swar_word eq_newl = (low7 ^ swar_0x0a) + swar_lo7_; // 0x0a is \n
    const swar_word eq_squo = (low7 ^ swar_0x27) + swar_lo7_; // 0x27 is single quote
    // OR-ing with w ensures bytes >= 0x80 (such as 0x8a or 0xa7) have
    // bit 7 forced to 1 so they invert to 0x00 rather than falsely
    // matching.
    return ~((eq_newl & eq_squo) | w) & swar_high_;
}

// flags, among the bytes of the word starting at s, those which may
// need an escape in a double-quoted scalar
C4_ALWAYS_INLINE swar_word swar_dquo_mask_(const char *C4_RESTRICT s) noexcept
{
    const swar_word w = swar_load_(s);
    return (swar_nonprint_flags_(w) | swar_eq_flags_(w, '"') | swar_eq_flags_(w, '\\')) & swar_high_;
}
// flags bytes for json emitter: less than 0x20, ==0x22 (") or ==0x5c (\)
C4_ALWAYS_INLINE swar_word swar_json_mask_(const char *C4_RESTRICT s) noexcept
{
    // this formula works. can it be improved?
    //
    // but watchout for lane overflows!
    //
    const swar_word w = swar_load_(s);
    // clear the high bit so that in the next steps, carries can
    // safely enter it without overflowing:
    const swar_word low7       = w & swar_lo7_;
    // detect < 0x20 and == 0x22 together. trick taken from,
    // and kudos to, Falk Hüffner and Daniel Lemire in
    // https://lemire.me/blog/2025/04/13/detect-control-characters :
    const swar_word lt20_or_22 = (low7 ^ swar_0x02) + swar_0x5f;
    const swar_word eq5c       = (low7 ^ swar_0x5c) + swar_lo7_;
    return ~((lt20_or_22 & eq5c) | w) & swar_high_;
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
C4_ALWAYS_INLINE size_t swar_pop_first_(swar_word &C4_RESTRICT mask) noexcept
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

// clears all bits up until a byte index.
C4_ALWAYS_INLINE swar_word swar_clear_bytes_(swar_word mask, size_t byteindex) noexcept
{
    RYML_ASSERT_BASIC_(byteindex < C4_WORDSIZE);
    #if RYML_SWAR_LITTLE_ENDIAN_
    return mask & (swar_0xff << (byteindex << 3u));
    #else // big-endian
    return mask & (swar_0xff >> (byteindex << 3u));
    #endif
}

} // namespace detail
} // namespace yml
} // namespace c4

#endif // C4_YML_DETAIL_SWAR_HPP_
