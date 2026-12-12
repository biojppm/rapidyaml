#ifndef C4_YML_EXTRA_INTS_REFERENCE_RESOLVER_HPP_
#include "c4/yml/extra/ints_reference_resolver.hpp"
#endif

#ifndef C4_YML_EXTRA_EVENT_INTS_HPP_
#include "c4/yml/extra/event_ints.hpp"
#endif
#ifndef C4_YML_DETAIL_LOOKUP_ANCHOR_HPP_
#include "c4/yml/detail/lookup_anchor.hpp"
#endif
#ifndef C4_YML_DETAIL_DBGPRINT_HPP_
#include "c4/yml/detail/dbgprint.hpp"
#endif

#ifndef RYML_DBG
#define rymldbgprints_()
#define rymldbgprints_orig_()
#else
#define rymldbgprints_() extra::ievt::events_ints_print(src, arena, dst.ptr, dst.cap < m_wpos+1 ? dst.cap : m_wpos+1)
#define rymldbgprints_orig_() extra::ievt::events_ints_print(src, arena, evts.ptr, evts.len)
#ifndef C4_YML_EXTRA_INTS_UTILS_HPP_
#include "c4/yml/extra/ints_utils.hpp"
#endif
#endif

/** @cond dev */

C4_SUPPRESS_WARNING_PUSH
C4_SUPPRESS_WARNING_GCC("-Wuseless-cast")
// NOLINTBEGIN(*-signed-bitwise)

namespace c4 {
namespace yml {
namespace extra {
namespace ievt {

// assertion helpers
#define rymlassertb_(...) RYML_ASSERT_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, __VA_ARGS__)
namespace {
enum : evt_size { nosibling = -1 }; // NOLINT
enum : evt_bits { // NOLINT
    kv_mask = ievt::KEY_|ievt::VAL_,
    retain_mask = ievt::PEX2|ievt::KEY_|ievt::VAL_,
};
template<class I>
C4_ALWAYS_INLINE bool overlaps_(void const *mema_, I lena, void const *memb_, I lenb) noexcept
{
    const char* mema = reinterpret_cast<const char*>(mema_);//NOLINT
    const char* memb = reinterpret_cast<const char*>(memb_);//NOLINT
    return (mema+lena) > memb && mema < (memb+lenb);
}
C4_ALWAYS_INLINE bool anchor_range_was_sent_(ReferenceResolver::AnchorData const* ad) RYML_NOEXCEPT
{
    RYML_ASSERT_BASIC_(ad);
    RYML_ASSERT_BASIC_(ad->outrng.beg != nosibling || ad->outrng.beg == ad->outrng.end);
    return ad->outrng.beg != nosibling;
}
} // namespace


//-----------------------------------------------------------------------------

ReferenceResolver::ReferenceResolver(Callbacks const& cb) noexcept
    : ConstBuffers()
    , dst()
    , m_anchor_map(cb)
    , m_keymaps()
    , m_parents(cb)
    , m_siblings(cb)
    , m_params()
    , m_opts()
    , m_sz_limit()
    , m_sz_rref()
    , m_wpos()
    , m_resize()
{
    #if RYML_USE_ASSERT
    ResolveParams p = {};
    rymlassertb_(m_anchor_map.m_small_limit == static_cast<id_type>(p.anchor_map_linear_threshold));
    #endif
}

void ReferenceResolver::reset_(ConstBuffers const& evts_, evtbuf evts_out_,
                               ResolveOptions const& opts_, ResolveParams const& params)
{
    if(overlaps_(evts_out_.ptr, evts_out_.cap, evts_.evts.ptr, evts_.evts.len))
        RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "input and output event memory overlaps");
    if((evts_.evts.len > evts_.evts.cap) || dst.len > dst.cap)
        RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "invalid data");
    this->ConstBuffers::operator=(evts_);
    dst = evts_out_;
    m_params = params;
    m_opts = opts_;
    m_sz_limit = opts_.max_size(evts.len);
    m_sz_rref = evts.len;
    m_wpos = 0;
    m_anchor_map.m_small_limit = static_cast<id_type>(params.anchor_map_linear_threshold);
    m_parents.clear();
    m_siblings.resize(static_cast<id_type>(evts.cap));
    reset_siblings_range_(0, evts.len + 1);
}


//-----------------------------------------------------------------------------

C4_ALWAYS_INLINE C4_NODISCARD evt_size ReferenceResolver::next_sibling_memoized_(evt_size pos)
{
    rymlassertb_(pos < evts.len);
    evt_size sib = m_siblings[pos];
    return sib != nosibling ? sib : next_sibling_memoized_fill_(pos);
}

C4_NO_INLINE C4_NODISCARD evt_size ReferenceResolver::next_sibling_memoized_fill_(evt_size pos)
{
    return (m_siblings[pos] = !(evts.ptr[pos] & ievt::BEG_) ?
            ievt::nextpos(evts.ptr, pos) :
            (1 + matching_close_memoized_fill_(pos)));
}

C4_NODISCARD evt_size ReferenceResolver::matching_close_memoized_(evt_size pos)
{
    rymlassertb_(pos < evts.len);
    rymlassertb_(evts.ptr[pos] & ievt::BEG_);
    evt_size sib = m_siblings[pos];
    // subtract 1 because we have the sibling
    sib = (sib != nosibling) ? (sib-1) : matching_close_memoized_fill_(pos);
    rymlassertb_(evts.ptr[sib] & ievt::END_);
    return sib;
}

C4_NODISCARD evt_size ReferenceResolver::matching_close_memoized_fill_(evt_size pos)
{
    rymlassertb_(evts.ptr[pos] & ievt::BEG_);
    const evt_bits open = evts.ptr[pos] & detail::mask_open_close;
    const evt_bits close = (open & ~ievt::BEG_) | ievt::END_;
    ++pos; // skip the start event
    while(pos < evts.len)
    {
        if(detail::hasall(evts.ptr[pos], close))
            break;
        evt_size & C4_RESTRICT sib = m_siblings[pos];
        if(sib == nosibling)
        {
            sib = !(evts.ptr[pos] & ievt::BEG_) ?
                ievt::nextpos(evts.ptr, pos) :
                (1 + matching_close_memoized_fill_(pos));
        }
        pos = sib;
    }
    rymlassertb_(detail::hasall(evts.ptr[pos], close));
    return pos;
}

void ReferenceResolver::reset_siblings_range_(evt_size beg, evt_size end)
{
    id_type sbeg = static_cast<id_type>(beg);
    id_type send = static_cast<id_type>(end);
    rymlassertb_(sbeg <= send);
    rymlassertb_(sbeg <= m_siblings.size());
    rymlassertb_(send <= m_siblings.size());
    for( ; sbeg < send; ++sbeg)
        m_siblings[sbeg] = nosibling;
}


//-----------------------------------------------------------------------------

evt_size ReferenceResolver::resolve_resize(ConstBuffers const& evt_, evtbuf *evts_out_,
                                           ResolveOptions const& opts, ResolveParams const& params)
{
    if(!evt_.evts.len)
    {
        evts_out_->len = 0;
        return 0;
    }
    reset_(evt_, *evts_out_, opts, params);
    m_resize = true;
    resolve_();
    dst.len = m_wpos;
    *evts_out_ = dst;
    return m_wpos;
}

evt_size ReferenceResolver::resolve_noresize(ConstBuffers const& evt_, evtbuf evts_out_,
                                             ResolveOptions const& opts, ResolveParams const& params)
{
    if(!evt_.evts.len)
        return 0;
    reset_(evt_, evts_out_, opts, params);
    m_resize = false;
    resolve_();
    return m_wpos;
}

void ReferenceResolver::resolve_()
{
    _c4dbgp("resolving...");
rymldbgprints_orig_();
    m_anchor_map.clear();
    // exit early if there's nothing to do
    if(!(gather_anchors_and_check_has_refs_() ||
         m_opts.keep_repeated_keys() ||
         m_opts.merge_always() ||
         (m_opts.clear_anchors() && m_anchor_map.m_arr.empty())))
    {
        _c4dbgp("no resolve needed...");
        return;
    }
    // we need to resolve
    rymldbgprints_();
    m_anchor_map.sort();
    if(dst.cap)
        dst.ptr[0] = 0;
    send_stream_();
}

evt_size ReferenceResolver::resolve_noresize_retry(evtbuf evts_out_)
{
    if(evts_out_.cap < m_wpos)
        return m_wpos;
    // no need to gather anchors again - don't call reset
    m_wpos = 0;
    m_keymaps.clear();
    if(dst.cap)
        dst.ptr[0] = 0;
    send_stream_();
    return m_wpos;
}


//-----------------------------------------------------------------------------

bool ReferenceResolver::gather_anchors_and_check_has_refs_()
{
    bool has_refs = false;
    for(evt_size pos = 0; pos < evts.len; pos = nextpos(evts.ptr, pos))
    {
        if(evts.ptr[pos] & ievt::ANCH)
        {
            add_anchor_(pos);
        }
        else if(evts.ptr[pos] & ievt::ALIA)
        {
            has_refs = true;
        }
        else if(is_merge_elm_(pos))
        {
            pos = next_sibling_memoized_(pos);
            has_refs = true;
        }
        else if(detail::hasall(evts.ptr[pos], ievt::ESTR))
        {
            break;
        }
    }
    return has_refs;
}

void ReferenceResolver::add_anchor_(evt_size pos)
{
    _c4dbgpf("ANCH[{}]: found anch='{}'!", pos, getstr(pos));
    rymlassertb_(evts.ptr[pos] & ievt::ANCH);
    rymlassertb_(pos + 3 < evts.len);
    // must be followed either by an entry or by TAG_ then entry
    Range_ rng;
    rng.beg = pos + (!(evts.ptr[pos + 3] & ievt::TAG_) ? 3 : 6);
    rymlassertb_(rng.beg < evts.len);
    rymlassertb_(detail::isentry(evts.ptr[rng.beg]));
    if(evts.ptr[rng.beg] & ievt::SCLR)
    {
        rng.end = rng.beg + 3;
    }
    else
    {
        rymlassertb_(detail::seqormap(evts.ptr[rng.beg]));
        rng.end = next_sibling_memoized_(rng.beg); // END_ must be part of the range, so extend beyond it
    }
    _c4dbgpf("ANCH[{}]: found anch='{}': ... rng={}:{}", pos, getstr(pos), rng.beg, rng.end);
    AnchorData& anch = m_anchor_map.insert(getstr(pos));
    anch.visit_count = static_cast<id_type>(pos);
    anch.rng = rng;
    anch.outrng.beg = anch.outrng.end = nosibling;
    anch.outctx = {};
}

auto ReferenceResolver::find_anchor_data_(evt_size pos, csubstr anchor) const -> AnchorData const*
{
    auto rng = m_anchor_map.equal_range(anchor);
    rymlassertb_(rng.hi > rng.lo);
    for(auto const& kv : rng)
    {
        _c4dbgpf("find_anchor_data[{}] anchor='{}' entry={}/{}: vcount={} entryanchor='{}'", pos, anchor, &kv - rng.lo, rng.hi-rng.lo, kv.val.visit_count, kv.key);
        rymlassertb_(kv.key == anchor);
        if(static_cast<evt_size>(kv.val.visit_count) == pos)
        {
            _c4dbgpf("get_anchor_data[{}] anchor='{}' entry={}/{}: got it!", pos, anchor, &kv - rng.lo, rng.hi-rng.lo);
            return &kv.val;
        }
    }
    return nullptr;
}

bool ReferenceResolver::is_vanilla_anchor_(evt_size pos) const
{
    rymlassertb_(evts.ptr[pos] & ievt::ANCH);
    AnchorData const *anch = find_anchor_data_(pos, getstr(pos));
    if C4_LIKELY (!!anch)
        return ! is_merge_elm_(anch->rng.beg);
    RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "anchor not found at [{}]: '{}'", pos, getstr(pos));
}

C4_NODISCARD auto ReferenceResolver::lookup_anchor_(evt_size pos) const
    -> AnchorData*
{
    _c4dbgpf("lookup anchor: {}", pos);
    rymlassertb_(evts.ptr[pos] & (ievt::ALIA|ievt::ANCH));
    _c4dbgpf("lookup anchor: {}: '{}'", pos, getstr(pos));
    AnchorData * anchor = yml::detail::lookup_anchor(
        const_cast<AnchorMap&>(m_anchor_map), //NOLINT
        static_cast<id_type>(pos),
        getstr(pos),
        m_opts);
    // reject cyclic references to prevent a blowout:
    bool cyclic = false;
    if(anchor)
    {
        _c4dbgpf("lookup anchor: {}: '{}' found at {}. rng={}:{}", pos, getstr(pos), anchor->visit_count, anchor->rng.beg, anchor->rng.end);
        cyclic = is_cyclic_ref_(static_cast<evt_size>(anchor->visit_count));
    }
    // the branches are organized to hit the happy case first,
    // making this a bit harder to read
    if C4_LIKELY (anchor && !cyclic) // happy path, vanilla situation
    {
        return anchor;
    }
    else if( ! anchor)
    {
        if(m_opts.ignore_missing_anchors()) // no anchor found, but that's ok
            return nullptr;
        // no anchor found, and that's bad
        RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "missing anchor: '{}' at ALIA[{}]", getstr(pos), pos);
    }
    else // anchor found, but it was cyclic
    {
        RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "cyclic reference: '{}' at ALIA[{}]: ANCH at {}", getstr(pos), anchor->visit_count, pos);
    }
}

C4_NODISCARD bool ReferenceResolver::is_cyclic_ref_(evt_size anchor) const RYML_NOEXCEPT
{
    rymlassertb_(detail::hasall(evts.ptr[anchor], ievt::ANCH));
    const evt_size elm = detail::find_next_entry_(evts.ptr, evts.len, anchor, ievt::KEY_|ievt::VAL_);
    for(id_type i = 0; i < m_parents.size(); ++i)
        if(elm == m_parents.top(i))
            return true;
    return false;
}

evt_size ReferenceResolver::count_extra_(evt_size beg, evt_size end) const noexcept
{
    evt_size count = end - beg;
    for(evt_size pos = beg; pos < end; pos = nextpos(dst.ptr, pos))
        if(detail::hasall(dst.ptr[pos], ievt::RREF))
            count += count_extra_(dst.ptr[pos+1], dst.ptr[pos+2]) - 3;
    return count;
}

void ReferenceResolver::check_sz_(evt_size extra) const
{
    if C4_UNLIKELY (m_sz_limit && m_wpos + m_sz_rref + extra > m_sz_limit)
        RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "size exceeds limit={}", m_sz_limit);
}


//-----------------------------------------------------------------------------

C4_NODISCARD auto ReferenceResolver::elm_range_(evt_size elm) -> Range_
{
    rymlassertb_(detail::isentry(evts.ptr[elm]));
    Range_ rng;
    rng.beg = elm;
    if(evts.ptr[elm] & (ievt::SCLR|ievt::ALIA|ievt::RREF)) // scalars
    {
        rng.end = elm + 3;
    }
    else // containers
    {
        rymlassertb_(detail::seqormap(evts.ptr[elm]));
        rng.end = matching_close_memoized_(elm) + 1/*include the end*/;
    }
    return rng;
}

C4_NODISCARD auto ReferenceResolver::keyval_range_(evt_size beg, evt_bits mask_anchtag) -> Range_
{
    rymlassertb_(evts.ptr[beg] & (ievt::KEY_|ievt::SCLR));
    rymlassertb_(detail::isentry(evts.ptr[beg]));
    Range_ r = elm_range_(detail::find_next_entry_(evts.ptr, evts.len, beg, ievt::VAL_));
    r.beg = extend_left_to_anchtag_(beg, mask_anchtag);
    return r;
}

C4_NODISCARD auto ReferenceResolver::keyval_range_val_(evt_size beg) -> Range_
{
    rymlassertb_(evts.ptr[beg] & ievt::KEY_);
    rymlassertb_(detail::isentry(evts.ptr[beg]));
    return elm_range_(detail::find_next_entry_(evts.ptr, evts.len, beg, ievt::VAL_));
}

evt_size ReferenceResolver::extend_left_to_anchtag_(evt_size pos, evt_bits mask_anchtag) const
{
    rymlassertb_(detail::isentry(evts.ptr[pos]));
    rymlassertb_(0 == (mask_anchtag & ~(ievt::ANCH|ievt::TAG_)));
    evt_size extend = 0;
    if(mask_anchtag && (evts.ptr[pos] & ievt::PEX2)) // NOLINT
    {
        if(mask_anchtag & (evts.ptr[pos - 3] & (ievt::ANCH|ievt::TAG_))) // NOLINT
        {
            extend = 3;
            if(detail::hasall(evts.ptr[pos - 3], ievt::TAG_|ievt::PEX2)
               &&
               (mask_anchtag & (evts.ptr[pos - 6] & ievt::ANCH)))
            {
                extend = 6;
            }
        }
    }
    _c4dbgpf("extend_left: pos={} extend={} -> {}", pos, extend, pos-extend);
    rymlassertb_(pos > extend);
    return pos - extend;
}

C4_NODISCARD auto ReferenceResolver::mergemap_range_(cevtbuf const& e, Range_ rng) const -> Range_
{
    (void)e;
    rymlassertb_(rng.end - rng.beg >= 2);
    rymlassertb_(detail::hasall(e.ptr[rng.beg], ievt::BMAP));
    rymlassertb_(detail::hasall(e.ptr[rng.end - 1], ievt::EMAP));
    ++rng.beg; // skip BMAP
    --rng.end; // skip EMAP
    return rng;
}


//-----------------------------------------------------------------------------

bool ReferenceResolver::grow_dst_(evt_size extra)
{
    if C4_LIKELY ((dst.cap - (m_wpos + 1)) >= extra) // add 1 for the sentinel
    {
        return true;
    }
    else if(m_resize)
    {
        evt_size newcap = m_wpos + extra + 1; // add 1 for the sentinel
        evt_size nextcap = (3 * dst.cap) / 2; // don't grow too quick
        newcap = newcap > nextcap ? newcap : nextcap;
        //newcap = newcap > 256 ? newcap : 256;
        newcap = newcap > 8 ? newcap : 8;
        _c4dbgpf("grow_evts!!! wpos={} extra={} cap={}->{}", m_wpos, extra, dst.cap, newcap);
        rymlassertb_(m_wpos < dst.cap || dst.cap == 0); // there's a sentinel at m_wpos
        evtbuf tmp = dst;
        tmp.len = m_wpos + (dst.cap != 0); // ensure copying the sentinel
        dst = detail::resize(tmp, newcap, m_anchor_map.m_arr.m_callbacks);
        --dst.len;
        return true;
    }
    return false; // fail to grow
}

void ReferenceResolver::copy_evt_(evt_size pos)
{
    _c4dbgpf("write_ex2! [{}->{}] {}", pos, m_wpos, c4::fmt::hex(evts.ptr[pos]));
    check_sz_(1);
    if(grow_dst_(1))
    {
        rymlassertb_(m_wpos + 1 < dst.cap);
        rymlassertb_((dst.ptr[m_wpos] & ~ievt::PEX2) == 0);
        dst.ptr[m_wpos    ] |= evts.ptr[pos] & ~ievt::PEX2;
        dst.ptr[m_wpos + 1]  = 0; // add sentinel
++m_wpos;
printf("crl!!! m_wpos=%d\n", m_wpos);
rymldbgprints_();
--m_wpos;
    }
    ++m_wpos;
}

evt_size ReferenceResolver::copy_range_(evt_size beg, evt_size end)
{
    evt_size num = end - beg;
    if(num)
    {
        _c4dbgpf("copy! sz={} {}:{} -> {}:{}", end-beg, beg, end, m_wpos, m_wpos+(end-beg));
        check_sz_(num);
        evt_size next = m_wpos + num;
        rymlassertb_(beg < evts.len);
        rymlassertb_(end <= evts.len);
        rymlassertb_(beg < end);
        if(grow_dst_(num))
        {
            rymlassertb_(next < dst.cap);
            rymlassertb_((dst.ptr[m_wpos] & ~ievt::PEX2) == 0);
            dst.ptr[m_wpos] |= evts.ptr[beg] & ~ievt::PEX2; // keep the current sentinel
            // don't memcpy the first element, because it was done just now
            if(num - 1)
                memcpy(dst.ptr + m_wpos + 1, evts.ptr + beg + 1, static_cast<size_t>(num - 1) * sizeof(evt_bits));
            dst.ptr[next] = evts.ptr[end] & ievt::PEX2; // add sentinel
m_wpos = next;
printf("crl!!! m_wpos=%d\n", m_wpos);
rymldbgprints_();
        }
        m_wpos = next;
    }
    return end;
}

evt_size ReferenceResolver::copy_range_(evt_size refpos, evt_size beg, evt_size end)
{
    evt_size num = end - beg;
    if(num)
    {
        _c4dbgpf("copy! sz={} {}:{} -> {}:{}", end-beg, beg, end, m_wpos, m_wpos+(end-beg));
        check_sz_(num);
        evt_size next = m_wpos + num;
        rymlassertb_(refpos == nosibling || refpos < evts.len);
        rymlassertb_(beg < evts.len);
        rymlassertb_(end <= evts.len);
        rymlassertb_(beg < end);
        if(grow_dst_(num))
        {
            rymlassertb_(next < dst.cap);
            rymlassertb_((dst.ptr[m_wpos] & ~ievt::PEX2) == 0);
            if(refpos == nosibling)
            {
                dst.ptr[m_wpos] |= evts.ptr[beg] & ~ievt::PEX2; // keep the current sentinel
            }
            else
            {
                dst.ptr[m_wpos] |= evts.ptr[refpos] & kv_mask; // keep the current sentinel
                dst.ptr[m_wpos] |= evts.ptr[beg] & ~retain_mask; // keep the current sentinel
            }
            // don't memcpy the first element, because it was done just now
            if(num - 1)
                memcpy(dst.ptr + m_wpos + 1, evts.ptr + beg + 1, static_cast<size_t>(num - 1) * sizeof(evt_bits));
            dst.ptr[next] = evts.ptr[end] & ievt::PEX2; // add sentinel
m_wpos = next;
printf("crl!!! m_wpos=%d\n", m_wpos);
rymldbgprints_();
        }
        m_wpos = next;
    }
    return end;
}

void ReferenceResolver::write_rref_(evt_size refpos, evt_size beg, evt_size end)
{
    _c4dbgpf("write_rref! [{}->{}] {}:{}", refpos, m_wpos, beg, end);
    rymlassertb_(refpos < evts.len);
    rymlassertb_(beg < m_wpos);
    rymlassertb_(end <= m_wpos);
    m_sz_rref += count_extra_(beg, end);
    size_t num = static_cast<size_t>(end - beg);
    if(num > 3)
    {
        write_ex2_(ievt::RREF, beg, end);
    }
    else if(num) // copy the data
    {
        if(grow_dst_(end - beg))
        {
            rymlassertb_(end < dst.cap);
            rymlassertb_((dst.ptr[m_wpos] & ~ievt::PEX2) == 0);
            if(refpos == nosibling)
            {
                dst.ptr[m_wpos] |= dst.ptr[beg] & ~ievt::PEX2; // keep the current sentinel
            }
            else
            {
                dst.ptr[m_wpos] |= evts.ptr[refpos] & kv_mask; // keep the current sentinel
                dst.ptr[m_wpos] |= dst.ptr[beg] & ~retain_mask; // keep the current sentinel
            }
            if(num - 1)
                memcpy(dst.ptr + m_wpos + 1, dst.ptr + beg + 1, (num - 1) * sizeof(evt_bits));
            dst.ptr[m_wpos + 3] = dst.ptr[end] & ievt::PEX2; // add sentinel
m_wpos += end - beg;
printf("crl!!! m_wpos=%d\n", m_wpos);
rymldbgprints_();
m_wpos -= end - beg;
        }
        m_wpos += end - beg;
    }
}

void ReferenceResolver::write_ex2_(evt_bits evt, evt_bits b1, evt_bits b2)
{
    _c4dbgpf("write_ex2! [{}] {}:{}:{}", m_wpos, evt, b1, b2);
    if(grow_dst_(3))
    {
        rymlassertb_(m_wpos + 3 < dst.cap);
        rymlassertb_((dst.ptr[m_wpos] & ~ievt::PEX2) == 0);
        dst.ptr[m_wpos    ] |= evt & ~ievt::PEX2;
        dst.ptr[m_wpos + 1]  = b1;
        dst.ptr[m_wpos + 2]  = b2;
        dst.ptr[m_wpos + 3]  = ievt::PEX2; // add sentinel
m_wpos += 3;
printf("crl!!! m_wpos=%d\n", m_wpos);
rymldbgprints_();
m_wpos -= 3;
    }
    m_wpos += 3;
}


//-----------------------------------------------------------------------------

void ReferenceResolver::send_range_from_alia_(evt_size posref, evt_size pos, evt_size end, evt_bits stopbits, evt_bits mask)
{
    _c4dbgpf("send_range_from_alia: posref={} {}:{}", posref, pos, end);
    rymlassertb_(posref != nosibling);
    rymlassertb_(end > pos);
    const evt_bits evt = evts.ptr[pos];
    evt_bits entry = evt;
    evt_size skip = 0;
    if(evt & ievt::TAG_)
    {
        copy_range_(posref, pos, pos + 3);
        entry = evts.ptr[pos + 3];
        skip = 3;
    }
    rymlassertb_(detail::isentry(entry));
    if(entry & ievt::SCLR)
    {
        _c4dbgp("send_range_from_alia: scalar");
        rymlassertb_(end == pos + skip + 3);
        pos += skip;
        copy_range_(posref, pos, pos + 3);
    }
    else
    {
        _c4dbgp("send_range_from_alia: container");
        rymlassertb_(detail::seqormap(entry));
        rymlassertb_(detail::hasall(evts.ptr[end - 1], ievt::END_ | (entry & (ievt::SEQ_|ievt::MAP_))));
        rymlassertb_(end - pos >= skip + 2);
        pos += skip;
        copy_range_(posref, pos, pos + 1);
        if(end - pos > 2)
            evt_size _ = send_range_(pos + 1, end - 1, stopbits, mask);
        copy_range_(end - 1, end);
    }
}

void ReferenceResolver::send_anchor_rng_(AnchorData const* anch, evt_size posref, evt_bits mask, evt_bits mask_descend, anchor_flags flags)
{
    _c4dbgpf("[{}->{}]: send ANCH '{}' {}:{}", anch->visit_count, m_wpos, prs_(getstr(static_cast<evt_size>(anch->visit_count))), anch->rng.beg, anch->rng.end);
    rymlassertb_(anch);
    if(!(flags & IS_MERGEREF_))
    {
        Range_ rng = anch->rng;
        _c4dbgpf("[{}->{}]: ANCH '{}' vanilla {}:{}", anch->visit_count, m_wpos, prs_(getstr(static_cast<evt_size>(anch->visit_count))), rng.beg, rng.end);
        if(mask)
        {
            _c4dbgpf("[{}->{}]: ANCH '{}' vanilla: mask! anch={} tag={}", anch->visit_count, m_wpos, prs_(getstr(static_cast<evt_size>(anch->visit_count))),
                     (mask & ievt::ANCH) ? "yes" : "no",
                     (mask & ievt::TAG_) ? "yes" : "no");
            evt_size pos = extend_left_to_anchtag_(rng.beg, mask);
            if(evts.ptr[pos] & ievt::ANCH)
            {
                rymlassertb_(pos + 3 <= rng.beg);
                copy_range_(posref, pos, pos + 3);
                pos += 3;
            }
            rng.beg = pos;
        }
        if(!(flags & FROM_ALIA_))
            evt_size _ = send_range_(rng.beg, rng.end, /*stopbits*/0, mask_descend);
        else
            send_range_from_alia_(posref, rng.beg, rng.end, /*stopbits*/0, mask_descend);
    }
    else
    {
        Range_ rng = mergemap_range_(evts, anch->rng);
        _c4dbgpf("[{}->{}]: ANCH '{}' mergemap {}:{}", anch->visit_count, m_wpos, prs_(getstr(static_cast<evt_size>(anch->visit_count))), rng.beg, rng.end);
        if(rng.beg < rng.end)
        {
            if(!(flags & FROM_ALIA_))
                evt_size _ = send_range_(rng.beg, rng.end, /*stopbits*/0, mask_descend);
            else
                send_range_from_alia_(posref, rng.beg, rng.end, /*stopbits*/0, mask_descend);
        }
    }
}

void ReferenceResolver::send_anchor_rng_firsttime_(AnchorData const* ad, evt_size posref, evt_bits mask, evt_bits mask_descend, anchor_flags flags)
{
    _c4dbgpf("[{}->{}]: ANCH '{}' {}:{}: enter", ad->visit_count, m_wpos, prs_(getstr(static_cast<evt_size>(ad->visit_count))), ad->rng.beg, ad->rng.end);
    rymlassertb_(ad);
    rymlassertb_(!anchor_range_was_sent_(ad));
    rymlassertb_(posref != nosibling);
    const evt_size beg = m_wpos;
    const evt_size skip_anchor = ((mask & ievt::ANCH) && (evts.ptr[posref] & ievt::ANCH)) ? 3 : 0;
    send_anchor_rng_(ad, posref, mask, mask_descend, flags);
    rymlassertb_(!skip_anchor || beg + 3 < m_wpos);
    // mutable members:
    ad->outrng.beg = beg + skip_anchor;
    ad->outrng.end = m_wpos;
    ad->outctx = evts.ptr[posref] & kv_mask;
    _c4dbgpf("[{}->{}]: ANCH '{}' {}:{}: exit. mark output={}:{} ({}={})", ad->visit_count, m_wpos, prs_(getstr(static_cast<evt_size>(ad->visit_count))), ad->rng.beg, ad->rng.end, ad->outrng.beg, ad->outrng.end, ad->outctx, (ad->outctx & ievt::KEY_) ? "KEY" : "VAL");
}

C4_NODISCARD bool ReferenceResolver::has_anchors_(evt_size beg, evt_size end) const noexcept
{
    rymlassertb_(end <= m_wpos);
    while(beg < end)
    {
        rymlassertb_(beg < m_wpos);
        rymlassertb_(beg < dst.cap); // fixme
        if((dst.ptr[beg] & ievt::ANCH)
           || ((dst.ptr[beg] & ievt::RREF)
               && has_anchors_(dst.ptr[beg+1], dst.ptr[beg+2])))
            return true;
        beg = ievt::nextpos(dst.ptr, beg);
    }
    return false;
}

void ReferenceResolver::send_anchor_maybe_reuse_(AnchorData const* anch, evt_size refpos, evt_bits mask, evt_bits mask_descend, anchor_flags flags, Range_ rng)
{
    rymlassertb_(anch);
    rymlassertb_(anchor_range_was_sent_(anch));
    rymlassertb_(rng.beg < m_wpos);
    rymlassertb_(rng.end <= m_wpos);
    // ensure also it was sent in the same context as the refpos,
    // ie that the refpos is key or val similar to what was sent.X
    const bool same_context =
        (flags & IS_MERGEREF_) ||
        ((refpos != nosibling) &&
         (evts.ptr[refpos] & kv_mask) == anch->outctx);
    _c4dbgpf("anchor data: was sent to {}:{}. same_context={}", rng.beg, rng.end, same_context);
    if(same_context)
    {
        const bool has_anchors_to_skip =
            ! (mask_descend & ievt::ANCH)
            && has_anchors_(rng.beg, rng.end);
        if( ! has_anchors_to_skip)
        {
            _c4dbgpf("anchor data: no anchors, use rref to sent at {}:{}", rng.beg, rng.end);
            write_rref_(refpos, rng.beg, rng.end);
            return;
        }
    }
    _c4dbgp("anchor data: send again");
    send_anchor_rng_(anch, refpos, mask, mask_descend, flags);
}

void ReferenceResolver::send_anchor_(AnchorData const* anch, evt_size refpos, evt_bits mask, evt_bits mask_descend, anchor_flags flags)
{
    rymlassertb_(anch);
    const bool sent = anchor_range_was_sent_(anch);
    _c4dbgpf("send_anchor_: refpos={} {}:{} -> {}:{}  sent={}", refpos, anch->rng.beg, anch->rng.end, anch->outrng.beg, anch->outrng.end, sent?"yes":"no");
    rymlassertb_(!sent || anch->outrng.beg < m_wpos);
    rymlassertb_(!sent || anch->outrng.end <= m_wpos);
    if(sent || (flags & IS_MERGEREF_))
    {
        if( ! m_opts.ievt_full_copy()) // prefer RREFs
        {
            if( ! (flags & IS_MERGEREF_))
            {
                _c4dbgp("send_anchor_: not mergeref");
                rymlassertb_(sent);
                send_anchor_maybe_reuse_(anch, refpos, mask, mask_descend, flags, anch->outrng);
            }
            else if(sent)
            {
                _c4dbgp("send_anchor_: mergeref, sent");
                rymlassertb_(flags & IS_MERGEREF_);
                const Range_ rng = mergemap_range_(dst, anch->outrng);
                send_anchor_maybe_reuse_(anch, refpos, mask, mask_descend, flags, rng);
            }
            else
            {
                _c4dbgp("send_anchor_: mergeref, not sent");
                rymlassertb_(flags & IS_MERGEREF_);
                send_anchor_rng_(anch, refpos, mask, mask_descend, flags);
            }
        }
        else
        {
            _c4dbgp("send_anchor_: do full copy");
            send_anchor_rng_(anch, refpos, mask, mask_descend, flags);
        }
    }
    else
    {
        _c4dbgp("send_anchor_: first time");
        rymlassertb_(!(flags & IS_MERGEREF_));
        send_anchor_rng_firsttime_(anch, refpos, mask, mask_descend, flags & ~IS_MERGEREF_);
    }
}

evt_size ReferenceResolver::send_anchor_elm_(evt_size pos, evt_bits mask, evt_bits mask_descend)
{
    _c4dbgpf("[{}->{}]: ANCH '{}'", pos, m_wpos, prs_(getstr(pos)));
    rymlassertb_(evts.ptr[pos] & ievt::ANCH);
    AnchorData const* anch = lookup_anchor_(pos);
    rymlassertb_(anch);
    mask |= ievt::TAG_ | (m_opts.clear_anchors() ? 0 : ievt::ANCH);
    send_anchor_(anch, pos, mask, mask_descend, /*anchor_flags*/0);
    return anch->rng.end;
}

evt_size ReferenceResolver::send_alia_resolved_(evt_size pos)
{
    _c4dbgpf("[{}->{}]: ALIA '{}'", pos, m_wpos, prs_(getstr(pos)));
    rymlassertb_(evts.ptr[pos] & ievt::ALIA);
    AnchorData const* anch = lookup_anchor_(pos);
    if C4_LIKELY (anch != nullptr)
        send_anchor_(anch, pos, ievt::TAG_, ievt::TAG_, FROM_ALIA_);
    else
        copy_range_(pos, pos + 3); // not found; copy the ALIA unresolved
    return pos + 3;
}

void ReferenceResolver::send_merge_ref_repeat_(evt_size pos)
{
    _c4dbgpf("[{}->{}]: mergeref repeat '{}'", pos, m_wpos, prs_(getstr(pos)));
    rymlassertb_(evts.ptr[pos] & ievt::ALIA);
    AnchorData const* anch = lookup_anchor_(pos);
    if C4_LIKELY (anch != nullptr)
        send_anchor_(anch, nosibling, ievt::TAG_, ievt::TAG_, IS_MERGEREF_);
    else
        copy_range_(pos, pos + 3); // not found; copy the ALIA unresolved
}


//-----------------------------------------------------------------------------

void ReferenceResolver::send_stream_()
{
    _c4dbgp("send_stream!");
    rymlassertb_(detail::hasall(evts.ptr[0], ievt::BSTR));
    evt_size lpos = 0; // last copied pos
    evt_size mask = ievt::TAG_ | (m_opts.clear_anchors() ? 0 : ievt::ANCH);
    evt_size pos = 1;
    while(pos < evts.len)
    {
        if(detail::seqormap(evts.ptr[pos]))
        {
            _c4dbgpf("send_stream: container at {}", pos);
            copy_range_(lpos, pos);
            lpos = pos = descend_(pos, mask);
        }
        else if((evts.ptr[pos] & ievt::ANCH) && is_vanilla_anchor_(pos))
        {
            _c4dbgpf("send_stream: ANCH at {}. mask={}", pos, !!(mask & ievt::ANCH));
            copy_range_(lpos, pos);
            lpos = pos = send_anchor_elm_(pos, mask, mask);
        }
        else if(evts.ptr[pos] & ievt::ALIA)
        {
            _c4dbgpf("send_stream: alia at {}", pos);
            copy_range_(lpos, pos);
            lpos = pos = send_alia_resolved_(pos);
        }
        else if(!detail::hasall(evts.ptr[pos], ievt::ESTR))
        {
            pos = ievt::nextpos(evts.ptr, pos);
        }
        else
        {
            _c4dbgpf("send_stream: end at {}", pos);
            ++pos;
            break;
        }
    }
    _c4dbgpf("send_stream: finished, lpos={} pos={}", lpos, pos);
    copy_range_(lpos, pos);
}

evt_size ReferenceResolver::send_range_(evt_size pos, evt_size end, evt_bits stopbits, evt_bits mask)
{
    _c4dbgpf("send_range: {}:{}", pos, end);
    evt_size lpos = pos; // last copied pos
    while(pos < end)
    {
        if(detail::seqormap(evts.ptr[pos]))
        {
            _c4dbgpf("send_range: container at {}", pos);
            copy_range_(lpos, pos);
            lpos = pos = descend_(pos, mask);
        }
        else if(evts.ptr[pos] & ievt::ANCH)
        {
            _c4dbgpf("send_range: ANCH at {}. mask={}", pos, !!(mask & ievt::ANCH));
            copy_range_(lpos, pos);
            lpos = pos = send_anchor_elm_(pos, mask, mask);
        }
        else if(evts.ptr[pos] & ievt::ALIA)
        {
            _c4dbgpf("send_range: ALIA at {}", pos);
            copy_range_(lpos, pos);
            lpos = pos = send_alia_resolved_(pos);
        }
        else if(stopbits && detail::hasall(evts.ptr[pos], stopbits))
        {
            ++pos;
            break;
        }
        else
        {
            pos = next_sibling_memoized_(pos);
        }
    }
    copy_range_(lpos, pos);
    return pos;
}

evt_size ReferenceResolver::send_range_repeat_(evt_size pos, evt_size end, evt_bits stopbits, evt_bits mask)
{
    _c4dbgpf("send_range_repeat: {}:{}", pos, end);
    evt_size lpos = pos; // last copied pos
    while(pos < end)
    {
        if(detail::seqormap(evts.ptr[pos]))
        {
            _c4dbgpf("send_range_repeat: container at {}", pos);
            copy_range_(lpos, pos);
            lpos = pos = descend_(pos, mask);
        }
        else if((evts.ptr[pos] & ievt::ANCH) && is_vanilla_anchor_(pos))
        {
            _c4dbgpf("send_range_repeat: ANCH at {}. mask={}", pos, !!(mask & ievt::ANCH));
            copy_range_(lpos, pos);
            lpos = pos = send_anchor_elm_(pos, mask, mask);
        }
        else if(evts.ptr[pos] & ievt::ALIA)
        {
            _c4dbgpf("send_range_repeat: ALIA at {}", pos);
            copy_range_(lpos, pos);
            lpos = pos = send_alia_resolved_(pos);
        }
        else if(is_merge_elm_(pos)) // NOLINT
        {
            _c4dbgpf("send_range_repeat: << at {}", pos);
            if(!is_any_merge_elm_alia_missing_(pos))
            {
                const evt_size xpos = extend_left_to_anchtag_(pos, ievt::ANCH|ievt::TAG_);
                if(lpos < xpos)
                    copy_range_(lpos, xpos);
                lpos = pos = send_merge_elm_repeat_(pos);
            }
            else // ignore
            {
                pos = next_sibling_memoized_(pos); // don't assign to lpos
            }
        }
        else if(stopbits && detail::hasall(evts.ptr[pos], stopbits))
        {
            ++pos;
            break;
        }
        else
        {
            pos = next_sibling_memoized_(pos);
        }
    }
    copy_range_(lpos, pos);
    return pos;
}

C4_NODISCARD evt_size ReferenceResolver::descend_(evt_size pos, evt_bits mask)
{
    rymlassertb_(detail::seqormap(evts.ptr[pos]));
    rymlassertb_(m_parents.empty() || m_parents.top() != pos);
    m_parents.emplace_top() = pos;
    copy_evt_(pos);
    if(detail::hasall(evts.ptr[pos], ievt::BSEQ))
    {
        pos = send_range_(pos + 1, evts.len, ievt::ESEQ, mask);
    }
    if(detail::hasall(evts.ptr[pos], ievt::BMAP))
    {
        pos = send_map_(pos, mask);
    }
    m_parents.pop();
    return pos;
}


//-----------------------------------------------------------------------------

C4_NODISCARD evt_size ReferenceResolver::send_map_(evt_size pos, evt_bits mask)
{
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::BMAP));
    _c4dbgpf("resolve[{}]: enter", pos);
    evt_size ret;
    KnownKeys const* C4_RESTRICT keymap = nullptr;
    // the call to requires_merge_() is expensive, so avoid it
    if(m_opts.keep_repeated_keys() || !requires_merge_(pos, &keymap))
    {
        _c4dbgpf("resolve[{}]: repeat keys", pos);
        ret = send_map_repeat_(pos, mask);
    }
    else
    {
        _c4dbgpf("resolve[{}]: merge keys (interleaved)", pos);
        rymlassertb_(!!keymap);
        ret = send_map_merge_(pos, keymap, mask);
    }
    if(keymap)
        pop_keymap_(keymap);
    _c4dbgpf("resolve[{}]: exit -> {}", pos, ret);
    return ret;
}


//-----------------------------------------------------------------------------

C4_NODISCARD evt_size ReferenceResolver::send_map_repeat_(evt_size pos, evt_bits mask)
{
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::BMAP));
    return send_range_repeat_(pos + 1, evts.len, ievt::EMAP, mask);
}


evt_size ReferenceResolver::send_merge_elm_repeat_(evt_size pos)
{
    _c4dbgpf("send_merge_elm_repeat_: enter={}", pos);
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::KEY_|ievt::SCLR));
    rymlassertb_("<<" == getstr(pos));
    pos += 3; // skip the scalar
    // ignore any anchors or tags after the << scalar
    while(evts.ptr[pos] & (ievt::TAG_|ievt::ANCH))
        pos = nextpos(evts.ptr, pos);
    if(detail::hasall(evts.ptr[pos], ievt::VAL_|ievt::ALIA))
    {
        _c4dbgpf("send_merge_elm_repeat_: single={}", pos);
        send_merge_ref_repeat_(pos);
        pos += 3;
    }
    else
    {
        rymlassertb_(detail::hasall(evts.ptr[pos], ievt::VAL_|ievt::BSEQ));
        _c4dbgpf("send_merge_elm_repeat_: seq={}", pos);
        pos += 1; // skip the BSEQ
        while(true)
        {
            if C4_LIKELY (evts.ptr[pos] & ievt::ALIA)
            {
                _c4dbgpf("send_merge_elm_repeat_: alia={}", pos);
                send_merge_ref_repeat_(pos);
                pos = next_sibling_memoized_(pos);
                if(detail::hasall(evts.ptr[pos], ievt::ESEQ))
                    break;
            }
            else
            {
                RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "invalid merge element. pos={}", pos);
            }
        }
        ++pos; // skip the ESEQ
    }
    _c4dbgpf("send_merge_elm_repeat_: exit={}", pos);
    return pos;
}


//-----------------------------------------------------------------------------

C4_NODISCARD bool ReferenceResolver::requires_merge_(evt_size pos, KnownKeys const* C4_RESTRICT * keymap_)
{
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::BMAP));
    rymlassertb_(pos + 1 < evts.len);
    // try to exit early
    if( ! m_opts.merge_always() && ! has_merge_elms_(pos))
        return false;
    _c4dbgpf("reqmerge[{}]", pos);
    // gather all the keys in the keymap
    KnownKeys *C4_RESTRICT keymap;
    *keymap_ = keymap = push_keymap_();
    keymap->start_adding();
    for(evt_size ch = pos + 1; ch < evts.len; ch = next_sibling_memoized_(ch))
    {
        _c4dbgpf("reqmerge[{}]: ch={}", pos, ch);
        if(detail::hasall(evts.ptr[ch], ievt::EMAP))
        {
            break;
        }
        else if(detail::hasall(evts.ptr[ch], ievt::KEY_|ievt::ALIA))
        {
            keymap->add(getstr(ch), static_cast<id_type>(ch), KnownKeys::ORIGINAL);
            continue;
        }
        // otherwise we're only interested on scalar keys
        else if(!detail::hasall(evts.ptr[ch], ievt::KEY_|ievt::SCLR))
        {
            continue;
        }
        // it's a key, scalar. process it!
        _c4dbgpf("reqmerge[{}]: ch={} is key|sclr", pos, ch);
        rymlassertb_(detail::hasnone(evts.ptr[ch], ievt::ALIA));
        rymlassertb_(detail::hasall(evts.ptr[ch], ievt::KEY_|ievt::SCLR));
        csubstr key = getstr(ch);
        if( ! is_merge_elm_(ch, key))
        {
            keymap->add(key, static_cast<id_type>(ch), KnownKeys::ORIGINAL);
        }
        else if(is_any_merge_elm_alia_missing_(ch))
        {
            _c4dbgpf("reqmerge[{}]: ch={} merge elm, but missing entries!", pos, ch);
        }
        else
        {
            _c4dbgpf("reqmerge[{}]: ch={} merge elm!", pos, ch);
            Range_ rng = keyval_range_val_(ch);
            if(detail::hasall(evts.ptr[rng.beg], ievt::VAL_|ievt::ALIA))
            {
                _c4dbgpf("reqmerge[{}]: ch={} merge elm: single. rng={}:{}!", pos, ch, rng.beg, rng.end);
                add_merge_elm_to_known_keys_(keymap, rng.beg, KnownKeys::MERGEDIN);
            }
            else
            {
                _c4dbgpf("reqmerge[{}]: ch={} merge elm: seq! rng={}:{}", pos, ch, rng.beg, rng.end);
                rymlassertb_(rng.beg == ch + 3);
                rymlassertb_(detail::hasall(evts.ptr[ch + 3], ievt::BSEQ));
                ++rng.beg;
                while(true)
                {
                    _c4dbgpf("reqmerge[{}]: ch={} merge elm: seq, seqentry={}!", pos, ch, rng.beg);
                    if(evts.ptr[rng.beg] & ievt::ALIA)
                        add_merge_elm_to_known_keys_(keymap, rng.beg, KnownKeys::MERGEDIN);
                    rng.beg = nextpos(evts.ptr, rng.beg);
                    if(detail::hasall(evts.ptr[rng.beg], ievt::ESEQ))
                        break;
                }
            }
        }
    }
    keymap->adding_is_complete();
    // finally, we can tell whether a merge is required
    if( ! keymap->requires_merge())
    {
        _c4dbgpf("reqmerge[{}]: not required.", pos);
        return false;
    }
    _c4dbgpf("reqmerge[{}]: required!", pos);
    // should we report an error on repeated keys (depending on opts)?
    KnownKeys::Entry const* first_badkey = keymap->first_bad_key();
    if C4_LIKELY (!first_badkey)
        return keymap->has_key_conflict() || keymap->has_mergedin_anchors();
    RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "map at pos={} has repeated keys. first={}", pos, getstr(static_cast<evt_size>(first_badkey->id)));
}

auto ReferenceResolver::push_keymap_() -> KnownKeys*
{
    _c4dbgpf("push keymap! depth={}", m_keymaps.m_num_actv);
    KnownKeys *kk = &m_keymaps.push(m_anchor_map.m_arr.m_callbacks);
    kk->reset(m_opts);
    kk->m_known_keys.m_small_limit = static_cast<id_type>(m_params.known_keys_linear_threshold);
    return kk;
}

void ReferenceResolver::pop_keymap_(KnownKeys const* keymap)
{
    _c4dbgpf("pop keymap! depth={}", m_keymaps.m_num_actv);
    m_keymaps.pop(*keymap);
}

void ReferenceResolver::add_merge_elm_to_known_keys_(KnownKeys *keymap, evt_size beg, evt_size end, key_status status)
{
    _c4dbgpf("add_knownkeys: add merge_elm rng={}:{}", beg, end);
    while(beg < end)
    {
        if(detail::hasall(evts.ptr[beg], ievt::KEY_|ievt::SCLR))
        {
            _c4dbgpf("add_knownkeys: add merge_elm rng={}:{}: key={}", beg, end, getstr(beg));
            keymap->add(getstr(beg), static_cast<id_type>(beg), status);
        }
        else if(evts.ptr[beg] & ievt::RREF)
        {
            _c4dbgpf("add_knownkeys: RREF {}:{}", evts.ptr[beg+1], evts.ptr[beg+2]);
            add_merge_elm_to_known_keys_(keymap, evts.ptr[beg+1], evts.ptr[beg+2], status);
        }
        beg = next_sibling_memoized_(beg);
    }
}

void ReferenceResolver::add_merge_elm_to_known_keys_(KnownKeys *keymap, evt_size alia, key_status status)
{
    _c4dbgpf("add_knownkeys: alia={} '{}'", alia, getstr(alia));
    rymlassertb_(detail::hasall(evts.ptr[alia], ievt::VAL_|ievt::ALIA));
    AnchorData const* anch = lookup_anchor_(alia);
    if(anch)
    {
        _c4dbgpf("add_knownkeys: alia={} targetrng={}:{}", alia, anch->rng.beg, anch->rng.end);
        if C4_LIKELY (detail::hasall(evts.ptr[anch->rng.beg], ievt::BMAP))
            add_merge_elm_to_known_keys_(keymap, anch->rng.beg + 1, anch->rng.end - 1, status);
        else
            RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "merge element alias is not a map: '{}' at pos={}", getstr(alia), alia);
    }
}

C4_NODISCARD bool ReferenceResolver::has_merge_elms_(evt_size pos)
{
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::BMAP));
    rymlassertb_(pos + 1 < evts.len);
    for(evt_size ch = pos + 1; true; ch = next_sibling_memoized_(ch))
    {
        rymlassertb_(ch < evts.len);
        if(detail::hasall(evts.ptr[ch], ievt::EMAP))
            break;
        else if(detail::hasall(evts.ptr[ch], ievt::KEY_|ievt::SCLR)) // NOLINT
            if(is_merge_elm_(ch))
                return true;
    }
    return false;
}

// is it an element like `<<: *ref` or `<<: [*ref1,*ref2]`?
bool ReferenceResolver::is_merge_elm_(evt_size pos) const
{
    return detail::hasall(evts.ptr[pos], ievt::KEY_|ievt::SCLR)
        && is_merge_elm_(pos, getstr(pos));
}

// is it an element like `<<: *ref` or `<<: [*ref1,*ref2]`?
bool ReferenceResolver::is_merge_elm_(evt_size pos, csubstr key) const
{
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::KEY_|ievt::SCLR));
    if(!(evts.ptr[pos] & ievt::PLAI) || key != "<<")
        return false;
    pos += 3;
    if(detail::hasall(evts.ptr[pos], ievt::VAL_|ievt::ALIA))
    {
        return true;
    }
    else if(detail::hasall(evts.ptr[pos], ievt::VAL_|ievt::BSEQ))
    {
        bool isref = false;
        ++pos;
        while(true)
        {
            if(evts.ptr[pos] & ievt::ALIA)
            {
                isref = true;
                pos += 3;
            }
            else if(detail::hasall(evts.ptr[pos], ievt::ESEQ))
            {
                break;
            }
            else
            {
                if C4_LIKELY (!isref)
                    pos = nextpos(evts.ptr, pos);
                else
                    RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "invalid reference at pos={}", pos);

            }
        }
        return isref;
    }
    return false;
}

bool ReferenceResolver::is_any_merge_elm_alia_missing_(evt_size pos) const
{
    rymlassertb_(is_merge_elm_(pos));
    if(!m_opts.ignore_missing_anchors())
        return false;
    pos += 3;
    if(detail::hasall(evts.ptr[pos], ievt::VAL_|ievt::ALIA))
    {
        if( ! lookup_anchor_(pos))
            return true;
    }
    else if(detail::hasall(evts.ptr[pos], ievt::VAL_|ievt::BSEQ))
    {
        ++pos;
        while(!detail::hasall(evts.ptr[pos], ievt::ESEQ))
        {
            if((evts.ptr[pos] & ievt::ALIA) && ! lookup_anchor_(pos))
                return true;
            pos = nextpos(evts.ptr, pos);
        }
    }
    return false;
}


//-----------------------------------------------------------------------------

C4_NODISCARD evt_size ReferenceResolver::send_map_merge_(evt_size parent, KnownKeys const* C4_RESTRICT keymap, evt_bits mask)
{
rymldbgprints_();
    _c4dbgpf("resolve[{}]: start merge", parent); (void)parent;
    rymlassertb_(detail::hasall(evts.ptr[parent], ievt::BMAP));
    rymlassertb_(!m_opts.keep_repeated_keys());
    rymlassertb_(keymap);
    // iterate by unique key
    for(id_type i = 0; i < keymap->m_unique_keys.m_size; ++i)
    {
        KnownKeys::KnownKeyRange_ keyentries;
        KnownKeys::Entry const* selected = keymap->select(i, &keyentries);
        rymlassertb_(keyentries.lo < keyentries.hi);
        rymlassertb_(selected);
        _c4dbgpf("resolve[{}]: key {}/{}: #entries={} sel_id={}: {}", parent, i, keymap->m_unique_keys.m_size, keyentries.hi-keyentries.lo, selected->id, prs_(keyentries.lo->key, true));
        // iterate all the key's candidate entries
        for(auto const& kv : keyentries)
        {
            evt_size id = static_cast<evt_size>(kv.val.id);
            rymlassertb_(detail::hasall(evts.ptr[id], ievt::KEY_|ievt::SCLR) || detail::hasall(evts.ptr[id], ievt::KEY_|ievt::ALIA));
            _c4dbgpf("resolve[{}]: key {}/{}: entry[{}/{}] id={}", parent, i, keymap->m_unique_keys.m_size, &kv-keyentries.lo, keyentries.hi-keyentries.lo, id);
            if(&kv.val == selected)
            {
                if(kv.val.status & KnownKeys::ORIGINAL)
                {
                    _c4dbgpf("resolve[{}]: key id={} ... selected, original", parent, id);
                    send_keyval_(id, mask);
                }
                else
                {
                    _c4dbgpf("resolve[{}]: key id={} ... selected, mergedin", parent, id);
                    send_keyval_(id, mask & ~ievt::ANCH);
                }
            }
            #ifdef RYML_DBG
            else // not selected!
            {
                _c4dbgpf("resolve[{}]: key id={} ... not selected, ignore", parent, id);
            }
            #endif
        }
rymldbgprints_();
    }
    evt_size end = next_sibling_memoized_(parent);
    rymlassertb_(parent > 0);
    rymlassertb_(end > parent);
    copy_evt_(end - 1);
    _c4dbgpf("resolve[{}]: done.", parent);
    return end;
}


void ReferenceResolver::send_keyval_(evt_size id, evt_bits extend_mask)
{
    rymlassertb_(detail::hasall(evts.ptr[id], ievt::KEY_|ievt::SCLR) || detail::hasall(evts.ptr[id], ievt::KEY_|ievt::ALIA));
    const Range_ r = keyval_range_(id, extend_mask);
    _c4dbgpf("send_keyval[{}]: key={} extend_mask: anch={} tag={} -> rng={}", id, prs_(getstr(id)), !!(extend_mask & ievt::ANCH), !!(extend_mask & ievt::TAG_), r.beg, r.end);
    evt_size _ = send_range_(r.beg, r.end, /*stopbits*/0, extend_mask);
}


#undef rymldbgprints_
#undef rymlassertb_

} // namespace ievt
} // namespace extra
} // namespace yml
} // namespace c4

// NOLINTEND(*-signed-bitwise)
C4_SUPPRESS_WARNING_POP

/** @endcond */
