#ifndef C4_YML_EXTRA_IEVT_IEVT_FORMAT_DEF_HPP_
#define C4_YML_EXTRA_IEVT_IEVT_FORMAT_DEF_HPP_

/** @file ievt_format.def.hpp */

#ifndef C4_FORMAT_HPP_
#include <c4/format.hpp>
#endif
#ifndef C4_YML_EXTRA_IEVT_IEVT_UTILS_HPP_
#include <c4/yml/extra/ievt/ievt_utils.hpp>
#endif

namespace c4 {
namespace yml {
namespace extra {
namespace ievt {


C4_SUPPRESS_WARNING_PUSH
C4_SUPPRESS_WARNING_GCC_CLANG("-Wold-style-cast")
// NOLINTBEGIN(*-signed-bitwise,*avoid-c-style-cast)


namespace detail {
template<class Writer>
C4_NO_INLINE
void format_zeros(Writer &C4_RESTRICT writer,
                  cievtbuf evts,
                  evt_size &evtpos, evt_size &evtnumber, substr buf)
{
    RYML_ASSERT_BASIC_(!(evts.ptr[evtpos] & ~ievt::PEX2));
    evt_size count = 0;
    while(evtpos + count < evts.len)
    {
        evt_bits evt = evts.ptr[evtpos + count];
        if((evt & ~ievt::PEX2) || count == 20)
            break;
        ++count;
        writer.append(ievt::to_str_sub(buf, evt));
        writer.append(',');
    }
    writer.append('\n');
    evtpos += count - 1;
    evtnumber += count - 1;
}
inline csubstr getstr_safe(cievtbufs const& C4_RESTRICT bufs, evt_size evtpos) noexcept
{
    const evt_bits evt  = bufs.evts.ptr[evtpos    ];
    const evt_size offs = bufs.evts.ptr[evtpos + 1];
    const evt_size len  = bufs.evts.ptr[evtpos + 2];
    const bool in_arena = evt & ievt::AREN;
    csubstr region = !in_arena ? bufs.src : bufs.arena;
    bool safe = (offs >= 0) && (len >= 0)
        && (offs <= (evt_bits)region.len) // NOLINT
        && (len <= ((evt_bits)region.len - bufs.evts.ptr[evtpos + 1]));
    return safe ? region.sub((size_t)offs, (size_t)len) : csubstr("ERR!!!");
}
} // namespace detail


template<class Writer>
C4_NO_INLINE
void format_ints(Writer &C4_RESTRICT writer,
                 cievtbufs const& C4_RESTRICT bufs,
                 bool indent)
{
    if(!bufs.evts.len)
        return;
    char buf[200];
    evt_size level = 0;
    bool uses_arena = false;
    for(evt_bits evtpos = 0, evtnumber = 0;
        evtpos < bufs.evts.len;
        ++evtnumber,
            evtpos = ievt::nextpos(bufs.evts.ptr, evtpos))
    {
        evt_bits evt = bufs.evts.ptr[evtpos];
        writer.append('[');
        writer.append(to_chars_sub(buf, evtnumber));
        writer.append("][");
        writer.append(to_chars_sub(buf, evtpos));
        writer.append("] ");
        if(indent)
        {
            if(evt & ievt::END_)
                level = level ? level - 1 : 0;
            writer.append(' ', (size_t)(2*level)); // NOLINT
            if(evt & ievt::BEG_)
                ++level;
        }
        if(!(evt & ~ievt::PEX2))
        {
            detail::format_zeros(writer, bufs.evts, evtpos, evtnumber, buf);
            continue;
        }
        writer.append(ievt::to_str_sub(buf, evt));
        writer.append('(');
        writer.append(to_chars_sub(buf, c4::fmt::hex(evt)));
        writer.append(')');
        if(evt & ievt::WSTR)
        {
            uses_arena = uses_arena || (evt & ievt::AREN);
            evt_size offs = bufs.evts.ptr[evtpos + 1];
            evt_size len = bufs.evts.ptr[evtpos + 2];
            writer.append(": ");
            writer.append(to_chars_sub(buf, offs));
            writer.append(" [");
            writer.append(to_chars_sub(buf, len));
            writer.append("]~~~");
            writer.append(detail::getstr_safe(bufs, evtpos));
            writer.append("~~~");
        }
        if(evt & ievt::RREF)
        {
            evt_size beg = bufs.evts.ptr[evtpos + 1];
            evt_size end = bufs.evts.ptr[evtpos + 2];
            writer.append(": ");
            writer.append(to_chars_sub(buf, beg));
            writer.append(':');
            writer.append(to_chars_sub(buf, end));
        }
        writer.append('\n');
    }
    writer.append("src.len=");
    writer.append(to_chars_sub(buf, bufs.src.len));
    if(uses_arena)
        writer.append(" arena.len=");
    else
        writer.append(" arena.len(unused)=");
    writer.append(to_chars_sub(buf, bufs.arena.len));
    writer.append('\n');
}



template<class Writer>
C4_NO_INLINE
void format_ints_as_c_data(Writer &C4_RESTRICT writer,
                           cievtbufs const& C4_RESTRICT bufs,
                           bool indent)
{
    if(!bufs.evts.len)
        return;
    char buf[200];
    evt_size level = 0;
    for(evt_bits evtpos = 0, evtnumber = 0;
        evtpos < bufs.evts.len;
        ++evtnumber,
            evtpos = ievt::nextpos(bufs.evts.ptr, evtpos))
    {
        evt_bits evt = bufs.evts.ptr[evtpos];
        writer.append("/*[");
        writer.append(to_chars_sub(buf, evtnumber));
        writer.append("][");
        writer.append(to_chars_sub(buf, evtpos));
        writer.append("]*/ ");
        if(indent)
        {
            if(evt & ievt::END_)
                level = level ? level - 1 : 0;
            writer.append(' ', (size_t)(2*level)); // NOLINT
            if(evt & ievt::BEG_)
                ++level;
        }
        if(!(evt & ~ievt::PEX2))
        {
            detail::format_zeros(writer, bufs.evts, evtpos, evtnumber, buf);
            continue;
        }
        writer.append(ievt::to_str_sub(buf, evt));
        if(evt & ievt::WSTR)
        {
            evt_size offs = bufs.evts.ptr[evtpos + 1];
            evt_size len = bufs.evts.ptr[evtpos + 2];
            writer.append(", ");
            writer.append(to_chars_sub(buf, offs));
            writer.append(',');
            writer.append(to_chars_sub(buf, len));
            writer.append(",/*");
            writer.append(detail::getstr_safe(bufs, evtpos));
            writer.append("*/");
        }
        else if(evt & ievt::RREF)
        {
            evt_size begin = bufs.evts.ptr[evtpos + 1];
            evt_size end = bufs.evts.ptr[evtpos + 2];
            writer.append(',');
            writer.append(to_chars_sub(buf, begin));
            writer.append(',');
            writer.append(to_chars_sub(buf, end));
            writer.append(',');
        }
        else
        {
            writer.append(',');
        }
        writer.append('\n');
    }
}

C4_SUPPRESS_WARNING_POP
// NOLINTEND(*-signed-bitwise,*avoid-c-style-cast)

} // namespace ievt
} // namespace extra
} // namespace yml
} // namespace c4

#endif /* C4_YML_EXTRA_IEVT_IEVT_FORMAT_DEF_HPP_ */
