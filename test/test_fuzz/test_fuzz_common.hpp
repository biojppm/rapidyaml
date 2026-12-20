#pragma once
#ifndef TEST_FUZZ_COMMON_HPP_
#define TEST_FUZZ_COMMON_HPP_

#ifdef RYML_SINGLE_HEADER
#include <ryml_all.hpp>
#else
#include <c4/yml/std/std.hpp>
#include <c4/yml/parse.hpp>
#include <c4/yml/error.def.hpp>
#include <c4/yml/emit.hpp>
#include <c4/yml/parse_handler_tree.hpp>
#include <c4/yml/parse_engine.def.hpp>
#include <c4/yml/writer_buf.hpp>
#include <c4/yml/resolve_options.hpp>
#ifdef RYML_DBG
#include <c4/yml/detail/dbgprint.hpp>
#endif
#endif

#include <cstdio>
#ifdef C4_EXCEPTIONS
#include <stdexcept>
#else
#include <csetjmp>
extern std::jmp_buf jmp_env;
extern c4::csubstr jmp_msg;
#endif


#ifdef RYML_DBG
#define _if_dbg(...) __VA_ARGS__
inline bool& report_errors() { static bool enabled = true; return enabled; }
#else
#define _if_dbg(...)
inline bool& report_errors() { static bool enabled = false; return enabled; }
#endif

#define ASSERT_FUZZ(cond)                               \
    if(!(cond))                                         \
    {                                                   \
        (void)fprintf(stderr, "%s:%d: ", __FILE__, __LINE__); \
        dump2stderr("panic: " #cond "\n");              \
        abort();                                        \
    }

// watchout: VS2022 requires C4_NORETURN to come before inline
[[noreturn]] void throwerr(c4::csubstr msg);

void dump2stderr(c4::csubstr s);

c4::yml::Callbacks create_custom_callbacks();


namespace c4 {
namespace yml {

} // namespace yml
} // namespace c4

#endif /* TEST_FUZZ_COMMON_HPP_ */
