#ifdef RYML_SINGLE_HEADER_INTS
    #ifndef _RYML_SINGLE_HEADER_AMALGAMATED_HPP_
        #include <ryml_ints.hpp>
    #endif
#elif defined(RYML_SINGLE_HEADER)
    #ifndef _RYML_SINGLE_HEADER_AMALGAMATED_HPP_
        #include <ryml_all.hpp>
    #endif
#endif

#ifndef C4_YML_ESCAPE_SCALAR_HPP_
#include "c4/yml/escape_scalar.hpp"
#endif

#ifndef C4_YML_EXTRA_IEVT_IEVT_TO_TESTSUITE_HPP_
#include "c4/yml/extra/ievt/ievt_to_testsuite.hpp"
#endif


namespace c4 {
namespace yml {
namespace extra {
namespace ievt {

// NOLINTBEGIN(*-signed-bitwise)

C4_NODISCARD RYML_EXPORT
size_t ievt_to_testsuite(cievtbufs const& C4_RESTRICT bufs, // NOLINT(*-use-internal-linkage)
                         substr evts_test_suite)
{
    size_t sz = 0;
    auto append = [&](csubstr s){
        size_t next = sz + s.len;
        if (s.len && (next <= evts_test_suite.len && evts_test_suite.len))
            memcpy(evts_test_suite.str + sz, s.str, s.len);
        sz = next;
    };
    bool has_tag = false;
    csubstr tag;
    auto maybe_append_tag = [&]{
        if(has_tag)
        {
            if(tag.begins_with('<'))
            {
                append(" ");
                append(tag);
            }
            else
            {
                RYML_ASSERT_BASIC_(tag.begins_with('!'));
                append(" <");
                append(tag);
                append(">");
            }
        }
        has_tag = false;
    };
    bool has_anchor = false;
    csubstr anchor;
    auto maybe_append_anchor = [&]{
        if(has_anchor)
        {
            append(" &");
            append(anchor);
        }
        has_anchor = false;
    };
    auto append_cont = [&](csubstr evt, csubstr style){
        append(evt);
        if(style.len)
        {
            append(" ");
            append(style);
        }
        maybe_append_anchor();
        maybe_append_tag();
        append("\n");
    };
    auto append_esc = [&](csubstr str){
        substr buf = sz <= evts_test_suite.len ? evts_test_suite.sub(sz) : evts_test_suite.last(0);
        sz += escape_scalar(buf, str);
        append("\n");
    };
    auto append_val = [&](csubstr evt, csubstr val){
        append("=VAL");
        maybe_append_anchor();
        maybe_append_tag();
        append(" ");
        append(evt);
        append_esc(val);
    };
    evt_bits evt = 0;
    for(evt_bits i = 0; i < bufs.evts.len; i += (evt & ievt::WSTR) ? 3 : 1)
    {
        evt = bufs.evts.ptr[i];
        if(evt & ievt::SCLR)
        {
            csubstr s = bufs.getstr(i);
            if(evt & ievt::SQUO)
                append_val("'", s);
            else if(evt & ievt::DQUO)
                append_val("\"", s);
            else if(evt & ievt::LITL)
                append_val("|", s);
            else if(evt & ievt::FOLD)
                append_val(">", s);
            else //if(evt & ievt::PLAI)
                append_val(":", s);
        }
        else if((evt & ievt::BSEQ) == ievt::BSEQ)
        {
            if(evt & ievt::FLOW)
                append_cont("+SEQ", "[]");
            else
                append_cont("+SEQ", "");
        }
        else if((evt & ievt::ESEQ) == ievt::ESEQ)
        {
            append("-SEQ\n");
        }
        else if((evt & ievt::BMAP) == ievt::BMAP)
        {
            if(evt & ievt::FLOW)
                append_cont("+MAP", "{}");
            else
                append_cont("+MAP", "");
        }
        else if((evt & ievt::EMAP) == ievt::EMAP)
        {
            append("-MAP\n");
        }
        else if(evt & ievt::ALIA)
        {
            append("=ALI *");
            append(bufs.getstr(i));
            append("\n");
        }
        else if(evt & ievt::TAG_)
        {
            has_tag = true;
            tag = bufs.getstr(i);
        }
        else if(evt & ievt::ANCH)
        {
            has_anchor = true;
            anchor = bufs.getstr(i);
        }
        else if((evt & ievt::BDOC) == ievt::BDOC)
        {
            if(evt & ievt::FLOW)
                append("+DOC ---\n");
            else
                append("+DOC\n");
        }
        else if((evt & ievt::EDOC) == ievt::EDOC)
        {
            if(evt & ievt::FLOW)
                append("-DOC ...\n");
            else
                append("-DOC\n");
        }
        else if((evt & ievt::BSTR) == ievt::BSTR)
        {
             append("+STR\n");
        }
        else if((evt & ievt::ESTR) == ievt::ESTR)
        {
            append("-STR\n");
        }
    }
    return sz;
}

// NOLINTEND(*-signed-bitwise)

} // namespace ievt
} // namespace extra
} // namespace yml
} // namespace c4
