#pragma once
#ifndef TEST_FUZZ_INTS_HPP_
#define TEST_FUZZ_INTS_HPP_

#include "./test_fuzz_common.hpp"

#ifndef C4_YML_EXTRA_EVENT_HANDLER_INTS_HPP_
#include <c4/yml/extra/event_handler_ints.hpp>
#endif
#ifndef C4_YML_EXTRA_EMITTER_INTS_HPP_
#include <c4/yml/extra/emitter_ints.hpp>
#endif
#ifndef C4_YML_EXTRA_EMITTER_INTS_DEF_HPP_
#include <c4/yml/extra/emitter_ints.def.hpp>
#endif
#ifndef C4_YML_EXTRA_INTS_REFERENCE_RESOLVER_HPP_
#include <c4/yml/extra/ints_reference_resolver.hpp>
#endif
#ifdef RYML_DBG
#include <c4/yml/extra/ints_utils.hpp>
#define dbg_prints_(ints) extra::ievt::events_ints_print(ints.src, ints.arena, ints.evts.ptr, ints.evts.len)
#else
#define dbg_prints_(ints)
#endif

namespace c4 {
namespace yml {

template<bool resize_buffers> using HandlerInts = extra::ievt::EventHandlerInts<resize_buffers>;
template<bool resize_buffers> using ParserInts = ParseEngine<HandlerInts<resize_buffers>>;

namespace detail {
inline void init_src(extra::ievt::Buffers *ints, std::string *srcbuf, csubstr src)
{
    srcbuf->assign(src.begin(), src.end());
    ints->src = to_substr(*srcbuf);
}
template<bool resize_buffers>
inline void resize_bufs(extra::ievt::Buffers *ints, HandlerInts<resize_buffers> const& handler)
{
    if C4_IF_CONSTEXPR (!resize_buffers)
    {
        ints->arena = detail::resize(ints->arena, handler.required_size_arena(), get_callbacks());
        ints->evts = extra::ievt::detail::resize(ints->evts, handler.required_size_events(), get_callbacks());
    }
}
inline void destroy_ints(extra::ievt::evtbuf *ints)
{
    *ints = extra::ievt::detail::destroy(*ints, get_callbacks());
}
inline void destroy_ints(extra::ievt::Buffers *ints)
{
    destroy_ints(&ints->evts);
    ints->arena = detail::destroy(ints->arena, get_callbacks());
    ints->src = {};
    ints->arena = {};
}
inline size_t emit_ints(EmitType_e is_yaml, extra::ievt::ConstBuffers const& ints, substr buf, bool error_on_excess)
{
    extra::ievt::EmitterInts<WriterBuf> em(EmitOptions{}, buf);
    em.emit_as(is_yaml, ints.evts.ptr, ints.evts.len, 0, ints.src, ints.arena);
    return em.get_result(error_on_excess).len;
}
inline void emit_ints(EmitType_e is_yaml, extra::ievt::ConstBuffers const& ints, std::string *dst)
{
    dst->resize(ints.src.len);
    size_t sz = emit_ints(is_yaml, ints, to_substr(*dst), /*err_on_excess*/false);
    if(sz > dst->size())
    {
        dst->resize(sz);
        size_t sz2 = emit_ints(is_yaml, ints, to_substr(*dst), /*err_on_excess*/true);
        ASSERT_FUZZ(sz2 == sz);
    }
    dst->resize(sz);
}


template<bool resize_buffers, class FnParse>
inline int fuzztest_ints(uint32_t case_number, csubstr src, FnParse const& fn_parse, EmitType_e is_yaml)
{
    _if_dbg(dbg_printf_("in[{}]: [{}]~~~\n{}\n~~~\n", case_number, src.len, src); fflush(NULL));
    C4_UNUSED(case_number);
    set_callbacks(create_custom_callbacks());
    namespace xievt = extra::ievt;
    HandlerInts<resize_buffers> handler{};
    ParserInts<resize_buffers> parser(&handler);
    xievt::ReferenceResolver resolver;
    xievt::Buffers parsed{};
    xievt::evtbuf resolved{};
    std::string srcbuf;
    std::string emitted;
    init_src(&parsed, &srcbuf, src);
    auto doemit = [&](xievt::ConstBuffers const& ints){
        emit_ints(is_yaml, ints, &emitted);
        _if_dbg(dbg_printf_("emitted[{}]: [{}]~~~\n{}\n~~~\n", case_number, emitted.size(), to_csubstr(emitted)); fflush(NULL));
        C4_DONT_OPTIMIZE(emitted);
    };
    int status = 0;
    C4_IF_EXCEPTIONS_(try, if(setjmp(jmp_env) == 0))
    {
        handler.reset(parsed); // start with empty buffers
        fn_parse(parser, parsed.src);
        if C4_IF_CONSTEXPR (resize_buffers)
        {
            ASSERT_FUZZ(handler.fits_buffers());
            handler.get_buffers(&parsed, /*transfer_ownership*/true);
        }
        else
        {
            if(!handler.fits_buffers())
            {
                resize_bufs(&parsed, handler);
                init_src(&parsed, &srcbuf, src);
                handler.reset(parsed);
                fn_parse(parser, parsed.src);
                ASSERT_FUZZ(handler.fits_buffers());
                parsed.evts.len = handler.required_size_events();
                ASSERT_FUZZ(parsed.evts.len <= parsed.evts.cap);
            }
        }
        dbg_prints_(parsed);
        doemit(parsed);
        // now resolve
        if C4_IF_CONSTEXPR (resize_buffers)
        {
            xievt::evt_size sz = resolver.resolve_resize(parsed, &resolved);
            ASSERT_FUZZ(sz == resolved.len);
        }
        else
        {
            xievt::evt_size sz = resolver.resolve_noresize(parsed, resolved);
            xievt::evt_size req = resolver.required_capacity_dst();
            if(sz && sz < req)
            {
                resolved = xievt::detail::resize(resolved, req, get_callbacks());
                xievt::evt_size szretry = resolver.resolve_noresize_retry(resolved);
                ASSERT_FUZZ(sz == szretry);
                ASSERT_FUZZ(req == resolver.required_capacity_dst());
                ASSERT_FUZZ(szretry < req);
            }
            resolved.len = sz;
        }
        xievt::Buffers rbufs{resolved, parsed.src, parsed.arena};
        dbg_prints_(rbufs);
        doemit(rbufs);
        if(resolved.ptr == parsed.evts.ptr)
            resolved = {};
    }
    C4_IF_EXCEPTIONS_(catch(std::exception const&), else)  // if an exception leaks from here, it is likely because of a greedy noexcept
    {
        _if_dbg(fprintf(stdout, "err\n"); fflush(NULL));
        status = 1;
    }
    destroy_ints(&parsed);
    destroy_ints(&resolved);
    return status;
}
} // namespace detail


template<bool resize_buffers>
inline int fuzztest_yaml_ints(uint32_t case_number, csubstr src)
{
    return detail::fuzztest_ints<resize_buffers>(
        case_number,
        src,
        [](ParserInts<resize_buffers> &parser, substr str){
            parser.parse_in_place_ev("input.yaml", str);
        },
        EMIT_YAML);
}
template<bool resize_buffers>
inline int fuzztest_json_ints(uint32_t case_number, csubstr src)
{
    return detail::fuzztest_ints<resize_buffers>(
        case_number,
        src,
        [](ParserInts<resize_buffers> &parser, substr str){
            parser.parse_json_in_place_ev("input.json", str);
        },
        EMIT_JSON);
}
inline int fuzztest_yaml_ints_resize(uint32_t case_number, csubstr src)
{
    return fuzztest_yaml_ints<true>(case_number, src);
}
inline int fuzztest_yaml_ints_noresize(uint32_t case_number, csubstr src)
{
    return fuzztest_yaml_ints<false>(case_number, src);
}
inline int fuzztest_json_ints_resize(uint32_t case_number, csubstr src)
{
    return fuzztest_json_ints<true>(case_number, src);
}
inline int fuzztest_json_ints_noresize(uint32_t case_number, csubstr src)
{
    return fuzztest_json_ints<false>(case_number, src);
}

} // namespace yml
} // namespace c4

#endif /* TEST_FUZZ_INTS_HPP_ */
