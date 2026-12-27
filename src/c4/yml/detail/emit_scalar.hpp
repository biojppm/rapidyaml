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

C4_ALWAYS_INLINE C4_NODISCARD bool scalar_is_multiline_(csubstr scalar) noexcept
{
    if(scalar.len < swar_min_len_)
    {
        for(size_t i = 0; i < scalar.len; ++i)
            if(scalar.str[i] == '\n')
                return true;
        return false;
    }
    else
    {
        return memchr(scalar.str, '\n', scalar.len);
    }
}

C4_ALWAYS_INLINE C4_NODISCARD bool emit_scalar_plain_is_docsimilar_(csubstr s) noexcept
{
    if(s.len >= 3)
    {
        char c = s.str[0];
        switch(c) // NOLINT(*paths*)
        {
        case '-': case '.':
            return s.str[1] == c && s.str[2] == c
                && (s.len == 3
                    || s.str[3] == ' '
                    || s.str[3] == '\n'
                    || s.str[3] == '\r'
                    || s.str[3] == '\t');
        }
    }
    return false;
}


//-----------------------------------------------------------------------------

template<class Emitter>
C4_NODISCARD size_t emit_escaped_newlines_(Emitter *C4_RESTRICT em, csubstr s, size_t i)
{
    RYML_ASSERT_BASIC_(s.len > i);
    RYML_ASSERT_BASIC_(s.str[i] == '\n');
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


//-----------------------------------------------------------------------------
// PLAIN

template<class Emitter>
C4_ALWAYS_INLINE void emit_scalar_plain_nonewl_(Emitter *C4_RESTRICT em, csubstr s, typename Emitter::indent_type ilevel)
{
    if C4_UNLIKELY(ilevel == 0 && emit_scalar_plain_is_docsimilar_(s))
        em->indent_(++ilevel); // indent the whole scalar
    em->write_(s);
}

template<class Emitter>
C4_ALWAYS_INLINE C4_NODISCARD size_t emit_scalar_plain_esc_newl_(Emitter *C4_RESTRICT em, csubstr s, size_t pos, size_t i, typename Emitter::indent_type ilevel)
{
    RYML_ASSERT_BASIC_(pos <= i);
    em->write_(s.range(pos, i));  // write everything up to this newline
    i = detail::emit_escaped_newlines_(em, s, i);
    pos = i+1;
    em->indent_(ilevel + 1); // indent the next line
    return pos;
}

template<class Emitter>
void emit_scalar_plain_(Emitter *C4_RESTRICT em, csubstr s, typename Emitter::indent_type ilevel)
{
    if C4_UNLIKELY(ilevel == 0 && emit_scalar_plain_is_docsimilar_(s))
        em->indent_(++ilevel); // indent the whole scalar
    size_t pos = 0; // tracks the last character that was already written
    if(s.len < swar_min_len_) // use naive loop on short scalars
    {
        for(size_t i = 0; i < s.len; ++i)
        {
            if(s.str[i] == '\n')
            {
                pos = emit_scalar_plain_esc_newl_(em, s, pos, i, ilevel);
                i = pos - 1;
            }
        }
    }
    else // use memchr() on long scalars
    {
        void const *ptr;
        while((ptr = memchr(s.str + pos, '\n', s.len - pos))) // NOLINT
        {
            size_t i = static_cast<size_t>(static_cast<const char*>(ptr) - s.str);
            RYML_ASSERT_BASIC_(i < s.len);
            pos = emit_scalar_plain_esc_newl_(em, s, pos, i, ilevel);
            RYML_ASSERT_BASIC_(pos <= s.len); // legal to loop again
        }
    }
    // write remaining characters at the end of the string
    if(pos < s.len)
        em->write_(s.sub(pos));
}


//-----------------------------------------------------------------------------
// DQUO

// writes everything up to (excluding) s[i] which was not yet written,
// then esc in place of the width bytes starting at s[i]. Returns the
// position up to which s was written.
template<class Emitter>
C4_NODISCARD C4_ALWAYS_INLINE size_t emit_scalar_dquo_esc_(Emitter *C4_RESTRICT em, csubstr s, size_t pos, size_t i, csubstr esc, size_t width=1u)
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
C4_NODISCARD C4_NO_INLINE size_t emit_scalar_dquo_hexesc_(Emitter *C4_RESTRICT em, csubstr s, size_t pos, size_t i, size_t width)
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
C4_NODISCARD C4_ALWAYS_INLINE size_t emit_scalar_dquo_char_(Emitter *C4_RESTRICT em, csubstr s, size_t pos, size_t i)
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
void emit_scalar_dquo_(Emitter *C4_RESTRICT em, csubstr s)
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


//-----------------------------------------------------------------------------
// SQUO

template<class Emitter>
size_t emit_scalar_squo_esc_squo_(Emitter *C4_RESTRICT em, csubstr s, size_t pos, size_t i)
{
    RYML_ASSERT_BASIC_(i < s.len);
    RYML_ASSERT_BASIC_(s[i] == '\'');
    RYML_ASSERT_BASIC_(pos <= i+1);
    em->write_(s.range(pos, ++i)); // write everything up to (including) this squote
    em->write_('\''); // write the squote again
    pos = i;
    return pos;
}

template<class Emitter>
size_t emit_scalar_squo_esc_newl_(Emitter *C4_RESTRICT em, csubstr s, size_t pos, size_t *C4_RESTRICT i, typename Emitter::indent_type ilevel)
{
    RYML_ASSERT_BASIC_(*i < s.len);
    RYML_ASSERT_BASIC_(s[*i] == '\n');
    RYML_ASSERT_BASIC_(pos <= *i);
    em->write_(s.range(pos, *i));  // write everything up to (excluding) this newl
    *i = detail::emit_escaped_newlines_(em, s, *i);
    if(*i < s.len)
        em->indent_(ilevel + 1);
    pos = (*i)+1;
    return pos;
}


template<class Emitter>
size_t emit_scalar_squo_esc_(Emitter *C4_RESTRICT em, csubstr s, size_t pos, size_t *C4_RESTRICT i, typename Emitter::indent_type ilevel)
{
    RYML_ASSERT_BASIC_(*i < s.len);
    RYML_ASSERT_BASIC_(s.str[*i] == '\n' || s.str[*i] == '\'');
    switch(s.str[*i])
    {
    case '\n': return detail::emit_scalar_squo_esc_newl_(em, s, pos, i, ilevel);
    case '\'': return detail::emit_scalar_squo_esc_squo_(em, s, pos, *i);
    }
    C4_UNREACHABLE(); // LCOV_EXCL_LINE
}


template<class Emitter>
void emit_scalar_squo_nonewl_(Emitter *C4_RESTRICT em, csubstr s)
{
    em->write_('\'');
    size_t pos = 0; // tracks the last character that was already written
    if(s.len < swar_min_len_)
    {
        for(size_t i = 0; i < s.len; ++i)
            if(s.str[i] == '\'')
                pos = detail::emit_scalar_squo_esc_squo_(em, s, pos, i);
    }
    else
    {
        void const *ptr;
        while((ptr = memchr(s.str + pos, '\'', s.len - pos))) // NOLINT
        {
            size_t i = static_cast<size_t>(static_cast<const char*>(ptr) - s.str);
            RYML_ASSERT_BASIC_(i < s.len);
            pos = detail::emit_scalar_squo_esc_squo_(em, s, pos, i);
            RYML_ASSERT_BASIC_(pos <= s.len);
        }
    }
    // write remaining characters at the end of the string
    if(pos < s.len)
        em->write_(s.sub(pos));
    em->write_('\'');
}


template<class Emitter>
void emit_scalar_squo_(Emitter *C4_RESTRICT em, csubstr s, typename Emitter::indent_type ilevel)
{
    em->write_('\'');
    size_t pos = 0; // tracks the last character that was already written
    size_t i = 0;
    // shorter scalars are checked faster one byte at a time
    if(s.len >= swar_min_len_)
    {
        while(i + swar_size_ <= s.len)
        {
            // skip a whole word when none of its bytes may need an escape
            swar_word mask = swar_squo_mask_emitter_(s.str + i);
            if C4_LIKELY(!mask)
            {
                i += swar_size_;
                continue;
            }
            // otherwise check only the flagged bytes. There is an
            // added difficulty here: escaping a newline will also
            // consume any following newlines, so it can go over the
            // number of bytes in this word, and consume more than the
            // current word.
            size_t maskbyteindex = 0; // counting from the word begin
            do
            {
                maskbyteindex = swar_pop_first_(mask);
                size_t itmp = i + maskbyteindex;
                em->write_(s.range(pos, itmp));
                // may consume several newlines, exceeding word size:
                pos = emit_scalar_squo_esc_(em, s, /*pos*/itmp, &itmp, ilevel);
                // set the index to the next unconsumed byte. that is
                // pos because that's after the last written byte:
                maskbyteindex = pos - i; // subtract i to transform back to wordsize
                if(maskbyteindex < C4_WORDSIZE)
                    mask = swar_clear_bytes_(mask, maskbyteindex);
                else
                    break;
            } while(mask);
            i += maskbyteindex; // may be larger than word size!!!
        }
    }
    for( ; i < s.len; ++i)
        if(s.str[i] == '\n' || s.str[i] == '\'')
            pos = emit_scalar_squo_esc_(em, s, pos, &i, ilevel);
    // write remaining characters at the end of the string
    if(pos < s.len)
        em->write_(s.sub(pos));
    em->write_('\'');
}


//-----------------------------------------------------------------------------
// BLOCK


template<class Emitter>
C4_NODISCARD size_t emit_scalar_literal_esc_newl_(Emitter *C4_RESTRICT em, csubstr s, size_t pos, size_t i, typename Emitter::indent_type ilevel)
{
    RYML_ASSERT_BASIC_(i < s.len);
    RYML_ASSERT_BASIC_(pos <= i);
    csubstr since_pos = s.range(pos, i+1); // include the newline
    em->indent_(ilevel + 1);
    em->write_(since_pos);
    pos = i+1; // already written
    return pos;
}


template<class Emitter>
void emit_scalar_literal_(Emitter *C4_RESTRICT em, csubstr s, typename Emitter::indent_type ilevel)
{
    RYML_ASSERT_BASIC_(s.find('\r') == csubstr::npos);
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
        if(trimmed.len < swar_min_len_)
        {
            for(size_t i = 0; i < trimmed.len; ++i)
                if(trimmed[i] == '\n')
                    pos = emit_scalar_literal_esc_newl_(em, trimmed, pos, i, ilevel);
        }
        else
        {
            void const *ptr;
            while((ptr = memchr(trimmed.str + pos, '\n', trimmed.len - pos))) // NOLINT
            {
                size_t i = static_cast<size_t>(static_cast<const char*>(ptr) - trimmed.str);
                RYML_ASSERT_BASIC_(i < trimmed.len);
                pos = emit_scalar_literal_esc_newl_(em, trimmed, pos, i, ilevel);
                RYML_ASSERT_BASIC_(pos <= trimmed.len);
            }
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
void emit_scalar_folded_(Emitter *C4_RESTRICT em, csubstr s, typename Emitter::indent_type ilevel)
{
    RYML_ASSERT_BASIC_(s.find('\r') == csubstr::npos);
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


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------


// not inlined: the other C0 controls are rare
template<class Emitter>
C4_NODISCARD C4_NO_INLINE size_t emit_json_write_scalar_c0ctrl_(Emitter *C4_RESTRICT em, csubstr s, size_t pos, size_t i)
{
    constexpr const char hexdigits[] = "0123456789abcdef";
    const uint8_t curr = static_cast<uint8_t>(s.str[i]);
    const char uesc[6] = {'\\', 'u', '0', '0', hexdigits[curr >> 4u], hexdigits[curr & 0xfu]};
    em->write_(s.range(pos, i));
    em->write_(csubstr(uesc, sizeof(uesc)));
    return i + 1;
}


// always inlined: '"', '\\' and '\n' can be frequent, and a call costs
// more than these two writes
template<class Emitter>
C4_NODISCARD C4_ALWAYS_INLINE size_t emit_json_write_scalar_esc_(Emitter *C4_RESTRICT em, csubstr s, size_t pos, size_t i)
{
    const uint8_t curr = static_cast<uint8_t>(s.str[i]);
    RYML_ASSERT_BASIC_(curr < UINT8_C(0x20) || curr == '"' || curr == '\\');
    csubstr esc;
    switch(curr)
    {
    case '"' : esc = "\\\""; break;
    case '\\': esc = "\\\\"; break;
    case '\n': esc = "\\n"; break;
    case '\t': esc = "\\t"; break;
    case '\r': esc = "\\r"; break;
    case '\b': esc = "\\b"; break;
    case '\f': esc = "\\f"; break;
    default:
        return emit_json_write_scalar_c0ctrl_(em, s, pos, i); // the other C0 controls
    }
    em->write_(s.range(pos, i));
    em->write_(esc);
    return i + 1;
}


template<class Emitter>
void emit_json_write_scalar_dquo_(Emitter *C4_RESTRICT em, csubstr s)
{
    em->write_('"');
    size_t i = 0;
    size_t pos = 0;
    if(s.len >= swar_min_len_)
    {
        for( ; i + swar_size_ <= s.len; i += swar_size_)
        {
            // skip a whole word when none of its bytes may need an escape
            swar_word mask = swar_json_mask_(s.str + i);
            if C4_LIKELY(!mask)
                continue;
            // otherwise check only the flagged bytes
            do {
                pos = emit_json_write_scalar_esc_(em, s, pos, i + swar_pop_first_(mask));
            } while(mask);
        }
    }
    for( ; i < s.len; ++i)
    {
        const uint8_t curr = static_cast<uint8_t>(s.str[i]);
        // RFC 8259 section 7 requires escaping only '"', '\\' and
        // U+0000..U+001F. Everything else, including U+007F and all
        // bytes >= 0x80, is written as is: UTF-8 is not validated here.
        if C4_LIKELY(curr >= UINT8_C(0x20) && curr != '"' && curr != '\\')
            continue;
        pos = emit_json_write_scalar_esc_(em, s, pos, i);
    }
    if(pos < s.len)
        em->write_(s.sub(pos));
    em->write_('"');
}


/** write a number in JSON syntax, which is stricter than the syntax
 * accepted by csubstr::is_number(): there is no leading '+' and no
 * leading zero, and there must be digits before and after the point.
 * @pre s.is_number() must be true */
template<class Emitter>
void emit_json_write_number_(Emitter *C4_RESTRICT em, csubstr s)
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


template<class Emitter>
C4_NODISCARD bool emit_json_maybe_write_naninf_(Emitter *C4_RESTRICT em, csubstr s)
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


} // namespace detail
} // namespace yml
} // namespace c4

#endif /* C4_YML_DETAIL_EMIT_SCALAR_HPP_ */
