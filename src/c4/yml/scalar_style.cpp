#ifndef C4_YML_SCALAR_STYLE_HPP_
#include "c4/yml/scalar_style.hpp"
#endif
#ifndef C4_YML_SCALAR_CHARCONV_HPP_
#include "c4/yml/scalar_charconv.hpp"
#endif
#ifndef C4_YML_ERROR_HPP_
#include "c4/yml/error.hpp"
#endif
#ifndef C4_YML_DETAIL_SWAR_HPP_
#include "c4/yml/detail/swar.hpp"
#endif

#include <cstdint>
#include <cstring>


namespace c4 {
namespace yml {

namespace {
// whether a byte needs a closer look in scalar_style_query_squo(): LF,
// and the bytes which may start a character that can only be written
// as an escape sequence in a double-quoted scalar. These are the C0
// controls except TAB, DEL, and the lead bytes of the C1 controls
// (0xC2) and of U+FFFE and U+FFFF (0xEF).
C4_ALWAYS_INLINE bool squo_needs_check_(uint8_t c) noexcept
{
    if C4_LIKELY(static_cast<uint8_t>(c - UINT8_C(0x20)) < UINT8_C(0x5f)) // printable ASCII
        return false;
    if(c >= UINT8_C(0x80))
        return c == UINT8_C(0xc2) || c == UINT8_C(0xef);
    return c != '\t';
}

// whether the character starting at scalar[i] can be written in a
// single-quoted scalar. The bytes after the lead byte of a character
// are accepted on their own, so the caller may check every byte.
C4_ALWAYS_INLINE bool squo_char_ok_(csubstr scalar, size_t i) noexcept
{
    const uint8_t curr = static_cast<uint8_t>(scalar.str[i]);
    if C4_LIKELY(!squo_needs_check_(curr))
        return true;
    if(curr == '\n')
    {
        // see https://www.yaml.info/learn/quote.html#noplain
        // cannot have whitespace around a newline, as it would be
        // folded away when parsing
        if(i > 0 && (scalar.str[i - 1] == ' ' || scalar.str[i - 1] == '\t'))
            return false;
        if(i + 1 < scalar.len && (scalar.str[i + 1] == ' ' || scalar.str[i + 1] == '\t'))
            return false;
        return true;
    }
    if(curr == UINT8_C(0xc2))
    {
        // the C1 controls are C2 80..C2 9F; NEL (C2 85) is printable
        if(i + 1 < scalar.len)
        {
            const uint8_t next = static_cast<uint8_t>(scalar.str[i + 1]);
            return next < UINT8_C(0x80) || next > UINT8_C(0x9f) || next == UINT8_C(0x85);
        }
        return true;
    }
    if(curr == UINT8_C(0xef))
    {
        // U+FFFE and U+FFFF are EF BF BE and EF BF BF
        return !(i + 2 < scalar.len && scalar.str[i + 1] == '\xbf'
                 && (scalar.str[i + 2] == '\xbe' || scalar.str[i + 2] == '\xbf'));
    }
    // the C0 controls other than TAB and LF, and DEL. A raw CR is a
    // line break, which parsers normalize away, also inside quotes. It
    // can only be kept as the escape sequence \r of a double-quoted
    // scalar.
    return false;
}
} // namespace

bool scalar_style_query_squo(csubstr scalar) noexcept
{
    size_t i = 0;
    // shorter scalars are checked faster one byte at a time
    if(scalar.len >= detail::swar_min_len_)
    {
        while(i + detail::swar_size_ <= scalar.len)
        {
            // skip a whole word when none of its bytes needs a closer look
            const detail::swar_word mask = detail::swar_squo_mask_(scalar.str + i);
            if C4_LIKELY(!mask)
            {
                i += detail::swar_size_;
                continue;
            }
            const size_t end = i + detail::swar_size_;
            const bool single = detail::swar_single_bit_(mask);
            i += detail::swar_first_nzbyte_(mask);
            // the characters U+00A0..U+00BF (C2 A0..C2 BF), such as NBSP
            // and the copyright sign, are flagged by their lead byte but
            // always accepted: skip a run of them, also past this word.
            // The outer test is only for speed: most flagged bytes are not C2.
            if C4_UNLIKELY(scalar.str[i] == '\xc2')
            {
                while(i + 1u < scalar.len && scalar.str[i] == '\xc2'
                      && static_cast<uint8_t>(static_cast<uint8_t>(scalar.str[i + 1u]) - UINT8_C(0xa0)) < UINT8_C(0x20))
                    i += 2u;
            }
            if(single)
            {
                // no other byte of this word needs a closer look. i is
                // already past the word when a run skipped above ends
                // beyond it.
                if(i < end)
                {
                    if(!squo_char_ok_(scalar, i))
                        return false;
                    i = end;
                }
                continue;
            }
            for( ; i < end; ++i)
                if(!squo_char_ok_(scalar, i))
                    return false;
        }
    }
    for( ; i < scalar.len; ++i)
        if(!squo_char_ok_(scalar, i))
            return false;
    return true;
}


namespace {
bool is_wsnl_(char c) noexcept
{
    return c == ' ' || c == '\n' || c == '\t' || c == '\r';
}
bool is_valid_bulk_(csubstr s, size_t i)
{
    C4_ASSERT(i >= 1 && i+1 < s.len);
    C4_ASSERT(s.str[i] == ':' || s.str[i] == '#');
    switch(s.str[i])
    {
    case ':': return !is_wsnl_(s.str[i+1]);
    case '#': return !is_wsnl_(s.str[i-1]);
    }
    C4_UNREACHABLE(); // LCOV_EXCL_LINE
}
} // namespace


bool scalar_style_query_plain_flow(csubstr scalar) noexcept
{
    // see https://www.yaml.info/learn/quote.html#noplain
    if(!scalar.len)
        return !scalar.str;
    // same whitespace constraints as single-quoted scalars
    if(!scalar_style_query_squo(scalar))
        return false;
    // first
    switch(scalar.str[0])
    {
    case ' ': case '\n': case '\t': case '\r':
    case '!': case '&': case '*': case ',':
    case '"': case '\'': case '|': case '>':
    case '{': case '}': case '[': case ']':
    case '#': case '`': case '%': case '@':
        return false;
    case '-': case ':': case '?':
        if(scalar.len == 1 || is_wsnl_(scalar.str[1]))
            return false;
        break;
    case '\xef': C4_UNLIKELY20 // a leading BOM is read as an encoding mark
        if(scalar.begins_with("\xef\xbb\xbf"))
            return false;
        break;
    }
    // bulk
    for(size_t i = 1; i + 1 < scalar.len; ++i)
    {
        switch(scalar.str[i])
        {
        case ',': case '{': case '}': case '[': case ']':
            return false;
        case ':': case '#':
            if(!is_valid_bulk_(scalar, i))
                return false;
            break;
        }
    }
    // last
    if(scalar.len > 1)
    {
        switch(scalar.back())
        {
        case ' ': case '\n': case '\t': case '\r':
        case ',':
        case '{': case '}':
        case '[': case ']':
        case '#':
        case ':':
            return false;
        }
    }
    return true;
}


namespace {
/** RYML_QUERY_STY_LONG_THRESHOLD, clamped. Values below 3 act as 3: a
 * scalar needs 3 bytes to have one between the first and the
 * last. Values above PTRDIFF_MAX act as PTRDIFF_MAX, or GCC warns that
 * memchr() may be asked for more bytes than an object can have. A
 * template, so that a negative value is compared before any
 * conversion, and a value that is already a size_t gives no warning
 * for its cast. A class, since CodeQL reports a function called only
 * at namespace scope as unreachable. */
template<class I, I value>
struct query_sty_threshold_
{
    enum : size_t { // NOLINT
        clamped = value <= 3 ? static_cast<size_t>(3)
            : value >= PTRDIFF_MAX ? static_cast<size_t>(PTRDIFF_MAX)
            : static_cast<size_t>(value),
    };
};
enum : size_t { // NOLINT
    /** scalar_style_query_plain_block() finds the first ':' or '#'
     * with memchr() in scalars of this many bytes or more. With the
     * default of 32, it saves little or nothing in shorter ones, and
     * costs more when they have a ':' or '#'. */
    query_sty_long_threshold_ = query_sty_threshold_<decltype(RYML_QUERY_STY_LONG_THRESHOLD), (RYML_QUERY_STY_LONG_THRESHOLD)>::clamped,
};
static_assert(query_sty_long_threshold_ >= 3, "a scalar needs 3 bytes to have one between the first and the last");
} // namespace

bool scalar_style_query_plain_block(csubstr scalar) noexcept
{
    // see https://www.yaml.info/learn/quote.html#noplain
    if(!scalar.len)
        return !scalar.str;
    // same whitespace constraints as single-quoted scalars
    if(!scalar_style_query_squo(scalar))
        return false;
    // first
    switch(scalar.str[0])
    {
    case ' ': case '\n': case '\t': case '\r':
    case '!': case '&': case '*': case ',':
    case '"': case '\'': case '|': case '>':
    case '{': case '}': case '[': case ']':
    case '#': case '`': case '%': case '@':
        return false;
    case '-': case ':': case '?':
        if(scalar.len == 1 || is_wsnl_(scalar.str[1]))
            return false;
        break;
    case '\xef': C4_UNLIKELY20 // a leading BOM is read as an encoding mark
        if(scalar.begins_with("\xef\xbb\xbf"))
            return false;
        break;
    }
    // bulk: only ':' and '#' need a closer look. In long scalars the
    // loop starts at the first of them, which memchr() finds faster.
    size_t i = 1;
    const size_t end = scalar.len - 1u; // the index of the last character
    if(scalar.len >= query_sty_long_threshold_)
    {
        const char *bulk = scalar.str + 1;
        size_t n = end - 1u; // the bytes between the first and the last
        if(const void *p = std::memchr(bulk, ':', n))
            n = static_cast<size_t>(static_cast<const char*>(p) - bulk);
        if(const void *p = std::memchr(bulk, '#', n))
            n = static_cast<size_t>(static_cast<const char*>(p) - bulk);
        i += n;
    }
    // with i + 1 < scalar.len, GCC keeps two counters in this loop
    for( ; i < end; ++i)
    {
        switch(scalar.str[i])
        {
        case ':': case '#':
            if(!is_valid_bulk_(scalar, i))
                return false;
            break;
        }
    }
    // last
    if(scalar.len > 1)
    {
        switch(scalar.back())
        {
        case ' ': case '\n': case '\t': case '\r':
        case '#':
        case ':':
            return false;
        }
    }
    return true;
}


// see also ievt implementation in emitter_ints
NodeType scalar_style_choose_block(csubstr scalar) noexcept
{
    if(scalar.len)
    {
        if(scalar_style_query_plain_block(scalar))
            return SCALAR_PLAIN;
        else if(scalar_style_query_squo(scalar))
            return SCALAR_SQUO;
        return SCALAR_DQUO;
    }
    return scalar.str ? SCALAR_SQUO : SCALAR_PLAIN;
}


// see also ievt implementation in emitter_ints
NodeType scalar_style_choose_json(csubstr scalar) noexcept
{
    // do not quote numbers or special scalars
    return scalar_is_plain_number_json(scalar)
        || scalar_is_special_json(scalar) ? SCALAR_PLAIN : SCALAR_DQUO;
}

} // namespace yml
} // namespace c4
