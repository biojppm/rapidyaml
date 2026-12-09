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
#else
#define rymldbgprints_() extra::ievt::events_ints_print(src, arena, evts.ptr, evts.len + (m_wpos > m_subject->evts.len))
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
bool overlaps_(void const *mema_, void const *memb_, size_t len) noexcept
{
    const char* mema = reinterpret_cast<const char*>(mema_);//NOLINT
    const char* memb = reinterpret_cast<const char*>(memb_);//NOLINT
    return (mema+len) > memb && mema < (memb+len);
}
#if !RYML_USE_ASSERT
#define rymlassert_not_recursive_(var)
#else
#define rymlassert_not_recursive_(var)              \
    rymlassertb_(!var);/*NOLINT*/                   \
    recursive_check_ reccheck_(&(var))
struct recursive_check_ // NOLINT
{
    bool *var;
    explicit recursive_check_(bool *var_) : var(var_) { *var = true; }
    ~recursive_check_() noexcept { *var = false; }
};
#endif
} // namespace


//-----------------------------------------------------------------------------

ReferenceResolver::ReferenceResolver(Callbacks const& cb) noexcept
    : Buffers()
    , m_anchor_map(cb)
    , m_ref_map(cb)
    , m_known_keys(cb)
    , m_parents(cb)
    , m_siblings(cb)
    , m_mapw_scratch(cb)
    , m_subject()
    , m_opts()
    , m_sz_limit()
    , m_newsz()
    , m_wpos()
    , m_mapw_beg()
    , m_mapw_end()
    , m_mapw_count()
    , m_mapw_posref()
    RYML_WITH_ASSERT_(
    , m_guard_resolving()
    , m_guard_merging()
    , m_guard_keymap()
    )
{
    #if RYML_USE_ASSERT
    ResolveParams p = {};
    rymlassertb_(m_anchor_map.m_small_limit == static_cast<id_type>(p.anchor_map_linear_threshold));
    rymlassertb_(m_known_keys.m_known_keys.m_small_limit == static_cast<id_type>(p.known_keys_linear_threshold));
    #endif
}

void ReferenceResolver::reset_(Buffers evts_, ResolveOptions const& opts_, ResolveParams const& params)
{
    Buffers::operator=(evts_);
    m_opts = opts_;
    m_sz_limit = opts_.max_size(evts.len);
    m_newsz = evts.len;
    m_wpos = evts.len;
    m_anchor_map.m_small_limit = static_cast<id_type>(params.anchor_map_linear_threshold);
    m_known_keys.reset(opts_);
    m_known_keys.m_known_keys.m_small_limit = static_cast<id_type>(params.known_keys_linear_threshold);
    m_parents.clear();
    m_siblings.resize(static_cast<id_type>(evts.cap));
    reset_siblings_range_(0, evts.cap);
    RYML_WITH_ASSERT_(m_guard_resolving = m_guard_merging = m_guard_keymap = false;)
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

C4_NODISCARD evt_size ReferenceResolver::next_sibling_memoized_(evt_size pos)
{
    rymlassertb_(pos < evts.len);
    evt_size sib = m_siblings[pos];
    return sib != nosibling ? sib : next_sibling_memoized_fill_(pos);
}

C4_NODISCARD evt_size ReferenceResolver::next_sibling_memoized_fill_(evt_size pos)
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
    while(pos < m_wpos)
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

void ReferenceResolver::resolve_resize(Buffers *evts_, ResolveOptions const& opts_, ResolveParams const& params)
{
    m_subject = evts_;
    resolve_(evts_, opts_, params);
    *m_subject = static_cast<Buffers const&>(*this);
    m_subject = nullptr;
}

void ReferenceResolver::resolve_(Buffers *evts_, ResolveOptions const& opts_, ResolveParams const& params)
{
    if(!evts_->evts.len)
        return;
    reset_(*evts_, opts_, params);
    m_anchor_map.clear();
    // exit early if there's nothing to do
    if(!(gather_anchors_and_check_has_refs_() ||
         m_opts.keep_repeated_keys() ||
         m_opts.merge_always() ||
         (m_opts.clear_anchors() && m_anchor_map.m_arr.empty())))
        return;
    // we need to resolve
    rymldbgprints_();
    m_anchor_map.sort();
    m_ref_map.sort();
    // now go to all refs, and resolve them
    resolve_range_stream_(0, evts.len, ievt::ESTR);
    // finally:
    evt_size orig = evts_->evts.len;
    if(m_opts.clear_anchors())
    {
        clear_anchors_(0, orig);
        if(m_wpos > orig)
            clear_anchors_(orig, m_wpos);
        m_anchor_map.clear();
    }
    // adjust for the sentinel
    m_wpos += (m_wpos > orig);
    evts.len = m_wpos;
    evts_->operator=(*this);
}

bool ReferenceResolver::gather_anchors_and_check_has_refs_()
{
    bool has_refs = false;
    for(evt_size pos = 0; pos < evts.len; pos = nextpos(evts.ptr, pos))
    {
        if(evts.ptr[pos] & ievt::ANCH)
        {
            add_anchor_(pos);
        }
        else if(is_merge_elm_(pos))
        {
            pos = next_sibling_memoized_(pos);
            has_refs = true;
        }
        else if(evts.ptr[pos] & ievt::ALIA)
        {
            add_ref_(pos);
            has_refs = true;
        }
        else if(detail::hasall(evts.ptr[pos], ievt::ESTR))
        {
            break;
        }
    }
    return has_refs;
}

void ReferenceResolver::clear_anchors_(evt_size beg, evt_size end)
{
    // walk again through the evts array. previously this was done by
    // going through the anchor map, but doing that makes it very
    // tricky to avoid stale anchor data, and so very likely to
    // clobber existing valid data.
    for(evt_size pos = beg; pos < end; pos = nextpos(evts.ptr, pos))
        if(evts.ptr[pos] & ievt::ANCH)
            clear_str_(pos);
}

C4_NODISCARD evt_size ReferenceResolver::descend_(evt_size pos)
{
    rymlassertb_(detail::seqormap(evts.ptr[pos]));
    rymlassertb_(m_parents.empty() || m_parents.top() != pos);
    m_parents.emplace_top() = pos;
    if(detail::hasall(evts.ptr[pos], ievt::BSEQ))
    {
        pos = resolve_children_seq_recur_(pos);
    }
    if(detail::hasall(evts.ptr[pos], ievt::BMAP))
    {
        evt_size ret = resolve_children_map_norecur_(pos);
        pos = resolve_children_map_recur_(pos);
        rymlassertb_(ret == pos);(void)ret;
    }
    m_parents.pop();
    return pos;
}

void ReferenceResolver::resolve_range_stream_(evt_size pos, evt_size end, evt_bits stopbits)
{
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::BSTR));
    for(++pos; pos < end; )
    {
        if(detail::seqormap(evts.ptr[pos]))
        {
            pos = descend_(pos);
        }
        else
        {
            if(evts.ptr[pos] & ievt::ALIA)
            {
                _c4dbgpf("[{}]: ALIA {}", pos, prs_(getstr(pos)));
                resolve_alia_(pos);
            }
            else if(detail::hasall(evts.ptr[pos], stopbits))
            {
                ++pos;
                break;
            }
            pos = nextpos(evts.ptr, pos);
        }
    }
}

evt_size ReferenceResolver::resolve_range_(evt_size pos, evt_size end, evt_bits stopbits)
{
    while(pos < end)
    {
        if(detail::seqormap(evts.ptr[pos]))
        {
            pos = descend_(pos);
        }
        else
        {
            if(evts.ptr[pos] & ievt::ALIA)
            {
                _c4dbgpf("[{}]: ALIA {}", pos, prs_(getstr(pos)));
                resolve_alia_(pos);
            }
            else if(detail::hasall(evts.ptr[pos], stopbits) && stopbits)
            {
                ++pos;
                break;
            }
            pos = next_sibling_memoized_(pos);
        }
    }
    return pos;
}

C4_NODISCARD evt_size ReferenceResolver::resolve_children_seq_recur_(evt_size pos)
{
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::BSEQ));
    return resolve_range_(pos + 1, evts.len, ievt::ESEQ);
}

C4_NODISCARD evt_size ReferenceResolver::resolve_children_map_recur_(evt_size pos)
{
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::BMAP));
    return resolve_range_(pos + 1, evts.len, ievt::EMAP);
}

C4_NODISCARD evt_size ReferenceResolver::resolve_children_map_norecur_(evt_size pos)
{
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::BMAP));
    rymlassert_not_recursive_(m_guard_resolving);
    _c4dbgpf("resolve[{}]: enter", pos);
    evt_size ret;
    // the call to requires_merge_() is expensive, so avoid it
    if(m_opts.keep_repeated_keys() || !requires_merge_(pos))
    {
        _c4dbgpf("resolve[{}]: merge fast (repeat)", pos);
        ret = resolve_map_repeat_(pos);
    }
    else
    {
        _c4dbgpf("resolve[{}]: merge slow (interleaved)", pos);
        Range_ newrng = {};
        ret = resolve_map_merge_(pos, newrng);
        if(newrng.end > newrng.beg)
        {
            #if RYML_USE_ASSERT
            m_guard_resolving = false;
            #endif
            evt_size _ = resolve_range_(newrng.beg, newrng.end, /*stopbits*/0); (void)_;// NOLINT
        }
    }
    _c4dbgpf("resolve[{}]: exit -> {}", pos, ret);
    return ret;
}

C4_NODISCARD evt_size ReferenceResolver::resolve_map_repeat_(evt_size pos)
{
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::BMAP));
    for(++pos; pos < evts.len; pos = next_sibling_memoized_(pos))
    {
        if(evts.ptr[pos] & ievt::ALIA)
        {
            resolve_alia_(pos);
        }
        else if(detail::hasall(evts.ptr[pos], ievt::KEY_|ievt::SCLR))
        {
            if(is_merge_elm_(pos)) // NOLINT
                if(!is_any_merge_elm_alia_missing_(pos))
                    handle_merge_elm_(pos);
        }
        else if(detail::hasall(evts.ptr[pos], ievt::EMAP))
        {
            ++pos;
            break;
        }
    }
    return pos;
}

C4_NODISCARD bool ReferenceResolver::requires_merge_(evt_size pos)
{
    rymlassert_not_recursive_(m_guard_keymap);
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::BMAP));
    rymlassertb_(pos + 1 < evts.len);
    // try to exit early
    if( ! m_opts.merge_always() && ! has_merge_elms_(pos))
        return false;
    _c4dbgpf("reqmerge[{}]", pos);
    // gather all the keys
    m_known_keys.start_adding();
    for(evt_size ch = pos + 1; ch < evts.len; ch = next_sibling_memoized_(ch))
    {
        _c4dbgpf("reqmerge[{}]: ch={}", pos, ch);
        if(detail::hasall(evts.ptr[ch], ievt::EMAP))
        {
            break;
        }
        else if(detail::hasall(evts.ptr[ch], ievt::KEY_|ievt::ALIA))
        {
            _c4dbgpf("reqmerge[{}]: ALIA ch={} ref={}", ch, prs_(getstr(ch)));
            resolve_alia_(ch);
            if(evts.ptr[ch] & ievt::SCLR)
            {
                _c4dbgpf("add_knownkeys: ALIA->SCLR pos={} alia -> {}", pos, prs_(getstr(ch)));
                m_known_keys.add(getstr(ch), static_cast<id_type>(ch), KnownKeys::ORIGINAL);
                add_to_known_keys_(evts.ptr[ch+1], evts.ptr[ch+2], KnownKeys::ORIGINAL);
            }
            if(evts.ptr[ch] & ievt::RREF)
            {
                _c4dbgpf("add_knownkeys: ALIA->RREF pos={} alia -> {}:{}", pos, evts.ptr[ch+1], evts.ptr[ch+2]);
                add_to_known_keys_(evts.ptr[ch+1], evts.ptr[ch+2], KnownKeys::ORIGINAL);
            }
            continue;
        }
        // otherwise we're only interested on scalar keys
        else if(!detail::hasall(evts.ptr[ch],ievt::KEY_|ievt::SCLR))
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
            add_known_key_and_maybe_mark_anchors_(ch, KnownKeys::ORIGINAL);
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
                add_to_known_keys_(rng.beg, KnownKeys::MERGEDIN);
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
                        add_to_known_keys_(rng.beg, KnownKeys::MERGEDIN);
                    rng.beg = nextpos(evts.ptr, rng.beg);
                    if(detail::hasall(evts.ptr[rng.beg], ievt::ESEQ))
                        break;
                }
            }
        }
    }
    m_known_keys.adding_is_complete();
    // finally, we can tell whether a merge is required
    if( ! m_known_keys.requires_merge())
    {
        _c4dbgpf("reqmerge[{}]: not required.", pos);
        return false;
    }
    _c4dbgpf("reqmerge[{}]: required!", pos);
    // should we report an error on repeated keys (depending on opts)?
    KnownKeys::Entry const* first_badkey = m_known_keys.first_bad_key();
    if C4_LIKELY (!first_badkey)
        return m_known_keys.has_key_conflict() || m_known_keys.has_mergedin_anchors();
    RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "map at pos={} has repeated keys. first={}", pos, getstr(static_cast<evt_size>(first_badkey->id)));
}

void ReferenceResolver::maybe_update_known_key_(evt_size oldpos, evt_size newpos)
{
    rymlassertb_(detail::hasall(evts.ptr[newpos], ievt::KEY_|ievt::SCLR));
    for(auto &kv : m_known_keys.m_known_keys.equal_range_mut(getstr(newpos)))
    {
        rymlassertb_(kv.key == getstr(newpos));
        if(kv.val.id == oldpos)
        {
            _c4dbgpf("update_known_key_: {}->{}, key={}", oldpos, newpos, getstr(newpos));
            kv.val.id = newpos;
            break;
        }
    }
}

bool ReferenceResolver::has_nested_anchors_(evt_size pos)
{
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::KEY_|ievt::SCLR));
    if(evts.ptr[pos + 3] & ievt::ANCH)
        return true;
    // we have to do a slow search
    Range_ rng = keyval_range_(pos, 0);
    // don't start at rng.beg
    for( ; pos < rng.end; pos = ievt::nextpos(evts.ptr, pos))
        if(evts.ptr[pos] & ievt::ANCH)
            return true;
    return false;
}

void ReferenceResolver::add_known_key_and_maybe_mark_anchors_(evt_size pos, uint32_t status)
{
    rymlassertb_(!(status & KnownKeys::CONFLICT));
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::KEY_|ievt::SCLR));
    if((status & KnownKeys::MERGEDIN) && has_nested_anchors_(pos))
        status |= KnownKeys::MGINANCH;
    _c4dbgpf("add_knownkeys: add pos={} key={} hasanch={}", pos, prs_(getstr(pos)), !!(status & KnownKeys::MGINANCH));
    m_known_keys.add(getstr(pos), static_cast<id_type>(pos), status);
}

void ReferenceResolver::add_to_known_keys_(evt_size beg, evt_size end, uint32_t status)
{
    _c4dbgpf("add_knownkeys: {}:{}", beg, end);
    while(beg < end)
    {
        if(detail::hasall(evts.ptr[beg], ievt::KEY_|ievt::SCLR))
        {
            add_known_key_and_maybe_mark_anchors_(beg, status);
        }
        else if(evts.ptr[beg] & ievt::RREF)
        {
            _c4dbgpf("add_knownkeys: RREF {}:{}", evts.ptr[beg+1], evts.ptr[beg+2]);
            add_to_known_keys_(evts.ptr[beg+1], evts.ptr[beg+2], status);
        }
        beg = next_sibling_memoized_(beg);
    }
}

void ReferenceResolver::add_to_known_keys_(evt_size alia, uint32_t status)
{
    _c4dbgpf("add_knownkeys: alia={} '{}'", alia, getstr(alia));
    rymlassertb_(detail::hasall(evts.ptr[alia], ievt::VAL_|ievt::ALIA));
    AnchorData const* anch = lookup_anchor_(alia);
    if(anch)
    {
        _c4dbgpf("add_knownkeys: alia={} targetrng={}:{}", alia, anch->rng.beg, anch->rng.end);
        if C4_LIKELY (detail::hasall(evts.ptr[anch->rng.beg], ievt::BMAP))
            add_to_known_keys_(anch->rng.beg + 1, anch->rng.end - 1, status);
        else
            RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "merge element alias is not a map: '{}' at pos={}", getstr(alia), alia);
    }
}


C4_NODISCARD evt_size ReferenceResolver::resolve_map_merge_(evt_size parent, Range_ &newrng)
{
    // copy the map data to a scratch space, and then overwrite it by
    // selectively copying from the scratch to in-place at the map. if
    // the merged data overflows the available space in the map, spill
    // the excess elements, adding them at the end of the evts buffer,
    // after the ESTR event.
    _c4dbgpf("resolve[{}]: start merge", parent);
    rymlassert_not_recursive_(m_guard_merging);
    rymlassertb_(detail::hasall(evts.ptr[parent], ievt::BMAP));
    rymlassertb_(!m_opts.keep_repeated_keys());
    // remove original members which were not selected
    for(id_type i = 0; i < m_known_keys.m_unique_keys.m_size; ++i)
    {
        KnownKeys::KnownKeyRange_ keyentries;
        KnownKeys::Entry const* selected = m_known_keys.select(i, &keyentries);
        for(auto const& kv : keyentries)
        {
            evt_size id = static_cast<evt_size>(kv.val.id);
            if((kv.val.status & KnownKeys::ORIGINAL) && &kv.val != selected)
            {
                _c4dbgpf("resolve[{}]: remove key {}/{}: entry[{}] id={}: remove anchors. key={}", parent, i, m_known_keys.m_unique_keys.m_size, &kv-keyentries.lo, kv.val.id, prs_(getstr(id)));
                resolve_map_merge_remove_unselected_orig_member_(id);
                _c4dbgpf("resolve[{}]: remove key {}/{}: entry[{}] id={}: anchors removed!", parent, i, m_known_keys.m_unique_keys.m_size, &kv-keyentries.lo, kv.val.id);
            }
        }
    }
    // prepare to overwrite the map: copy data to scratch
    mapw_reset_(parent);
    // this is the range of new members added at the end (past the
    // ESTR event), when (if) the data overflows the original
    // space in the map.
    newrng.beg = m_wpos;
    // we're ready. iterate by unique key
    for(id_type i = 0; i < m_known_keys.m_unique_keys.m_size; ++i)
    {
        KnownKeys::KnownKeyRange_ keyentries;
        KnownKeys::Entry const* selected = m_known_keys.select(i, &keyentries);
        rymlassertb_(keyentries.lo < keyentries.hi);
        rymlassertb_(selected);
        const bool is_last = (i + 1 == m_known_keys.m_unique_keys.m_size);
        _c4dbgpf("resolve[{}]: key {}/{}: #entries={} sel_id={}: {}", parent, i, m_known_keys.m_unique_keys.m_size, keyentries.hi-keyentries.lo, selected->id, prs_(keyentries.lo->key, true));
        // iterate all the key's candidate entries
        for(auto const& kv : keyentries)
        {
            evt_size id = static_cast<evt_size>(kv.val.id);
            _c4dbgpf("resolve[{}]: key {}/{}: entry[{}/{}] id={}", parent, i, m_known_keys.m_unique_keys.m_size, &kv-keyentries.lo, keyentries.hi-keyentries.lo, id);
            if(&kv.val == selected)
            {
                if(kv.val.status & KnownKeys::ORIGINAL)
                {
                    _c4dbgpf("resolve[{}]: key id={} ... selected, original", parent, id);
                    mapw_cpkeyval_original_(id, is_last);
                }
                else
                {
                    _c4dbgpf("resolve[{}]: key id={} ... selected, mergedin", parent, id);
                    mapw_cpkeyval_mergedin_(id, is_last);
                }
            }
            else // not selected!
            {
                _c4dbgpf("resolve[{}]: key id={} ... unselected: ignore", parent, id);
            }
        }
    }
    newrng.end = m_wpos;
    reset_siblings_range_(m_mapw_beg, m_mapw_end);
    // did we spill the map to the end of the array?
    if(newrng.end > newrng.beg)
    {
        _c4dbgpf("resolve[{}]: spill! inplace: {}->{}={}:{}<-{} (clear {}) | at_end: {}:{} ({}) | total={}", parent, m_mapw_end-m_mapw_beg, m_mapw_posref-m_mapw_beg, m_mapw_beg, m_mapw_posref, m_mapw_end, m_mapw_end-m_mapw_posref, newrng.beg, newrng.end, newrng.end-newrng.beg, (newrng.end-newrng.beg)+(m_mapw_posref-m_mapw_beg));
        // insert a reference BEFORE the map ends
        rymlassertb_(m_mapw_posref != -1);
        rymlassertb_(m_mapw_posref >= m_mapw_beg);
        rymlassertb_(m_mapw_posref + 3 <= m_mapw_end);
        replace_with_ref_(m_mapw_posref, newrng.beg, newrng.end);
        m_mapw_count += 3;
        clear_range_(m_mapw_posref + 3, m_mapw_end);
    }
    // clear any free space still remaining inside the map
    else if(m_mapw_beg + m_mapw_count < m_mapw_end)
    {
        _c4dbgpf("resolve[{}]: slack! inplace: {}->{}={}:{}<-{} (clear {})", parent, m_mapw_end-m_mapw_beg, m_mapw_count, m_mapw_beg, m_mapw_beg+m_mapw_count, m_mapw_end, (m_mapw_end-m_mapw_beg)-m_mapw_count);
        rymlassertb_(m_mapw_count < m_mapw_end - m_mapw_beg);
        clear_range_(m_mapw_beg + m_mapw_count, m_mapw_end);
    }
    if(newrng.end > newrng.beg)
        reset_siblings_range_(newrng.beg, newrng.end);
    _c4dbgpf("resolve[{}]: done.", parent);
    return m_mapw_end + 1;
}


void ReferenceResolver::mapw_reset_(evt_size map_pos)
{
    rymlassertb_(detail::hasall(evts.ptr[map_pos], ievt::BMAP));
    m_mapw_count = 0; // current write slot
    m_mapw_posref = -1;
    // this is the number of slots we have to write
    // in-place, ie between BMAP and EMAP:
    m_mapw_beg = map_pos + 1;
    m_mapw_end = matching_close_memoized_(map_pos);
    _c4dbgpf("resolve[{}]: mapw {}:{} {}", map_pos, m_mapw_beg, m_mapw_end, m_mapw_end-m_mapw_beg);
    rymlassertb_(m_mapw_end - m_mapw_beg > 3);
    // copy the data, +1 for including the sentinel event because of PEX2
    size_t sz = static_cast<size_t>((m_mapw_end + 1) - m_mapw_beg);
    m_mapw_scratch.resize(sz);
    memcpy(&m_mapw_scratch[0], evts.ptr + m_mapw_beg, sz * sizeof(evt_bits));
}

void ReferenceResolver::resolve_map_merge_remove_unselected_orig_member_(evt_size id)
{
    rymlassertb_(evts.ptr[id] & ievt::KEY_);
    const Range_ r = keyval_range_(id, ievt::ANCH|ievt::TAG_);
    for(evt_size pos = r.beg; pos < r.end; pos = nextpos(evts.ptr, pos))
    {
        if(evts.ptr[pos] & ievt::ANCH)
        {
            _c4dbgpf("rem anchor: {}: {}", pos, getstr(pos));
            rem_anchor_from_map_(pos);
        }
    }
}

// shift>0 means data moved right
void ReferenceResolver::mapw_update_oldpos_original_(evt_size beg, evt_size end, evt_size shift)
{
    _c4dbgpf("mapw update oldpos: {}:{} shift={}", beg, end, shift);
    rymlassertb_(shift != 0);
    rymlassertb_(beg < end);
    for(evt_size pos = beg; pos < end; pos = nextpos(evts.ptr, pos))
    {
        if(evts.ptr[pos] & ievt::ANCH)
        {
            _c4dbgpf("mapw update anchor='{}' pos={} oldpos={}", getstr(pos), pos, pos-shift);
            update_anchor_pos_(/*oldpos*/(pos - shift), pos);
            update_rref_pos_(getstr(pos), shift, beg - shift, end - shift);
        }
        else if(evts.ptr[pos] & ievt::ALIA)
        {
            _c4dbgpf("mapw update alia='{}' pos={} oldpos={}", getstr(pos), pos, pos-shift);
            update_alia_pos_(getstr(pos), /*oldpos*/(pos - shift), pos);
        }
        else if(detail::hasall(evts.ptr[pos], ievt::KEY_|ievt::SCLR))
        {
            _c4dbgpf("mapw update key={} pos={} oldpos={}", prs_(getstr(pos)), pos, pos-shift);
            maybe_update_known_key_(/*oldpos*/(pos - shift), pos);
        }
    }
}
// shift>0 means data moved right
void ReferenceResolver::mapw_update_oldpos_mergedin_(evt_size beg, evt_size end, evt_size shift)
{
    _c4dbgpf("mapw update oldpos: {}:{} shift={}", beg, end, shift);
    rymlassertb_(shift != 0);
    rymlassertb_(beg < end);
    for(evt_size pos = beg; pos < end; pos = nextpos(evts.ptr, pos))
    {
        if(evts.ptr[pos] & ievt::ANCH)
        {
            _c4dbgpf("mapw remove anchor: pos={} anchor='{}'", pos, getstr(pos)); // LCOV_EXCL_LINE
            clear_str_(pos); // LCOV_EXCL_LINE
        }
        else if(detail::hasall(evts.ptr[pos], ievt::KEY_|ievt::SCLR))
        {
            _c4dbgpf("mapw update key: pos={} key='{}'", pos, getstr(pos));
            maybe_update_known_key_(/*oldpos*/(pos - shift), pos);
        }
    }
}

void ReferenceResolver::mapw_cpkeyval_original_(evt_size id, bool is_last_entry)
{
    rymlassertb_(id >= m_mapw_beg && id < m_mapw_end);
    evt_bits const* C4_RESTRICT tmp = &m_mapw_scratch[0];
    _c4dbgpf("mapw cp original orig={} scratch={}", id, id-m_mapw_beg);
    Range_ const r = keyval_range_scratch_(id - m_mapw_beg, ievt::TAG_ | ievt::ANCH);
    rymlassertb_(r.beg < r.end);
    rymlassertb_(r.beg >= 0 && r.beg < static_cast<evt_size>(m_mapw_scratch.size()));
    rymlassertb_(r.beg >= 0 && r.end <= static_cast<evt_size>(m_mapw_scratch.size()));
    evt_size const dst = mapw_cpdata_(tmp, static_cast<evt_size>(m_mapw_scratch.m_size),
                                      r.beg, r.end, is_last_entry);
    // shift>0 means data moved right
    evt_size const orig = m_mapw_beg + r.beg;
    evt_size const shift = dst - orig; static_assert(std::is_signed<evt_size>::value, "signed");
    _c4dbgpf("mapw cp original id={}: #={} scratch={}:{} orig={}:{} dst={}:{} shift={}", id, r.end - r.beg, r.beg, r.end, orig, orig+r.end - r.beg, dst, dst+r.end - r.beg, shift);
    if(shift)
        mapw_update_oldpos_original_(dst, dst + (r.end - r.beg), shift);
}

void ReferenceResolver::mapw_cpkeyval_mergedin_(evt_size id, bool is_last_entry)
{
    const Range_ r = keyval_range_(id, ievt::TAG_); // do not copy the anchor!
    const evt_size dst = mapw_cpdata_(evts.ptr, evts.cap, r.beg, r.end, is_last_entry);
    const evt_size num = r.end - r.beg;
    // the copied elements may include anchors, which would duplicate
    // them. so clear those unconditionally:
    clear_anchors_(dst, dst + num);
    // shift>0 means data moved right
    evt_size const shift = dst - r.beg; static_assert(std::is_signed<evt_size>::value, "signed");
    _c4dbgpf("mapw cp mergedin id={}: #={} orig={}:{} dst={}:{} shift={}", id, num, r.beg, r.end, dst, dst+num, shift);
    if(shift)
        mapw_update_oldpos_mergedin_(dst, dst + num, shift);
}

evt_size ReferenceResolver::mapw_cpdata_(evt_bits const* C4_RESTRICT data, evt_size data_sz, evt_size beg, evt_size end, bool is_last_entry)
{
    evt_size sz = end - beg;
    _c4dbgpf("mapw {}:{} {}/{}: copy {}", m_mapw_beg, m_mapw_end, m_mapw_count, m_mapw_end-m_mapw_beg, sz);
    rymlassertb_(beg < end);
    rymlassertb_(beg < data_sz || beg == end);
    rymlassertb_(end <= data_sz);(void)data_sz;
    rymlassertb_(sz);
    // leave room for a RREF before spilling to past ESTR
    evt_size extra = is_last_entry ? 0 : 3;
    evt_size dstpos = m_mapw_beg + m_mapw_count;
    _c4dbgpf("mapw {}:{} {}/{}: dstpos={} is_last={} extra={}", m_mapw_beg, m_mapw_end, m_mapw_count, m_mapw_end-m_mapw_beg, dstpos, is_last_entry, extra);
    if(dstpos + sz + extra < m_mapw_end)
    {
        _c4dbgpf("mapw {}:{} {}/{}: still in place", m_mapw_beg, m_mapw_end, m_mapw_count, m_mapw_end-m_mapw_beg);
        rymlassertb_(data != &m_mapw_scratch[0] || static_cast<size_t>(beg) < m_mapw_scratch.size());
        // we only need to copy if the data is going to end up
        // in a different position
        if(data != &m_mapw_scratch[0] || beg != m_mapw_count)
        {
            _c4dbgpf("mapw {}:{} {}/{}: needs copy", m_mapw_beg, m_mapw_end, m_mapw_count, m_mapw_end-m_mapw_beg);
            rymlassertb_(dstpos > 2);
            rymlassertb_(dstpos + sz < evts.len);
            const evt_bits xbeg = evts.ptr[dstpos] & ievt::PEX2;
            const evt_bits xend = data[end] & ievt::PEX2;
            const size_t szt = static_cast<size_t>(sz) * sizeof(evt_bits);
            if( ! overlaps_(evts.ptr + dstpos, data + beg, szt))
                memcpy(evts.ptr + dstpos, data + beg, szt);
            else
                memmove(evts.ptr + dstpos, data + beg, szt);
            evts.ptr[dstpos] &= ~ievt::PEX2;
            evts.ptr[dstpos] |= xbeg;
            evts.ptr[dstpos + sz] &= ~ievt::PEX2;
            evts.ptr[dstpos + sz] |= xend;
        }
    }
    else
    {
        // save the ref position
        if(m_mapw_posref == -1)
        {
            _c4dbgpf("mapw {}:{} {}/{}: start spilling!", m_mapw_beg, m_mapw_end, m_mapw_count, m_mapw_end-m_mapw_beg);
            rymlassertb_(dstpos + 3 <= m_mapw_end);
            m_mapw_posref = dstpos;
        }
        _c4dbgpf("mapw {}:{} {}/{}: spilled", m_mapw_beg, m_mapw_end, m_mapw_count, m_mapw_end-m_mapw_beg);
        dstpos = m_wpos;
        copy_range_to_end_(data, beg, end);
    }
    m_mapw_count += sz;
    return dstpos;
}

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

C4_NODISCARD auto ReferenceResolver::elm_range_scratch_(evt_size elm) -> Range_
{
    id_type selm = static_cast<id_type>(elm);
    rymlassertb_(detail::isentry(m_mapw_scratch[selm]));
    Range_ rng;
    rng.beg = elm;
    if(m_mapw_scratch[selm] & (ievt::SCLR|ievt::ALIA|ievt::RREF)) // scalars
    {
        rng.end = rng.beg + 3;
    }
    else // containers.
    {
        rymlassertb_(detail::seqormap(m_mapw_scratch[selm]));
        // it's scratch space, so don't use the memoized matching close!
        rng.end = detail::find_matching_close_(&m_mapw_scratch[0], static_cast<evt_size>(m_mapw_scratch.size()), rng.beg)
            + 1/*include the end*/;
    }
    return rng;
}

C4_NODISCARD auto ReferenceResolver::keyval_range_(evt_size beg, evt_bits mask_anchtag) -> Range_
{
    rymlassertb_(evts.ptr[beg] & (ievt::KEY_|ievt::SCLR));
    rymlassertb_(detail::isentry(evts.ptr[beg]));
    Range_ r = elm_range_(detail::find_next_entry_(evts.ptr, evts.len, beg, ievt::VAL_));
    r.beg = extend_left_to_anchtag_(evts.ptr, beg, mask_anchtag);
    return r;
}

C4_NODISCARD auto ReferenceResolver::keyval_range_scratch_(evt_size beg, evt_bits mask_anchtag) -> Range_
{
    evt_bits const* tmp = &m_mapw_scratch[0];
    rymlassertb_(beg >= 0 && static_cast<id_type>(beg) < m_mapw_scratch.size());
    rymlassertb_(tmp[beg] & ievt::KEY_);
    rymlassertb_(detail::isentry(tmp[beg]));
    // initialize the range
    Range_ r = elm_range_scratch_(detail::find_next_entry_(tmp, static_cast<evt_size>(m_mapw_scratch.size()), beg, ievt::VAL_));
    r.beg = extend_left_to_anchtag_(tmp, beg, mask_anchtag);
    return r;
}

C4_NODISCARD auto ReferenceResolver::keyval_range_val_(evt_size beg) -> Range_
{
    rymlassertb_(evts.ptr[beg] & ievt::KEY_);
    rymlassertb_(detail::isentry(evts.ptr[beg]));
    return elm_range_(detail::find_next_entry_(evts.ptr, evts.len, beg, ievt::VAL_));
}

void ReferenceResolver::add_anchor_(evt_size pos)
{
    rymlassertb_(evts.ptr[pos] & ievt::ANCH);
    rymlassertb_(pos + 3 < evts.len);
    AnchorData& r = m_anchor_map.insert(getstr(pos));
    // must be followed either by an entry or by TAG_ then entry
    r.rng.beg = pos + (!(evts.ptr[pos + 3] & ievt::TAG_) ? 3 : 6);
    rymlassertb_(r.rng.beg < evts.len);
    rymlassertb_(detail::isentry(evts.ptr[r.rng.beg]));
    if(evts.ptr[r.rng.beg] & ievt::SCLR)
    {
        r.rng.end = r.rng.beg + 3;
    }
    else
    {
        rymlassertb_(detail::seqormap(evts.ptr[r.rng.beg]));
        r.rng.end = next_sibling_memoized_(r.rng.beg); // END_ must be part of the range, so extend beyond it
    }
    r.visit_count = static_cast<id_type>(pos);
    r.removed = false;
    r.hasrref = false;
}

void ReferenceResolver::add_ref_(evt_size pos)
{
    rymlassertb_(evts.ptr[pos] & ievt::ALIA);
    rymlassertb_(pos + 3 < evts.len);
    RefData& r = m_ref_map.insert(getstr(pos));
    r.pos = pos;
    r.removed = false;
}

void ReferenceResolver::rem_ref_(evt_size pos)
{
    _c4dbgpf("rem_ref_[{}]", pos);
    rymlassertb_(evts.ptr[pos] & ievt::ALIA);
    rymlassertb_(pos + 3 <= evts.len);
    for(auto &kv : m_ref_map.equal_range_mut(getstr(pos)))
    {
        if(kv.val.pos == pos)
            kv.val.removed = true;
    }
}

auto ReferenceResolver::get_anchor_data_(evt_size pos, csubstr anchor) -> AnchorData*
{
    auto rng = m_anchor_map.equal_range_mut(anchor);
    rymlassertb_(rng.hi > rng.lo);
    for(auto &kv : rng)
    {
        _c4dbgpf("get_anchor_data[{}] anchor='{}' entry={}/{}: vcount={} entryanchor='{}'", pos, anchor, &kv - rng.lo, rng.hi-rng.lo, kv.val.visit_count, kv.key);
        rymlassertb_(kv.key == anchor);
        if(static_cast<evt_size>(kv.val.visit_count) == pos)
        {
            _c4dbgpf("get_anchor_data[{}] anchor='{}' entry={}/{}: got it!", pos, anchor, &kv - rng.lo, rng.hi-rng.lo);
            return &kv.val;
        }
    }
    return nullptr; // LCOV_EXCL_LINE
}

C4_SUPPRESS_WARNING_GCC_PUSH
#if defined(__GNUC__) && (__GNUC__ >= 6)
C4_SUPPRESS_WARNING_GCC("-Wnull-dereference")
#endif
void ReferenceResolver::update_anchor_pos_(evt_size oldpos, evt_size newpos)
{
    _c4dbgpf("update_anchor_: {}->{}, anchor={}", oldpos, newpos, getstr(newpos));
    AnchorData *ad = get_anchor_data_(oldpos, getstr(newpos));
    rymlassertb_(ad != nullptr);
    ad->visit_count = static_cast<id_type>(newpos);
    evt_size shift = newpos - oldpos;
    ad->rng.beg += shift;
    ad->rng.end += shift;
}
// beg:end is for old range, enclosing that of the anchor
void ReferenceResolver::update_alia_pos_(csubstr alia, evt_size oldpos, evt_size newpos)
{
    _c4dbgpf("update_alia: '{}' {}->{}", alia, oldpos, newpos);
    for(auto &C4_RESTRICT kv : m_ref_map.equal_range_mut(alia))
    {
        _c4dbgpf("update_alia: '{}' pos={}", alia, kv.val.pos);
        rymlassertb_(kv.key == alia);
        if(kv.val.pos == oldpos)
        {
            _c4dbgpf("update_alia: '{}' found it!", alia, kv.val.pos);
            kv.val.pos = newpos;
            break;
        }
    }
}
void ReferenceResolver::update_rref_pos_(csubstr anch, evt_size shift, evt_size beg, evt_size end)
{
    _c4dbgpf("update_rref: anchor='{}': rng={}:{}", anch, beg, end);
    for(auto &C4_RESTRICT kv : m_ref_map.equal_range_mut(anch))
    {
        _c4dbgpf("update_rref: anchor='{}' rng={}:{} pos={}", anch, beg,end, kv.val.pos);
        rymlassertb_(kv.key == anch);
        if(kv.val.pos >= beg && kv.val.pos < end)
        {
            _c4dbgpf("update_rref: anchor='{}' rng={}:{} pos={}->", anch, beg,end, kv.val.pos, kv.val.pos+shift); // LCOV_EXCL_LINE
            kv.val.pos += shift; // LCOV_EXCL_LINE
        }
        if(kv.val.removed)
            continue;
        evt_size pos = kv.val.pos;
        rymlassertb_(evts.ptr[pos] & (ievt::RREF|ievt::ALIA));
        if(evts.ptr[pos] & ievt::RREF)
        {
            // LCOV_EXCL_START
            evt_size * rref = evts.ptr + pos;
            if(pos >= m_mapw_beg + m_mapw_count && pos < m_mapw_end)
            {
                _c4dbgpf("update_rref: anchor='{}' rng={}:{} actually on scratch {}->{}", anch, beg,end, pos, pos - m_mapw_beg);
                rref = &m_mapw_scratch[pos - m_mapw_beg];
            }
            if(rref[1] >= beg && rref[2] <= end)
            {
                _c4dbgpf("update_rref: anchor='{}' rng={}:{} pos={} {}:{} -> {}:{}", anch, beg,end, pos, rref[1], rref[2], rref[1] + shift, rref[2] + shift);
                rref[1] += shift;
                rref[2] += shift;
            }
            // LCOV_EXCL_STOP
        }
    }
}
void ReferenceResolver::rem_anchor_from_map_(evt_size pos, csubstr anch)
{
    _c4dbgpf("rem_anchor_from_map: {}, anchor={}", pos, anch);
    AnchorData *ad = get_anchor_data_(pos, anch);
    rymlassertb_(ad != nullptr);
    ad->removed = true;
    // if the anchor is removed but there exist RREFs to it, we must
    // copy the anchored data to the end of the map and update the
    // RREF target to point to the copied data
    if(ad->hasrref)
    {
        // LCOV_EXCL_START
        const Range_ r = ad->rng;
        evt_size shift = m_wpos - r.beg;
        _c4dbgpf("rem_anchor_from_map: {}, anchor={} has rrefs! 1. copy to end {}:{} -> {}:{} (shift {})", pos, anch, r.beg, r.end, shift + r.beg, shift + r.end, shift);
        copy_range_to_end_(evts.ptr, r.beg, r.end);
        _c4dbgpf("rem_anchor_from_map: {}, anchor={} has rrefs! 2. update rrefs", pos, anch);
        update_rref_pos_(anch, shift, r.beg, r.end);
        // LCOV_EXCL_STOP
    }
}
C4_SUPPRESS_WARNING_GCC_PUSH
void ReferenceResolver::rem_anchor_from_map_(evt_size pos)
{
    rymlassertb_(evts.ptr[pos] & ievt::ANCH);
    rem_anchor_from_map_(pos, getstr(pos));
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

void ReferenceResolver::resolve_alia_(evt_size pos)
{
    rymlassertb_(evts.ptr[pos] & ievt::ALIA);
    AnchorData * anch = lookup_anchor_(pos);
    if(anch)
        anch->hasrref = set_rref_(pos, anch->rng.beg, anch->rng.end);
}

C4_NODISCARD auto ReferenceResolver::lookup_anchor_(evt_size pos) const
    -> AnchorData*
{
    _c4dbgpf("lookup anchor: {}", pos);
    rymlassertb_(evts.ptr[pos] & ievt::ALIA);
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
        _c4dbgpf("lookup anchor: {}: '{}' found at {}. removed={}", pos, getstr(pos), anchor->visit_count, anchor->removed);
        // don't check cyclic if the anchor was removed!
        if(!anchor->removed)
            cyclic = is_cyclic_ref_(static_cast<evt_size>(anchor->visit_count));
    }
    // the branches are organized to hit the happy case first,
    // making this a bit harder to read
    if C4_LIKELY (anchor && !anchor->removed && !cyclic) // happy path, vanilla situation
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
    else if(anchor->removed)
    {
        RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "anchor was removed while merging: '{}' seen at ALIA[{}]", getstr(pos), pos); // LCOV_EXCL_LINE
    }
    else // anchor found, but it was cyclic
    {
        RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "cyclic reference: '{}' at ALIA[{}]: ANCH at {}", getstr(pos), anchor->visit_count, pos);
    }
}

evt_size ReferenceResolver::count_extra(evt_size beg, evt_size end) const noexcept
{
    evt_size count = end - beg;
    for(evt_size pos = beg; pos < end; pos = nextpos(evts.ptr, pos))
        if(detail::hasall(evts.ptr[pos], ievt::RREF))
            count += count_extra(evts.ptr[pos+1], evts.ptr[pos+2]);
    return count;
}

void ReferenceResolver::clear_str_(evt_size pos)
{
    evts.ptr[pos] &= ievt::PEX2; // keep only these flags (no unary ~ operator)
    evts.ptr[pos + 1] = 0;
    evts.ptr[pos + 2] = 0;
    evts.ptr[pos + 3] &= ~ievt::PEX2;
}

void ReferenceResolver::clear_str2_(evt_size pos)
{
    evts.ptr[pos] &= ievt::PEX2; // keep only these flags (no unary ~ operator)
    evts.ptr[pos + 1] = 0;
    evts.ptr[pos + 2] = 0;
    evts.ptr[pos + 3] = 0;
    evts.ptr[pos + 4] = 0;
    evts.ptr[pos + 5] = 0;
    evts.ptr[pos + 6] &= ~ievt::PEX2;
}

evt_size ReferenceResolver::extend_left_to_anchtag_(evt_bits const* evt, evt_size pos, evt_bits mask_anchtag) const
{
    rymlassertb_(detail::isentry(evt[pos]));
    rymlassertb_(0 == (mask_anchtag & ~(ievt::ANCH|ievt::TAG_)));
    evt_size extend = 0;
    if(mask_anchtag && (evt[pos] & ievt::PEX2)) // NOLINT
    {
        if(mask_anchtag & (evt[pos - 3] & (ievt::ANCH|ievt::TAG_))) // NOLINT
        {
            extend = 3;
            if(detail::hasall(evt[pos - 3], ievt::TAG_|ievt::PEX2)
               &&
               (mask_anchtag & (evt[pos - 6] & ievt::ANCH)))
            {
                extend = 6;
            }
        }
    }
    _c4dbgpf("extend_left: pos={} extend={}", pos, extend);
    rymlassertb_(pos > extend || (pos == extend && evt == &m_mapw_scratch[0]));
    return pos - extend;
}

void ReferenceResolver::maybe_clear_anchtag_(evt_size pos)
{
    rymlassertb_(detail::isentry(evts.ptr[pos]));
    if(evts.ptr[pos] & ievt::PEX2) // NOLINT
    {
        if(evts.ptr[pos - 3] & (ievt::ANCH|ievt::TAG_)) // NOLINT
        {
            if(detail::hasall(evts.ptr[pos - 3], ievt::TAG_|ievt::PEX2)
               &&
               (evts.ptr[pos - 6] & ievt::ANCH))
            {
                rem_anchor_from_map_(pos - 6);
                clear_str2_(pos - 6);
            }
            else
            {
                if(evts.ptr[pos - 3] & ievt::ANCH)
                    rem_anchor_from_map_(pos - 3);
                clear_str_(pos - 3);
            }
        }
    }
}

void ReferenceResolver::set_noref_(evt_size pos)
{
    rymlassertb_(evts.ptr[pos] & ievt::ALIA);
    rymlassertb_(evts.ptr[pos + 3] & ievt::PEX2);
    rem_ref_(pos);
    evts.ptr[pos] &= ievt::PEX2; // keep only these flags (no unary ~ operator)
    evts.ptr[pos + 1] = 0;
    evts.ptr[pos + 2] = 0;
    evts.ptr[pos + 3] &= ~ievt::PEX2;
}

void ReferenceResolver::replace_with_ref_(evt_size pos, evt_size beg, evt_size end)
{
    _c4dbgpf("replace_with_ref_[{}]: ref! {}:{}", pos, beg, end);
    evt_size extra = m_sz_limit ? count_extra(beg, end) : 0;
    m_newsz += extra;
    if C4_LIKELY (!m_sz_limit || m_newsz < m_sz_limit)
    {
        //maybe_clear_anchtag_(pos);
        evts.ptr[pos] = ievt::RREF | (evts.ptr[pos] & ievt::PEX2);
        evts.ptr[pos + 1] = beg;
        evts.ptr[pos + 2] = end;
        evts.ptr[pos + 3] |= ievt::PEX2;
    }
    else
    {
        RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "aliasing would exceed max size limit");
    }
}

bool ReferenceResolver::set_rref_(evt_size pos, evt_size beg, evt_size end)
{
    _c4dbgpf("set_rref_[{}]: tgt={}:{}", pos, beg, end);
    rymlassertb_(pos + 3 <= evts.len);
    rymlassertb_(evts.ptr[pos] & ievt::ALIA);
    rymlassertb_(evts.ptr[pos + 3] & ievt::PEX2);
    if(!((beg + 3 == end) && (evts.ptr[beg] & ievt::SCLR)))
    {
        replace_with_ref_(pos, beg, end);
        return true;
    }
    _c4dbgpf("set_rref_[{}]: set scalar! {}:{}", pos, evts.ptr[beg + 1], evts.ptr[beg + 2]);
    rem_ref_(pos);
    evts.ptr[pos] &= ievt::PEX2|ievt::KEY_|ievt::VAL_; // retain only this
    evts.ptr[pos] |= evts.ptr[beg] & ~(ievt::PEX2|ievt::KEY_|ievt::VAL_); // copy everything but this
    evts.ptr[pos + 1] = evts.ptr[beg + 1];
    evts.ptr[pos + 2] = evts.ptr[beg + 2];
    return false;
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


void ReferenceResolver::handle_merge_elm_(evt_size child)
{
    rymlassertb_(detail::hasall(evts.ptr[child], ievt::KEY_|ievt::SCLR));
    rymlassertb_("<<" == getstr(child));
    // clear any anchors or tags immediately preceding the << scalar
    maybe_clear_anchtag_(child);
    if(detail::hasall(evts.ptr[child + 3], ievt::VAL_|ievt::ALIA))
    {
        merge_map_single_(child);
    }
    else if(detail::hasall(evts.ptr[child + 3], ievt::VAL_|ievt::BSEQ))
    {
        merge_map_multiple_(child);
    }
}

void ReferenceResolver::merge_map_single_(evt_size pos)
{
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::KEY_|ievt::SCLR));
    rymlassertb_(detail::hasall(evts.ptr[pos + 3], ievt::VAL_|ievt::ALIA));
    rymlassertb_("<<" == getstr(pos));
    clear_str_(pos); // clear the << scalar
    apply_merge_ref_(pos + 3);
}

void ReferenceResolver::merge_map_multiple_(evt_size pos)
{
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::KEY_|ievt::SCLR));
    rymlassertb_(detail::hasall(evts.ptr[pos + 3], ievt::VAL_|ievt::BSEQ));
    rymlassertb_("<<" == getstr(pos));
    clear_str_(pos); // clear the << scalar
    evts.ptr[pos + 3] = 0; // clear the BSEQ
    pos += 4;
    while(true)
    {
        if C4_LIKELY (evts.ptr[pos] & ievt::ALIA)
        {
            apply_merge_ref_(pos);
            pos = next_sibling_memoized_(pos);
            if(detail::hasall(evts.ptr[pos], ievt::ESEQ))
                break;
        }
        else
        {
            RYML_ERR_BASIC_CB_(m_anchor_map.m_arr.m_callbacks, "invalid merge element. pos={}", pos);
        }
    }
    // clear the ESEQ
    rymlassertb_(detail::hasall(evts.ptr[pos], ievt::ESEQ));
    evts.ptr[pos] &= ievt::PEX2; // keep only these flags (no unary ~ operator)
}

void ReferenceResolver::apply_merge_ref_(evt_size pos)
{
    AnchorData * anch = lookup_anchor_(pos);
    if(!anch)
        return;
    Range_ rng = anch->rng;
    rymlassertb_(detail::hasall(evts.ptr[rng.beg], ievt::BMAP)); // ditto
    rymlassertb_(detail::hasall(evts.ptr[rng.end - 1], ievt::EMAP));
    ++rng.beg; // skip BMAP
    --rng.end; // skip EMAP
    if(rng.beg == rng.end) // src map is empty?
    {
        set_noref_(pos);
    }
    else
    {
        anch->hasrref = set_rref_(pos, rng.beg, rng.end);
    }
}


void ReferenceResolver::clear_range_(evt_size beg, evt_size end) noexcept
{
    rymlassertb_(beg <= end);
    rymlassertb_(beg <= evts.len);
    rymlassertb_(end + 1 < evts.len);
    size_t num = static_cast<size_t>(end - beg);
    if(num)
    {
        evt_bits first = evts.ptr[beg] & ievt::PEX2;
        memset(evts.ptr + beg, 0, num * sizeof(evt_size));
        evts.ptr[beg] = first;
        evts.ptr[end] &= ~ievt::PEX2;
    }
}

void ReferenceResolver::copy_range_to_end_(evt_bits const* mem, evt_size beg, evt_size end)
{
    rymlassertb_(end > beg);
    const evt_size num = end - beg;
    rymlassertb_(num);
    evt_bits const* orig = evts.ptr;
    if(grow_evts_to_add_(num))
    {
        if(mem == orig)
            mem = evts.ptr;
        rymlassertb_(m_wpos < evts.cap); // there must be room for the sentinel
        rymlassertb_(m_wpos == evts.len); // there must be room for the sentinel
        const evt_bits xbeg = evts.ptr[m_wpos] & ievt::PEX2;
        const evt_bits xend = mem[end] & ievt::PEX2;
        _c4dbgpf("copy_range_to_end_({}:{}->{}:{}): xbeg={} xend={} curr_sentinel={}", beg, end, m_wpos, m_wpos+num, c4::fmt::hex(xbeg), c4::fmt::hex(xend), c4::fmt::hex(evts.ptr[m_wpos]));
        rymlassertb_(/*no overlap*/!((mem+end) > (evts.ptr + m_wpos) && (mem+beg) < (evts.ptr + m_wpos+num)));
        memcpy(evts.ptr + m_wpos, mem + beg, static_cast<size_t>(num) * sizeof(evt_size));
        evts.ptr[m_wpos] &= ~ievt::PEX2;
        evts.ptr[m_wpos] |= xbeg;
        evts.len += num;
        evts.ptr[evts.len] = xend;
        _c4dbgpf("copy_range_to_end_({}:{}->{}:{}): now_sentinel={}", beg, end, m_wpos, m_wpos+num, c4::fmt::hex(evts.ptr[evts.len]));
    }
    m_wpos += num;
}

C4_SUPPRESS_WARNING_PUSH
C4_SUPPRESS_WARNING_MSVC(4702) // unreachable code
bool ReferenceResolver::grow_evts_to_add_(evt_size extra)
{
    evt_size slack = evts.cap - (m_wpos + 1);
    if(slack >= extra)
    {
        return true;
    }
    else /*if(can_resize)*/ // NOLINT
    {
        evt_size newcap = m_wpos + extra + 1;
        evt_size nextcap = (3 * evts.cap) / 2; // do not grow too quick
        newcap = newcap > nextcap ? newcap : nextcap;
        _c4dbgpf("grow_evts!!! {}->{}", evts.cap, nextcap);
        // adjust copy size for the sentinel
        evtbuf tmp = evts;
        evt_size has_extra_sentinel = m_wpos > m_subject->evts.len;
        tmp.len += has_extra_sentinel;
        tmp = detail::resize(tmp, newcap, m_known_keys.m_known_keys.m_arr.m_callbacks);
        tmp.len -= has_extra_sentinel; // remove the adjustment
        m_subject->evts = evts = tmp; // finally assign
        m_siblings.resize(static_cast<id_type>(evts.cap));
        return true;
    }
    return false; // to be implemented later
}
C4_SUPPRESS_WARNING_POP

#undef rymldbgprints_
#undef rymlassertb_
#undef rymlassert_not_recursive_

} // namespace ievt
} // namespace extra
} // namespace yml
} // namespace c4

// NOLINTEND(*-signed-bitwise)
C4_SUPPRESS_WARNING_POP

/** @endcond */
