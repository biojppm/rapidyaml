#ifndef C4_YML_EXTRA_IEVT_IEVT_RESOLVER_HPP_
#include "c4/yml/extra/ievt/ievt_resolver.hpp"
#endif

#ifndef C4_YML_EXTRA_IEVT_IEVT_EVENT_HPP_
#include "c4/yml/extra/ievt/ievt_event.hpp"
#endif
#ifndef C4_YML_DETAIL_LOOKUP_ANCHOR_HPP_
#include "c4/yml/detail/lookup_anchor.hpp"
#endif
#ifndef C4_YML_DETAIL_EMIT_SCALAR_HPP_
#include "c4/yml/detail/emit_scalar.hpp"
#endif
#ifndef C4_YML_DETAIL_DBGPRINT_HPP_
#include "c4/yml/detail/dbgprint.hpp"
#endif

#ifndef RYML_DBG
#define rymlwithdbg_(...)
#define rymldbgprints_()
#define rymldbgprints_orig_()
#define rymldbgprints_sz_(extra)
#else
#define rymlwithdbg_(...) __VA_ARGS__
#if 1 // use this to print on every data sent to dst
#   define rymldbgprints_()
#   define rymldbgprints_orig_()
#   define rymldbgprints_sz_(extra)
#else
#   define rymldbgprints_() extra::ievt::events_ints_print(src, arena, dst.ptr, dst.cap < dst.len+1 ? dst.cap : dst.len+1)
#   define rymldbgprints_orig_() extra::ievt::events_ints_print(src, arena, evts.ptr, evts.len)
#   define rymldbgprints_sz_(extra)              \
    {                                            \
        dst.len += (extra);                      \
        _dbg_print("dst: up to %d\n", dst.len);  \
        rymldbgprints_();                        \
        dst.len -= (extra);                      \
    }
#endif
#ifndef C4_YML_EXTRA_IEVT_IEVT_UTILS_HPP_
#include "c4/yml/extra/ievt/ievt_utils.hpp"
#endif
#endif

// facts about using RREF for anchored elements
//
// To minimize memory traffic, scalars should be sent without RREF
// (including tag when present); no need for reuse. So reuse with RREF
// is only for containers.
//
// Now, before discussing how they can be reused, containers have the
// form
//
//   (KEY or VAL)|(BSEQ or BMAP)|(FLOW or BLCK)  // begin event
//   ... bulk contents ...
//   ... bulk contents ...
//   ... bulk contents ...
//   (ESEQ or EMAP)
//
// that is, the container contents (the bulk) are wrapped by the two
// begin+end events (the shell). So there are two types of container
// reuse: either bulk-only or full (shell+bulk). The container shell
// is the most context-sensitive piece of data, because the opening
// event cannot simply be used in different contexts (eg, key vs val).
//
// To work around this constraint, the RREF is used only to point to
// the container bulk, and the container shell is always sent
// regardless of context, even if it could be fully used.
//
// However, note that presence of any anchors in the bulk of an
// anchored container prevents any type of reuse with RREF. So if a
// container is referenced a second time, its contents will have to be
// fully resent with anchors omitted; subsequently, this anchor-free
// reissue can be pointed at with RREF.
//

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
evt_bits quote_plain_(evt_bits evt, csubstr scalar, bool as_key, bool flow) noexcept
{
    const char quote = yml::detail::plain_scalar_quote_(scalar, as_key, flow);
    return !quote ? evt : ((evt & ~ievt::PLAI) | (quote == '"' ? ievt::DQUO : ievt::SQUO));
}

C4_ALWAYS_INLINE IevtResolver::Range_ rng_none_() noexcept
{
    return {nosibling, nosibling};
}
C4_ALWAYS_INLINE bool rng_is_set_(IevtResolver::Range_ rng) noexcept
{
    return rng.beg != nosibling;
}
} // namespace


//-----------------------------------------------------------------------------

IevtResolver::~IevtResolver() noexcept
{
    m_keymaps.destroy_(m_anchor_map.m_arr.m_callbacks);
}

IevtResolver::IevtResolver(Callbacks const& cb) noexcept
    : cievtbufs()
    , dst()
    , out()
    , m_anchor_map(cb)
    , m_keymaps()
    , m_parents(cb)
    , m_flow_depth()
    , m_siblings(cb)
    , m_rrefsz()
    , m_params()
    , m_opts()
    , m_sz_limit()
    , m_resize()
{
    #if RYML_USE_ASSERT
    ResolveParams p = {};
    rymlassertb_(m_anchor_map.m_small_limit == static_cast<id_type>(p.anchor_map_linear_threshold));
    #endif
}

void IevtResolver::reset_(cievtbufs const& evts_, ievtbuf evts_out_,
                               ResolveOptions const& opts_, ResolveParams const& params)
{
    if C4_UNLIKELY (overlaps_(evts_out_.ptr, evts_out_.cap, evts_.evts.ptr, evts_.evts.len))
        RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "input and output event memory overlaps");
    if C4_UNLIKELY (evts_.evts.len > evts_.evts.cap)
        RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "invalid input events");
    this->cievtbufs::operator=(evts_);
    dst = evts_out_;
    dst.len = 0;
    m_params = params;
    m_opts = opts_;
    m_sz_limit = opts_.max_size(evts.len);
    m_anchor_map.m_small_limit = static_cast<id_type>(params.anchor_map_linear_threshold);
    m_parents.clear();
    m_flow_depth = 0;
    m_siblings.resize(static_cast<id_type>(evts.cap));
    reset_siblings_range_(0, evts.len);
    if(rrefsz_resize_(dst.cap > evts.cap ? dst.cap : evts.cap))
        m_rrefsz[0] = 0;
    m_keymaps.clear();
}


//-----------------------------------------------------------------------------

evt_size IevtResolver::resolve_resize(cievtbufs const& evt_, ievtbuf *dst_,
                                           ResolveOptions const& opts, ResolveParams const& params)
{
    if(!evt_.evts.len)
    {
        dst_->len = 0;
        return 0;
    }
    out = dst_;
    reset_(evt_, *dst_, opts, params);
    m_resize = true;
    resolve_();
    // return the result
    out->len = dst.len;
    rymlassertb_(dst_->len == dst.len);
    rymlassertb_(dst_->cap == dst.cap);
    rymlassertb_(dst_->ptr == dst.ptr);
    return dst.len;
}

evt_size IevtResolver::resolve_noresize(cievtbufs const& evt_, ievtbuf dst_,
                                             ResolveOptions const& opts, ResolveParams const& params)
{
    if(!evt_.evts.len)
        return 0;
    reset_(evt_, dst_, opts, params);
    m_resize = false;
    resolve_();
    return dst.len;
}

void IevtResolver::resolve_()
{
    _c4dbgp("------------\nresolving... -------------------");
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
    _c4dbgp("resolve is needed!");
    rymldbgprints_();
    m_anchor_map.sort();
    send_stream_();
}

evt_size IevtResolver::resolve_noresize_retry(ievtbuf dst_)
{
    if(!dst_.cap || !evts.len || dst_.cap < required_capacity_dst())
        return 0;
    _c4dbgpf("-----------\nresolving: retry! dst.len={} dst.cap={} wpos={} -------------------", dst_.len, dst_.cap, dst.len);
    // no need to gather anchors again - so don't call reset
    dst = dst_;
    send_stream_();
    return dst.len;
}


//-----------------------------------------------------------------------------

C4_ALWAYS_INLINE C4_NODISCARD evt_size IevtResolver::next_sibling_memoized_(evt_size pos)
{
    rymlassertb_(pos < evts.len);
    evt_size sib = m_siblings[pos];
    return sib != nosibling ? sib : next_sibling_memoized_fill_(pos);
}

C4_NO_INLINE C4_NODISCARD evt_size IevtResolver::next_sibling_memoized_fill_(evt_size pos)
{
    return (m_siblings[pos] = !(evts.ptr[pos] & ievt::BEG_) ?
            ievt::nextpos(evts.ptr, pos) :
            (1 + matching_close_memoized_fill_(pos)));
}

C4_NODISCARD evt_size IevtResolver::matching_close_memoized_(evt_size pos)
{
    rymlassertb_(pos < evts.len);
    rymlassertb_(evts.ptr[pos] & ievt::BEG_);
    evt_size sib = m_siblings[pos];
    // subtract 1 because we have the sibling
    sib = (sib != nosibling) ? (sib-1) : matching_close_memoized_fill_(pos);
    rymlassertb_(evts.ptr[sib] & ievt::END_);
    return sib;
}

C4_NODISCARD evt_size IevtResolver::matching_close_memoized_fill_(evt_size pos)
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

void IevtResolver::reset_siblings_range_(evt_size beg, evt_size end)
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

bool IevtResolver::gather_anchors_and_check_has_refs_()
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

void IevtResolver::add_anchor_(evt_size pos)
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
    AnchorData_& anch = m_anchor_map.insert(getstr(pos));
    anch.visit_count = static_cast<id_type>(pos);
    anch.rng = rng;
    anch.withtag = extend_left_to_anchtag_(rng.beg, ievt::TAG_);
    anch.dst = rng_none_();
    anch.bulk = rng_none_();
    anch.flow_quotes = AnchorData_::FLOW_QUOTES_UNKNOWN;
}


C4_SUPPRESS_WARNING_MSVC_WITH_PUSH(4702) // unreachable code
auto IevtResolver::find_anchor_data_(evt_size pos, csubstr anchor) const -> AnchorData_ const*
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
    // we can't reach this because it can only be
    // called for anchors that were added before.
    // but we still assert this understanding:
    rymlassertb_(false); // LCOV_EXCL_LINE
    C4_NEVER_REACH(); // LCOV_EXCL_LINE

}

bool IevtResolver::is_vanilla_anchor_(evt_size pos) const
{
    C4_SUPPRESS_WARNING_MSVC_WITH_PUSH(4702) // unreachable code
    rymlassertb_(evts.ptr[pos] & ievt::ANCH);
    AnchorData_ const *anch = find_anchor_data_(pos, getstr(pos));
    if C4_LIKELY (!!anch)
        return ! is_merge_elm_(anch->rng.beg);
    // we can't reach this because it can only be
    // called for anchors that were added before.
    // but we still assert this understanding:
    rymlassertb_(false); // LCOV_EXCL_LINE
    C4_NEVER_REACH(); // LCOV_EXCL_LINE
}
C4_SUPPRESS_WARNING_MSVC_POP


C4_NODISCARD auto IevtResolver::lookup_anchor_(evt_size pos) const
    -> AnchorData_*
{
    _c4dbgpf("lookup anchor: {}", pos);
    rymlassertb_(evts.ptr[pos] & (ievt::ALIA|ievt::ANCH));
    _c4dbgpf("lookup anchor: {}: '{}'", pos, getstr(pos));
    AnchorData_ * anchor = yml::detail::lookup_anchor(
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

C4_NODISCARD bool IevtResolver::is_cyclic_ref_(evt_size anchor) const RYML_NOEXCEPT
{
    rymlassertb_(detail::hasall(evts.ptr[anchor], ievt::ANCH));
    const evt_size elm = detail::find_next_entry_(evts.ptr, evts.len, anchor, ievt::KEY_|ievt::VAL_);
    for(id_type i = 0; i < m_parents.size(); ++i)
        if(elm == m_parents.top(i))
            return true;
    return false;
}


//-----------------------------------------------------------------------------

C4_NODISCARD auto IevtResolver::elm_range_(evt_size elm) -> Range_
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

C4_NODISCARD auto IevtResolver::keyval_range_(evt_size beg, evt_bits mask_anchtag) -> Range_
{
    rymlassertb_(evts.ptr[beg] & (ievt::KEY_|ievt::SCLR));
    rymlassertb_(detail::isentry(evts.ptr[beg]));
    Range_ r = elm_range_(detail::find_next_entry_(evts.ptr, evts.len, beg, ievt::VAL_));
    r.beg = extend_left_to_anchtag_(beg, mask_anchtag);
    return r;
}

C4_NODISCARD auto IevtResolver::keyval_range_val_(evt_size beg) -> Range_
{
    rymlassertb_(evts.ptr[beg] & ievt::KEY_);
    rymlassertb_(detail::isentry(evts.ptr[beg]));
    return elm_range_(detail::find_next_entry_(evts.ptr, evts.len, beg, ievt::VAL_));
}

evt_size IevtResolver::extend_left_to_anchtag_(evt_size pos, evt_bits mask_anchtag) const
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


//-----------------------------------------------------------------------------

// to check the expansion of the resolved size, we have to memoize the
// accumulated logical size from RREFs, because these can be recursive.

#if 0 // debug scaffold
template<class WTF>
void pr(WTF const& wtf, evt_size m_wpos, evt_size more, int line)
{
    dbg_printf_("{}:{}: after sz={} vs {}=(wpos={} + more={}):", __FILE__, line, wtf.m_size, m_wpos+more, m_wpos, more);
    for(evt_size i = 0; i <= m_wpos + more; i++)
    {
        if(!(i % 10))
            dbg_printf_("\n[{}] ", i);
        dbg_printf_("{},", wtf[i]);
    }
    dbg_printf_("\n");
}
#endif

C4_ALWAYS_INLINE bool IevtResolver::rrefsz_resize_(evt_size cap)
{
    if(m_sz_limit && m_opts.ievt_use_rref())
    {
        m_rrefsz.resize(static_cast<id_type>(cap));
        return true;
    }
    return false;
}

C4_ALWAYS_INLINE void IevtResolver::rrefsz_check_(evt_size rrefsz) const
{
    if C4_UNLIKELY (dst.len + rrefsz > m_sz_limit)
        RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "size exceeds limit={}", m_sz_limit);
}

// extend and keep rref size
C4_ALWAYS_INLINE void IevtResolver::rrefsz_xtkeep_(evt_size num)
{
    if(m_sz_limit)
    {
        evt_size extra = num;
        if(m_opts.ievt_use_rref())
        {
            rymlassertb_(static_cast<id_type>(dst.len + num) < m_rrefsz.m_size);
            extra = m_rrefsz[dst.len];
            for(evt_size beg = dst.len, end = dst.len + num; beg <= end; ++beg)
                m_rrefsz[beg] = extra;
        }
        rrefsz_check_(extra);
    }
}

// extend and add rref to size
C4_ALWAYS_INLINE void IevtResolver::rrefsz_xtrref_(evt_size refbeg, evt_size refend)
{
    rymlassertb_(m_opts.ievt_use_rref());
    if(m_sz_limit)
    {
        rymlassertb_(static_cast<id_type>(dst.len + 3) < m_rrefsz.m_size);
        // m_rrefsz is cumulative, so count only the RREFs inside this range.
        // Use -1 because m_rrefsz[pos] already includes an RREF starting at pos.
        evt_size val = (m_rrefsz[dst.len] += m_rrefsz[refend - 1] - m_rrefsz[refbeg - 1] + refend - refbeg);
        rrefsz_check_(val);
        rrefsz_xtkeep_(3);
    }
}


//-----------------------------------------------------------------------------

bool IevtResolver::dst_resize_(evt_size cap)
{
    evt_size nextcap = (3 * dst.cap) / 2; // don't grow too quick
    cap = cap > nextcap ? cap : nextcap;
    //newcap = newcap > 256 ? newcap : 256;
    cap = cap > 8 ? cap : 8;
    _c4dbgpf("dst_grow_: wpos={} extra={} cap={}->{}", dst.len, cap - dst.len - 1, dst.cap, cap);
    rrefsz_resize_(cap);
    if( ! m_resize)
        return false; // fail to grow
    rymlassertb_(dst.len < dst.cap || dst.cap == 0); // there's a sentinel at dst.len
    ievtbuf tmp = dst;
    evt_size extra = (dst.cap != 0); // ensure copying the sentinel
    tmp.len += extra;
    dst = detail::resize(tmp, cap, m_anchor_map.m_arr.m_callbacks);
    dst.len -= extra; // adjust back the sentinel
    out->ptr = dst.ptr;
    out->cap = dst.cap;
    out->len = 0;
    return true;
}

void IevtResolver::copy_evt_(evt_size pos)
{
    _c4dbgpf("write_evt! [{}->{}] {}", pos, dst.len, c4::fmt::hex(evts.ptr[pos]));
    if(dst_grow_(1))
    {
        rymlassertb_(dst.len + 1 < dst.cap);
        rymlassertb_((dst.ptr[dst.len] & ~ievt::PEX2) == 0);
        // to keep the current sentinel, use |= on the event
        dst.ptr[dst.len    ] |= evts.ptr[pos] & ~ievt::PEX2;
        dst.ptr[dst.len + 1]  = 0; // add sentinel
        rymldbgprints_sz_(1);
    }
    rrefsz_xtkeep_(1);
    ++dst.len;
}

void IevtResolver::copy_evt_adapt_(evt_size pos, evt_size refpos)
{
    _c4dbgpf("write_evt! [{}->{}] {}", pos, dst.len, c4::fmt::hex(evts.ptr[pos]));
    if(dst_grow_(1))
    {
        rymlassertb_(dst.len + 1 < dst.cap);
        rymlassertb_((dst.ptr[dst.len] & ~ievt::PEX2) == 0);
        // to keep the current sentinel, use |= on the event
        dst.ptr[dst.len    ] |= evts.ptr[refpos] & kv_mask;
        dst.ptr[dst.len    ] |= evts.ptr[pos] & ~retain_mask;
        dst.ptr[dst.len + 1]  = 0; // add sentinel
        rymldbgprints_sz_(1);
    }
    rrefsz_xtkeep_(1);
    ++dst.len;
}

// whether a map from a block container has plain scalars that need
// quotes when it is merged into a flow map. Look also at the maps merged
// into it, but not at nested containers: these are handled when emitting.
C4_NODISCARD bool IevtResolver::needs_flow_quotes_(AnchorData_ const* anch)
{
    if(anch->flow_quotes == AnchorData_::FLOW_QUOTES_UNKNOWN)
    {
        anch->flow_quotes = AnchorData_::FLOW_QUOTES_NO; // also ends any cycles
        if(detail::hasall(evts.ptr[anch->rng.beg], ievt::BMAP)
           && needs_flow_quotes_(anch->rng.beg + 1, anch->rng.end - 1, /*merge*/false))
            anch->flow_quotes = AnchorData_::FLOW_QUOTES_YES;
    }
    return anch->flow_quotes == AnchorData_::FLOW_QUOTES_YES;
}

C4_NODISCARD bool IevtResolver::needs_flow_quotes_(evt_size pos, evt_size end, bool merge)
{
    for( ; pos < end; pos = next_sibling_memoized_(pos))
    {
        const evt_bits evt = evts.ptr[pos];
        const bool as_key = (evt & ievt::KEY_) != 0;
        if(as_key)
            merge = is_merge_elm_(pos);
        evt_size scalar = pos;
        if(evt & ievt::ALIA)
        {
            AnchorData_ const* ref = lookup_anchor_(pos);
            if(!ref)
                continue;
            if(merge && needs_flow_quotes_(ref))
                return true;
            scalar = ref->rng.beg;
        }
        else if(merge && detail::hasall(evt, ievt::BSEQ))
        {
            if(needs_flow_quotes_(pos + 1, matching_close_memoized_(pos), merge))
                return true;
        }
        const evt_bits bits = evts.ptr[scalar];
        if(detail::hasall(bits, ievt::SCLR|ievt::PLAI) && quote_plain_(bits, getstr(scalar), as_key, /*flow*/true) != bits)
            return true;
    }
    return false;
}

// quote the plain scalars in entries merged into a flow map, when
// needed. Nested containers are handled when emitting.
void IevtResolver::adapt_merged_(evt_size beg)
{
    if(dst.len >= dst.cap) // not written; will retry with more memory
        return;
    cievtbufs merged = *this;
    merged.evts = dst;
    evt_size depth = 0;
    for(evt_size pos = beg; pos < dst.len; pos = nextpos(dst.ptr, pos))
    {
        const evt_bits evt = dst.ptr[pos];
        if(evt & ievt::BEG_)
            ++depth;
        else if(evt & ievt::END_)
            --depth;
        else if(!depth && detail::hasall(evt, ievt::SCLR|ievt::PLAI))
            dst.ptr[pos] = quote_plain_(evt, merged.getstr(pos), (evt & ievt::KEY_) != 0, /*flow*/true);
    }
}

void IevtResolver::copy_ex2_adapt_(evt_size pos, evt_size refpos)
{
    _c4dbgpf("write_ex2! [{}->{}] {}+{}:{}", pos, dst.len, c4::fmt::hex(evts.ptr[pos]), evts.ptr[pos+1], evts.ptr[pos+2]);
    if(dst_grow_(3))
    {
        rymlassertb_(dst.len + 3 < dst.cap);
        rymlassertb_((dst.ptr[dst.len] & ~ievt::PEX2) == 0);
        // to keep the current sentinel, use |= on the event
        dst.ptr[dst.len    ] |= evts.ptr[refpos] & kv_mask;
        evt_bits bits = evts.ptr[pos] & ~retain_mask;
        if(detail::hasall(bits, ievt::SCLR|ievt::PLAI))
            bits = quote_plain_(bits, getstr(pos), (evts.ptr[refpos] & ievt::KEY_) != 0, m_flow_depth > 0);
        dst.ptr[dst.len    ] |= bits;
        dst.ptr[dst.len + 1]  = evts.ptr[pos + 1];
        dst.ptr[dst.len + 2]  = evts.ptr[pos + 2];
        dst.ptr[dst.len + 3]  = ievt::PEX2; // add sentinel
        rymldbgprints_sz_(1);
    }
    rrefsz_xtkeep_(3);
    dst.len += 3;
}

// must pass mem by ref! otherwise it may become stale when it is the
// dst and it grows.
void IevtResolver::copy_mem_(cievtbuf const& mem, evt_size beg, evt_size end)
{
    const evt_size num = end - beg;
    _c4dbgpf("copy [{}->dst]! sz={} {}:{} -> {}:{}", &mem == &evts ? "src" : "dst", num, beg, end, dst.len, dst.len+num);
    if(num)
    {
        const evt_size next = dst.len + num;
        rymlassertb_(beg < mem.len);
        rymlassertb_(end < mem.len); // cannot call this on the last copy
        rymlassertb_(beg < end);
        if(dst_grow_(num))
        {
            rymlassertb_(!overlaps_(mem.ptr + beg, num, dst.ptr + dst.len, num));
            rymlassertb_(dst.len >= 0);
            rymlassertb_(dst.len < dst.cap);
            rymlassertb_(next < dst.cap);
            rymlassertb_((dst.ptr[dst.len] & ~ievt::PEX2) == 0);
            // to keep the current sentinel, use |= on the event
            dst.ptr[dst.len] |= mem.ptr[beg] & ~ievt::PEX2;
            // don't memcpy the first element, because it was done just now
            if(num > 1)
            {
                memcpy(dst.ptr + dst.len + 1,
                       mem.ptr + beg + 1,
                       static_cast<size_t>(num - 1) * sizeof(evt_bits));
            }
            dst.ptr[next] = mem.ptr[end] & ievt::PEX2; // add sentinel
            rymldbgprints_sz_(num);
        }
        rrefsz_xtkeep_(num);
        dst.len = next;
    }
}

C4_ALWAYS_INLINE void IevtResolver::copy_range_(evt_size beg, evt_size end)
{
    copy_mem_(evts, beg, end);
}

void IevtResolver::write_rref_(evt_size beg, evt_size end)
{
    _c4dbgpf("write_rref[{}]: RREF:{}:{}", dst.len, beg, end);
    if(dst_grow_(3))
    {
        rymlassertb_(dst.len + 3 < dst.cap);
        rymlassertb_((dst.ptr[dst.len] & ~ievt::PEX2) == 0);
        // to keep the current sentinel, use |= on the event
        dst.ptr[dst.len    ] |= ievt::RREF;
        dst.ptr[dst.len + 1]  = beg;
        dst.ptr[dst.len + 2]  = end;
        dst.ptr[dst.len + 3]  = ievt::PEX2; // add sentinel
        rymldbgprints_sz_(3);
    }
    rrefsz_xtrref_(beg, end);
    dst.len += 3;
}


//-----------------------------------------------------------------------------

C4_NODISCARD bool IevtResolver::has_anchors_(evt_size beg, evt_size end) const noexcept
{
    while(beg < end)
    {
        rymlassertb_(beg < dst.len);
        rymlassertb_(beg < evts.cap); // fixme
        if((evts.ptr[beg] & ievt::ANCH)
           || ((evts.ptr[beg] & ievt::RREF) && has_anchors_(evts.ptr[beg+1], evts.ptr[beg+2])))
            return true;
        beg = ievt::nextpos(evts.ptr, beg);
    }
    return false;
}

void IevtResolver::send_anchor_container_bulk_(AnchorData_ const* anch)
{
    rymlassertb_(anch);
    _c4dbgpf("ANCH[{}] bulk: enter anch={}", anch->visit_count, prs_(getstr(static_cast<evt_size>(anch->visit_count))));
    _c4dbgpf("ANCH[{}] bulk: rng={}:{}", anch->visit_count, anch->rng.beg, anch->rng.end);
    rymlassertb_(detail::seqormap(evts.ptr[anch->rng.beg]));
    rymlassertb_(anch->rng.end - anch->rng.beg > 1);
    const Range_ orig = {anch->rng.beg + 1, anch->rng.end - 1};
    rymlassertb_(orig.end >= orig.beg);
    _c4dbgpf("ANCH[{}] bulk: rng={}:{} payload={}:{}", anch->visit_count, anch->rng.beg, anch->rng.end, orig.beg, orig.end);
    if(orig.end > orig.beg)
    {
        if(rng_is_set_(anch->bulk))
        {
            _c4dbgpf("ANCH[{}] bulk: duplicate, prev sent to {}:{}", anch->visit_count, anch->bulk.beg, anch->bulk.end);
            if( ! m_opts.ievt_use_rref())
                copy_mem_(dst, anch->bulk.beg, anch->bulk.end);
            else if(anch->bulk.end > anch->bulk.beg) // the emitter does not expect empty RREFs
                write_rref_(anch->bulk.beg, anch->bulk.end);
        }
        else if(rng_is_set_(anch->dst)) // data was already sent, but it contained anchors
        {
            _c4dbgpf("ANCH[{}] bulk: send again without anchors (with anchors at {}:{})", anch->visit_count, anch->dst.beg, anch->dst.end);
            // send again, but this time omit any anchors
            const evt_size beg = dst.len;
            const evt_size _ = descend_(anch->rng.beg, /*mask*/0, /*send_shell*/false);(void)_;
            anch->dst.beg = beg;
            anch->dst.end = dst.len;
            anch->bulk = anch->dst; // save it!
            _c4dbgpf("ANCH[{}] bulk: save={}:{}", anch->visit_count, anch->bulk.beg, anch->bulk.end);
        }
        else // first time sending the data
        {
            const evt_bits mask = m_opts.clear_anchors() ? 0 : ievt::ANCH;
            _c4dbgpf("ANCH[{}] bulk: first time!", anch->visit_count, anch->bulk.beg, anch->bulk.end);
            const evt_size beg = dst.len;
            const evt_size _ = descend_(anch->rng.beg, mask, /*send_shell*/false);(void)_;
            anch->dst.beg = beg;
            anch->dst.end = dst.len;
            if( ! mask || ! has_anchors_(orig.beg, orig.end)) // FIXME this is expensive
            {
                anch->bulk = anch->dst;
                _c4dbgpf("ANCH[{}] bulk: save={}:{}", anch->visit_count, anch->bulk.beg, anch->bulk.end);
            }
        }
    }
    else // empty bulk, but mark the anchor
    {
        _c4dbgpf("ANCH[{}] bulk: empty", anch->visit_count);
        anch->dst.beg = dst.len;
        anch->dst.end = dst.len;
        anch->bulk = anch->dst;
    }
    _c4dbgpf("ANCH[{}] bulk: exit", anch->visit_count);
}

void IevtResolver::send_anchor_data_ann_(evt_size pos, evt_size start, evt_size beg)
{
    _c4dbgpf("ANCH: send annotations {}:{}", start, beg);
    rymlassertb_(beg > start);
    const evt_size sz = beg - start; // annotations before beg
    rymlassertb_(sz == 3 || sz == 6);
    rymlassertb_(evts.ptr[start] & (ievt::ANCH|ievt::TAG_));
    copy_ex2_adapt_(start, pos); // copy ANCH or TAG preceding the rng
    if(sz > 3)
    {
        rymlassertb_(sz == 6);
        rymlassertb_(evts.ptr[start] & ievt::ANCH);
        rymlassertb_(evts.ptr[start + 3] & ievt::TAG_);
        copy_ex2_adapt_(start + 3, pos); // copy TAG preceding the rng
    }
}

void IevtResolver::send_anchor_data_(AnchorData_ const* anch, evt_size pos, evt_size start)
{
    _c4dbgpf("ANCH[{}]: send data, container pos={} start={}", anch->visit_count, pos, start);
    rymlassertb_(anch);
    rymlassertb_(detail::seqormap(evts.ptr[anch->rng.beg]));
    rymlassertb_(anch->rng.end - anch->rng.beg > 1);
    rymlassertb_(anch->rng.beg >= start);
    const Range_ rng = anch->rng;
    if(rng.beg > start)
        send_anchor_data_ann_(pos, start, rng.beg);
    copy_evt_adapt_(rng.beg, pos); // start the container, but adapt to context
    send_anchor_container_bulk_(anch); // copy the bulk or use RREF if possible
    copy_evt_(rng.end - 1); // end the container
}

evt_size IevtResolver::send_anchor_elm_(evt_size pos, evt_bits mask)
{
    _c4dbgpf("[{}->{}]: ANCH '{}'", pos, dst.len, prs_(getstr(pos)));
    rymlassertb_(evts.ptr[pos] & ievt::ANCH);
    AnchorData_ const* anch = lookup_anchor_(pos);
    rymlassertb_(anch);
    rymlassertb_(detail::isentry(evts.ptr[anch->rng.beg]));
    const evt_size start = (mask & ievt::ANCH) ? pos : pos + 3;
    if(evts.ptr[anch->rng.beg] & ievt::SCLR) // just copy the scalar and possibly its tag
        copy_range_(start, anch->rng.end);
    else
        send_anchor_data_(anch, pos, start);
    return anch->rng.end;
}

evt_size IevtResolver::send_alia_resolved_(evt_size pos)
{
    _c4dbgpf("[{}->{}]: ALIA '{}'", pos, dst.len, prs_(getstr(pos)));
    rymlassertb_(evts.ptr[pos] & ievt::ALIA);
    AnchorData_ const* anch = lookup_anchor_(pos);
    if C4_LIKELY (anch != nullptr)
    {
        rymlassertb_(detail::isentry(evts.ptr[anch->rng.beg]));
        if(evts.ptr[anch->rng.beg] & ievt::SCLR) // just copy the scalar and possibly its tag
        {
            if(anch->withtag < anch->rng.beg)
            {
                rymlassertb_(anch->withtag + 3 == anch->rng.beg);
                copy_ex2_adapt_(anch->withtag, pos);
            }
            copy_ex2_adapt_(anch->rng.beg, pos);
        }
        else // must be a container
        {
            send_anchor_data_(anch, pos, anch->withtag);
        }
    }
    else
    {
        copy_range_(pos, pos + 3); // not found; copy the ALIA unresolved
    }
    return pos + 3;
}

void IevtResolver::send_merge_ref_repeat_(evt_size pos)
{
    _c4dbgpf("[{}->{}]: mergeref repeat '{}'", pos, dst.len, prs_(getstr(pos)));
    rymlassertb_(evts.ptr[pos] & ievt::ALIA);
    AnchorData_ const* anch = lookup_anchor_(pos);
    if C4_UNLIKELY (anch == nullptr)
    {
        copy_range_(pos, pos + 3); // not found; copy the ALIA unresolved // LCOV_EXCL_LINE
    }
    else if(m_flow_depth && !(evts.ptr[anch->rng.beg] & evts.ptr[m_parents.top()] & ievt::FLOW)
            && needs_flow_quotes_(anch))
    {
        // send a copy only for this. Maps merged into it are also copied.
        const Range_ bulk = anch->bulk;
        const evt_size beg = dst.len;
        anch->bulk = rng_none_();
        send_anchor_container_bulk_(anch);
        anch->bulk = bulk;
        adapt_merged_(beg);
    }
    else
    {
        send_anchor_container_bulk_(anch); // copy the bulk or RREF to it if possible
    }
}


//-----------------------------------------------------------------------------

void IevtResolver::send_stream_()
{
    _c4dbgp("send_stream!");
    rymlassertb_(!evts.len || detail::hasall(evts.ptr[0], ievt::BSTR));
    for(auto &anch : m_anchor_map.m_arr)
        anch.val.dst = anch.val.bulk = rng_none_();
    m_keymaps.clear();
    dst.len = 0;
    if(dst.cap)
        dst.ptr[0] = 0;
    evt_size lpos = 0; // last copied pos
    evt_size mask = ievt::TAG_ | (m_opts.clear_anchors() ? 0 : ievt::ANCH);
    evt_size pos = 1;
    while(pos < evts.len)
    {
        if(detail::seqormap(evts.ptr[pos]))
        {
            _c4dbgpf("send_stream: container at {}", pos);
            copy_range_(lpos, pos);
            lpos = pos = descend_(pos, mask, /*send_shell*/true);
            _c4dbgpf("send_stream: container ... now at {}", pos);
        }
        else if((evts.ptr[pos] & ievt::ANCH) && is_vanilla_anchor_(pos))
        {
            _c4dbgpf("send_stream: ANCH at {}. mask={}", pos, !!(mask & ievt::ANCH));
            copy_range_(lpos, pos);
            lpos = pos = send_anchor_elm_(pos, mask);
            _c4dbgpf("send_stream: ANCH ... now at {}. mask={}", pos, !!(mask & ievt::ANCH));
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
    rymlassertb_(detail::hasall(evts.ptr[pos-1], ievt::ESTR));
    copy_range_(lpos, pos-1); // don't copy the last event in this call
    copy_evt_(pos-1);
}

evt_size IevtResolver::send_range_(evt_size pos, evt_size end, evt_bits stopbits, evt_bits mask, bool send_shell)
{
    rymlwithdbg_(evt_size beg = pos;)
    _c4dbgpf("send_range[{}:{}{}]: enter", beg, end, end < evts.len ? "" : "(to stopbits)");
    evt_size lpos = pos; // last copied pos
    while(pos < end)
    {
        if(detail::seqormap(evts.ptr[pos]))
        {
            _c4dbgpf("send_range[{}:]: container at {}", beg, pos);
            copy_range_(lpos, pos);
            lpos = pos = descend_(pos, mask, /*send_shell*/true);
            _c4dbgpf("send_range[{}:]: container ... now at {}", beg, pos);
        }
        else if(evts.ptr[pos] & ievt::ANCH)
        {
            _c4dbgpf("send_range[{}:]: ANCH at {}. mask={}", beg, pos, !!(mask & ievt::ANCH));
            copy_range_(lpos, pos);
            lpos = pos = send_anchor_elm_(pos, mask);
            _c4dbgpf("send_range[{}:]: ANCH ... now at {}", beg, pos);
        }
        else if(evts.ptr[pos] & ievt::ALIA)
        {
            _c4dbgpf("send_range[{}:]: ALIA at {}", beg, pos);
            copy_range_(lpos, pos);
            lpos = pos = send_alia_resolved_(pos);
            _c4dbgpf("send_range[{}:]: ANCH ... now at {}", beg, pos);
        }
        else if(stopbits && detail::hasall(evts.ptr[pos], stopbits))
        {
            _c4dbgpf("send_range[{}:]: end at {}{}", beg, pos, send_shell ? "(+1 from send_shell)" : "before the end");
            pos += !!send_shell; // advance past the stop bits?
            break;
        }
        else
        {
            pos = next_sibling_memoized_(pos);
        }
    }
    copy_range_(lpos, pos);
    _c4dbgpf("send_range[{}:{}{}]: exit at {}", beg, end, end < evts.len ? "" : "(to stopbits)", pos);
    return pos;
}

C4_NODISCARD evt_size IevtResolver::send_map_repeat_(evt_size pos, evt_bits mask, bool send_shell)
{
    _c4dbgpf("send_map_repeat[{}]: enter. mask={} shell={}", pos, !!mask, send_shell);
    rymlwithdbg_(evt_size map = pos;)
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::BMAP));
    evt_size lpos = ++pos; // last copied pos
    while(pos < evts.len)
    {
        if(detail::seqormap(evts.ptr[pos]))
        {
            _c4dbgpf("send_map_repeat[{}]: container at {}", map, pos);
            copy_range_(lpos, pos);
            lpos = pos = descend_(pos, mask, /*send_shell*/true);
            _c4dbgpf("send_map_repeat[{}]: container ... now at {}", map, pos);
        }
        else if((evts.ptr[pos] & ievt::ANCH) && is_vanilla_anchor_(pos))
        {
            _c4dbgpf("send_map_repeat[{}]: ANCH at {}. mask={}", map, pos, !!(mask & ievt::ANCH));
            copy_range_(lpos, pos);
            lpos = pos = send_anchor_elm_(pos, mask);
            _c4dbgpf("send_map_repeat[{}]: ANCH ... now at {}", map, pos);
        }
        else if(evts.ptr[pos] & ievt::ALIA)
        {
            _c4dbgpf("send_map_repeat[{}]: ALIA at {}", map, pos);
            copy_range_(lpos, pos);
            lpos = pos = send_alia_resolved_(pos);
            _c4dbgpf("send_map_repeat[{}]: ALIA ... now at {}", map, pos);
        }
        else if(is_merge_elm_(pos)) // NOLINT
        {
            _c4dbgpf("send_map_repeat[{}]: << at {}", map, pos);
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
            _c4dbgpf("send_map_repeat[{}]: << ... now at {}", map, pos);
        }
        else if(detail::hasall(evts.ptr[pos], ievt::EMAP))
        {
            _c4dbgpf("send_map_repeat[{}]: end at {}{}", map, pos, send_shell ? "(+1 from send_shell)" : " before the end");
            pos += !!send_shell; // advance past the stop bits?
            break;
        }
        else
        {
            pos = next_sibling_memoized_(pos);
        }
    }
    copy_range_(lpos, pos);
    _c4dbgpf("send_map_repeat[{}]: exit -> {}", map, pos);
    return pos;
}

C4_NODISCARD evt_size IevtResolver::descend_(evt_size pos, evt_bits mask, bool send_shell)
{
    rymlwithdbg_(evt_size cont=pos;)
    _c4dbgpf("descend[{}]: mask={} shell={}", cont, !!mask, send_shell);
    rymlassertb_(detail::seqormap(evts.ptr[pos]));
    if(send_shell)
        copy_evt_(pos);
    _c4dbgpf("descend[{}]: push_parent[{}]={}", pos, m_parents.m_size, pos);
    rymlassertb_(m_parents.empty() || m_parents.top() != pos);
    m_parents.emplace_top() = pos;
    const evt_size in_flow = (evts.ptr[pos] & ievt::FLOW) ? 1 : 0;
    m_flow_depth += in_flow;
    if(detail::hasall(evts.ptr[pos], ievt::BSEQ))
    {
        pos = send_range_(pos + 1, evts.len, ievt::ESEQ, mask, send_shell);
    }
    else if(detail::hasall(evts.ptr[pos], ievt::BMAP))
    {
        pos = send_map_(pos, mask, send_shell);
    }
    m_parents.pop();
    m_flow_depth -= in_flow;
    _c4dbgpf("descend[{}]: pop_parent[{}]={}", pos, m_parents.m_size, pos);
    _c4dbgpf("descend[{}]: exit -> {}. mask={} shell={}", cont, pos, !!mask, send_shell);
    return pos;
}


//-----------------------------------------------------------------------------

C4_NODISCARD evt_size IevtResolver::send_map_(evt_size pos, evt_bits mask, bool send_shell)
{
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::BMAP));
    rymlwithdbg_(evt_size map=pos;)
    _c4dbgpf("resolve[{}]: enter. mask={} shell={}", map, !!mask, !!send_shell);
    keymap_id keymap = nosibling;
    // the call to requires_merge_() is expensive, so avoid it
    if(m_opts.keep_repeated_keys() || !requires_merge_(pos, &keymap))
    {
        _c4dbgpf("resolve[{}]: repeat keys", map);
        pos = send_map_repeat_(pos, mask, send_shell);
    }
    else
    {
        _c4dbgpf("resolve[{}]: merge keys (interleaved)", map);
        rymlassertb_(keymap != nosibling);
        pos = send_map_merge_(pos, keymap, mask, send_shell);
    }
    if(keymap != nosibling)
        pop_keymap_(keymap);
    _c4dbgpf("resolve[{}]: exit -> {}. mask={} shell={}", map, pos, !!mask, !!send_shell);
    return pos;
}


//-----------------------------------------------------------------------------

evt_size IevtResolver::send_merge_elm_repeat_(evt_size pos)
{
    _c4dbgpf("send_merge_elm_repeat_: enter={}", pos);
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::KEY_|ievt::SCLR));
    rymlassertb_("<<" == getstr(pos));
    pos += 3; // skip the scalar
    pos = skip_tag_or_anchor_(pos);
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

C4_NODISCARD bool IevtResolver::requires_merge_(evt_size pos, keymap_id *keymap_)
{
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::BMAP));
    rymlassertb_(pos + 1 < evts.len);
    // try to exit early
    if( ! m_opts.merge_always() && ! has_merge_elms_(pos))
    {
        _c4dbgpf("reqmerge[{}]: no need!", pos);
        return false;
    }
    _c4dbgpf("reqmerge[{}]: check keymap", pos);
    // push a keymap and gather all the keys in it. We cannot hold a
    // pointer to the keymap because of potential relocation during
    // resizes caused by pushes that may happen from a callee in this
    // loop.
    const keymap_id keymap = *keymap_ = push_keymap_();
    m_keymaps.get(keymap).start_adding();
    for(evt_size ch = pos + 1; ch < evts.len; ch = next_sibling_memoized_(ch))
    {
        _c4dbgpf("reqmerge[{}]: ch={}", pos, ch);
        if(detail::hasall(evts.ptr[ch], ievt::EMAP))
        {
            break;
        }
        else if(detail::hasall(evts.ptr[ch], ievt::KEY_|ievt::ALIA))
        {
            m_keymaps.get(keymap).add(getstr(ch), static_cast<id_type>(ch), KnownKeys::ORIGINAL);
            continue;
        }
        // otherwise we're only interested on scalar keys
        else if(!detail::hasall(evts.ptr[ch], ievt::KEY_|ievt::SCLR))
        {
            continue;
        }
        // it's a key, scalar. process it!
        rymlassertb_(detail::hasnone(evts.ptr[ch], ievt::ALIA));
        rymlassertb_(detail::hasall(evts.ptr[ch], ievt::KEY_|ievt::SCLR));
        csubstr key = getstr(ch);
        if( ! is_merge_elm_(ch, key))
        {
            _c4dbgpf("reqmerge[{}]: ch={} add key|sclr: {}", pos, ch, prs_(getstr(ch)));
            m_keymaps.get(keymap).add(key, static_cast<id_type>(ch), KnownKeys::ORIGINAL);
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
                rng.beg = skip_tag_or_anchor_(rng.beg);
                rymlassertb_(detail::hasall(evts.ptr[rng.beg], ievt::BSEQ));
                ++rng.beg;
                while(rng.beg < evts.len)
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
    m_keymaps.get(keymap).adding_is_complete();
    *keymap_ = keymap;
    // finally, we can tell whether a merge is required
    if( ! m_keymaps.get(keymap).requires_merge())
    {
        _c4dbgpf("reqmerge[{}]: not required.", pos);
        return false;
    }
    _c4dbgpf("reqmerge[{}]: required!", pos);
    // should we report an error on repeated keys (depending on opts)?
    KnownKeys::Entry const* first_badkey = m_keymaps.get(keymap).first_bad_key();
    if C4_LIKELY (!first_badkey)
        return m_keymaps.get(keymap).has_key_conflict();
    RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "map at pos={} has repeated keys. first={}", pos, getstr(static_cast<evt_size>(first_badkey->id)));
}

auto IevtResolver::push_keymap_() -> keymap_id
{
    _c4dbgpf("keymap push! depth={}", m_keymaps.m_num_actv);
    keymap_id id = m_keymaps.push(m_anchor_map.m_arr.m_callbacks);
    KnownKeys *kk = &m_keymaps.get(id);
    kk->opts(m_opts);
    kk->clear();
    kk->m_known_keys.m_small_limit = static_cast<id_type>(m_params.known_keys_linear_threshold);
    return id;
}

void IevtResolver::pop_keymap_(keymap_id id)
{
    _c4dbgpf("keymap pop! depth={}", m_keymaps.m_num_actv);
    m_keymaps.pop(id);
}


C4_NODISCARD evt_size IevtResolver::skip_tag_or_anchor_(evt_size pos) const
{
    rymlassertb_(pos < evts.len);
    while(pos < evts.len && (evts.ptr[pos] & (ievt::TAG_|ievt::ANCH)))
        pos = nextpos(evts.ptr, pos);
    rymlassertb_(pos < evts.len);
    return pos;
}

void IevtResolver::add_merge_elm_to_known_keys_(keymap_id keymap, evt_size beg, evt_size end, key_status status)
{
    _c4dbgpf("add_knownkeys: add merge_elm rng={}:{}", beg, end);
    while(beg < end)
    {
        if(detail::hasall(evts.ptr[beg], ievt::KEY_|ievt::SCLR))
        {
            _c4dbgpf("add_knownkeys: add merge_elm key: {} key={}", beg, prs_(getstr(beg)));
            m_keymaps.get(keymap).add(getstr(beg), static_cast<id_type>(beg), status);
        }
        else if(evts.ptr[beg] & ievt::RREF)
        {
            _c4dbgpf("add_knownkeys: RREF {}:{}", evts.ptr[beg+1], evts.ptr[beg+2]); // LCOV_EXCL_LINE
            add_merge_elm_to_known_keys_(keymap, evts.ptr[beg+1], evts.ptr[beg+2], status); // LCOV_EXCL_LINE
        }
        beg = next_sibling_memoized_(beg);
    }
}

void IevtResolver::add_merge_elm_to_known_keys_(keymap_id keymap, evt_size alia, key_status status)
{
    _c4dbgpf("add_knownkeys: alia={} '{}'", alia, getstr(alia));
    rymlassertb_(detail::hasall(evts.ptr[alia], ievt::VAL_|ievt::ALIA));
    AnchorData_ const* anch = lookup_anchor_(alia);
    if(anch)
    {
        _c4dbgpf("add_knownkeys: alia={} targetrng={}:{}", alia, anch->rng.beg, anch->rng.end);
        if C4_LIKELY (detail::hasall(evts.ptr[anch->rng.beg], ievt::BMAP))
            add_merge_elm_to_known_keys_(keymap, anch->rng.beg + 1, anch->rng.end - 1, status | from_flow_(anch->rng.beg));
        else
            RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "merge element alias is not a map: '{}' at pos={}", getstr(alia), alia);
    }
}

C4_NODISCARD bool IevtResolver::has_merge_elms_(evt_size pos)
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
bool IevtResolver::is_merge_elm_(evt_size pos) const
{
    return detail::hasall(evts.ptr[pos], ievt::KEY_|ievt::SCLR)
        && is_merge_elm_(pos, getstr(pos));
}

// is it an element like `<<: *ref` or `<<: [*ref1,*ref2]`?
bool IevtResolver::is_merge_elm_(evt_size pos, csubstr key) const
{
    rymlassertb_(pos < evts.len);
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::KEY_|ievt::SCLR));
    if(!(evts.ptr[pos] & ievt::PLAI) || key != "<<")
        return false;
    pos += 3;
    pos = skip_tag_or_anchor_(pos);
    if(detail::hasall(evts.ptr[pos], ievt::VAL_|ievt::ALIA))
    {
        return true;
    }
    else if(detail::hasall(evts.ptr[pos], ievt::VAL_|ievt::BSEQ))
    {
        bool isref = false;
        ++pos;
        while(pos < evts.len)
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

bool IevtResolver::is_any_merge_elm_alia_missing_(evt_size pos) const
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

C4_NODISCARD evt_size IevtResolver::send_map_merge_(evt_size parent, const keymap_id keymap, evt_bits mask, bool send_shell)
{
    rymldbgprints_();
    _c4dbgpf("resolve[{}]: start merge", parent); (void)parent;
    rymlassertb_(detail::hasall(evts.ptr[parent], ievt::BMAP));
    rymlassertb_(!m_opts.keep_repeated_keys());
    rymlassertb_(keymap != nosibling);
    auto km = [this,keymap]{ return m_keymaps.cget(keymap); };
    auto kv = [this,keymap](id_type id){ return m_keymaps.cget(keymap).kv(id); };
    // iterate by unique key
    for(id_type i = 0; i < km().m_unique_keys.m_size; ++i)
    {
        KnownKeys::KnownKeyIdRange_ keyentries;
        id_type selected_id = km().select(i, &keyentries);
        rymlassertb_(keyentries.lo < keyentries.hi);
        rymlassertb_(selected_id != NONE);
        _c4dbgpf("resolve[{}]: key {}/{}: #entries={} sel_entry={} sel_anchor={}: {}", parent, i, km().m_unique_keys.m_size, keyentries.hi-keyentries.lo, selected_id, kv(selected_id).val.id, prs_(kv(selected_id).key, true));
        // iterate all the key's candidate entries
        for(id_type r = keyentries.lo; r < keyentries.hi; ++r)
        {
            evt_size id = static_cast<evt_size>(kv(r).val.id);
            rymlassertb_(detail::hasall(evts.ptr[id], ievt::KEY_|ievt::SCLR) || detail::hasall(evts.ptr[id], ievt::KEY_|ievt::ALIA));
            _c4dbgpf("resolve[{}]: key {}/{}: entry[{}/{}] id={}", parent, i, km().m_unique_keys.m_size, r, keyentries.hi-keyentries.lo, id);
            if(r == selected_id)
            {
                if(kv(r).val.status & KnownKeys::ORIGINAL)
                {
                    _c4dbgpf("resolve[{}]: key id={} ... selected, original", parent, id);
                    send_keyval_(id, mask); // this can cause a relocation of known_keys
                }
                else
                {
                    _c4dbgpf("resolve[{}]: key id={} ... selected, mergedin", parent, id);
                    const evt_size beg = dst.len;
                    const bool from_flow = (kv(r).val.status & KnownKeys::FROMFLOW) != 0;
                    send_keyval_(id, mask & ~ievt::ANCH); // this can cause a relocation of known_keys
                    if((evts.ptr[parent] & ievt::FLOW) && !from_flow)
                        adapt_merged_(beg);
                }
            }
            rymlwithdbg_(else { // not selected!
                _c4dbgpf("resolve[{}]: key id={} ... not selected, ignore", parent, id);
            })
        }
        rymldbgprints_();
    }
    evt_size end = next_sibling_memoized_(parent);
    rymlassertb_(parent > 0);
    rymlassertb_(end > parent);
    if(send_shell)
        copy_evt_(end - 1);
    _c4dbgpf("resolve[{}]: done.", parent);
    return end - !send_shell;
}


void IevtResolver::send_keyval_(evt_size id, evt_bits extend_mask)
{
    rymlassertb_(detail::hasall(evts.ptr[id], ievt::KEY_|ievt::SCLR)
                 || detail::hasall(evts.ptr[id], ievt::KEY_|ievt::ALIA));
    const Range_ r = keyval_range_(id, extend_mask);
    _c4dbgpf("send_keyval[{}]: key={} extend_mask: anch={} tag={} -> rng={}", id, prs_(getstr(id)), !!(extend_mask & ievt::ANCH), !!(extend_mask & ievt::TAG_), r.beg, r.end);
    // this can cause a relocation of known_keys
    evt_size _ = send_range_(r.beg, r.end, /*stopbits*/0, extend_mask, /*send_shell*/true);(void)_;
}

#undef rymlassertb_
#undef rymlwithdbg_
#undef rymldbgprints_
#undef rymldbgprints_sz_
#undef rymldbgprints_orig_

} // namespace ievt
} // namespace extra
} // namespace yml
} // namespace c4

// NOLINTEND(*-signed-bitwise)
C4_SUPPRESS_WARNING_POP

/** @endcond */
