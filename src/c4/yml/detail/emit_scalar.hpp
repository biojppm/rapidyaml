#ifndef C4_YML_DETAIL_EMIT_SCALAR_HPP_
#define C4_YML_DETAIL_EMIT_SCALAR_HPP_

#ifndef C4_YML_ERROR_HPP_
#include "c4/yml/error.hpp"
#endif
#ifndef C4_YML_SCALAR_CHARCONV_HPP_
#include "c4/yml/scalar_charconv.hpp"
#endif
#ifndef C4_YML_DETAIL_SWAR_HPP_
#include "c4/yml/detail/swar.hpp"
#endif

namespace c4 {
namespace yml {
namespace detail {


template<class Emitter>
C4_NODISCARD size_t emit_escaped_newlines_(Emitter *em, csubstr s, size_t i)
{
    RYML_ASSERT_BASIC_(s.len > i);
    RYML_ASSERT_BASIC_(s.str[i] == '\n');
    //_c4dbgpf("nl@i={} rem=[{}]~~~{}~~~", i, s.sub(i).len, s.sub(i));
    // add an extra newline for each sequence of consecutive
    // newline/whitespace
    em->newl_();
    do
    {
        em->newl_(); // write the newline again
        ++i; // increase the outer loop counter!
    } while(i < s.len && s.str[i] == '\n');
    RYML_ASSERT_BASIC_(i > 0);
    --i;
    RYML_ASSERT_BASIC_(s.str[i] == '\n');
    return i;
}


inline bool has_char_(csubstr s, char c) noexcept
{
    return s.len && std::memchr(s.str, c, s.len) != nullptr;
}

/** whether a plain scalar from a block container has something that is
 * not plain in a flow container */
inline bool plain_scalar_has_flow_delimiters_(csubstr s) noexcept
{
    for(size_t i = 0; i < s.len; ++i)
    {
        switch(s.str[i])
        {
        case ',': case '[': case ']': case '{': case '}':
            return true;
        case '?':
            // Some flow readers also treat the leading '?' or ':' in "?x"
            // or ":x" as an indicator even without a following space.
            if(i == 0 || s.str[i - 1] == ':')
                return true;
            break;
        default:
            break;
        }
    }
    return s.begins_with(':');
}

/** a fast check for scalars that can stay plain in a flow container:
 * whether there are no line breaks, and none of the characters
 * examined in the function above */
inline bool plain_scalar_is_safe_in_flow_(csubstr s) noexcept
{
    const auto flags = [](const char *str) noexcept {
        const swar_word w = swar_load_(str);
        const swar_word b = w | (swar_ones_ * 0x20u); // changes [] to {}
        return (swar_eq_ascii_flags_(w, ',') | swar_eq_ascii_flags_(w, '?') | swar_eq_ascii_flags_(w, '\n')
                | swar_eq_ascii_flags_(b, '{') | swar_eq_ascii_flags_(b, '}')) & ~w & swar_high_;
    };
    if(s.len >= swar_size_)
    {
        if(s.str[0] == ':')
            return false;
        for(size_t i = 0; i + swar_size_ < s.len; i += swar_size_)
            if(flags(s.str + i))
                return false;
        return !flags(s.str + s.len - swar_size_); // may overlap the previous word
    }
    return !plain_scalar_has_flow_delimiters_(s) && s.first_of('\n') == npos;
}

/** get the quote needed by a plain scalar when it is moved to another
 * place, eg when it was copied by an alias. Return 0 if it can stay
 * plain. Quotes are not added when they are not needed, because they
 * can make an implicit key too long. */
inline char plain_scalar_quote_(csubstr s, bool as_key, bool flow) noexcept
{
    // The ':' in "a:: v" is part of the key, but ": a:" starts a map.
    const bool indicator = !as_key && s.len && (s.back() == ':' || s == '-' || s == '?');
    if C4_LIKELY(!indicator && (!flow || plain_scalar_is_safe_in_flow_(s)))
        return '\0';
    const bool quote = indicator || plain_scalar_has_flow_delimiters_(s);
    if((quote || as_key) && has_char_(s, '\n'))
        return '"'; // do not fold whitespace around line breaks
    return quote ? '\'' : '\0';
}


// Some parsers, such as libyaml, need the ':' to be at most 1024
// characters after the start of a flow key without '?'. YAML 1.2.2 has
// this limit only for block keys and for keys of single-pair flow maps.
// These are characters, not bytes, and include the anchor, the tag, the
// quotes and the escapes.
enum : size_t { implicit_key_max_chars_ = 1024u }; // NOLINT

inline size_t count_chars_(csubstr s) noexcept
{
    size_t count = 0;
    for(size_t i = 0; i < s.len; ++i) // skip the UTF-8 continuation bytes
        count += (static_cast<uint8_t>(s.str[i]) & 0xc0u) != 0x80u;
    return count;
}

/** use this as the emitter in the functions below to count the
 * characters that they write */
struct CharCounter_
{
    using indent_type = size_t;
    size_t count = 0;
    void write_(char) noexcept { ++count; }
    void write_(csubstr s) noexcept { count += count_chars_(s); }
    void newl_() noexcept { ++count; }
    void indent_(indent_type level) noexcept { count += 2u * level; }
};


/** whether a plain scalar is indented because it starts like a document marker */
C4_ALWAYS_INLINE bool emit_scalar_plain_is_indented_(csubstr s, size_t ilevel) noexcept
{
    return ilevel == 0 && (s.begins_with("...") || s.begins_with("---"));
}

template<class Emitter>
void emit_scalar_plain_(Emitter *em, csubstr s, typename Emitter::indent_type ilevel)
{
    if C4_UNLIKELY(emit_scalar_plain_is_indented_(s, static_cast<size_t>(ilevel)))
    {
        em->indent_(ilevel + 1); // indent the next line
        ++ilevel;
    }
    size_t pos = 0; // tracks the last character that was already written
    for(size_t i = 0; i < s.len; ++i)
    {
        const char curr = s.str[i];
        if C4_UNLIKELY(curr == '\n')
        {
            csubstr sub = s.range(pos, i);
            em->write_(sub);  // write everything up to (including) this newline
            i = detail::emit_escaped_newlines_(em, s, i);
            pos = i+1;
            if(pos < s.len)
                em->indent_(ilevel + 1); // indent the next line
        }
    }
    // write remaining characters at the end of the string
    if(pos < s.len)
        em->write_(s.sub(pos));
}


// writes everything up to (excluding) s[i] which was not yet written,
// then esc in place of the width bytes starting at s[i]. Returns the
// position up to which s was written.
template<class Emitter>
C4_NODISCARD C4_ALWAYS_INLINE size_t emit_scalar_dquo_esc_(Emitter *em, csubstr s, size_t pos, size_t i, csubstr esc, size_t width=1u)
{
    RYML_ASSERT_BASIC_(pos <= i);
    if(pos < i) // there is nothing to write when escapes follow each other
        em->write_(s.range(pos, i));
    em->write_(esc);
    return i + width;
}

// not inlined: these characters are rare. Writes the character of
// width bytes starting at s[i] as \xNN. This is used for the C0
// controls and DEL (one byte), and for the C1 controls, whose second
// UTF-8 byte is the code point.
template<class Emitter>
C4_NODISCARD C4_NO_INLINE size_t emit_scalar_dquo_hexesc_(Emitter *em, csubstr s, size_t pos, size_t i, size_t width)
{
    constexpr const char hexdigits[] = "0123456789abcdef";
    const uint8_t cp = static_cast<uint8_t>(s.str[i + width - 1u]);
    const char xesc[4] = {'\\', 'x', hexdigits[cp >> 4u], hexdigits[cp & 0xfu]};
    return emit_scalar_dquo_esc_(em, s, pos, i, csubstr(xesc, sizeof(xesc)), width);
}

// whether s[i] may need an escape in a double-quoted scalar: '"',
// '\\', the C0 controls except TAB, DEL, and the lead bytes of the
// C1 controls (0xC2) and of U+FFFE and U+FFFF (0xEF)
C4_ALWAYS_INLINE bool emit_scalar_dquo_needs_check_(uint8_t c) noexcept
{
    if C4_LIKELY(static_cast<uint8_t>(c - UINT8_C(0x20)) < UINT8_C(0x5f)) // printable ASCII
        return c == '"' || c == '\\';
    if(c >= UINT8_C(0x80))
        return c == UINT8_C(0xc2) || c == UINT8_C(0xef);
    return c != '\t';
}

// if s[i] starts a character which must be escaped in a double-quoted
// scalar, writes everything before it which was not yet written, and
// then the escape. Returns the position up to which s was written.
//
// YAML 1.2.2 section 5.1 requires the characters outside c-printable
// to be escaped on output. These are the C0 controls except TAB, LF
// and CR, DEL, the C1 controls except NEL, and U+FFFE and U+FFFF. LF
// and CR are escaped as well, because they are line breaks.
//
// The bytes after the lead byte of an escaped character never need an
// escape themselves, so the caller may go on with s[i+1].
template<class Emitter>
C4_NODISCARD C4_ALWAYS_INLINE size_t emit_scalar_dquo_char_(Emitter *em, csubstr s, size_t pos, size_t i)
{
    const uint8_t curr = static_cast<uint8_t>(s.str[i]);
    if C4_LIKELY(!emit_scalar_dquo_needs_check_(curr))
        return pos;
    // the escapes picked by this switch all have 2 characters, which
    // are faster to write than a variable number of them
    const char *esc;
    switch(curr)
    {
    case '"': esc = "\\\""; break;
    case '\\': esc = "\\\\"; break;
    case '\n': esc = "\\n"; break;
    case '\r': esc = "\\r"; break;
    case '\0': esc = "\\0"; break;
    case '\a': esc = "\\a"; break;
    case '\b': esc = "\\b"; break;
    case '\v': esc = "\\v"; break;
    case '\f': esc = "\\f"; break;
    case UINT8_C(0x1b): esc = "\\e"; break;
    case UINT8_C(0xc2): // the C1 controls are C2 80..C2 9F; NEL (C2 85) is printable
        if(i + 1u < s.len)
        {
            const uint8_t next = static_cast<uint8_t>(s.str[i + 1u]);
            if(next >= UINT8_C(0x80) && next <= UINT8_C(0x9f) && next != UINT8_C(0x85))
                return emit_scalar_dquo_hexesc_(em, s, pos, i, 2u);
        }
        return pos;
    case UINT8_C(0xef): // U+FFFE and U+FFFF are EF BF BE and EF BF BF
        if(i + 2u >= s.len || s.str[i + 1u] != '\xbf')
            return pos;
        if(s.str[i + 2u] == '\xbe')
            return emit_scalar_dquo_esc_(em, s, pos, i, "\\ufffe", 3u);
        if(s.str[i + 2u] == '\xbf')
            return emit_scalar_dquo_esc_(em, s, pos, i, "\\uffff", 3u);
        return pos;
    default: // the other C0 controls, and DEL
        return emit_scalar_dquo_hexesc_(em, s, pos, i, 1u);
    }
    return emit_scalar_dquo_esc_(em, s, pos, i, csubstr(esc, 2u));
}

template<class Emitter>
void emit_scalar_dquo_(Emitter *em, csubstr s)
{
    size_t pos = 0; // tracks the last character that was already written
    em->write_('"');
    size_t i = 0;
    // shorter scalars are checked faster one byte at a time
    if(s.len >= swar_min_len_)
    {
        while(i + swar_size_ <= s.len)
        {
            // skip a whole word when none of its bytes may need an escape
            swar_word mask = swar_dquo_mask_(s.str + i);
            if C4_LIKELY(!mask)
            {
                i += swar_size_;
                continue;
            }
            // otherwise check only the flagged bytes
            do
            {
                pos = emit_scalar_dquo_char_(em, s, pos, i + swar_pop_first_(mask));
            } while(mask);
            i += swar_size_;
        }
    }
    for( ; i < s.len; ++i)
        pos = emit_scalar_dquo_char_(em, s, pos, i);
    // write remaining characters at the end of the string
    if(pos < s.len)
        em->write_(s.sub(pos));
    em->write_('"');
}


template<class Emitter>
void emit_scalar_squo_(Emitter *em, csubstr s, typename Emitter::indent_type ilevel)
{
    size_t pos = 0; // tracks the last character that was already written
    em->write_('\'');
    for(size_t i = 0; i < s.len; ++i)
    {
        if(s[i] == '\n')
        {
            em->write_(s.range(pos, i));  // write everything up to (excluding) this char
            //_c4dbgpf("newline at {}. writing ~~~{}~~~", i, s.range(pos, i));
            i = detail::emit_escaped_newlines_(em, s, i);
            //_c4dbgpf("newline --> {}", i);
            if(i < s.len)
                em->indent_(ilevel + 1);
            pos = i+1;
        }
        else if(s[i] == '\'')
        {
            csubstr sub = s.range(pos, i+1);
            //_c4dbgpf("squote at {}. writing ~~~{}~~~", i, sub);
            em->write_(sub); // write everything up to (including) this squote
            em->write_('\''); // write the squote again
            pos = i+1;
        }
    }
    // write remaining characters at the end of the string
    if(pos < s.len)
        em->write_(s.sub(pos));
    em->write_('\'');
}



template<class Emitter>
void emit_scalar_literal_(Emitter *em, csubstr s, typename Emitter::indent_type ilevel)
{
    RYML_ASSERT_BASIC_(s.find("\r") == csubstr::npos);
    csubstr trimmed = s.trimr('\n');
    const size_t numnewlines_at_end = s.len - trimmed.len;
    const bool is_newline_only = (trimmed.len == 0 && (s.len > 0));
    const bool explicit_indentation = s.triml("\n\r").begins_with_any(" \t");
    //
    em->write_('|');
    if(explicit_indentation)
        em->write_('2');
    //
    if(numnewlines_at_end > 1 || is_newline_only)
        em->write_('+');
    else if(numnewlines_at_end == 0)
        em->write_('-');
    //
    if(trimmed.len)
    {
        em->newl_();
        size_t pos = 0; // tracks the last character that was already written
        for(size_t i = 0; i < trimmed.len; ++i)
        {
            if(trimmed[i] != '\n')
                continue;
            // write everything up to this point
            csubstr since_pos = trimmed.range(pos, i+1); // include the newline
            em->indent_(ilevel + 1);
            em->write_(since_pos);
            pos = i+1; // already written
        }
        if(pos < trimmed.len)
        {
            em->indent_(ilevel + 1);
            em->write_(trimmed.sub(pos));
        }
    }
    for(size_t i = !is_newline_only; i < numnewlines_at_end; ++i)
        em->newl_();
}


template<class Emitter>
void emit_scalar_folded_(Emitter *em, csubstr s, typename Emitter::indent_type ilevel)
{
    RYML_ASSERT_BASIC_(s.find("\r") == csubstr::npos);
    csubstr trimmed = s.trimr('\n');
    const size_t numnewlines_at_end = s.len - trimmed.len;
    const bool is_newline_only = (trimmed.len == 0 && (s.len > 0));
    const bool explicit_indentation = s.triml("\n\r").begins_with_any(" \t");
    //
    em->write_('>');
    if(explicit_indentation)
        em->write_('2');
    //
    if(numnewlines_at_end == 0)
        em->write_('-');
    else if(numnewlines_at_end > 1 || is_newline_only)
        em->write_('+');
    //
    if(trimmed.len)
    {
        em->newl_();
        size_t pos = 0; // tracks the last character that was already written
        bool prev_indented = true; // newlines at the start are not folded
        while(pos < trimmed.len)
        {
            const size_t first = trimmed.first_not_of('\n', pos);
            RYML_ASSERT_BASIC_(first != npos);
            const bool indented = (trimmed.str[first] == ' ' || trimmed.str[first] == '\t');
            // only newlines between two lines without indentation are folded
            if(!prev_indented && !indented)
                em->newl_();
            for( ; pos < first; ++pos)
                em->newl_();
            pos = trimmed.find('\n', first);
            if(pos == npos)
                pos = trimmed.len;
            em->indent_(ilevel + 1);
            em->write_(trimmed.range(first, pos));
            prev_indented = indented;
        }
    }
    for(size_t i = !is_newline_only; i < numnewlines_at_end; ++i)
        em->newl_();
}



/** the number of characters written before a key with an anchor or a tag
 * @param anchor the anchor of the key, or null
 * @param tag the tag of the key, or null. It can be empty. */
inline size_t count_key_props_chars_(csubstr const* anchor, csubstr const* tag) noexcept
{
    size_t count = 0;
    if(anchor)
        count += 2u + count_chars_(*anchor); // the '&' and the space
    if(tag)
        count += (tag->begins_with('!') ? 1u : 2u) + count_chars_(*tag); // the space, and maybe a '!'
    return count;
}

/** whether a scalar key is too long for a flow map, and needs a '?'
 * @param key the key
 * @param props the number of characters of the anchor and the tag
 * @param quote the quote with which the key is written, or 0
 * @param ilevel the indentation level */
C4_NODISCARD C4_NO_INLINE inline bool flow_key_requires_qmark_(csubstr key, size_t props, char quote, size_t ilevel)
{
    // the parsers with this limit read the '?' in {?key: val} as the
    // indicator, and would reject {? ?key: val}
    if(!quote && key.begins_with('?'))
        return false;
    if(key.len > 4u * implicit_key_max_chars_) // each character has at most 4 bytes
        return true;
    CharCounter_ em;
    em.count = props;
    if(quote == '"')
    {
        emit_scalar_dquo_(&em, key);
    }
    else if(!has_char_(key, '\n') && (quote ? !has_char_(key, '\'') : !emit_scalar_plain_is_indented_(key, ilevel)))
    {
        em.count += quote ? 2u : 0u;
        if(em.count + key.len <= implicit_key_max_chars_)
            return false;
        em.write_(key);
    }
    else if(quote)
    {
        emit_scalar_squo_(&em, key, ilevel);
    }
    else
    {
        emit_scalar_plain_(&em, key, ilevel);
    }
    return em.count > implicit_key_max_chars_;
}

/** whether a scalar key may be too long for a flow map: a quick check
 * to avoid calling @ref flow_key_requires_qmark_() for short keys */
C4_NODISCARD C4_ALWAYS_INLINE bool flow_key_may_require_qmark_(csubstr key, size_t props, size_t ilevel) noexcept
{
    // Each byte takes at most 4 characters, eg "\x01", or more if it is
    // a newline: it can be doubled, and the next line is indented. There
    // are also two quotes.
    const size_t max = implicit_key_max_chars_ - 2u;
    return key.len > max / 4u || props + (key.len * (4u + (2u * ilevel))) > max;
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

template<class Emitter>
C4_NODISCARD bool emit_json_maybe_write_naninf_(Emitter *em, csubstr s)
{
    switch(s.len)
    {
    case 3: case 4: case 5: // inf, nan, .nan, -.inf
    case 8: case 9: // infinity, -infinity
        break;
    default:
        return false;
    }
    const char first = s.str[0];
    csubstr rest = s.sub(1);
    if(s.len == 4 && first == '.')
    {
        if(scalar_is_inf3(rest.str))
            goto write_inf_positive; // NOLINT
        else if(scalar_is_nan3(rest.str))
            goto write_nan; // NOLINT
    }
    else if(first == '-' || first == '+') // begins with sign: must be inf
    {
        // match [-+].inf
        if((rest.len == 4 && rest.str[0] == '.' && scalar_is_inf3(rest.str + 1))
           // match [-+]inf
           || (rest.len == 3 && scalar_is_inf3(rest.str))
           // match [-+]infinity
           || (rest.len == 8 && (0 == memcmp(rest.str, "infinity", 8))))
        {
            if(first == '-')
                goto write_inf_negative; // NOLINT
            else
                goto write_inf_positive; // NOLINT
        }
    }
    else if(s.len == 8 && (0 == memcmp(s.str, "infinity", 8)))
    {
        goto write_inf_positive; // NOLINT
    }
    else if(s.len == 3)
    {
        if(scalar_is_inf3(s.str))
            goto write_inf_positive; // NOLINT
        else if(scalar_is_nan3(s.str))
            goto write_nan; // NOLINT
    }
    return false;
write_inf_positive:
    em->write_("\".inf\"");
    return true;
write_inf_negative:
    em->write_("\"-.inf\"");
    return true;
write_nan:
    em->write_("\".nan\"");
    return true;
}


// always inlined: '"', '\\' and '\n' can be frequent, and a call costs
// more than these two writes
template<class Emitter>
C4_NODISCARD C4_ALWAYS_INLINE size_t emit_json_write_scalar_esc_(Emitter *em, csubstr s, size_t pos, size_t i, csubstr esc)
{
    em->write_(s.range(pos, i));
    em->write_(esc);
    return i + 1;
}

// not inlined: the other C0 controls are rare
template<class Emitter>
C4_NODISCARD C4_NO_INLINE size_t emit_json_write_scalar_c0ctrl_(Emitter *em, csubstr s, size_t pos, size_t i)
{
    constexpr const char hexdigits[] = "0123456789abcdef";
    const uint8_t curr = static_cast<uint8_t>(s.str[i]);
    const char uesc[6] = {'\\', 'u', '0', '0', hexdigits[curr >> 4u], hexdigits[curr & 0xfu]};
    return emit_json_write_scalar_esc_(em, s, pos, i, csubstr(uesc, sizeof(uesc)));
}

template<class Emitter>
void emit_json_write_scalar_dquo_(Emitter *em, csubstr s)
{
    size_t pos = 0;
    em->write_('"');
    for(size_t i = 0; i < s.len; ++i)
    {
        const uint8_t curr = static_cast<uint8_t>(s.str[i]);
        // RFC 8259 section 7 requires escaping only '"', '\\' and
        // U+0000..U+001F. Everything else, including U+007F and all
        // bytes >= 0x80, is written as is: UTF-8 is not validated here.
        if C4_LIKELY(curr >= UINT8_C(0x20) && curr != '"' && curr != '\\')
            continue;
        // write everything up to (excluding) this char, then its escape
        switch(curr)
        {
        case '"': pos = emit_json_write_scalar_esc_(em, s, pos, i, "\\\""); break;
        case '\\': pos = emit_json_write_scalar_esc_(em, s, pos, i, "\\\\"); break;
        case '\n': pos = emit_json_write_scalar_esc_(em, s, pos, i, "\\n"); break;
        case '\t': pos = emit_json_write_scalar_esc_(em, s, pos, i, "\\t"); break;
        case '\r': pos = emit_json_write_scalar_esc_(em, s, pos, i, "\\r"); break;
        case '\b': pos = emit_json_write_scalar_esc_(em, s, pos, i, "\\b"); break;
        case '\f': pos = emit_json_write_scalar_esc_(em, s, pos, i, "\\f"); break;
        default: pos = emit_json_write_scalar_c0ctrl_(em, s, pos, i); break; // the other C0 controls
        }
    }
    if(pos < s.len)
    {
        csubstr sub = s.sub(pos);
        em->write_(sub);
    }
    em->write_('"');
}


/** write a number in JSON syntax, which is stricter than the syntax
 * accepted by csubstr::is_number(): there is no leading '+' and no
 * leading zero, and there must be digits before and after the point.
 * @pre s.is_number() must be true */
template<class Emitter>
void emit_json_write_number_(Emitter *em, csubstr s)
{
    RYML_ASSERT_BASIC_(s.is_number());
    const bool negative = s.str[0] == '-';
    csubstr num = (negative || s.str[0] == '+') ? s.sub(1) : s;
    // quote 01 or 0x1F when they come with a sign, as without it
    if(num.len > 1 && num.str[0] == '0' && num.str[1] != '.' && num.str[1] != 'e' && num.str[1] != 'E')
    {
        emit_json_write_scalar_dquo_(em, s);
        return;
    }
    if(negative)
        em->write_('-');
    if(num.str[0] == '.')
        em->write_('0');
    const size_t frac = num.find('.') + 1; // 0 when there is no point
    if(frac && (frac == num.len || num.str[frac] == 'e' || num.str[frac] == 'E'))
    {
        em->write_(num.first(frac));
        em->write_('0');
        num = num.sub(frac);
    }
    em->write_(num);
}


} // namespace detail
} // namespace yml
} // namespace c4

#endif /* C4_YML_DETAIL_EMIT_SCALAR_HPP_ */
