#ifndef C4_YML_EXTRA_IEVT_IEVT_EMITTER_HPP_
#define C4_YML_EXTRA_IEVT_IEVT_EMITTER_HPP_

/** @file ievt_emitter.hpp */

#ifndef C4_YML_EMIT_OPTIONS_HPP_
#include "c4/yml/emit_options.hpp"
#endif
#ifndef C4_YML_EXTRA_IEVT_IEVT_EVENT_HPP_
#include "c4/yml/extra/ievt/ievt_event.hpp"
#endif
#ifndef C4_YML_EXTRA_DETAIL_STACK_HPP_
#include "c4/yml/detail/stack.hpp"
#endif


namespace c4 {
namespace yml {
namespace extra {
namespace ievt {

/** @cond dev */
namespace detail {
struct keyspecs;
}
/** @endcond */

/** A YAML/JSON emitter, templated on a writer class such as @ref WriterBuf,
 * @ref WriterFile, or @ref WriterOStream
 * @ingroup doc_emit
 */
template<class Writer>
class IevtEmitter : public Writer
{
public:

    /** Construct the emitter and its internal Writer state.
     *
     * @param opts @ref EmitOptions
     * @param args arguments to be forwarded to the constructor of the writer.
     */
    template<class ...WriterArgs>
    IevtEmitter(EmitOptions const& opts, WriterArgs &&...args) noexcept // NOLINT(*explicit*)
        : Writer(std::forward<WriterArgs>(args)...)
        , m_evts()
        , m_evts_size()
        , m_src()
        , m_arena()
        , m_opts(opts)
        , m_col()
        , m_depth()
        , m_ilevel()
        , m_pws()
        , m_flow_pws()
    {}

public:

    void emit_as(EmitType_e type, cievtbufs evts, int startpos=0)
    {
        emit_as(type, evts.evts.ptr, evts.evts.len, startpos, evts.src, evts.arena);
    }
    void emit_as(EmitType_e type,
                 evt_bits const* evts,
                 evt_size evts_size,
                 csubstr src,
                 csubstr arena)
    {
        emit_as(type, evts, evts_size, 0, src, arena);
    }
    void emit_as(EmitType_e type,
                 evt_bits const* evts,
                 evt_size evts_size,
                 evt_size pos,
                 csubstr src,
                 csubstr arena);

public:

    /** get the emit options for this object */
    EmitOptions const& options() const noexcept { return m_opts; }

private: // pending whitespace

    // NOLINTBEGIN(*-signed-bitwise)

    /// pending whitespace
    typedef enum : uint32_t { PWS_NONE_ = 0u, PWS_SPACE_ = 1u, PWS_NEWL_ = 2u } Pws_e; // NOLINT

    /// set pending whitespace, ignoring pending
    C4_ALWAYS_INLINE void pend_none_() noexcept // LCOV_EXCL_LINE
    {
        m_pws = PWS_NONE_;
    }
    /// set pending whitespace, ignoring pending
    C4_ALWAYS_INLINE void pend_newl_() noexcept // LCOV_EXCL_LINE
    {
        m_pws = PWS_NEWL_;
    }
    /// set pending whitespace, ignoring pending
    C4_ALWAYS_INLINE void pend_space_() noexcept // LCOV_EXCL_LINE
    {
        m_pws = PWS_SPACE_;
    }
    /// write pending whitespace, and then set the next pending whitespace
    C4_ALWAYS_INLINE void write_pws_and_pend_(Pws_e next=PWS_NONE_) noexcept // LCOV_EXCL_LINE
    {
        if(m_pws == PWS_SPACE_)
        {
            write_(' ');
        }
        else if(m_pws == PWS_NEWL_)
        {
            newl_();
            indent_(m_ilevel);
        }
        m_pws = next;
    }

    /// specs for obtaining pending whitespace in flow mode
    struct flow_pws
    {
        size_t max_cols = 0; // leave this member first to avoid padding
        Pws_e pend_after_comma = PWS_NONE_;
        bool active = false;
        C4_ALWAYS_INLINE Pws_e next_pws(size_t col) const noexcept // LCOV_EXCL_LINE
        {
            return (active && col >= max_cols) ? PWS_NEWL_ : pend_after_comma;
        }
        void start(evt_bits ty, size_t max_cols_) noexcept;
        void stop() noexcept { active = false; }
    };

    C4_NODISCARD bool maybe_start_flow_pws_ml_(evt_size node) noexcept;
    C4_NODISCARD flow_pws setup_flow_pws_sl_(evt_size node) noexcept;

private:

    void emit_yaml_(evt_size pos);

    C4_NODISCARD evt_size visit_stream_(evt_size pos);
    C4_NODISCARD evt_size visit_doc_(evt_size pos, bool expl);
    C4_NODISCARD evt_size visit_doc_val_(evt_size pos);
    C4_NODISCARD evt_size visit_blck_container_(evt_size pos);
    C4_NODISCARD evt_size visit_flow_container_(evt_size pos);

    C4_NODISCARD evt_size visit_flow_sl_(evt_size pos);
    C4_NODISCARD evt_size visit_flow_sl_seq_(evt_size pos);
    C4_NODISCARD evt_size visit_flow_sl_map_(evt_size pos);

    C4_NODISCARD evt_size visit_flow_ml_(evt_size pos);
    C4_NODISCARD evt_size visit_flow_ml_seq_(evt_size pos);
    C4_NODISCARD evt_size visit_flow_ml_map_(evt_size pos);

    C4_NODISCARD evt_size visit_blck_(evt_size pos);
    C4_NODISCARD evt_size visit_blck_seq_(evt_size pos);
    C4_NODISCARD evt_size visit_blck_map_(evt_size pos);

    C4_NODISCARD evt_size kickoff_key(evt_size pos, evt_size keypos);
    C4_NODISCARD detail::keyspecs key_requires_qmark_block_(evt_size pos) RYML_NOEXCEPT;
    C4_NODISCARD evt_size write_tag_or_anchor(evt_size pos, evt_size dst);

    void blck_write_scalar_key_(csubstr str, evt_bits type, detail::keyspecs ks);
    void blck_write_scalar_val_(csubstr str, evt_bits type);

    C4_NODISCARD evt_size flow_close_entry_sl_(evt_size pos, Pws_e pend_after);
    C4_NODISCARD evt_size flow_close_entry_ml_(evt_size pos, Pws_e pend_after);
    void flow_write_scalar_(csubstr str, evt_bits type);

private:

    void emit_json_(evt_size pos);

    C4_NODISCARD evt_size json_visit_stream_(evt_size pos);
    C4_NODISCARD evt_size json_visit_nested_(evt_size pos);
    C4_NODISCARD evt_size json_visit_container_(evt_size pos);
    C4_NODISCARD evt_size json_visit_container_ml_(evt_size pos);
    C4_NODISCARD evt_size json_visit_container_sl_(evt_size pos);
    C4_NODISCARD evt_size json_visit_seq_ml_(evt_size pos);
    C4_NODISCARD evt_size json_visit_seq_sl_(evt_size pos);
    C4_NODISCARD evt_size json_visit_map_ml_(evt_size pos);
    C4_NODISCARD evt_size json_visit_map_sl_(evt_size pos);
    C4_NODISCARD evt_size json_writek_(evt_size pos);
    C4_NODISCARD evt_size json_writev_(evt_size pos, evt_bits ty, bool has_anchor_or_tag);

    C4_NODISCARD evt_size json_check_anchor_tag_(evt_size pos) const
    {
        RYML_ASSERT_BASIC_(m_evts[pos] & (ievt::ANCH|ievt::TAG_|ievt::ALIA));
        if C4_UNLIKELY((m_evts[pos] & (ievt::ANCH|ievt::ALIA)) && m_opts.json_err_on_anchor())
            RYML_ERR_BASIC_("JSON does not have anchors. pos={}", pos);
        if C4_UNLIKELY((m_evts[pos] & ievt::TAG_) && m_opts.json_err_on_tag())
            RYML_ERR_BASIC_("JSON does not have tags. pos={}", pos);
        return pos + 3;
    }

private:

    void write_tag_(csubstr tag)
    {
        if(!tag.begins_with('!'))
            write_('!');
        write_(tag);
    }
    void write_ref_(csubstr ref)
    {
        write_('*'); // the events have the name without the leading '*'
        write_(ref);
    }

    C4_ALWAYS_INLINE csubstr getstr_(evt_size id) noexcept
    {
        RYML_ASSERT_BASIC_(id + 2 < m_evts_size);
        RYML_ASSERT_BASIC_(m_evts[id] & ievt::WSTR);
        csubstr region = (m_evts[id] & ievt::AREN) ? m_arena : m_src;
        RYML_ASSERT_BASIC_(region.str + m_evts[id + 1] <= region.end());
        RYML_ASSERT_BASIC_(region.str + (m_evts[id + 1] + m_evts[id + 2]) <= region.end());
        region.str = region.str + m_evts[id + 1];
        region.len = static_cast<size_t>(m_evts[id + 2]);
        return region;
    }

public:

    using indent_type = evt_size;

    template<size_t N>
    C4_ALWAYS_INLINE void write_(const char (&a)[N]) // LCOV_EXCL_LINE
    {
        this->Writer::append(std::forward<const char (&)[N]>(a));
        m_col += N-1;
    }
    C4_ALWAYS_INLINE void write_(csubstr s) // LCOV_EXCL_LINE
    {
        this->Writer::append(s);
        m_col += s.len;
    }
    C4_ALWAYS_INLINE void write_(char c) // LCOV_EXCL_LINE
    {
        this->Writer::append(c);
        ++m_col;
    }

    C4_ALWAYS_INLINE void indent_(indent_type level) // LCOV_EXCL_LINE
    {
        C4_SUPPRESS_WARNING_GCC_CLANG_WITH_PUSH("-Wsign-conversion")
        size_t num = static_cast<size_t>(2u * level); // NOLINT
        this->Writer::append(' ', num);
        m_col += num;
        C4_SUPPRESS_WARNING_GCC_CLANG_POP
    }

    /// write a newline and reset the column
    C4_ALWAYS_INLINE void newl_() // LCOV_EXCL_LINE
    {
        this->Writer::append('\n');
        m_col = 0;
    }

private:

    struct RrefHandler /// handler for @ref RREF elements
    {
        evt_size refpos; /// position of the rref event
        evt_size refend; /// position at which the rref ends
        evt_size resume; /// position to resume after the rref ends
        evt_size rframe; /// handler to resume the rref ends.
                         /// 0 means no-op, 1 means pop the next handler frame, etc
    };

    #ifndef RYML_IEVT_EMIT_RREF_HANDLER_SSO_SIZE
    #define RYML_IEVT_EMIT_RREF_HANDLER_SSO_SIZE (4)
    #endif
    using RrefStack = yml::detail::stack<RrefHandler, RYML_IEVT_EMIT_RREF_HANDLER_SSO_SIZE>;

    C4_NODISCARD bool rref_active_() const noexcept { return !m_rref_stack.empty(); }
    C4_NODISCARD evt_size rref_start_(evt_size pos);
    C4_NODISCARD evt_size rref_check_skip_zeroes_(evt_size pos) const RYML_NOEXCEPT;

    C4_NODISCARD evt_size skip_zeroes_(evt_size pos) const RYML_NOEXCEPT;
    C4_NODISCARD evt_size maybe_skip_zeroes_(evt_size pos) const RYML_NOEXCEPT;

    // NOLINTEND(*-signed-bitwise)

private:

    evt_bits const* m_evts;
    evt_size    m_evts_size;
    csubstr     m_src;
    csubstr     m_arena;
    EmitOptions m_opts;
    size_t      m_col;
    evt_size    m_depth;
    evt_size    m_ilevel;
    Pws_e       m_pws;
    flow_pws    m_flow_pws;
    mutable RrefStack m_rref_stack;

};

} // namespace ievt
} // namespace extra
} // namespace yml
} // namespace c4

#endif /* C4_YML_EXTRA_IEVT_IEVT_EMITTER_HPP_ */
