#ifndef C4_YML_EXTRA_INTS_REFERENCE_RESOLVER_HPP_
#define C4_YML_EXTRA_INTS_REFERENCE_RESOLVER_HPP_

#ifndef C4_YML_EXTRA_EVENT_INTS_HPP_
#include "c4/yml/extra/event_ints.hpp"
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

struct RYML_EXPORT ReferenceResolver : private ConstBuffers
{
public:

    ReferenceResolver() noexcept : ReferenceResolver(get_callbacks()) {}
    explicit ReferenceResolver(Callbacks const& cb) noexcept;
    ReferenceResolver(ReferenceResolver&&) = delete;
    ReferenceResolver(ReferenceResolver const&) = delete;
    ReferenceResolver& operator= (ReferenceResolver&&) = delete;
    ReferenceResolver& operator= (ReferenceResolver const&) = delete;
    ~ReferenceResolver() noexcept = default;

public:

    evt_size resolve_resize(ConstBuffers const& evt, evtbuf *evts_out,
                            ResolveOptions const& opts={}, ResolveParams const& params={});

    evt_size resolve_noresize(ConstBuffers const& evt, evtbuf evts_out,
                              ResolveOptions const& opts={}, ResolveParams const& params={});
    evt_size resolve_noresize_retry(evtbuf evts_out);

public:

    /** @cond dev */

    struct Range_
    {
        evt_size beg; /// beginning pos of the range
        evt_size end; /// end pos of the range (past 1)
    };

    struct AnchorData
    {
        id_type  visit_count;  /// the pos of the anchor
        Range_   rng;          /// range of the anchored data
        mutable Range_ outrng; /// range of the anchored data in the output copy
        mutable evt_bits outctx; /// key-val status where the data was first written
    };

    using anchor_flags = uint32_t;
    enum : anchor_flags { // NOLINT
        IS_MERGEREF_ = 1,
        FROM_ALIA_ = 2,
    };

private:

    using KnownKeys = yml::detail::KnownKeys;
    using key_status = KnownKeys::status_bits;
    using Keymaps   = yml::detail::Keymaps;
    using AnchorMap = yml::detail::small_map<csubstr, AnchorData, RYML_IEVT_RESOLVER_SSO_SIZE, /*stable*/true>;
    template<class T> using vec = yml::detail::stack<T, RYML_IEVT_RESOLVER_SSO_SIZE>;

private:

    evtbuf  dst;                   // output buffer
    AnchorMap m_anchor_map;        // anchor lookup helper
    Keymaps   m_keymaps;           // stacked maps of known keys
    vec<evt_size> m_parents;       // parents in a call stack: needed to detect cyclic refs
    vec<evt_size> m_siblings;      // memoization of siblings
    ResolveParams m_params;
    ResolveOptions m_opts;
    evt_size m_sz_limit;           // size limit computed from options
    evt_size m_sz_rref;            // extra size from RREFs
    evt_size m_wpos;               // write-position: including region added after ESTR
    bool m_resize;                 // can we resize the output buffer

private: // copy utils (the workhorses)

    evt_size copy_range_(evt_size refpos, evt_size beg, evt_size end);
    evt_size copy_range_(evt_size beg, evt_size end);
    void copy_evt_(evt_size pos);
    void write_ex2_(evt_bits evt, evt_bits b1, evt_bits b2);
    void write_rref_(evt_size refpos, evt_size beg, evt_size end);

private:

    void send_keyval_(evt_size id, evt_bits mask);

private:

    void resolve_();
    void send_stream_();
    C4_NODISCARD evt_size send_range_(evt_size beg, evt_size end, evt_bits stopbits, evt_bits mask);
    C4_NODISCARD evt_size send_range_repeat_(evt_size beg, evt_size end, evt_bits stopbits, evt_bits mask);
    void send_range_from_alia_(evt_size posref, evt_size beg, evt_size end, evt_bits stopbits, evt_bits mask);
    void reset_(ConstBuffers const& evts_, evtbuf evts_out_, ResolveOptions const& opts_, ResolveParams const& params);
    void reset_siblings_range_(evt_size beg, evt_size end);
    bool gather_anchors_and_check_has_refs_();
    void clear_anchors_(evt_size beg, evt_size end);

    KnownKeys* push_keymap_();
    void pop_keymap_(KnownKeys const* km);

    C4_NODISCARD evt_size next_sibling_memoized_(evt_size pos);
    C4_NODISCARD evt_size next_sibling_memoized_fill_(evt_size pos);
    C4_NODISCARD evt_size matching_close_memoized_(evt_size pos);
    C4_NODISCARD evt_size matching_close_memoized_fill_(evt_size pos);
    C4_NODISCARD bool is_cyclic_ref_(evt_size anchor) const RYML_NOEXCEPT;
    C4_NODISCARD Range_ elm_range_(evt_size keyval);
    C4_NODISCARD Range_ keyval_range_(evt_size keyval, evt_bits mask_anchtag);
    C4_NODISCARD Range_ keyval_range_val_(evt_size keyval);
    C4_NODISCARD Range_ mergemap_range_(cevtbuf const& e, Range_ anchor_rng) const;

    C4_NODISCARD evt_size descend_(evt_size map, evt_bits mask);
    C4_NODISCARD evt_size send_map_(evt_size map, evt_bits mask);
    C4_NODISCARD evt_size send_map_repeat_(evt_size map, evt_bits mask);
    C4_NODISCARD bool has_merge_elms_(evt_size map);
    C4_NODISCARD bool requires_merge_(evt_size map, KnownKeys const* C4_RESTRICT * keymap);
    C4_NODISCARD evt_size send_map_merge_(evt_size map, KnownKeys const* C4_RESTRICT keymap, evt_bits mask);
    void add_anchor_(evt_size pos);
    C4_NODISCARD evt_size send_alia_resolved_(evt_size pos);
    C4_NODISCARD evt_size send_anchor_elm_(evt_size pos, evt_bits mask, evt_bits mask_descend);
    C4_NODISCARD bool has_anchors_(evt_size beg, evt_size end) const noexcept;
    void send_anchor_(AnchorData const* ad, evt_size refpos, evt_bits mask, evt_bits mask_descend, anchor_flags flags);
    void send_anchor_maybe_reuse_(AnchorData const* ad, evt_size refpos, evt_bits mask, evt_bits mask_descend, anchor_flags flags, Range_ rng);
    void send_anchor_rng_(AnchorData const* ad, evt_size refpos, evt_bits mask, evt_bits mask_descend, anchor_flags flags);
    void send_anchor_rng_firsttime_(AnchorData const* ad, evt_size refpos, evt_bits mask, evt_bits mask_descend, anchor_flags flags);
    C4_NODISCARD AnchorData * lookup_anchor_(evt_size pos) const;
    void check_sz_(evt_size extra) const;
    C4_NODISCARD evt_size count_extra_(evt_size beg, evt_size end) const noexcept;
    C4_NODISCARD evt_size extend_left_to_anchtag_(evt_size pos, evt_bits mask_anchtag) const;
    AnchorData const* find_anchor_data_(evt_size pos, csubstr anchor) const;
    bool is_vanilla_anchor_(evt_size pos) const;
    bool is_merge_elm_(evt_size pos) const;
    bool is_merge_elm_(evt_size pos, csubstr key) const;
    bool is_any_merge_elm_alia_missing_(evt_size pos) const;
    evt_size send_merge_elm_repeat_(evt_size child);
    void send_merge_ref_repeat_(evt_size pos);
    void add_merge_elm_to_known_keys_(KnownKeys *keymap, evt_size beg, evt_size end, key_status status);
    void add_merge_elm_to_known_keys_(KnownKeys *keymap, evt_size alia, key_status status);
    bool grow_dst_(evt_size extra);

    /** @endcond */

};

/** @} */


//-----------------------------------------------------------------------------
// helpers for the stable map

/** @cond dev */
// extract pos to be used in the stable sort
C4_ALWAYS_INLINE id_type getpos(ReferenceResolver::AnchorData const& val) noexcept
{
    return val.visit_count;
}
/** @endcond */

} // namespace ievt
} // namespace extra
} // namespace yml
} // namespace c4

C4_SUPPRESS_WARNING_MSVC_POP

#endif /* C4_YML_EXTRA_INTS_REFERENCE_RESOLVER_HPP_ */
