#ifndef C4_YML_FILTER_PROCESSOR_HPP_
#define C4_YML_FILTER_PROCESSOR_HPP_

#ifndef C4_YML_ERROR_HPP_
#include "c4/yml/error.hpp"
#endif

#ifdef RYML_DBG
#include "c4/charconv.hpp"
#include "c4/yml/detail/dbgprint.hpp"
#endif

namespace c4 {
namespace yml {

/** @addtogroup doc_scalar_filter */
/** @{ */


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

/** Result for filtering a scalar which does not not fit in the intended
 * memory. */
struct FilterResult
{
    C4_ALWAYS_INLINE bool valid() const noexcept { return str.str != nullptr; }
    C4_ALWAYS_INLINE size_t required_len() const noexcept { return str.len; }
    C4_ALWAYS_INLINE csubstr get() const RYML_NOEXCEPT { RYML_ASSERT_BASIC_(valid()); return str; }
    csubstr str;
};
/** Result for filtering a scalar which does not fit in the intended
 * memory. */
struct FilterResultMidExtending
{
    C4_ALWAYS_INLINE bool valid() const noexcept { return str.str != nullptr; }
    C4_ALWAYS_INLINE size_t required_len() const noexcept { return reqlen; }
    C4_ALWAYS_INLINE csubstr get() const RYML_NOEXCEPT { RYML_ASSERT_BASIC_(valid()); return str; }
    csubstr str;
    size_t reqlen;
    size_t resume_pos;
};


//-----------------------------------------------------------------------------

/** Filters an input string into a different output string */
struct FilterProcessorSrcDst
{
    csubstr src;
    substr dst;
    size_t rpos; ///< read position
    size_t wpos; ///< write position

    C4_ALWAYS_INLINE FilterProcessorSrcDst(csubstr src_, substr dst_) noexcept
        : src(src_)
        , dst(dst_)
        , rpos(0)
        , wpos(0)
    {
        RYML_ASSERT_BASIC_(!dst.overlaps(src));
    }

    C4_ALWAYS_INLINE void setwpos(size_t wpos_) noexcept { wpos = wpos_; }
    C4_ALWAYS_INLINE void setpos(size_t rpos_, size_t wpos_) noexcept { rpos = rpos_; wpos = wpos_; }
    C4_ALWAYS_INLINE void set_at_end() noexcept { skip(src.len - rpos); }

    C4_ALWAYS_INLINE bool has_more_chars() const noexcept { return rpos < src.len; }
    C4_ALWAYS_INLINE bool has_more_chars(size_t maxpos) const noexcept { RYML_ASSERT_BASIC_(maxpos <= src.len); return rpos < maxpos; }

    C4_ALWAYS_INLINE csubstr rem() const noexcept { return src.sub(rpos); }
    C4_ALWAYS_INLINE csubstr sofar() const noexcept { return csubstr(dst.str, wpos <= dst.len ? wpos : dst.len); }
    C4_ALWAYS_INLINE FilterResult result() const noexcept
    {
        FilterResult ret;
        ret.str.str = wpos <= dst.len ? dst.str : nullptr;
        ret.str.len = wpos;
        return ret;
    }

    C4_ALWAYS_INLINE char curr() const noexcept { RYML_ASSERT_BASIC_(rpos < src.len); return src[rpos]; }
    C4_ALWAYS_INLINE char next() const noexcept { return rpos+1 < src.len ? src[rpos+1] : '\0'; }
    C4_ALWAYS_INLINE bool skipped_chars() const noexcept { return wpos != rpos; }

    C4_ALWAYS_INLINE void skip() noexcept { ++rpos; }
    C4_ALWAYS_INLINE void skip(size_t num) noexcept { rpos += num; }

    C4_ALWAYS_INLINE void set_at(size_t pos, char c) noexcept // NOLINT(readability-make-member-function-const)
    {
        RYML_ASSERT_BASIC_(pos < wpos);
        dst.str[pos] = c;
    }
    C4_ALWAYS_INLINE void set(char c) noexcept
    {
        if(wpos < dst.len)
            dst.str[wpos] = c;
        ++wpos;
    }
    C4_ALWAYS_INLINE void set(char c, size_t num) noexcept
    {
        RYML_ASSERT_BASIC_(num > 0);
        if(wpos + num <= dst.len)
            memset(dst.str + wpos, c, num);
        wpos += num;
    }

    C4_ALWAYS_INLINE void copy() noexcept
    {
        RYML_ASSERT_BASIC_(rpos < src.len);
        if(wpos < dst.len)
            dst.str[wpos] = src.str[rpos];
        ++wpos;
        ++rpos;
    }
    C4_ALWAYS_INLINE void copy(size_t num) noexcept
    {
        RYML_ASSERT_BASIC_(num);
        RYML_ASSERT_BASIC_(rpos+num <= src.len);
        if(wpos + num <= dst.len)
            memcpy(dst.str + wpos, src.str + rpos, num);
        wpos += num;
        rpos += num;
    }

    C4_ALWAYS_INLINE void translate_esc(char c) noexcept
    {
        if(wpos < dst.len)
            dst.str[wpos] = c;
        ++wpos;
        rpos += 2;
    }
    C4_ALWAYS_INLINE void translate_esc_bulk(const char *C4_RESTRICT s, size_t nw, size_t nr) noexcept
    {
        RYML_ASSERT_BASIC_(nw > 0);
        RYML_ASSERT_BASIC_(nr > 0);
        RYML_ASSERT_BASIC_(rpos+nr <= src.len);
        if(wpos+nw <= dst.len)
            memcpy(dst.str + wpos, s, nw);
        wpos += nw;
        rpos += 1 + nr;
    }
    C4_ALWAYS_INLINE void translate_esc_extending(const char *C4_RESTRICT s, size_t nw, size_t nr) noexcept
    {
        translate_esc_bulk(s, nw, nr);
    }
};


//-----------------------------------------------------------------------------
// filter in place

// debugging scaffold
/** @cond dev */
#if defined(RYML_DBG) && 0
#define _c4dbgip(...) _c4dbgpf(__VA_ARGS__)
#else
#define _c4dbgip(...)
#endif
/** @endcond */

/** Filters in place. While the result may be larger than the source,
 * any extending happens only at the end of the string (like on
 * literal/folded block scalars, where only the end may
 * extend). Consequently, it's impossible for characters to be left
 * unfiltered.
 *
 * @see FilterProcessorInplaceMidExtending */
struct FilterProcessorInplaceEndExtending
{
    substr src;  ///< the subject string
    size_t wcap; ///< write capacity - the capacity of the subject string's buffer
    size_t rpos; ///< read position
    size_t wpos; ///< write position

    C4_ALWAYS_INLINE FilterProcessorInplaceEndExtending(substr src_, size_t wcap_) noexcept
        : src(src_)
        , wcap(wcap_)
        , rpos(0)
        , wpos(0)
    {
        RYML_ASSERT_BASIC_(wcap >= src.len);
    }

    C4_ALWAYS_INLINE void setwpos(size_t wpos_) noexcept { wpos = wpos_; }
    C4_ALWAYS_INLINE void setpos(size_t rpos_, size_t wpos_) noexcept { rpos = rpos_; wpos = wpos_; }
    C4_ALWAYS_INLINE void set_at_end() noexcept { skip(src.len - rpos); }

    C4_ALWAYS_INLINE bool has_more_chars() const noexcept { return rpos < src.len; }
    C4_ALWAYS_INLINE bool has_more_chars(size_t maxpos) const noexcept { RYML_ASSERT_BASIC_(maxpos <= src.len); return rpos < maxpos; }

    C4_ALWAYS_INLINE FilterResult result() const noexcept
    {
        _c4dbgip("inplace: wpos={} wcap={} small={}", wpos, wcap, wpos > rpos);
        FilterResult ret;
        ret.str.str = (wpos <= wcap) ? src.str : nullptr;
        ret.str.len = wpos;
        return ret;
    }
    C4_ALWAYS_INLINE csubstr sofar() const noexcept { return csubstr(src.str, wpos <= wcap ? wpos : wcap); }
    C4_ALWAYS_INLINE csubstr rem() const noexcept { return src.sub(rpos); }

    C4_ALWAYS_INLINE char curr() const noexcept { RYML_ASSERT_BASIC_(rpos < src.len); return src[rpos]; }
    C4_ALWAYS_INLINE char next() const noexcept { return rpos+1 < src.len ? src[rpos+1] : '\0'; }

    C4_ALWAYS_INLINE void skip() noexcept { ++rpos; }
    C4_ALWAYS_INLINE void skip(size_t num) noexcept { rpos += num; }

    void set_at(size_t pos, char c) noexcept
    {
        RYML_ASSERT_BASIC_(pos < wpos);
        const size_t save = wpos;
        wpos = pos;
        set(c);
        wpos = save;
    }
    void set(char c) noexcept
    {
        if(wpos < wcap)  // respect write-capacity
            src.str[wpos] = c;
        ++wpos;
    }
    void set(char c, size_t num) noexcept
    {
        RYML_ASSERT_BASIC_(num);
        if(wpos + num <= wcap)  // respect write-capacity
            memset(src.str + wpos, c, num);
        wpos += num;
    }

    void copy() noexcept
    {
        RYML_ASSERT_BASIC_(wpos <= rpos);
        RYML_ASSERT_BASIC_(rpos < src.len);
        if(wpos < wcap)  // respect write-capacity
            src.str[wpos] = src.str[rpos];
        ++rpos;
        ++wpos;
    }
    void copy(size_t num) noexcept
    {
        RYML_ASSERT_BASIC_(num);
        RYML_ASSERT_BASIC_(rpos+num <= src.len);
        RYML_ASSERT_BASIC_(wpos <= rpos);
        if(wpos + num <= wcap)  // respect write-capacity
        {
            if(wpos + num <= rpos) // there is no overlap
                memcpy(src.str + wpos, src.str + rpos, num);
            else                   // there is overlap
                memmove(src.str + wpos, src.str + rpos, num);
        }
        rpos += num;
        wpos += num;
    }

    void translate_esc(char c) noexcept
    {
        RYML_ASSERT_BASIC_(rpos + 2 <= src.len);
        RYML_ASSERT_BASIC_(wpos <= rpos);
        if(wpos < wcap) // respect write-capacity
            src.str[wpos] = c;
        rpos += 2; // add 1u to account for the escape character
        ++wpos;
    }

    void translate_esc_bulk(const char *C4_RESTRICT s, size_t nw, size_t nr) noexcept
    {
        RYML_ASSERT_BASIC_(nw > 0);
        RYML_ASSERT_BASIC_(nr > 0);
        RYML_ASSERT_BASIC_(nw <= nr + 1u);
        RYML_ASSERT_BASIC_(rpos+nr <= src.len);
        RYML_ASSERT_BASIC_(wpos <= rpos);
        const size_t wpos_next = wpos + nw;
        const size_t rpos_next = rpos + nr + 1u; // add 1u to account for the escape character
        RYML_ASSERT_BASIC_(wpos_next <= rpos_next);
        if(wpos_next <= wcap)
            memcpy(src.str + wpos, s, nw);
        rpos = rpos_next;
        wpos = wpos_next;
    }

    C4_ALWAYS_INLINE void translate_esc_extending(const char *C4_RESTRICT s, size_t nw, size_t nr) noexcept
    {
        translate_esc_bulk(s, nw, nr);
    }
};


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

/** Filters in place. The result may be larger than the source, and
 * extending may happen anywhere. As a result, some characters may be
 * left unfiltered when there is no slack in the buffer and the
 * write-position would overlap the read-position. Consequently, it's
 * possible for characters to be left unfiltered. In YAML, this
 * happens only with double-quoted strings, and only with a small
 * number of escape sequences such as `\L` which is substituted by three
 * bytes. These escape sequences cause a call to translate_esc_extending()
 * which is the only entry point to this unfiltered situation.
 *
 * @see FilterProcessorInplaceEndExtending */
struct FilterProcessorInplaceMidExtending
{
    substr src;  ///< the subject string
    size_t wcap; ///< write capacity - the capacity of the subject string's buffer
    size_t rpos; ///< read position
    size_t wpos; ///< write position
    size_t maxcap; ///< watermark of the max capacity needed for filtering
                   ///< the string. This may be larger than the final size,
                   ///< because the string may both enlarge and shrink
                   ///< while filtering.
    size_t first_unfiltered; ///< first character left unfiltered,
                             ///< either because of lack of capacity
                             ///< or because of read-write overlap (wpos > rpos)

    C4_ALWAYS_INLINE FilterProcessorInplaceMidExtending(substr src_, size_t wcap_) noexcept
        : src(src_)
        , wcap(wcap_)
        , rpos(0)
        , wpos(0)
        , maxcap(src.len)
        , first_unfiltered(npos)
    {
        RYML_ASSERT_BASIC_(wcap >= src.len);
    }

    C4_ALWAYS_INLINE void setwpos(size_t wpos_) noexcept { wpos = wpos_; }
    C4_ALWAYS_INLINE void setpos(size_t rpos_, size_t wpos_) noexcept { rpos = rpos_; wpos = wpos_; }
    C4_ALWAYS_INLINE void set_at_end() noexcept { skip(src.len - rpos); }

    C4_ALWAYS_INLINE bool has_more_chars() const noexcept { return rpos < src.len; }
    C4_ALWAYS_INLINE bool has_more_chars(size_t maxpos) const noexcept { RYML_ASSERT_BASIC_(maxpos <= src.len); return rpos < maxpos; }

    C4_ALWAYS_INLINE bool _unf_ok() const noexcept { return first_unfiltered == npos; }
    C4_ALWAYS_INLINE bool _unf_chk(size_t num) noexcept
    {
        if(first_unfiltered != npos)
            return false;
        bool ret = wpos + num <= wcap && wpos <= rpos;
        if(!ret)
        {
            _c4dbgip("inplace: set first unfiltered={}   maxcap={}->{}!", wpos, maxcap, (wpos+1u > maxcap ? wpos+1u : maxcap));
            first_unfiltered = wpos;
        }
        return ret;
    }
    C4_ALWAYS_INLINE bool _unf_chk_shift(size_t num, size_t shift) noexcept
    {
        if(first_unfiltered != npos)
            return false;
        bool ret = wpos + num <= wcap && wpos <= rpos && src.len + shift <= wcap;
        if(!ret)
        {
            _c4dbgip("inplace: set first unfiltered={}   maxcap={}->{}!", wpos, maxcap, (wpos+1u > maxcap ? wpos+1u : maxcap));
            first_unfiltered = wpos;
        }
        return ret;
    }
    C4_ALWAYS_INLINE void _bumpw(size_t num) noexcept
    {
        wpos += num;
        maxcap = wpos > maxcap ? wpos : maxcap;
    }
    C4_ALWAYS_INLINE void _bumprw(size_t numr, size_t numw) noexcept
    {
        rpos += numr;
        wpos += numw;
        maxcap = wpos > maxcap ? wpos : maxcap;
    }

    C4_ALWAYS_INLINE FilterResultMidExtending result() const noexcept
    {
        _c4dbgip("inplace: wpos={} wcap={} unfiltered={} maxcap={}", this->wpos, this->wcap, this->unfiltered_chars, this->maxcap);
        FilterResultMidExtending ret;
        ret.str.str = _unf_ok() ? src.str : nullptr;
        ret.str.len = wpos;
        ret.reqlen = maxcap;
        ret.resume_pos = first_unfiltered;
        return ret;
    }
    C4_ALWAYS_INLINE csubstr sofar() const noexcept { return csubstr(src.str, wpos <= wcap ? wpos : wcap); }
    C4_ALWAYS_INLINE csubstr rem() const noexcept { return src.sub(rpos); }

    C4_ALWAYS_INLINE char curr() const noexcept { RYML_ASSERT_BASIC_(rpos < src.len); return src[rpos]; }
    C4_ALWAYS_INLINE char next() const noexcept { return rpos+1 < src.len ? src[rpos+1] : '\0'; }

    C4_ALWAYS_INLINE void skip() noexcept { ++rpos; }
    C4_ALWAYS_INLINE void skip(size_t num) noexcept { rpos += num; }

    void set_at(size_t pos, char c) noexcept
    {
        RYML_ASSERT_BASIC_(pos < wpos);
        const size_t save = wpos;
        wpos = pos;
        set(c);
        wpos = save;
    }
    void set(char c) noexcept
    {
        if(_unf_chk(1))  // respect write-capacity
            src.str[wpos] = c;
        _bumpw(1);
    }
    void set(char c, size_t num) noexcept
    {
        RYML_ASSERT_BASIC_(num);
        if(_unf_chk(num))  // respect write-capacity
            memset(src.str + wpos, c, num);
        _bumpw(num);
    }

    void copy() noexcept
    {
        RYML_ASSERT_BASIC_(rpos < src.len);
        if(_unf_chk(1))
            src.str[wpos] = src.str[rpos];
        _bumprw(1, 1);
    }
    void copy(size_t num) noexcept
    {
        RYML_ASSERT_BASIC_(num);
        RYML_ASSERT_BASIC_(rpos+num <= src.len);
        if(_unf_chk(num))
        {
            if(wpos + num <= rpos) // there is no overlap
                memcpy(src.str + wpos, src.str + rpos, num);
            else                   // there is overlap
                memmove(src.str + wpos, src.str + rpos, num);
        }
        _bumprw(num, num);
    }

    void translate_esc(char c) noexcept
    {
        RYML_ASSERT_BASIC_(rpos + 2 <= src.len);
        if(_unf_chk(1))
            src.str[wpos] = c;
        _bumprw(2, 1);
    }

    C4_NO_INLINE void translate_esc_bulk(const char *C4_RESTRICT s, size_t nw, size_t nr) noexcept
    {
        RYML_ASSERT_BASIC_(!csubstr(s, nw).overlaps(src));
        RYML_ASSERT_BASIC_(rpos+nr <= src.len);
        RYML_ASSERT_BASIC_(nw > 0);
        RYML_ASSERT_BASIC_(nr > 0);
        RYML_ASSERT_BASIC_(nr+1u >= nw);
        if(_unf_chk(nw))  // respect write-capacity
            memcpy(src.str + wpos, s, nw);
        _bumprw(nr + 1, nw); // add 1 to read, to account for the escape character
    }

    C4_NO_INLINE void translate_esc_extending(const char *C4_RESTRICT s, size_t nw, size_t nr) noexcept
    {
        RYML_ASSERT_BASIC_(!csubstr(s, nw).overlaps(src));
        RYML_ASSERT_BASIC_(rpos+nr <= src.len);
        RYML_ASSERT_BASIC_(nw > 0);
        RYML_ASSERT_BASIC_(nr > 0);
        RYML_ASSERT_BASIC_(nr+1u < nw);
        size_t wpos_next = wpos + nw;
        size_t rpos_next = rpos + nr + 1u; // add 1u to account for the escape character
        if(wpos_next <= rpos_next) // read and write do not overlap. just do a vanilla copy.
        {
            if(_unf_chk(nw))  // respect write-capacity
                memcpy(src.str + wpos, s, nw);
            _bumprw(nr + 1, nw); // add 1 to read, to account for the escape character
        }
        else // there is read-write overlap. move the (yet-to-be-read) string to the right.
        {
            RYML_ASSERT_BASIC_(wpos_next > rpos_next);
            const size_t remread = src.len - rpos_next;
            const size_t shift = remread ? wpos_next - rpos_next : 0;
            if(shift)
            {
                maxcap = src.len + shift > maxcap ? src.len + shift : maxcap;
                if(_unf_chk_shift(nw, shift))
                {
                    RYML_ASSERT_BASIC_(remread);
                    src.len += shift; // extend the string up to capacity
                    memmove(src.str + wpos_next, src.str + rpos_next, remread);
                    memcpy(src.str + wpos, s, nw);
                    rpos = wpos_next; // wpos, not rpos
                    wpos = wpos_next;
                }
                else
                {
                    rpos = rpos_next;
                    wpos = wpos_next;
                }
            }
            else // at the end
            {
                if(_unf_chk(nw))
                    memcpy(src.str + wpos, s, nw);
                rpos = rpos_next;
                wpos = wpos_next;
            }
            maxcap = wpos > maxcap ? wpos : maxcap;
        }
    }
};

#undef _c4dbgip


/** @} */

} // namespace yml
} // namespace c4

#endif /* C4_YML_FILTER_PROCESSOR_HPP_ */
