#ifndef TEST_EVENTS_INTS_HPP_
#define TEST_EVENTS_INTS_HPP_

#ifdef RYML_SINGLE_HEADER
#include <ryml_all.hpp>
#else
#include <c4/yml/writer_buf.hpp>
#include <c4/yml/writer_file.hpp>
#include <c4/yml/writer_ostream.hpp>
#include <c4/yml/parse_engine.hpp>
#include <c4/yml/extra/event_handler_ints.hpp>
#include <c4/yml/extra/ints_utils.hpp>
#include <c4/yml/extra/ints_format.hpp>
#include <c4/yml/extra/emitter_ints.hpp>
#include <c4/yml/extra/emitter_ints.def.hpp>
#include <c4/yml/extra/ints_reference_resolver.hpp>
#include <c4/yml/extra/ints_to_testsuite.hpp>
#include <c4/span.hpp>
#endif

#include <test_lib/test_utils.hpp>
#include <test_lib/test_compare_events.hpp>
#include <gtest/gtest.h>

namespace c4 {
namespace yml {
namespace extra {
namespace ievt {


//-----------------------------------------------------------------------------

// provide a structured input for the event integers, grouping the
// relevant data for the event in a single structure to simplify
// specifying events in tests
struct IntEventWithScalar
{
    evt_bits flags, str_start, str_len;
    csubstr scalar;
    bool needs_filter;
    IntEventWithScalar(evt_bits t, evt_bits start=0, evt_bits len=0, csubstr sclr={}, bool needs_filter_=false)
        : flags(t)
        , str_start(start)
        , str_len(len)
        , scalar(sclr)
        , needs_filter(needs_filter_)
    {
    }
    size_t required_size() const { return (flags & ievt::WSTR) ? 3u : 1u; } // NOLINT
};


size_t num_ints(IntEventWithScalar const *evt, size_t evt_sz);


void test_events_ints(IntEventWithScalar const* expected, size_t expected_sz,
                      evt_bits const* actual, size_t actual_sz,
                      csubstr yaml,
                      csubstr parsed_source,
                      csubstr arena);

void test_events_ints_compare(ievt::Buffers const& expected, ievt::Buffers const& actual,
                              evt_bits mask_ignore=0);


void test_events_ints_invariants(
    csubstr parsed_yaml,
    csubstr arena,
    evt_bits const* evts_ints,
    evt_bits evts_ints_sz);

void test_compare_emitted_yaml_ints(std::string const& emitted, std::string const& expected);



//-----------------------------------------------------------------------------

// test structural integrity and consistency of int buffers
void verify_visit_seq(evt_bits const* evts, evt_size evts_sz,
                      evt_size const* expected, evt_size exsz);

inline void verify_visit_seq(cspan<ievt::evt_bits> evts, cspan<ievt::evt_size> expected)
{
    verify_visit_seq(evts.data(), static_cast<evt_size>(evts.size()),
                     expected.data(), static_cast<evt_size>(expected.size()));
}
inline void verify_visit_seq(ievt::evtbuf evts, cspan<ievt::evt_size> expected)
{
    verify_visit_seq(evts.ptr, evts.len,
                     expected.data(), static_cast<evt_size>(expected.size()));
}

// check
void verify_visit_seq(evt_bits const* evts, evt_size evts_sz);
inline void verify_visit_seq(cspan<ievt::evt_bits> evts)
{
    verify_visit_seq(evts.data(), static_cast<evt_size>(evts.size()));
}
inline void verify_visit_seq(ievt::evtbuf evts)
{
    verify_visit_seq(evts.ptr, evts.len);
}


//-----------------------------------------------------------------------------

C4_SUPPRESS_WARNING_PUSH
C4_SUPPRESS_WARNING_GCC_CLANG("-Wold-style-cast")

struct TestBuffers : public ievt::Buffers
{
    Callbacks callbacks;
    Buffers unresolved;
    bool owned;

public:

    void destroy()
    {
        if(owned)
        {
            if(evts.ptr)
            {
                if(unresolved.evts.ptr == evts.ptr)
                    unresolved.evts = {};
                evts = detail::destroy(evts, callbacks);
            }
            if(arena.str)
            {
                if(unresolved.arena.str == arena.str)
                    unresolved.arena = {};
                arena = yml::detail::destroy(arena, callbacks);
            }
            if(unresolved.evts.ptr)
                unresolved.evts = detail::destroy(unresolved.evts, callbacks);
            if(unresolved.arena.str)
                unresolved.arena = yml::detail::destroy(unresolved.arena, callbacks);
        }
        evts = {};
        src = {};
        arena = {};
        unresolved = {};
        owned = false;
    }
    ~TestBuffers() noexcept
    {
        destroy();
    }
    TestBuffers() noexcept : ievt::Buffers(), callbacks(get_callbacks()), unresolved(), owned(false) {}
    TestBuffers(TestBuffers &&that) noexcept { mv_(&that); }
    TestBuffers(TestBuffers const&) = delete;
    TestBuffers& operator= (TestBuffers &&that) noexcept { if(&that != this) { destroy(); mv_(&that); } return *this; }
    TestBuffers& operator= (TestBuffers const&) = delete;

    void mv_(TestBuffers* that) noexcept
    {
        this->ievt::Buffers::operator=(*that);
        unresolved = that->unresolved;
        callbacks = that->callbacks;
        owned = that->owned;
        that->owned = false;
        that->destroy();
    }

    void copy_from(TestBuffers const& that)
    {
        destroy();
        src = that.src;
        evts = detail::resize(evts, that.evts.len, that.callbacks);
        arena = yml::detail::resize(arena, that.arena.len, that.callbacks);
        unresolved.evts = detail::resize(that.unresolved.evts, that.unresolved.evts.len, that.callbacks);
        unresolved.arena = yml::detail::resize(that.unresolved.arena, that.unresolved.arena.len, that.callbacks);
        callbacks = that.callbacks;
        owned = true;
    }

    void borrow_from(TestBuffers const& that)
    {
        destroy();
        src = that.src;
        evts = that.evts;
        arena = that.arena;
        unresolved = that.unresolved;
        callbacks = that.callbacks;
        owned = false;
    }

public:

    template<bool resize_buffers>
    void get_buffers(extra::ievt::EventHandlerInts<resize_buffers> &handler, bool transfer_ownership)
    {
        handler.get_buffers(this, transfer_ownership);
        owned = transfer_ownership;
        callbacks = handler.m_stack.m_callbacks;
    }

public:

    template<bool resize_buffers>
    void prepare_parse(ievt::EventHandlerInts<resize_buffers> &handler,
                       substr parsed_yaml,
                       evt_size evts_cap=-1, size_t arena_size=npos)
    {
        if(evts_cap == -1)
            evts_cap = ievt::estimate_events_size(to_csubstr(parsed_yaml));
        if(arena_size == npos)
            arena_size = parsed_yaml.size();
        _c4dbgpf("ints: setting buffer sizes: src={} ints={} arena={}", parsed_yaml.size(), evts_cap, arena_size);
        resize_(evts_cap, arena_size, parsed_yaml);
        handler.reset(*this);
    }

    template<bool resize_buffers>
    bool resize_post_parse(ievt::EventHandlerInts<resize_buffers> &handler, substr parsed_yaml)
    {
        bool ret = false;
        if C4_IF_CONSTEXPR (resize_buffers)
        {
            EXPECT_TRUE(handler.fits_buffers());
        }
        else
        {
            if(!handler.fits_buffers())
            {
                resize_(handler.required_size_events(), handler.required_size_arena(), parsed_yaml);
                handler.reset(*this);
                ret = true;
            }
        }
        return ret;
    }

    void resize_(evt_size evts_cap, size_t arena_size, substr parsed_yaml)
    {
        src = parsed_yaml;
        if(arena_size > arena.len)
        {
            arena = yml::detail::resize(arena, arena_size, get_callbacks());
        }
        ASSERT_GE(arena.len, arena_size);
        if(evts_cap > evts.len)
        {
            evt_size prev_len = evts.len;
            evts = detail::resize(evts, evts_cap, get_callbacks());
            EXPECT_EQ(prev_len, evts.len);
        }
        ASSERT_GE(evts.cap, evts_cap);
    }

public:

    void prepare_resolve_()
    {
        if(owned)
        {
            if(unresolved.evts.ptr)
                unresolved.evts = detail::destroy(unresolved.evts, callbacks);
            if(unresolved.arena.str)
                unresolved.arena = yml::detail::destroy(unresolved.arena, callbacks);
        }
        unresolved.Buffers::operator=(*this);
        evts = {};
    }
    void resolve_resize(ResolveOptions const& opts={}, ResolveParams const& params={})
    {
        prepare_resolve_();
        ievt::ReferenceResolver res;
        res.resolve_resize(unresolved, &evts, opts, params);
    }
    void resolve_noresize(ResolveOptions const& opts={}, ResolveParams const& params={})
    {
        prepare_resolve_();
        ievt::ReferenceResolver res;
        evt_size sz1 = res.resolve_noresize(unresolved, evts, opts, params);
        evts = detail::resize(evts, res.required_capacity_dst(), callbacks);
        evt_size sz2 = res.resolve_noresize_retry(evts);
        EXPECT_EQ(sz1, sz2);
        if(evts.cap)
        {
            ASSERT_LE(sz2+1, evts.cap);
            ASSERT_EQ(sz2+1, res.required_capacity_dst());
        }
        else
        {
            ASSERT_EQ(sz2, 0);
        }
        evts.len = sz2;
    }

public:

    void print(bool print_all=false) const
    {
        evt_size sz = print_all ? evts.cap : evts.len;
        WriterFile writer;
        format_ints_as_c_data(writer, src, arena, evts.ptr, sz, true);
    }

    evt_size num_ints() const
    {
        return evts.len;
    }

    // build an events array with zeros interpolated between every event
    void interpolate_zeros(ievt::TestBuffers const& buf, ievt::evt_size nz, std::vector<ievt::evt_bits> *mem)
    {
        mem->clear();
        mem->reserve((size_t)((nz + 1) * buf.evts.len)); // NOLINT
        std::vector<ievt::evt_size> oldpos;
        oldpos.resize((size_t)buf.evts.len);
        for(ievt::evt_size pos = 0; pos < buf.evts.len; pos = ievt::nextpos(buf.evts.ptr, pos))
        {
            oldpos[(size_t)pos] = (evt_size)mem->size(); // NOLINT
            ievt::evt_bits evt = buf.evts.ptr[pos];
            mem->push_back(evt);
            if(evt & ievt::RREF)
            {
                ASSERT_TRUE(buf.evts.ptr[pos + 1] < pos);
                ASSERT_TRUE(buf.evts.ptr[pos + 2] < pos);
                mem->push_back(oldpos[(size_t)buf.evts.ptr[pos + 1]]); // NOLINT
                mem->push_back(oldpos[(size_t)buf.evts.ptr[pos + 2]]); // NOLINT
            }
            else if(evt & ievt::EXT2)
            {
                mem->push_back(buf.evts.ptr[pos + 1]);
                mem->push_back(buf.evts.ptr[pos + 2]);
            }
            else if(detail::hasall(evt, ievt::ESTR))
            {
               break;
            }
            for(ievt::evt_size z = 0; z < nz; ++z)
            {
                mem->push_back(0);
            }
        }
        this->borrow_from(buf);
        this->evts.ptr = mem->data();
        this->evts.len = (ievt::evt_size)mem->size(); // NOLINT
    }

public:

    void test_invariants() const
    {
        SCOPED_TRACE("test_invariants");
        ievt::test_events_ints_invariants(src, arena, evts.ptr, evts.len);
    }

    void test_compare(ievt::Buffers const& that, evt_bits mask_ignore=0) const
    {
        SCOPED_TRACE("test_compare");
        ievt::test_events_ints_compare(that, *this, mask_ignore);
    }

    void test_expected_evts(csubstr yaml, ievt::IntEventWithScalar const* expected, evt_size sz) const
    {
        SCOPED_TRACE("compare_ints");
        ievt::test_events_ints(expected, (size_t)sz,
                               evts.ptr, (size_t)evts.len,
                               yaml,
                               src,
                               arena);
    }

    void test_expected_testsuite(csubstr expected_events, bool ignore_doc_style=false) const
    {
        SCOPED_TRACE("compare_testsuite");
        std::string actual_events = events_ints_to_testsuite<std::string>(
            src, arena,
            evts.ptr, evts.len);
        _c4dbgpf("~~~\n{}~~~\n", actual_events);
        test_compare_events(expected_events,
                            to_csubstr(actual_events),
                            ignore_doc_style,
                            /*ignore_container_style*/false,
                            /*ignore_scalar_style*/false,
                            /*ignore_tag_normalization*/true);
    }

public:

    void emit_yaml(FILE* file, EmitOptions const& opts={}, evt_size pos=0) const
    {
        ASSERT_TRUE(pos <= evts.len);
        ievt::EmitterInts<WriterFile> emitter(opts, file);
        emitter.emit_as(EMIT_YAML, evts.ptr, evts.len, pos, src, arena);
    }
    void emit_json(FILE* file, EmitOptions const& opts={}, evt_size pos=0) const
    {
        ASSERT_TRUE(pos <= evts.len);
        ievt::EmitterInts<WriterFile> emitter(opts, file);
        emitter.emit_as(EMIT_JSON, evts.ptr, evts.len, pos, src, arena);
    }

    template<class Stream>
    void emit_yaml_stream(Stream &stream, EmitOptions const& opts={}, evt_size pos=0) const
    {
        ievt::EmitterInts<WriterOStream<Stream>> emitter(opts, &stream);
        emitter.emit_as(EMIT_YAML, evts.ptr, evts.len, pos, src, arena);
    }
    template<class Stream>
    void emit_json_stream(Stream &stream, EmitOptions const& opts={}, evt_size pos=0) const
    {
        ievt::EmitterInts<WriterOStream<Stream>> emitter(opts, &stream);
        emitter.emit_as(EMIT_JSON, evts.ptr, evts.len, pos, src, arena);
    }

    size_t emit_yaml(substr yaml, EmitOptions const& opts={}, evt_size pos=0) const
    {
        ievt::EmitterInts<WriterBuf> emitter(opts, yaml);
        emitter.emit_as(EMIT_YAML, evts.ptr, evts.len, pos, src, arena);
        return emitter.get_result(/*error_on_excess*/false).len;
    }
    size_t emit_json(substr json, EmitOptions const& opts={}, evt_size pos=0) const
    {
        ievt::EmitterInts<WriterBuf> emitter(opts, json);
        emitter.emit_as(EMIT_JSON, evts.ptr, evts.len, pos, src, arena);
        return emitter.get_result(/*error_on_excess*/false).len;
    }

    template<class CharContainer>
    void emitrs_yaml(CharContainer *cont, EmitOptions const& opts={}, evt_size pos=0) const
    {
        const size_t cap = cont->capacity();
        cont->resize(cap);
        const size_t len = this->emit_yaml(to_substr(*cont), opts, pos);
        cont->resize(len);
        if(len > cap)
        {
            const size_t len2 = this->emit_yaml(to_substr(*cont), opts, pos);
            ASSERT_EQ(len2, len);
        }
    }
    template<class CharContainer>
    void emitrs_json(CharContainer *cont, EmitOptions const& opts={}, evt_size pos=0) const
    {
        const size_t cap = cont->capacity();
        cont->resize(cap);
        const size_t len = this->emit_json(to_substr(*cont), opts, pos);
        cont->resize(len);
        if(len > cap)
        {
            const size_t len2 = this->emit_json(to_substr(*cont), opts, pos);
            ASSERT_EQ(len2, len);
        }
    }

    template<class CharContainer>
    CharContainer emitrs_yaml(EmitOptions const& opts={}, evt_size pos=0) const
    {
        CharContainer c;
        this->emitrs_yaml(&c, opts, pos);
        return c;
    }
    template<class CharContainer>
    CharContainer emitrs_json(EmitOptions const& opts={}, evt_size pos=0) const
    {
        CharContainer c;
        this->emitrs_json(&c, opts, pos);
        return c;
    }
};


void parse_ints(substr src, TestBuffers *ints, ParserOptions const& opts={});
void parse_ints_noresize(csubstr src, substr srcbuf, TestBuffers *ints, ParserOptions const& opts={});


//-----------------------------------------------------------------------------

// helpers to create TestBuffers from static evt data
inline void mkevts(TestBuffers * ints,
                   TestBuffers const& actual,
                   evt_bits const* evts, evt_size sz)
{
    ints->destroy();
    *ints = {};
    ints->src = actual.src;
    ints->arena = actual.arena;
    ints->evts.ptr = const_cast<evt_size*>(evts); // NOLINT
    ints->evts.len = sz;
    ints->owned = false;
}
inline void mkevts(TestBuffers * ints, TestBuffers const& actual, cspan<evt_size> evts)
{
    mkevts(ints, actual, evts.data(), (evt_size)evts.size());
}
inline TestBuffers mkevts(TestBuffers const& actual, cspan<evt_size> evts)
{
    TestBuffers ints;
    mkevts(&ints, actual, evts.data(), (evt_size)evts.size());
    return ints;
}

C4_SUPPRESS_WARNING_POP

} // namespace ievt
} // namespace extra
} // namespace yml
} // namespace c4

#endif /* TEST_EVENTS_INTS_HPP_ */
