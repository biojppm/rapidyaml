#ifndef C4_YML_EXTRA_IEVT_IEVT_RESOLVER_HPP_
#define C4_YML_EXTRA_IEVT_IEVT_RESOLVER_HPP_

#ifndef C4_YML_EXTRA_IEVT_IEVT_EVENT_HPP_
#include "c4/yml/extra/ievt/ievt_event.hpp"
#endif
#ifndef C4_YML_DETAIL_KNOWN_KEYS_HPP_
#include "c4/yml/detail/known_keys.hpp"
#endif

#ifndef RYML_IEVT_RESOLVER_SSO_SIZE
#define RYML_IEVT_RESOLVER_SSO_SIZE (32)
#endif


C4_SUPPRESS_WARNING_MSVC_WITH_PUSH(4251) // needs to have dll-interface to be used by clients

namespace c4 {
namespace yml {
namespace extra {
namespace ievt {

/** @addtogroup doc_event_handlers_ints
 * @{ */

struct RYML_EXPORT IevtResolver : private cievtbufs
{
public:

    evt_size resolve_resize(cievtbufs const& evt, ievtbuf *evts_out,
                            ResolveOptions const& opts={}, ResolveParams const& params={});
    evt_size resolve_resize(cievtbufs const& evt, cievtbuf *evts_out,
                            ResolveOptions const& opts={}, ResolveParams const& params={})
    {
        RYML_ASSERT_BASIC_(evts_out->cap == 0);
        ievtbuf tmp = {};
        evt_size sz = resolve_resize(evt, &tmp, opts, params);
        *evts_out = tmp;
        return sz;
    }

    evt_size resolve_noresize(cievtbufs const& evt, ievtbuf evts_out,
                              ResolveOptions const& opts={}, ResolveParams const& params={});
    evt_size resolve_noresize_retry(ievtbuf evts_out);
    evt_size required_capacity_dst() const { return dst.len + !!dst.len; } // either 0 or wpos+1

public:

    explicit IevtResolver(Callbacks const& cb) noexcept;
    IevtResolver() noexcept : IevtResolver(get_callbacks()) {}
    IevtResolver(IevtResolver&&) = delete; // TODO
    IevtResolver(IevtResolver const&) = delete;
    IevtResolver& operator= (IevtResolver&&) = delete; // TODO
    IevtResolver& operator= (IevtResolver const&) = delete;
    ~IevtResolver() noexcept;

public:

    /** @cond dev */

    struct Range_
    {
        evt_size beg; // range begin
        evt_size end; // range end (past 1)
    };

    struct AnchorData_
    {
        id_type visit_count;  // the pos of the anchor
        Range_  rng;          // range of the anchored data
                              // (in the input events array)
                              // must be an entry.
        evt_size withtag;     // range extended left to include its preceding tag.
        mutable Range_ dst;   // range of the first-time-sent data, possibly with anchors
                              // (in the output events array)
        mutable Range_ bulk;  // range of anchor-less bulk data. may be a reissue
                              // (in the output events array)
        enum : uint8_t { FLOW_QUOTES_UNKNOWN, FLOW_QUOTES_NO, FLOW_QUOTES_YES };
        mutable uint8_t flow_quotes; // see needs_flow_quotes_()
    };

private:

    using KnownKeys = yml::detail::KnownKeys;
    using key_status = KnownKeys::status_bits;
    using Keymaps   = yml::detail::Keymaps;
    using keymap_id = yml::detail::Keymaps::keymap_id;
    using AnchorMap = yml::detail::small_map<csubstr, AnchorData_, RYML_IEVT_RESOLVER_SSO_SIZE, /*stable*/true>;
    template<class T> using vec = yml::detail::stack<T, RYML_IEVT_RESOLVER_SSO_SIZE>;

private:

    ievtbuf  dst;                   // output buffer
    ievtbuf *out;                   // output buffer, to be returned to user when resizing
    AnchorMap m_anchor_map;        // anchor lookup helper
    Keymaps   m_keymaps;           // stacked maps of known keys
    vec<evt_size> m_parents;       // parents in a call stack: needed to detect cyclic refs
    evt_size m_flow_depth;         // number of flow containers in the parents. A block
                                   // container can also be in one, when it is being
                                   // sent because of an alias or of a merge.
    vec<evt_size> m_siblings;      // memoization of siblings
    vec<evt_size> m_rrefsz;        // memoization of cumulative RREF sizes
    ResolveParams m_params;
    ResolveOptions m_opts;
    evt_size m_sz_limit;           // size limit computed from options
    bool m_resize;                 // can we resize the output buffer?

private: // copy utils (the workhorses)

    void copy_range_(evt_size beg, evt_size end);
    void copy_mem_(cievtbuf const& mem, evt_size beg, evt_size end);
    void copy_evt_(evt_size pos);
    void copy_evt_adapt_(evt_size pos, evt_size refpos);
    void copy_ex2_adapt_(evt_size pos, evt_size refpos);
    C4_NODISCARD bool needs_flow_quotes_(AnchorData_ const* anch);
    C4_NODISCARD bool needs_flow_quotes_(evt_size pos, evt_size end, bool merge);
    void adapt_merged_(evt_size beg);
    void write_rref_(evt_size beg, evt_size end);
    void send_anchor_container_bulk_(AnchorData_ const* anch);
    void send_anchor_data_(AnchorData_ const* anch, evt_size pos, evt_size start);
    void send_anchor_data_ann_(evt_size pos, evt_size start, evt_size beg);

private:

    void send_keyval_(evt_size id, evt_bits mask);

private:

    void resolve_();
    void send_stream_();
    C4_NODISCARD evt_size send_range_(evt_size beg, evt_size end, evt_bits stopbits, evt_bits mask, bool send_shell);
    void send_range_from_alia_(evt_size posref, evt_size beg, evt_size end, evt_bits stopbits, evt_bits mask);
    void reset_(cievtbufs const& evts_, ievtbuf evts_out_, ResolveOptions const& opts_, ResolveParams const& params);
    void reset_siblings_range_(evt_size beg, evt_size end);
    bool gather_anchors_and_check_has_refs_();
    void clear_anchors_(evt_size beg, evt_size end);

    keymap_id push_keymap_();
    void pop_keymap_(keymap_id id);

    C4_NODISCARD evt_size next_sibling_memoized_(evt_size pos);
    C4_NODISCARD evt_size next_sibling_memoized_fill_(evt_size pos);
    C4_NODISCARD evt_size matching_close_memoized_(evt_size pos);
    C4_NODISCARD evt_size matching_close_memoized_fill_(evt_size pos);
    C4_NODISCARD bool is_cyclic_ref_(evt_size anchor) const RYML_NOEXCEPT;
    C4_NODISCARD Range_ elm_range_(evt_size keyval);
    C4_NODISCARD Range_ keyval_range_(evt_size keyval, evt_bits mask_anchtag);
    C4_NODISCARD Range_ keyval_range_val_(evt_size keyval);

    C4_NODISCARD evt_size descend_(evt_size pos, evt_bits mask, bool send_shell);
    C4_NODISCARD evt_size send_map_(evt_size map, evt_bits mask, bool send_shell);
    C4_NODISCARD evt_size send_map_repeat_(evt_size map, evt_bits mask, bool send_shell);
    C4_NODISCARD evt_size send_map_merge_(evt_size map, keymap_id keymap, evt_bits mask, bool send_shell);
    C4_NODISCARD bool has_merge_elms_(evt_size map);
    C4_NODISCARD bool requires_merge_(evt_size map, keymap_id *id);
    void add_anchor_(evt_size pos);
    C4_NODISCARD evt_size send_alia_resolved_(evt_size pos);
    C4_NODISCARD evt_size send_anchor_elm_(evt_size pos, evt_bits mask);
    C4_NODISCARD bool has_anchors_(evt_size beg, evt_size end) const noexcept;
    C4_NODISCARD AnchorData_ * lookup_anchor_(evt_size pos) const;
    C4_NODISCARD evt_size extend_left_to_anchtag_(evt_size pos, evt_bits mask_anchtag) const;
    AnchorData_ const* find_anchor_data_(evt_size pos, csubstr anchor) const;
    bool is_vanilla_anchor_(evt_size pos) const;
    bool is_merge_elm_(evt_size pos) const;
    bool is_merge_elm_(evt_size pos, csubstr key) const;
    bool is_any_merge_elm_alia_missing_(evt_size pos) const;
    evt_size send_merge_elm_repeat_(evt_size child);
    void send_merge_ref_repeat_(evt_size pos);
    C4_NODISCARD key_status from_flow_(evt_size map) const noexcept { return (evts.ptr[map] & ievt::FLOW) ? KnownKeys::FROMFLOW : key_status{}; }
    void add_merge_elm_to_known_keys_(keymap_id keymap, evt_size beg, evt_size end, key_status status);
    void add_merge_elm_to_known_keys_(keymap_id keymap, evt_size alia, key_status status);

    C4_NODISCARD evt_size skip_tag_or_anchor_(evt_size pos) const;

public:

    bool dst_resize_(evt_size cap);
    C4_ALWAYS_INLINE bool dst_grow_(evt_size extra)
    {
        const evt_size newcap = dst.len + 1 + extra; // add 1 for the sentinel
        return (newcap <= dst.cap) ? true : dst_resize_(newcap);
    }

public:

    C4_ALWAYS_INLINE bool rrefsz_resize_(evt_size cap);
    // extend and keep rref size
    C4_ALWAYS_INLINE void rrefsz_xtkeep_(evt_size num);
    // extend and add to rref size
    C4_ALWAYS_INLINE void rrefsz_xtrref_(evt_size refbeg, evt_size refend);
    C4_ALWAYS_INLINE void rrefsz_check_(evt_size rrefsz) const;

    /** @endcond */

};

/** @} */


//-----------------------------------------------------------------------------
// helpers for the stable map

/** @cond dev */
// extract pos to be used in the stable sort
C4_ALWAYS_INLINE id_type getpos(IevtResolver::AnchorData_ const& val) noexcept
{
    return val.visit_count;
}
/** @endcond */

} // namespace ievt
} // namespace extra
} // namespace yml
} // namespace c4

C4_SUPPRESS_WARNING_MSVC_POP

#endif /* C4_YML_EXTRA_IEV_IEVT_RESOLVER_HPP_ */
