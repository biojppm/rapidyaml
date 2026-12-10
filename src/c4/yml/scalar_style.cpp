#ifndef C4_YML_SCALAR_STYLE_HPP_
#include "c4/yml/scalar_style.hpp"
#endif
#ifndef C4_YML_SCALAR_CHARCONV_HPP_
#include "c4/yml/scalar_charconv.hpp"
#endif
#ifndef C4_YML_ERROR_HPP_
#include "c4/yml/error.hpp"
#endif

#include <cstdint>
#include <cstring>


namespace c4 {
namespace yml {

bool scalar_style_query_squo(csubstr scalar) noexcept
{
    // see https://www.yaml.info/learn/quote.html#noplain
    // cannot have whitespace around a newline, as it would be
    // folded away when parsing
    for(size_t i = 0; i < scalar.len; ++i)
    {
        const uint8_t curr = static_cast<uint8_t>(scalar.str[i]);
        // only '\n' and '\r' are acted on below. Both are <= '\r',
        // so a single test skips most bytes.
        if C4_LIKELY(curr > '\r')
            continue;
        if(curr == '\n')
        {
            if(i > 0 && (scalar.str[i - 1] == ' ' || scalar.str[i - 1] == '\t'))
                return false;
            if(i + 1 < scalar.len && (scalar.str[i + 1] == ' ' || scalar.str[i + 1] == '\t'))
                return false;
        }
        else if(curr == '\r')
        {
            // a raw CR is a line break, which parsers normalize away,
            // also inside quotes. It can only be kept as the escape
            // sequence \r of a double-quoted scalar.
            return false;
        }
    }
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
        if(scalar.len == 1 || (scalar.str[1] == ' ' || scalar.str[1] == '\t'))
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
        if (scalar.len == 1 || (scalar.str[1] == ' ' || scalar.str[1] == '\t'))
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
