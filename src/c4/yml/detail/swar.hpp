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

/** a word with 0x01 in each byte */
constexpr const swar_word swar_ones_ = ~static_cast<swar_word>(0) / static_cast<swar_word>(0xff);
/** a word with 0x80 in each byte */
constexpr const swar_word swar_high_ = swar_ones_ * 0x80u;

C4_ALWAYS_INLINE swar_word swar_load_(const char *s) noexcept
{
    swar_word w;
    std::memcpy(&w, s, sizeof(w));
    return w;
}

// Marks: a mark is a word that has 0x80 in each byte that passed a
// test, and 0 in each other byte. Each byte of a word is tested apart
// from the others, so a mark does not depend on the byte order, and
// the marks can be added up without regard to their position, as
// estimate_tree_capacity() does.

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
    const swar_word lo7 = swar_ones_ * 0x7fu;
    const swar_word x = w ^ (swar_ones_ * b);
    return ~(((x & lo7) + lo7) | x | lo7);
}

/** adds up the bytes of w, as numbers from 0 to 255. The sum is at
 * most 8*255, so it fits in the 16-bit lane that the multiply fills */
C4_ALWAYS_INLINE swar_word swar_sum_bytes_(swar_word w) noexcept
{
    const swar_word lo8 = (~static_cast<swar_word>(0) / static_cast<swar_word>(0xffff)) * 0xffu; // 0x00ff00ff...
    const swar_word pairs = (w & lo8) + ((w >> 8u) & lo8); // 16-bit lanes, each <= 510
    // the multiply adds all the 16-bit lanes into the top lane
    const swar_word lanes = ~static_cast<swar_word>(0) / static_cast<swar_word>(0xffff); // 0x00010001...
    return (pairs * lanes) >> ((8u * sizeof(swar_word)) - 16u);
}

// Flags: the functions below set the high bit of each byte of w
// which has a property; the other bits are garbage until the result
// is masked with swar_high_. No byte with the property is missed. A
// byte without it may be flagged as well, because of the borrow of
// the subtraction, but only when a less significant byte has it.
// They take fewer operations than the marks, and are enough to find
// the bytes that need a closer look.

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

// given the nonzero mask of the word starting at s, returns the
// offset from s of the first flagged byte: no byte before it needs a
// closer look. When the byte order is not known, returns 0.
C4_ALWAYS_INLINE size_t swar_first_(swar_word mask) noexcept
{
#if C4_BYTE_ORDER == C4EL_
    return lsb(mask) >> 3u;
#elif C4_BYTE_ORDER == C4EB_
    return ((8u * swar_size_) - 1u - msb(mask)) >> 3u;
#else
    (void)mask;
    return 0u;
#endif
}

// given the nonzero mask of a word, whether it flags a single byte,
// the one at swar_first_(mask). When the byte order is not known,
// returns false.
C4_ALWAYS_INLINE bool swar_single_(swar_word mask) noexcept
{
#if C4_BYTE_ORDER == C4EL_ || C4_BYTE_ORDER == C4EB_
    return !(mask & (mask - 1u));
#else
    (void)mask;
    return false;
#endif
}

// given the nonzero mask of the word starting at s, clears the flag
// of the first flagged byte, and returns the offset of that byte from
// s. When the byte order is not little-endian, the bytes of a copy of
// the mask are visited in memory order, which is the order of the
// bytes of s.
C4_ALWAYS_INLINE size_t swar_pop_first_(swar_word &mask) noexcept
{
#if C4_BYTE_ORDER == C4EL_
    const size_t i = swar_first_(mask);
    mask &= mask - 1u;
#else
    unsigned char bytes[sizeof(mask)];
    std::memcpy(bytes, &mask, sizeof(mask));
    size_t i = 0;
    while(!bytes[i])
        ++i;
    bytes[i] = 0;
    std::memcpy(&mask, bytes, sizeof(mask));
#endif
    return i;
}

} // namespace detail
} // namespace yml
} // namespace c4

#endif // C4_YML_DETAIL_SWAR_HPP_
