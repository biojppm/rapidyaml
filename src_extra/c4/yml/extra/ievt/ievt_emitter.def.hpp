#ifndef C4_YML_EXTRA_EMITTER_INTS_DEF_HPP_
#define C4_YML_EXTRA_EMITTER_INTS_DEF_HPP_

/** @file ievt_emitter.def.hpp */

#ifndef C4_YML_EXTRA_IEVT_IEVT_EMITTER_HPP_
#include "c4/yml/extra/ievt/ievt_emitter.hpp"
#endif
#ifndef C4_YML_ERROR_HPP_
#include "c4/yml/error.hpp"
#endif
#ifndef C4_YML_DETAIL_EMIT_SCALAR_HPP_
#include "c4/yml/detail/emit_scalar.hpp"
#endif


C4_SUPPRESS_WARNING_PUSH
C4_SUPPRESS_WARNING_GCC_CLANG("-Wold-style-cast")
C4_SUPPRESS_WARNING_GCC("-Wuseless-cast")
C4_SUPPRESS_WARNING_MSVC(5054) // '|': deprecated between enumerations of different types
#if defined(__GNUC__) && (__GNUC__ > 8)
C4_SUPPRESS_WARNING_GCC("-Wdeprecated-enum-enum-conversion")
#endif
#if defined(__clang__) && (__clang_major__ >= 10)
C4_SUPPRESS_WARNING_CLANG("-Wdeprecated-anon-enum-enum-conversion")
#endif
// NOLINTBEGIN(*-signed-bitwise,*avoid-c-style-cast,*avoid-goto)

namespace c4 {
namespace yml {
namespace extra {
namespace ievt {

/** @cond dev */

namespace detail {
enum : evt_bits { // NOLINT
    styles_ievt_quot = ievt::SQUO|ievt::DQUO|ievt::LITL|ievt::FOLD,
    styles_ievt_sclr = ievt::PLAI|styles_ievt_quot,
    styles_ievt_cont = /*ievt::BLCK|*/ievt::FLOW|ievt::FSL_|ievt::FML1|ievt::FMLN,
};
C4_ALWAYS_INLINE bool query_blck_cont_(evt_bits evt) noexcept
{
    return !(evt & ievt::FLOW);
}
C4_ALWAYS_INLINE bool query_blck_cont_or_(evt_bits evt, evt_bits flowstyle) noexcept
{
    return (evt & flowstyle) || /*blck*/!(evt & ievt::FLOW);
}
inline bool scalar_key_requires_qmark_block(evt_bits evt, csubstr key) noexcept
{
    if(evt & (ievt::LITL|ievt::FOLD))
        return true;
    // an implicit key must fit in one line, so a key taking several
    // lines needs the '?'. Double-quoted keys have their newlines escaped.
    if((evt & ievt::DQUO) || key.first_of('\n') == npos)
        return false;
    return (evt & styles_ievt_sclr) || !(scalar_style_choose_block_ievt(key) & ievt::DQUO);
}
/** adapt a plain scalar from a block container which is written as
 * flow because it is inside another flow container */
inline evt_bits scalar_style_block_to_flow(evt_bits evt, csubstr scalar) noexcept
{
    const char quote = yml::detail::plain_scalar_quote_(scalar, (evt & ievt::KEY_) != 0, /*flow*/true);
    return !quote ? evt : ((evt & ~ievt::PLAI) | (quote == '"' ? ievt::DQUO : ievt::SQUO));
}
inline bool isempty(evt_bits const* C4_RESTRICT evts, evt_size pos)
{
    RYML_ASSERT_BASIC_(detail::seqormap(evts[pos]));
    ++pos;
    while(true)
    {
        if(evts[pos] & (ievt::SCLR|ievt::BEG_|ievt::TAG_|ievt::ANCH|ievt::ALIA|ievt::RREF)) // RREFs are never empty
            return false;
        else if(evts[pos] & ievt::END_)
            return true;
        pos = nextpos(evts, pos);
    }
}
} // namespace detail


//-----------------------------------------------------------------------------

template<class Writer>
void IevtEmitter<Writer>::emit_as(EmitType_e type,
                                  evt_bits const* evts,
                                  evt_size evts_size,
                                  evt_size pos,
                                  csubstr src,
                                  csubstr arena)
{
    RYML_ASSERT_BASIC_(evts || !evts_size);
    RYML_ASSERT_BASIC_(pos <= evts_size);
    if(!evts || !evts_size)
        return;
    m_evts = evts;
    m_evts_size = evts_size;
    m_src = src;
    m_arena = arena;
    m_col = 0;
    m_depth = 0;
    m_ilevel = 0;
    m_pws = PWS_NONE_;
    m_flow_pws = {};
    if(type == EMIT_YAML)
        emit_yaml_(pos);
    else if(type == EMIT_JSON)
        emit_json_(pos);
    else
        RYML_ERR_BASIC_("unknown emit type"); // LCOV_EXCL_LINE
    m_evts = nullptr;
    m_evts_size = 0;
    m_src = {};
    m_arena = {};
}


//-----------------------------------------------------------------------------

// The startup logic is made complicated from it having to accept
// initial non-root nodes, and having to deal with tricky tokens like
// doc separators, anchors, tags, optional keys or dashes, and
// comments.
//
// This function kickstarts the tree descent by handling all the
// initial and final logic at the top-level scope, thus avoiding
// top-level kickstart branches in the recursive descending code
// (which should be oblivious of such logic). This makes the recursive
// descending code a lot simpler.

template<class Writer>
void IevtEmitter<Writer>::emit_yaml_(evt_size pos)
{
    const detail::EmitKickoff ek = detail::kickoff_emit(m_evts, m_evts_size, pos, m_opts);

    evt_bits evt = m_evts[ek.valpos];
    if(ek.emit_dash)
    {
        ++m_ilevel;
        write_("- ");
    }
    else if(ek.emit_key)
    {
        pos = kickoff_key(pos, ek.keypos);
        if(detail::seqormap(evt) && detail::query_blck_cont_(evt))
            pend_newl_();
    }

    bool flushpws = false;

    // emit the payload
    if(detail::hasall(evt, ievt::BSTR))
    {
        RYML_ASSERT_BASIC_(m_ilevel == 0);
        pos = visit_stream_(pos);
    }
    else if(detail::hasall(evt, ievt::BDOC))
    {
        RYML_ASSERT_BASIC_(m_ilevel == 0);
        bool expl = evt & ievt::FLOW;
        if(expl)
        {
            write_("---");
            pend_space_();
        }
        pos = visit_doc_(pos, expl);
    }
    else if(detail::seqormap(evt))
    {
        {
            evt_size nextpos = write_tag_or_anchor(pos, ek.valpos);
            if(nextpos > pos && detail::seqormap(evt) && detail::query_blck_cont_(evt))
                pend_newl_();
            pos = nextpos;
        }
        pos = visit_blck_container_(pos);
        if(evt & ievt::FMLX)
        {
            pend_newl_();
            flushpws = true;
        }
    }
    else if(evt & (ievt::SCLR|ievt::ALIA))
    {
        pos = write_tag_or_anchor(pos, ek.valpos);
        pos = visit_doc_val_(pos);
    }

    // emit closing tokens
    if(ek.emit_dash || ek.emit_key)
    {
        --m_ilevel;
        pend_newl_();
        flushpws = true;
    }

    if(!ek.parent
       || flushpws
       || !(evt & ievt::SCLR)
       || !(evt & ievt::PLAI))
    {
        write_pws_and_pend_(PWS_NONE_);
    }
}

template<class Writer>
evt_size IevtEmitter<Writer>::write_tag_or_anchor(evt_size pos, evt_size dst)
{
    RYML_ASSERT_BASIC_(pos < m_evts_size);
    RYML_ASSERT_BASIC_(dst < m_evts_size);
    while(pos < dst)
    {
        const evt_bits evt = m_evts[pos];
        if(evt & ievt::ANCH)
        {
            write_pws_and_pend_(PWS_SPACE_);
            write_('&');
            write_(getstr_(pos));
            pos += 3;
        }
        else if(evt & ievt::TAG_)
        {
            write_pws_and_pend_(PWS_SPACE_);
            write_tag_(getstr_(pos));
            pos += 3;
        }
        else
        {
            pos += ievt::nextstep(evt); // LCOV_EXCL_LINE
        }
    }
    return pos;
}

template<class Writer>
evt_size IevtEmitter<Writer>::kickoff_key(evt_size pos, evt_size keypos)
{
    RYML_ASSERT_BASIC_(pos < m_evts_size);
    evt_bits evt = m_evts[keypos];
    if(evt & (ievt::SCLR|ievt::ALIA))
    {
        csubstr key = getstr_(keypos);
        const bool qmrk = (evt & ievt::SCLR) && detail::scalar_key_requires_qmark_block(evt, key);
        if(qmrk)
        {
            write_('?');
            pend_space_();
        }
        pos = write_tag_or_anchor(pos, keypos);
        if(evt & ievt::SCLR)
        {
            if(!(evt & detail::styles_ievt_sclr))
                evt |= detail::scalar_style_choose_block_ievt(key);
            write_pws_and_pend_(PWS_NONE_);
            // a document marker followed by ':' is a valid key at 0-indentation,
            // and indenting it would break the map
            const bool is_marker = m_ilevel == 0
                && (key.begins_with("---") || key.begins_with("..."))
                && (key.len == 3 || (key.str[3] != ' ' && key.str[3] != '\t' && key.str[3] != '\n'));
            m_ilevel += is_marker;
            blck_write_scalar_(key, evt);
            m_ilevel -= is_marker;
        }
        else
        {
            write_pws_and_pend_(PWS_SPACE_); // pend the space after the alias
            write_ref_(key);
        }
        if(qmrk)
            pend_newl_();
        write_pws_and_pend_(PWS_SPACE_);
        write_(':');
        ++m_ilevel;
    }
    else
    {
        RYML_ASSERT_BASIC_(detail::seqormap(evt));
        evt_bits keystyle = (evt & detail::styles_ievt_cont);
        write_('?');
        pend_space_();
        pos = write_tag_or_anchor(pos, keypos);
        ++m_ilevel;
        if(!keystyle)
            pend_newl_();
        pos = visit_blck_container_(pos);
        --m_ilevel;
        pend_newl_();
        write_pws_and_pend_(PWS_SPACE_);
        write_(':');
        ++m_ilevel;
    }
    return pos;
}


//-----------------------------------------------------------------------------

template<class Writer>
evt_size IevtEmitter<Writer>::visit_stream_(evt_size pos)
{
    m_ilevel = 0;
    bool has_tagh = false;
    while(pos < m_evts_size)
    {
        evt_bits evt = m_evts[pos];
        if(detail::hasall(evt, ievt::BDOC))
        {
            bool expl = (evt & ievt::FLOW) || has_tagh;
            if(expl)
            {
                if(has_tagh)
                    pend_newl_();
                write_pws_and_pend_(PWS_SPACE_);
                write_("---");
            }
            has_tagh = false;
            RYML_ASSERT_BASIC_(pos + 1 < m_evts_size);
            if(detail::hasnone(m_evts[pos + 1], ievt::EDOC))
            {
                pos = visit_doc_(pos, expl);
            }
        }
        else if(evt & ievt::YAML)
        {
            write_pws_and_pend_(PWS_NEWL_);
            write_("%YAML ");
            write_(getstr_(pos));
            pos += 3;
        }
        else if(evt & ievt::TAGH)
        {
            RYML_ASSERT_BASIC_(m_evts[pos + 3] & ievt::TAGP);
            write_pws_and_pend_(PWS_NEWL_);
            write_("%TAG ");
            write_(getstr_(pos));
            write_(' ');
            pos += 3;
            write_(getstr_(pos));
            pos += 3;
            has_tagh = true;
        }
        else
        {
            pos += ievt::nextstep(evt); // LCOV_EXCL_LINE
        }
    }
    return pos;
}


//-----------------------------------------------------------------------------

template<class Writer>
evt_size IevtEmitter<Writer>::visit_doc_val_(evt_size pos)
{
    // some plain scalars such as '...' and '---' must not
    // appear at 0-indentation
    evt_bits evt = m_evts[pos];
    RYML_ASSERT_BASIC_(evt & (ievt::SCLR|ievt::ALIA));
    RYML_ASSERT_BASIC_(evt & (ievt::VAL_|ievt::KEY_));
    const csubstr val = getstr_(pos);
    if(!(evt & ievt::ALIA))
    {
        evt_bits valstyle = evt & detail::styles_ievt_sclr;
        const bool is_ambiguous = ((evt & ievt::PLAI) || !valstyle)
            && (val.begins_with("...") || val.begins_with("---"));
        if(!valstyle)
            valstyle = detail::scalar_style_choose_block_ievt(val);
        if(is_ambiguous)
        {
            ++m_ilevel;
            if(m_pws != PWS_NONE_)
                pend_newl_();
            else
                indent_(m_ilevel);
        }
        else if(val.empty() && (valstyle & ievt::PLAI))
        {
            pend_none_();
        }
        write_pws_and_pend_(PWS_NONE_);
        blck_write_scalar_(val, valstyle);
        if(is_ambiguous)
            --m_ilevel;
    }
    else
    {
        write_pws_and_pend_(PWS_NONE_);
        write_ref_(val);
    }
    return pos;
}


//-----------------------------------------------------------------------------

template<class Writer>
evt_size IevtEmitter<Writer>::visit_doc_(evt_size pos, bool begin_expl)
{
    RYML_ASSERT_BASIC_(detail::hasall(m_evts[pos], ievt::BDOC));
    ++pos;
    bool anchor_or_tag = false;
    bool was_flow_container = false;
    while(pos < m_evts_size)
    {
        evt_bits evt = m_evts[pos];
        if(detail::seqormap(evt))
        {
            if(evt & ievt::FLOW)
            {
                was_flow_container = true;
                pos = visit_flow_container_(pos);
                if(evt & ievt::FMLX)
                    pend_newl_();
            }
            else
            {
                // empty containers are always written in flow style
                was_flow_container = detail::isempty(m_evts, pos);
                if(begin_expl || anchor_or_tag)
                    pend_newl_();
                pos = visit_blck_container_(pos);
            }
            anchor_or_tag = false;
        }
        else if(evt & ievt::SCLR)
        {
            RYML_ASSERT_BASIC_(evt & ievt::VAL_);
            pos = visit_doc_val_(pos);
            pend_newl_();
            pos += 3;
        }
        else if(evt & ievt::ANCH)
        {
            anchor_or_tag = true;
            write_pws_and_pend_(PWS_SPACE_);
            write_('&');
            write_(getstr_(pos));
            pos += 3;
        }
        else if(evt & ievt::TAG_)
        {
            anchor_or_tag = true;
            write_pws_and_pend_(PWS_SPACE_);
            write_tag_(getstr_(pos));
            pos += 3;
        }
        else if(evt & ievt::ALIA)
        {
            write_pws_and_pend_(PWS_NEWL_);
            write_ref_(getstr_(pos));
            pos += 3;
        }
        else if(detail::hasall(evt, ievt::EDOC))
        {
            // is there a better way?
            if(was_flow_container && (begin_expl || (evt & ievt::FLOW) || detail::has_next_doc_and_is_expl_(m_evts, m_evts_size, pos)))
            {
                pend_newl_();
            }
            if(evt & ievt::FLOW)
            {
                write_pws_and_pend_(PWS_NEWL_);
                write_("...");
            }
            ++pos;
            break;
        }
        else
        {
            pos += ievt::nextstep(evt); // LCOV_EXCL_LINE
        }
    }
    return pos;
}


//-----------------------------------------------------------------------------

template<class Writer>
evt_size IevtEmitter<Writer>::visit_blck_container_(evt_size pos)
{
    evt_bits evt = m_evts[pos];
    RYML_ASSERT_BASIC_(detail::seqormap(evt));
    RYML_ASSERT_BASIC_(pos + 1 < m_evts_size);
    if(!(evt & (ievt::FLOW|ievt::FSL_|ievt::FMLX))) // NOLINT(*nested-if)
        if(detail::isempty(m_evts, pos))
            evt |= ievt::FLOW|ievt::FSL_;
    write_pws_and_pend_(PWS_NONE_);
    if(evt & ievt::FSL_)
        pos = visit_flow_sl_(pos);
    else if(evt & ievt::FMLX)
        pos = visit_flow_ml_(pos);
    else
        pos = visit_blck_(pos);
    RYML_ASSERT_BASIC_(!(evt & ievt::END_));
    return pos;
}

template<class Writer>
evt_size IevtEmitter<Writer>::visit_flow_container_(evt_size pos)
{
    evt_bits evt = m_evts[pos];
    RYML_ASSERT_BASIC_(detail::seqormap(evt));
    RYML_ASSERT_BASIC_(pos + 1 < m_evts_size);
    if(!(evt & (ievt::FLOW|ievt::FSL_|ievt::FMLX)))
        evt |= ievt::FLOW|ievt::FSL_;
    write_pws_and_pend_(PWS_NONE_);
    if(evt & ievt::FMLX)
        pos = visit_flow_ml_(pos);
    else
        pos = visit_flow_sl_(pos);
    RYML_ASSERT_BASIC_(!(evt & ievt::END_));
    return pos;
}


//-----------------------------------------------------------------------------

template<class Writer>
evt_size IevtEmitter<Writer>::visit_blck_(evt_size pos)
{
    evt_bits evt = m_evts[pos];
    RYML_ASSERT_BASIC_(!(evt & ievt::STRM));
    RYML_ASSERT_BASIC_(detail::seqormap(evt) || detail::hasall(evt, ievt::BDOC));
    if C4_UNLIKELY(m_depth > (evt_size)m_opts.max_depth())
        RYML_ERR_BASIC_("max depth exceeded");
    if(detail::hasall(evt, ievt::BSEQ))
    {
        pos = visit_blck_seq_(pos);
    }
    else
    {
        RYML_ASSERT_BASIC_(detail::hasall(evt, ievt::BMAP));
        pos = visit_blck_map_(pos);
    }
    return pos;
}


//-----------------------------------------------------------------------------

template<class Writer>
evt_size IevtEmitter<Writer>::visit_flow_sl_(evt_size pos)
{
    evt_bits evt = m_evts[pos];
    RYML_ASSERT_BASIC_(!(evt & ievt::STRM));
    RYML_ASSERT_BASIC_(detail::seqormap(evt) || detail::hasall(evt, ievt::BDOC));
    if C4_UNLIKELY(m_depth > (evt_size)m_opts.max_depth())
        RYML_ERR_BASIC_("max depth exceeded");
    if(evt & ievt::SEQ_)
    {
        pos = visit_flow_sl_seq_(pos);
    }
    else
    {
        RYML_ASSERT_BASIC_(evt & ievt::MAP_);
        pos = visit_flow_sl_map_(pos);
    }
    return pos;
}


//-----------------------------------------------------------------------------

template<class Writer>
evt_size IevtEmitter<Writer>::visit_flow_ml_(evt_size pos)
{
    evt_bits evt = m_evts[pos];
    RYML_ASSERT_BASIC_(!(evt & ievt::STRM));
    RYML_ASSERT_BASIC_(detail::seqormap(evt) || detail::hasall(evt, ievt::BDOC));
    if C4_UNLIKELY(m_depth > (evt_size)m_opts.max_depth())
        RYML_ERR_BASIC_("max depth exceeded");
    if(evt & ievt::SEQ_)
    {
        pos = visit_flow_ml_seq_(pos);
    }
    else
    {
        RYML_ASSERT_BASIC_(evt & ievt::MAP_);
        pos = visit_flow_ml_map_(pos);
    }
    return pos;
}


//-----------------------------------------------------------------------------

template<class Writer>
evt_size IevtEmitter<Writer>::visit_blck_seq_(evt_size pos)
{
    RYML_ASSERT_BASIC_(detail::hasall(m_evts[pos], ievt::BSEQ));
    RYML_ASSERT_BASIC_(pos + 1 < m_evts_size);
    ++pos;
    bool newval = true;
    bool has_tag_or_anchor = false;
    evt_bits evt = {};
    while(pos < m_evts_size)
    {
        evt = m_evts[pos];
        if(detail::hasall(evt, ievt::ESEQ))
        {
            ++pos;
            break;
        }
        if(newval)
        {
            write_pws_and_pend_(PWS_SPACE_); // pend the space after the following dash
            write_('-');
            newval = false;
        }
        if(evt & ievt::SCLR)
        {
            write_pws_and_pend_(PWS_NEWL_);
            const csubstr val = getstr_(pos);
            if(!(evt & detail::styles_ievt_sclr))
                evt |= detail::scalar_style_choose_block_ievt(val);
            blck_write_scalar_(val, evt);
            pos += 3;
            goto nextval;
        }
        else if(detail::seqormap(evt))
        {
            if(has_tag_or_anchor)
            {
                bool blck = detail::hasnone(evt, detail::styles_ievt_cont);
                bool empty = (m_evts[pos + 1] & ievt::END_);
                if(!empty && blck)
                    pend_newl_();
            }
            ++m_depth;
            ++m_ilevel;
            pos = visit_blck_container_(pos);
            --m_depth;
            --m_ilevel;
            pend_newl_();
            goto nextval; // NOLINT
        }
        else if(evt & ievt::ALIA)
        {
            write_pws_and_pend_(PWS_NEWL_);
            write_ref_(getstr_(pos));
            pos += 3;
            goto nextval; // NOLINT
        }
        else if(evt & ievt::ANCH)
        {
            has_tag_or_anchor = true;
            write_pws_and_pend_(PWS_SPACE_);
            write_('&');
            write_(getstr_(pos));
            pos += 3;
        }
        else if(evt & ievt::TAG_)
        {
            has_tag_or_anchor = true;
            write_pws_and_pend_(PWS_SPACE_);
            write_tag_(getstr_(pos));
            pos += 3;
        }
        else if(evt & ievt::RREF)
        {
            pos = rref_start_(pos);
        }
        else
        {
            pos += ievt::nextstep(evt); // LCOV_EXCL_LINE
        }
        continue;
    nextval:
        newval = true;
        has_tag_or_anchor = false;
        if(rref_active_())
            pos = rref_check_skip_zeroes_(pos);
        else
            pos = maybe_skip_zeroes_(pos);
    }
    return pos;
}


//-----------------------------------------------------------------------------


template<class Writer>
C4_NODISCARD bool IevtEmitter<Writer>::key_requires_qmark_block_(evt_size pos) RYML_NOEXCEPT
{
    const evt_bits bits = detail::get_all_bits_key_or_val_(m_evts, m_evts_size, pos);
    if(bits & detail::mask_seqmap)
        return true;
    if(!(bits & ievt::SCLR))
        return false;
    while(!(m_evts[pos] & ievt::SCLR)) // skip the anchor and the tag
        pos = ievt::nextpos(m_evts, pos);
    return detail::scalar_key_requires_qmark_block(m_evts[pos], getstr_(pos));
}

template<class Writer>
evt_size IevtEmitter<Writer>::visit_blck_map_(evt_size pos)
{
    RYML_ASSERT_BASIC_(pos + 1 < m_evts_size);
    RYML_ASSERT_BASIC_(detail::hasall(m_evts[pos], ievt::BMAP));
    bool statenew = true;
    bool statekey = true;
    bool qmrk = false;
    ++pos;
    evt_bits evt = {};
    while(pos < m_evts_size)
    {
        evt = m_evts[pos];
        if(detail::hasall(evt, ievt::EMAP))
        {
            ++pos;
            break;
        }
        else if(evt & ievt::RREF)
        {
            pos = rref_start_(pos);
            continue;
        }
        if(statenew && (evt & (~ievt::PEX2)))
        {
            if(statekey)
            {
                qmrk = key_requires_qmark_block_(pos);
                if(!qmrk)
                {
                    write_pws_and_pend_(PWS_NONE_);
                }
                else
                {
                    write_pws_and_pend_(PWS_SPACE_);
                    write_('?');
                }
            }
            else
            {
                write_pws_and_pend_(PWS_SPACE_);
                write_(':');
            }
            statenew = false;
        }
        if(evt & ievt::SCLR)
        {
            write_pws_and_pend_(statekey ? PWS_NONE_ : PWS_NEWL_);
            const csubstr val = getstr_(pos);
            if(!(evt & detail::styles_ievt_sclr))
            {
                evt |= detail::scalar_style_choose_block_ievt(val);
                RYML_ASSERT_BASIC_(!(evt & (ievt::LITL|ievt::FOLD))); // litl/fold scalars require qmark
            }
            const bool is_marker = statekey && m_ilevel == 0
                && (val.begins_with("---") || val.begins_with("..."))
                && (val.len == 3 || (val.str[3] != ' ' && val.str[3] != '\t' && val.str[3] != '\n'));
            m_ilevel += is_marker;
            blck_write_scalar_(val, evt);
            m_ilevel -= is_marker;
            pos += 3;
            if((evt & (ievt::LITL|ievt::FOLD)) || (statekey && qmrk))
                pend_newl_();
            goto statenext; // NOLINT
        }
        else if(detail::seqormap(evt))
        {
            bool blck = !(evt & detail::styles_ievt_cont);
            ++m_depth;
            ++m_ilevel;
            if(blck)
                pend_newl_();
            write_pws_and_pend_(PWS_NONE_);
            pos = visit_blck_container_(pos);
            if(evt & ievt::FLOW)
                pend_newl_();
            --m_depth;
            --m_ilevel;
            goto statenext; // NOLINT
        }
        else if(evt & ievt::ALIA)
        {
            write_pws_and_pend_(statekey ? PWS_SPACE_ : PWS_NEWL_);
            write_ref_(getstr_(pos));
            pos += 3;
            goto statenext; // NOLINT
        }
        else if(evt & ievt::ANCH)
        {
            write_pws_and_pend_(PWS_SPACE_);
            write_('&');
            write_(getstr_(pos));
            pos += 3;
        }
        else if(evt & ievt::TAG_)
        {
            write_pws_and_pend_(PWS_SPACE_);
            write_tag_(getstr_(pos));
            pos += 3;
        }
        else if(0 == (evt & ~ievt::PEX2))
        {
            pos = skip_zeroes_(pos);
        }
        else
        {
            pos += ievt::nextstep(evt); // LCOV_EXCL_LINE
        }
        continue;
    statenext:
        statenew = true;
        statekey = !statekey;
        if(rref_active_())
            pos = rref_check_skip_zeroes_(pos);
        else
            pos = maybe_skip_zeroes_(pos);
    }
    return pos;
}


//-----------------------------------------------------------------------------

template<class Writer>
C4_NODISCARD bool IevtEmitter<Writer>::maybe_start_flow_pws_ml_(evt_size node) noexcept
{
    RYML_ASSERT_BASIC_((m_evts[node] & ievt::FMLX) || m_opts.force_flow_spc());
    if(m_flow_pws.active)
        return false;
    evt_bits evt = m_evts[node];
    if(m_opts.force_flow_spc())
        evt |= ievt::FSPC;
    m_flow_pws.start(evt, m_opts.max_cols());
    return true;
}

template<class Writer>
C4_NODISCARD typename IevtEmitter<Writer>::flow_pws IevtEmitter<Writer>::setup_flow_pws_sl_(evt_size node) noexcept
{
    flow_pws ret = {};
    if(m_flow_pws.active)
    {
        ret = m_flow_pws;
    }
    else
    {
        evt_bits evt = m_evts[node];
        if(m_opts.force_flow_spc())
            evt |= ievt::FSPC;
        ret.start(evt, 0);
    }
    return ret;
}

template<class Writer>
void IevtEmitter<Writer>::flow_pws::start(evt_bits evt, size_t max_cols_) noexcept
{
    max_cols = 0;
    pend_after_comma = (evt & ievt::FSPC) ? PWS_SPACE_ : PWS_NONE_;
    if(evt & ievt::FMLN)
    {
        max_cols_ = max_cols_ >= 2 ? max_cols_ : 2;
        // subtract 1 for the comma, and maybe the space from pend_after_comma
        max_cols = max_cols_ - 1 - pend_after_comma;
        active = true;
    }
    else if(evt & ievt::FML1)
    {
        pend_after_comma = PWS_NEWL_;
    }
}

template<class Writer>
C4_NODISCARD evt_size
IevtEmitter<Writer>::rref_start_(evt_size pos)
{
    RYML_ASSERT_BASIC_(m_evts[pos] & ievt::RREF);
    RYML_ASSERT_BASIC_(pos + 3 < m_evts_size);
    // check cyclic reference: it leads back to a reference being followed
    for(RrefHandler &C4_RESTRICT h : m_rref_stack)
    {
        if C4_UNLIKELY (m_evts[pos + 1] <= h.refpos && m_evts[pos + 2] > h.refpos)
            RYML_ERR_BASIC_("cyclic RREF element starting at pos={}", pos); // LCOV_EXCL_LINE
    }
    RrefHandler * C4_RESTRICT h = &m_rref_stack.emplace_top();
    h->refpos = pos;
    h->refend = m_evts[pos + 2];
    h->resume = pos + 3;
    h->rframe = 0;
    if(m_rref_stack.m_size > 1)
    {
        // when the previous one ends here as well, also pop all those that end with it
        RrefHandler const& C4_RESTRICT prev = m_rref_stack.top(1);
        if(h->resume == prev.refend)
            h->rframe = prev.rframe + 1;
    }
    if(!h->rframe)
    {
        while(h->resume < m_evts_size && !(m_evts[h->resume] & ~ievt::PEX2))
        {
            ++h->resume;
        }
    }
    return m_evts[pos + 1];
}

template<class Writer>
C4_NODISCARD evt_size
IevtEmitter<Writer>::rref_check_skip_zeroes_(evt_size pos) const RYML_NOEXCEPT
{
    RYML_ASSERT_BASIC_(rref_active_());
    RrefHandler const* C4_RESTRICT h = &m_rref_stack.top();
    while(pos < m_evts_size)
    {
        if(pos == h->refend)
        {
            pos = h->resume;
            m_rref_stack.pop();
            for(evt_size i = 0, numframes = h->rframe; i < numframes; ++i)
            {
                h = &m_rref_stack.top();
                pos = h->resume;
                m_rref_stack.pop();
            }
            RYML_ASSERT_BASIC_(pos < m_evts_size);
        }
        if(m_evts[pos] & ~ievt::PEX2) // nonzero
            break;
        ++pos;
    }
    return pos;
}

template<class Writer>
evt_size IevtEmitter<Writer>::skip_zeroes_(evt_size pos) const RYML_NOEXCEPT
{
    RYML_ASSERT_BASIC_(pos < m_evts_size);
    RYML_ASSERT_BASIC_(m_evts[pos] == 0 || m_evts[pos] == ievt::PEX2);
    if(!rref_active_())
    {
        do {
            ++pos;
        } while(pos < m_evts_size && !m_evts[pos]);
    }
    else
    {
        pos = rref_check_skip_zeroes_(pos); // LCOV_EXCL_LINE
    }
    return pos;
}

template<class Writer>
evt_size IevtEmitter<Writer>::maybe_skip_zeroes_(evt_size pos) const RYML_NOEXCEPT
{
    RYML_ASSERT_BASIC_(pos < m_evts_size);
    while(pos < m_evts_size && !(m_evts[pos] & ~ievt::PEX2))
        ++pos;
    return pos;
}

template<class Writer>
evt_size IevtEmitter<Writer>::flow_close_entry_sl_(evt_size pos, Pws_e pend_after)
{
    RYML_ASSERT_BASIC_(pos < m_evts_size);
    RYML_ASSERT_BASIC_(m_evts[pos]); // must have skipped zeroes
    if(!(m_evts[pos] & ievt::END_))
    {
        write_pws_and_pend_(pend_after);
        write_(',');
    }
    return pos;
}

template<class Writer>
evt_size IevtEmitter<Writer>::flow_close_entry_ml_(evt_size pos, Pws_e pend_after)
{
    RYML_ASSERT_BASIC_(pos < m_evts_size);
    RYML_ASSERT_BASIC_(m_evts[pos]); // must have skipped zeroes
    if(!(m_evts[pos] & ievt::END_))
    {
        write_pws_and_pend_(pend_after);
        write_(',');
    }
    else
    {
        pend_newl_();
    }
    return pos;
}


//-----------------------------------------------------------------------------

template<class Writer>
evt_size IevtEmitter<Writer>::visit_flow_sl_seq_(evt_size pos)
{
    RYML_ASSERT_BASIC_(detail::hasall(m_evts[pos], ievt::BSEQ));
    RYML_ASSERT_BASIC_(pos + 1 < m_evts_size);
    const flow_pws pws = setup_flow_pws_sl_(pos);
    const bool from_block = !(m_evts[pos] & ievt::FLOW);
    bool annotated = false; // whether the item has an anchor or a tag
    ++pos;
    write_('[');
    while(pos < m_evts_size)
    {
        evt_bits evt = m_evts[pos];
        if(detail::hasall(evt, ievt::ESEQ))
        {
            ++pos;
            break;
        }
        if(evt & ievt::SCLR)
        {
            write_pws_and_pend_(PWS_NONE_);
            const csubstr val = getstr_(pos);
            if(!(evt & detail::styles_ievt_sclr))
                evt |= detail::scalar_style_choose_flow_ievt(val);
            else if(from_block && (evt & ievt::PLAI))
                evt = detail::scalar_style_block_to_flow(evt, val);
            if C4_UNLIKELY(!val.len && (evt & ievt::PLAI) && !annotated)
                write_("null"); // an empty item would vanish
            else
                flow_write_scalar_(val, evt);
            pos += 3;
            goto nextval; // NOLINT
        }
        else if(detail::seqormap(evt))
        {
            ++m_depth;
            pos = visit_flow_container_(pos);
            --m_depth;
            goto nextval; // NOLINT
        }
        else if(evt & ievt::ALIA)
        {
            write_pws_and_pend_(PWS_NONE_);
            write_ref_(getstr_(pos));
            pos += 3;
            goto nextval; // NOLINT
        }
        else if(evt & ievt::ANCH)
        {
            write_pws_and_pend_(PWS_SPACE_);
            write_('&');
            write_(getstr_(pos));
            pos += 3;
            annotated = true;
        }
        else if(evt & ievt::TAG_)
        {
            write_pws_and_pend_(PWS_SPACE_);
            write_tag_(getstr_(pos));
            pos += 3;
            annotated = true;
        }
        else if(evt & ievt::RREF)
        {
            pos = rref_start_(pos);
        }
        else
        {
            pos += ievt::nextstep(evt); // LCOV_EXCL_LINE
        }
        continue;
    nextval:
        annotated = false;
        if(rref_active_())
            pos = rref_check_skip_zeroes_(pos);
        else
            pos = maybe_skip_zeroes_(pos);
        pos = flow_close_entry_sl_(pos, pws.next_pws(m_col));
    }
    write_(']');
    return pos;
}


//-----------------------------------------------------------------------------

template<class Writer>
evt_size IevtEmitter<Writer>::visit_flow_ml_seq_(evt_size pos)
{
    RYML_ASSERT_BASIC_(pos + 1 < m_evts_size);
    RYML_ASSERT_BASIC_(detail::hasall(m_evts[pos], ievt::BSEQ));
    if(m_opts.indent_flow_ml()) ++m_ilevel;
    write_('[');
    pend_newl_();
    const bool stop_at_end = maybe_start_flow_pws_ml_(pos);
    bool annotated = false; // whether the item has an anchor or a tag
    ++pos;
    while(pos < m_evts_size)
    {
        evt_bits evt = m_evts[pos];
        if(detail::hasall(evt, ievt::ESEQ))
        {
            ++pos;
            break;
        }
        if(evt & ievt::SCLR)
        {
            write_pws_and_pend_(PWS_NONE_);
            const csubstr val = getstr_(pos);
            if(!(evt & detail::styles_ievt_sclr))
                evt |= detail::scalar_style_choose_flow_ievt(val);
            if C4_UNLIKELY(!val.len && (evt & ievt::PLAI) && !annotated)
                write_("null"); // an empty item would vanish
            else
                flow_write_scalar_(val, evt);
            pos += 3;
            goto nextval; // NOLINT
        }
        else if(detail::seqormap(evt))
        {
            write_pws_and_pend_(PWS_NONE_);
            ++m_depth;
            pos = visit_flow_container_(pos);
            --m_depth;
            goto nextval; // NOLINT
        }
        else if(evt & ievt::ALIA)
        {
            write_pws_and_pend_(PWS_NONE_);
            write_ref_(getstr_(pos));
            pos += 3;
            goto nextval; // NOLINT
        }
        else if(evt & ievt::ANCH)
        {
            write_pws_and_pend_(PWS_SPACE_);
            write_('&');
            write_(getstr_(pos));
            pos += 3;
            annotated = true;
        }
        else if(evt & ievt::TAG_)
        {
            write_pws_and_pend_(PWS_SPACE_);
            write_tag_(getstr_(pos));
            pos += 3;
            annotated = true;
        }
        else if(evt & ievt::RREF)
        {
            pos = rref_start_(pos);
        }
        else
        {
            pos += ievt::nextstep(evt); // LCOV_EXCL_LINE
        }
        continue;
    nextval:
        annotated = false;
        if(rref_active_())
            pos = rref_check_skip_zeroes_(pos);
        else
            pos = maybe_skip_zeroes_(pos);
        pos = flow_close_entry_ml_(pos, m_flow_pws.next_pws(m_col));
    }
    if(stop_at_end)
        m_flow_pws.stop();
    if(m_opts.indent_flow_ml()) --m_ilevel;
    write_pws_and_pend_(PWS_NONE_);
    write_(']');
    return pos;
}


//-----------------------------------------------------------------------------

// whether the key starting at pos (with its anchor or tag, if any) must
// be written with '?'. If it is a scalar, also get its event with the
// style that must be used.
template<class Writer>
C4_NODISCARD C4_ALWAYS_INLINE bool IevtEmitter<Writer>::key_requires_qmark_flow_(evt_size pos, bool from_block, evt_bits *key_evt)
{
    size_t props = 0; // the number of characters of the anchor and the tag
    evt_bits evt = {};
    for( ; pos < m_evts_size; pos = ievt::nextpos(m_evts, pos))
    {
        evt = m_evts[pos];
        if C4_LIKELY(detail::isentry(evt)) // otherwise, skip padding zeroes
            break;
        if(evt & (ievt::ANCH|ievt::TAG_))
        {
            const csubstr str = getstr_(pos);
            props += (evt & ievt::ANCH) ? yml::detail::count_key_props_chars_(&str, nullptr)
                                        : yml::detail::count_key_props_chars_(nullptr, &str);
        }
    }
    RYML_ASSERT_BASIC_(pos < m_evts_size);
    if(evt & detail::mask_seqmap)
        return true;
    if(!(evt & ievt::SCLR))
        return false;
    const csubstr key = getstr_(pos);
    if C4_UNLIKELY(!(evt & detail::styles_ievt_sclr))
        evt |= detail::scalar_style_choose_flow_ievt(key);
    else if C4_UNLIKELY(from_block && (evt & ievt::PLAI))
        evt = detail::scalar_style_block_to_flow(evt, key);
    *key_evt = evt;
    const size_t ilevel = static_cast<size_t>(m_ilevel);
    if C4_LIKELY(!yml::detail::flow_key_may_require_qmark_(key, props, ilevel))
        return false;
    const char quote = (evt & ievt::PLAI) ? '\0' : (evt & ievt::SQUO) ? '\'' : '"';
    return yml::detail::flow_key_requires_qmark_(key, props, quote, ilevel);
}


//-----------------------------------------------------------------------------

template<class Writer>
evt_size IevtEmitter<Writer>::visit_flow_sl_map_(evt_size pos)
{
    RYML_ASSERT_BASIC_(pos + 1 < m_evts_size);
    RYML_ASSERT_BASIC_(detail::hasall(m_evts[pos], ievt::BMAP));
    const flow_pws pws = setup_flow_pws_sl_(pos);
    bool statenew = true;
    bool statekey = true;
    evt_bits key_evt = {};
    const bool from_block = !(m_evts[pos] & ievt::FLOW);
    ++pos;
    write_('{');
    while(pos < m_evts_size)
    {
        evt_bits evt = m_evts[pos];
        if(detail::hasall(evt, ievt::EMAP))
        {
            ++pos;
            break;
        }
        else if(evt & ievt::RREF)
        {
            pos = rref_start_(pos);
            continue;
        }
        if(statenew && (evt & (~ievt::PEX2)))
        {
            if(statekey)
            {
                if(key_requires_qmark_flow_(pos, from_block, &key_evt))
                {
                    write_pws_and_pend_(PWS_NONE_);
                    write_("? ");
                }
            }
            else
            {
                write_pws_and_pend_(PWS_SPACE_);
                write_(':');
            }
            statenew = false;
        }
        if(evt & ievt::SCLR)
        {
            write_pws_and_pend_(PWS_NONE_);
            const csubstr val = getstr_(pos);
            if(statekey)
                evt = key_evt;
            else if(!(evt & detail::styles_ievt_sclr))
                evt |= detail::scalar_style_choose_flow_ievt(val);
            else if(from_block && (evt & ievt::PLAI))
                evt = detail::scalar_style_block_to_flow(evt, val);
            flow_write_scalar_(val, evt);
            pos += 3;
            goto statenext; // NOLINT
        }
        else if(detail::seqormap(evt))
        {
            ++m_depth;
            write_pws_and_pend_(PWS_NONE_);
            pos = visit_flow_container_(pos);
            --m_depth;
            goto statenext; // NOLINT
        }
        else if(evt & ievt::ALIA)
        {
            write_pws_and_pend_(statekey ? PWS_SPACE_ : PWS_NONE_);
            write_ref_(getstr_(pos));
            pos += 3;
            goto statenext; // NOLINT
        }
        else if(evt & ievt::ANCH)
        {
            write_pws_and_pend_(PWS_SPACE_);
            write_('&');
            write_(getstr_(pos));
            pos += 3;
        }
        else if(evt & ievt::TAG_)
        {
            write_pws_and_pend_(PWS_SPACE_);
            write_tag_(getstr_(pos));
            pos += 3;
        }
        else if(0 == (evt & ~ievt::PEX2))
        {
            pos = skip_zeroes_(pos);
        }
        else
        {
            pos += ievt::nextstep(evt); // LCOV_EXCL_LINE
        }
        continue;
    statenext:
        if(rref_active_())
            pos = rref_check_skip_zeroes_(pos);
        else
            pos = maybe_skip_zeroes_(pos);
        if(!statekey)
            pos = flow_close_entry_sl_(pos, pws.next_pws(m_col));
        statenew = true;
        statekey = !statekey;
    }
    write_('}');
    return pos;
}


//-----------------------------------------------------------------------------

template<class Writer>
evt_size IevtEmitter<Writer>::visit_flow_ml_map_(evt_size pos)
{
    RYML_ASSERT_BASIC_(pos + 1 < m_evts_size);
    RYML_ASSERT_BASIC_(detail::hasall(m_evts[pos], ievt::BMAP));
    if(m_opts.indent_flow_ml()) ++m_ilevel;
    write_('{');
    pend_newl_();
    const bool stop_at_end = maybe_start_flow_pws_ml_(pos);
    bool statenew = true;
    bool statekey = true;
    evt_bits key_evt = {};
    ++pos;
    while(pos < m_evts_size)
    {
        evt_bits evt = m_evts[pos];
        if(detail::hasall(evt, ievt::EMAP))
        {
            ++pos;
            break;
        }
        else if(evt & ievt::RREF)
        {
            pos = rref_start_(pos);
            continue;
        }
        if(statenew && (evt & (~ievt::PEX2)))
        {
            if(statekey)
            {
                if(key_requires_qmark_flow_(pos, /*from_block*/false, &key_evt))
                {
                    write_pws_and_pend_(PWS_NONE_);
                    write_("? ");
                }
            }
            else
            {
                write_pws_and_pend_(PWS_SPACE_);
                write_(':');
            }
            statenew = false;
        }
        if(evt & ievt::SCLR)
        {
            write_pws_and_pend_(PWS_NONE_);
            const csubstr val = getstr_(pos);
            if(statekey)
                evt = key_evt;
            else if(!(evt & detail::styles_ievt_sclr))
                evt |= detail::scalar_style_choose_flow_ievt(val);
            flow_write_scalar_(val, evt);
            pos += 3;
            goto statenext; // NOLINT
        }
        else if(detail::seqormap(evt))
        {
            ++m_depth;
            write_pws_and_pend_(PWS_NONE_);
            pos = visit_flow_container_(pos);
            --m_depth;
            goto statenext; // NOLINT
        }
        else if(evt & ievt::ALIA)
        {
            write_pws_and_pend_(statekey ? PWS_SPACE_ : PWS_NONE_);
            write_ref_(getstr_(pos));
            pos += 3;
            goto statenext; // NOLINT
        }
        else if(evt & ievt::ANCH)
        {
            write_pws_and_pend_(PWS_SPACE_);
            write_('&');
            write_(getstr_(pos));
            pos += 3;
        }
        else if(evt & ievt::TAG_)
        {
            write_pws_and_pend_(PWS_SPACE_);
            write_tag_(getstr_(pos));
            pos += 3;
        }
        else if(0 == (evt & ~ievt::PEX2))
        {
            pos = skip_zeroes_(pos);
        }
        else
        {
            pos += ievt::nextstep(evt); // LCOV_EXCL_LINE
        }
        continue;
    statenext:
        if(rref_active_())
            pos = rref_check_skip_zeroes_(pos);
        else
            pos = maybe_skip_zeroes_(pos);
        if(!statekey)
            pos = flow_close_entry_ml_(pos, m_flow_pws.next_pws(m_col));
        statenew = true;
        statekey = !statekey;
    }
    if(stop_at_end)
        m_flow_pws.stop();
    if(m_opts.indent_flow_ml()) --m_ilevel;
    write_pws_and_pend_(PWS_NONE_);
    write_('}');
    return pos;
}


//-----------------------------------------------------------------------------

template<class Writer>
void IevtEmitter<Writer>::flow_write_scalar_(csubstr str, evt_bits evt)
{
    if((evt & ievt::PLAI) || !(evt & detail::styles_ievt_sclr))
    {
        yml::detail::emit_scalar_plain_(this, str, m_ilevel);
    }
    else if(evt & ievt::SQUO)
    {
        yml::detail::emit_scalar_squo_(this, str, m_ilevel);
    }
    else // if(evt & ievt::DQUO)
    {
        yml::detail::emit_scalar_dquo_(this, str);
    }
}

template<class Writer>
void IevtEmitter<Writer>::blck_write_scalar_(csubstr str, evt_bits evt)
{
    if((evt & ievt::PLAI) || !(evt & detail::styles_ievt_sclr))
    {
        yml::detail::emit_scalar_plain_(this, str, m_ilevel);
    }
    else if(evt & ievt::SQUO)
    {
        yml::detail::emit_scalar_squo_(this, str, m_ilevel);
    }
    else if(evt & ievt::DQUO)
    {
        yml::detail::emit_scalar_dquo_(this, str);
    }
    else if(evt & ievt::LITL)
    {
        yml::detail::emit_scalar_literal_(this, str, m_ilevel);
    }
    else // if(ty & ievt::FOLD)
    {
        yml::detail::emit_scalar_folded_(this, str, m_ilevel);
    }
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

template<class Writer>
void IevtEmitter<Writer>::emit_json_(evt_size pos)
{
    if(detail::hasall(m_evts[pos], ievt::BSTR))
        pos = json_visit_stream_(pos);
    else
        pos = json_visit_nested_(pos);
    write_pws_and_pend_(PWS_NONE_);
}

template<class Writer>
evt_size IevtEmitter<Writer>::json_visit_stream_(evt_size pos)
{
    evt_size numdocs = 0;
    evt_size lastdoc = 0;
    bool has_expl = false;
    // count numdocs
    for(evt_size p = pos; p < m_evts_size; p += ievt::nextstep(m_evts[p]))
    {
        if(detail::hasall(m_evts[p], ievt::BDOC))
        {
            ++numdocs;
            has_expl = has_expl || ((m_evts[p] & ievt::FLOW) != 0);
            lastdoc = p;
        }
        else if(detail::hasall(m_evts[p], ievt::ESTR))
        {
            break;
        }
    }
    const bool mldocs = (has_expl || numdocs > 1);
    if(mldocs)
    {
        if C4_UNLIKELY(m_opts.json_err_on_stream())
            RYML_ERR_BASIC_("multiple docs");
        ++m_depth;
        if(m_opts.indent_flow_ml()) ++m_ilevel;
        write_('[');
        newl_();
    }
    ++pos; // advance past BSTR
    while(pos < m_evts_size)
    {
        if(detail::hasall(m_evts[pos], ievt::BDOC))
        {
            RYML_ASSERT_BASIC_(pos + 1 < m_evts_size);
            const bool is_last_doc = pos == lastdoc;
            bool has_anchor_or_tag = false;
            ++pos; // advance past BDOC
            while(m_evts[pos] & (ievt::ANCH|ievt::TAG_))
            {
                has_anchor_or_tag = true;
                pos = json_check_anchor_tag_(pos);
            }
            pos = detail::find_next_entry_(m_evts, m_evts_size, pos, ievt::KEY_|ievt::VAL_);
            RYML_ASSERT_BASIC_(!(m_evts[pos] & ievt::KEY_));
            bool isflowml = false;
            if(mldocs)
            {
                indent_(m_ilevel);
            }
            else
            {
                isflowml = detail::seqormap(m_evts[pos]) && detail::query_blck_cont_or_(m_evts[pos], ievt::FMLX);
            }
            if(detail::hasall(m_evts[pos], ievt::BSEQ))
            {
                write_('[');
                pos = json_visit_container_(pos);
                write_(']');
            }
            else if(detail::hasall(m_evts[pos], ievt::BMAP))
            {
                write_('{');
                pos = json_visit_container_(pos);
                write_('}');
            }
            else if(m_evts[pos] & ievt::SCLR)
            {
                pos = json_writev_(pos, m_evts[pos], has_anchor_or_tag);
            }
            else
            {
                RYML_ASSERT_BASIC_(m_evts[pos] & ievt::ALIA);
                auto ignore = json_check_anchor_tag_(pos); (void)ignore;
                pos = json_writev_(pos, m_evts[pos], false);
            }
            pos = maybe_skip_zeroes_(pos);
            RYML_ASSERT_BASIC_(detail::hasall(m_evts[pos], ievt::EDOC));
            ++pos; // add 1 to advance past EDOC
            if(mldocs)
            {
                if(!is_last_doc)
                    write_(',');
                newl_();
            }
            else
            {
                if(isflowml)
                    newl_();
            }
        }
        else if(detail::hasall(m_evts[pos], ievt::ESTR))
        {
            pos += 3;
            break;
        }
        else
        {
            pos += ievt::nextstep(m_evts[pos]);
        }
    }
    write_pws_and_pend_(PWS_NONE_);
    if(mldocs)
    {
        if(m_opts.indent_flow_ml()) --m_ilevel;
        --m_depth;
        write_(']');
        newl_();
    }
    return pos;
}


template<class Writer>
evt_size IevtEmitter<Writer>::json_visit_nested_(evt_size pos)
{
    // look for the first of BSEQ|BMAP|SCLR|ALIA
    const detail::EmitKickoff ek = detail::kickoff_emit(m_evts, m_evts_size, pos, m_opts);
    if(ek.emit_key)
    {
        if C4_LIKELY(m_evts[ek.keypos] & (ievt::SCLR|ievt::ALIA))
        {
            pos = json_writek_(ek.keypos);
        }
        else
        {
            RYML_ERR_BASIC_("bad key");
        }
        write_(": ");
    }
    while(pos < m_evts_size)
    {
        const evt_bits evt = m_evts[pos];
        if(detail::hasall(evt, ievt::BSEQ))
        {
            write_('[');
            pos = json_visit_container_(pos);
            write_(']');
            if(evt & ievt::FMLX)
                pend_newl_();
            break;
        }
        else if(detail::hasall(evt, ievt::BMAP))
        {
            write_('{');
            pos = json_visit_container_(pos);
            write_('}');
            if(evt & ievt::FMLX)
                pend_newl_();
            break;
        }
        else if(evt & ievt::SCLR)
        {
            pos = json_writev_(pos, evt, /*has_anchor_or_tag*/false);
            if(ek.emit_key)
                pend_newl_();
            break;
        }
        else if(evt & ievt::ALIA)
        {
            if C4_UNLIKELY(m_opts.json_err_on_anchor())
                RYML_ERR_BASIC_("JSON does not have anchors");
            write_("\"*");
            write_(getstr_(pos));
            write_('"');
            if(ek.emit_key)
                pend_newl_();
            break;
        }
        else
        {
            pos += ievt::nextstep(evt); // LCOV_EXCL_LINE
        }
    }
    if(ek.emit_key || (detail::seqormap(m_evts[ek.valpos]) && detail::query_blck_cont_or_(m_evts[ek.valpos], ievt::FMLX)))
        pend_newl_();
    return pos;
}


template<class Writer>
evt_size IevtEmitter<Writer>::json_visit_container_sl_(evt_size pos)
{
    if(detail::hasall(m_evts[pos], ievt::BMAP))
        return json_visit_seq_sl_(pos);
    RYML_ASSERT_BASIC_(detail::hasall(m_evts[pos], ievt::BMAP));
    return json_visit_map_sl_(pos);
}

template<class Writer>
evt_size IevtEmitter<Writer>::json_visit_container_ml_(evt_size pos)
{
    if(detail::hasall(m_evts[pos], ievt::BMAP))
        return json_visit_seq_ml_(pos);
    RYML_ASSERT_BASIC_(detail::hasall(m_evts[pos], ievt::BMAP));
    return json_visit_map_ml_(pos);
}

template<class Writer>
evt_size IevtEmitter<Writer>::json_visit_container_(evt_size pos)
{
    bool isseq = detail::hasall(m_evts[pos], ievt::BSEQ);
    RYML_ASSERT_BASIC_(detail::hasall(m_evts[pos], ievt::BMAP) || isseq);
    if(detail::query_blck_cont_or_(m_evts[pos], ievt::FMLX))
    {
        if(m_opts.indent_flow_ml()) ++m_ilevel;
        pend_newl_();
        if(isseq)
            pos = json_visit_seq_ml_(pos);
        else
            pos = json_visit_map_ml_(pos);
        if(m_opts.indent_flow_ml()) --m_ilevel;
        write_pws_and_pend_(PWS_NONE_);
    }
    else
    {
        if(isseq)
            pos = json_visit_seq_sl_(pos);
        else
            pos = json_visit_map_sl_(pos);
    }
    return pos;
}


template<class Writer>
evt_size IevtEmitter<Writer>::json_visit_seq_sl_(evt_size pos)
{
    if C4_UNLIKELY(m_depth++ > (evt_size)m_opts.max_depth())
        RYML_ERR_BASIC_("max depth exceeded");
    RYML_ASSERT_BASIC_(m_evts[pos] & ievt::BEG_);
    const bool with_spc = (m_evts[pos] & ievt::FSPC) || m_opts.force_flow_spc();
    bool has_anchor_or_tag = false;
    ++pos;
    while(pos < m_evts_size)
    {
        evt_bits evt = m_evts[pos];
        if(evt & ievt::SCLR)
        {
            pos = json_writev_(pos, evt, has_anchor_or_tag);
            goto next_entry;
        }
        else if(detail::hasall(evt, ievt::BSEQ))
        {
            write_('[');
            pos = json_visit_seq_sl_(pos);
            write_(']');
            goto next_entry; // NOLINT
        }
        else if(detail::hasall(evt, ievt::BMAP))
        {
            write_('{');
            pos = json_visit_map_sl_(pos);
            write_('}');
            goto next_entry; // NOLINT
        }
        else if(evt & ievt::ALIA)
        {
            if C4_UNLIKELY(m_opts.json_err_on_anchor())
                RYML_ERR_BASIC_("JSON does not have anchors");
            write_("\"*");
            write_(getstr_(pos));
            write_('"');
            pos += 3;
            goto next_entry; // NOLINT
        }
        else if(evt & (ievt::ANCH|ievt::TAG_))
        {
            has_anchor_or_tag = true;
            pos = json_check_anchor_tag_(pos);
        }
        else if(detail::hasall(evt, ievt::ESEQ))
        {
            ++pos;
            break;
        }
        else if(evt & ievt::RREF)
        {
            pos = rref_start_(pos);
        }
        else
        {
            pos += ievt::nextstep(evt); // LCOV_EXCL_LINE
        }
        continue;
    next_entry:
        if(rref_active_())
            pos = rref_check_skip_zeroes_(pos);
        else
            pos = maybe_skip_zeroes_(pos);
        RYML_ASSERT_BASIC_(pos < m_evts_size);
        if(!detail::hasall(m_evts[pos], ievt::ESEQ)) // pos changed - don't use evt here
        {
            if(with_spc)
                write_(", ");
            else
                write_(',');
            has_anchor_or_tag = false;
        }
        else
        {
            ++pos;
            break;
        }
    }
    --m_depth;
    return pos;
}

template<class Writer>
evt_size IevtEmitter<Writer>::json_visit_map_sl_(evt_size pos)
{
    if C4_UNLIKELY(m_depth++ > (evt_size)m_opts.max_depth())
        RYML_ERR_BASIC_("max depth exceeded");
    RYML_ASSERT_BASIC_(m_evts[pos] & ievt::BEG_);
    const bool with_spc = (m_evts[pos] & ievt::FSPC) || m_opts.force_flow_spc();
    bool has_anchor_or_tag = false;
    bool statekey = true;
    ++pos;
    while(pos < m_evts_size)
    {
        evt_bits evt = m_evts[pos];
        if(evt & ievt::SCLR)
        {
            if(statekey)
                pos = json_writek_(pos);
            else
                pos = json_writev_(pos, evt, has_anchor_or_tag);
            goto next_entry; // NOLINT
        }
        else if(detail::hasall(evt, ievt::BSEQ))
        {
            if C4_UNLIKELY(statekey)
                RYML_ERR_BASIC_("JSON does not accept seq keys");
            write_('[');
            pos = json_visit_seq_sl_(pos);
            write_(']');
            goto next_entry; // NOLINT
        }
        else if(detail::hasall(evt, ievt::BMAP))
        {
            if C4_UNLIKELY(statekey)
                RYML_ERR_BASIC_("JSON does not accept map keys");
            write_('{');
            pos = json_visit_map_sl_(pos);
            write_('}');
            goto next_entry; // NOLINT
        }
        else if(evt & ievt::ALIA)
        {
            if C4_UNLIKELY(m_opts.json_err_on_anchor())
                RYML_ERR_BASIC_("JSON does not have anchors");
            write_("\"*");
            write_(getstr_(pos));
            write_('"');
            pos += 3;
            goto next_entry; // NOLINT
        }
        else if(evt & (ievt::ANCH|ievt::TAG_))
        {
            has_anchor_or_tag = true;
            pos = json_check_anchor_tag_(pos);
        }
        else if(detail::hasall(evt, ievt::EMAP))
        {
            ++pos;
            break;
        }
        else if(evt & ievt::RREF)
        {
            pos = rref_start_(pos);
        }
        else
        {
            pos += ievt::nextstep(evt); // LCOV_EXCL_LINE
        }
        continue;
    next_entry:
        if(rref_active_())
            pos = rref_check_skip_zeroes_(pos);
        else
            pos = maybe_skip_zeroes_(pos);
        RYML_ASSERT_BASIC_(pos < m_evts_size);
        if(statekey)
        {
            write_(": ");
        }
        else
        {
            if(!detail::hasall(m_evts[pos], ievt::EMAP)) // pos changed - don't use evt here
            {
                if(with_spc)
                    write_(", ");
                else
                    write_(',');
                has_anchor_or_tag = false;
            }
            else
            {
                ++pos;
                break;
            }
        }
        statekey = !statekey;
    }
    --m_depth;
    return pos;
}

template<class Writer>
evt_size IevtEmitter<Writer>::json_visit_seq_ml_(evt_size pos)
{
    if C4_UNLIKELY(m_depth++ > (evt_size)m_opts.max_depth())
        RYML_ERR_BASIC_("max depth exceeded");
    RYML_ASSERT_BASIC_(detail::hasall(m_evts[pos], ievt::BEG_));
    const evt_bits open = m_evts[pos];
    bool has_anchor_or_tag = false;
    ++pos;
    while(pos < m_evts_size)
    {
        evt_bits evt = m_evts[pos];
        if(evt & ievt::SCLR)
        {
            write_pws_and_pend_(PWS_NONE_);
            pos = json_writev_(pos, evt, has_anchor_or_tag);
            goto next_entry; // NOLINT
        }
        else if(detail::hasall(evt, ievt::BSEQ))
        {
            write_pws_and_pend_(PWS_NONE_);
            write_('[');
            pos = json_visit_container_(pos);
            write_(']');
            goto next_entry; // NOLINT
        }
        else if(detail::hasall(evt, ievt::BMAP))
        {
            write_pws_and_pend_(PWS_NONE_);
            write_('{');
            pos = json_visit_container_(pos);
            write_('}');
            goto next_entry; // NOLINT
        }
        else if(evt & ievt::ALIA)
        {
            if C4_UNLIKELY(m_opts.json_err_on_anchor())
                RYML_ERR_BASIC_("JSON does not have anchors");
            write_pws_and_pend_(PWS_NONE_);
            write_("\"*");
            write_(getstr_(pos));
            write_('"');
            pos += 3;
            goto next_entry; // NOLINT
        }
        else if(evt & (ievt::ANCH|ievt::TAG_))
        {
            pos = json_check_anchor_tag_(pos);
            has_anchor_or_tag = true;
        }
        else if(detail::hasall(evt, ievt::ESEQ))
        {
            ++pos;
            break;
        }
        else if(evt & ievt::RREF)
        {
            pos = rref_start_(pos);
        }
        else
        {
            pos += ievt::nextstep(evt); // LCOV_EXCL_LINE
        }
        continue;
    next_entry:
        if(rref_active_())
            pos = rref_check_skip_zeroes_(pos);
        else
            pos = maybe_skip_zeroes_(pos);
        RYML_ASSERT_BASIC_(pos < m_evts_size);
        if(!detail::hasall(m_evts[pos], ievt::ESEQ)) // pos changed -- don't use evt here
        {
            has_anchor_or_tag = false;
            write_(',');
            bool at_end = (m_col+1 >= m_opts.max_cols());
            if((open & ievt::FMLN) && !at_end)
            {
                if((open & ievt::FSPC) || m_opts.force_flow_spc())
                    write_(' ');
            }
            else if(at_end || detail::query_blck_cont_or_(open, ievt::FML1))
            {
                pend_newl_();
            }
        }
        else
        {
            ++pos; // advance past the close event
            if(detail::seqormap(open) && detail::query_blck_cont_or_(open, ievt::FMLX))
                pend_newl_();
            break;
        }
    }
    --m_depth;
    return pos;
}


template<class Writer>
evt_size IevtEmitter<Writer>::json_visit_map_ml_(evt_size pos)
{
    if C4_UNLIKELY(m_depth++ > (evt_size)m_opts.max_depth())
        RYML_ERR_BASIC_("max depth exceeded");
    RYML_ASSERT_BASIC_(m_evts[pos] & ievt::BEG_);
    const evt_bits open = m_evts[pos];
    bool has_anchor_or_tag = false;
    bool statekey = true;
    ++pos;
    while(pos < m_evts_size)
    {
        evt_bits evt = m_evts[pos];
        if(evt & ievt::SCLR)
        {
            write_pws_and_pend_(PWS_NONE_);
            if(statekey)
                pos = json_writek_(pos);
            else
                pos = json_writev_(pos, evt, has_anchor_or_tag);
            goto next_entry; // NOLINT
        }
        else if(detail::hasall(evt, ievt::BSEQ))
        {
            if C4_UNLIKELY(statekey)
                RYML_ERR_BASIC_("JSON does not accept seq keys");
            write_pws_and_pend_(PWS_NONE_);
            write_('[');
            pos = json_visit_container_(pos);
            write_(']');
            goto next_entry; // NOLINT
        }
        else if(detail::hasall(evt, ievt::BMAP))
        {
            if C4_UNLIKELY(statekey)
                RYML_ERR_BASIC_("JSON does not accept map keys");
            write_pws_and_pend_(PWS_NONE_);
            write_('{');
            pos = json_visit_container_(pos);
            write_('}');
            goto next_entry; // NOLINT
        }
        else if(evt & ievt::ALIA)
        {
            if C4_UNLIKELY(m_opts.json_err_on_anchor())
                RYML_ERR_BASIC_("JSON does not have anchors");
            write_pws_and_pend_(PWS_NONE_);
            write_("\"*");
            write_(getstr_(pos));
            write_('"');
            pos += 3;
            goto next_entry; // NOLINT
        }
        else if(evt & (ievt::ANCH|ievt::TAG_))
        {
            pos = json_check_anchor_tag_(pos);
            has_anchor_or_tag = true;
        }
        else if(detail::hasall(evt, ievt::EMAP))
        {
            ++pos;
            break;
        }
        else if(evt & ievt::RREF)
        {
            pos = rref_start_(pos);
        }
        else
        {
            pos += ievt::nextstep(evt); // LCOV_EXCL_LINE
        }
        continue;
    next_entry:
        if(rref_active_())
            pos = rref_check_skip_zeroes_(pos);
        else
            pos = maybe_skip_zeroes_(pos);
        RYML_ASSERT_BASIC_(pos < m_evts_size);
        if(statekey)
        {
            write_(": ");
        }
        else
        {
            if(!detail::hasall(m_evts[pos], ievt::EMAP)) // pos changed -- don't use evt here
            {
                has_anchor_or_tag = false;
                write_(',');
                bool at_end = (m_col+1 >= m_opts.max_cols());
                if((open & ievt::FMLN) && !at_end)
                {
                    if((open & ievt::FSPC) || m_opts.force_flow_spc())
                        write_(' ');
                }
                else if(at_end || detail::query_blck_cont_or_(open, ievt::FML1))
                {
                    pend_newl_();
                }
            }
            else
            {
                ++pos; // advance past the close event
                if(detail::seqormap(open) && detail::query_blck_cont_or_(open, ievt::FMLX))
                    pend_newl_();
                break;
            }
        }
        statekey = !statekey;
    }
    --m_depth;
    return pos;
}


template<class Writer>
evt_size IevtEmitter<Writer>::json_writek_(evt_size pos)
{
    csubstr key = getstr_(pos);
    if(key.len)
    {
        if(yml::detail::emit_json_maybe_write_naninf_(this, key))
            ;
        else
            yml::detail::emit_json_write_scalar_dquo_(this, key);
    }
    else
    {
        write_("\"\"");
    }
    return pos + 3;
}


template<class Writer>
evt_size IevtEmitter<Writer>::json_writev_(evt_size pos, evt_bits ty, bool has_anchor_or_tag)
{
    csubstr val = getstr_(pos);
    if(val.len)
    {
        // use double quoted style if the style is marked quoted
        bool dquoted = ((ty & detail::styles_ievt_quot)
                        || (detail::scalar_style_choose_json_ievt(val) & ievt::DQUO)); // choose the style
        if(dquoted)
            yml::detail::emit_json_write_scalar_dquo_(this, val);
        else if(yml::detail::emit_json_maybe_write_naninf_(this, val))
            ;
        else if(val.is_number())
            yml::detail::emit_json_write_number_(this, val);
        else
            write_(val);
    }
    else
    {
        if(val.str || (ty & detail::styles_ievt_quot) || has_anchor_or_tag)
            write_("\"\"");
        else
            write_("null");
    }
    return pos + 3;
}


/** @endcond */

} // namespace ievt
} // namespace extra
} // namespace yml
} // namespace c4

// NOLINTEND(*-signed-bitwise,*avoid-c-style-cast,*avoid-goto)
C4_SUPPRESS_WARNING_POP

#endif /* C4_YML_EXTRA_EMITTER_INTS_DEF_HPP_ */
