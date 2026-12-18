#pragma once
#ifndef TEST_FUZZ_SRLZ_HPP_
#define TEST_FUZZ_SRLZ_HPP_

#include "./test_fuzz_common.hpp"

namespace c4 {
namespace yml {


namespace {
template<class T>
C4_ALWAYS_INLINE void gcc_itoa_workaround(T const *, std::string *)
{
}
template<>
C4_ALWAYS_INLINE void gcc_itoa_workaround<int32_t>(int32_t const *val, std::string *workspace)
{
    #if defined(__GNUC__) && (__GNUC__ >= 8 && __GNUC__ <= 12)
    // This is a workaround for a gcc8-12 misbuild of the fuzz call to
    // deserialize_scalar<int32_t> (which forwards to itoa()). The
    // misbuild problem is a wrongful removal of the .ne. comparison
    // to std::numeric_limits<T>::min() in the inlined body of itoa().
    //
    // As a result, when the comparison should fail (ie when the input
    // val is INT_MIN), the removal of the comparison causes execution
    // to wrongly enter the first (true) branch, which subsequently
    // causes a buffer overflow in that branch.
    //
    // This behavior happens only in the fuzz call below: in other
    // contexts, calling any of itoa<i32>() / to_chars<i32>() /
    // scalar_serialize<i32>() for INT_MIN works as expected. Unit
    // tests were added to ensure this: see roundtrip_INT_MIN in
    // test_serialize_1.cpp.
    //
    // Also, this problem is seen only with optimized builds in
    // gcc8-12; not with earlier and not with later versions.
    //
    // Given that this problem is only observable here, we work around
    // it only here as well. The workaround consists of forcing a
    // store to /both/ `val` and `workspace`. It doesn't work if it is
    // done only for any one of these.
    //
    // So here we go:
    C4_DONT_OPTIMIZE(val);
    C4_DONT_OPTIMIZE(*workspace);
    #else // nothing to do otherwise
    (void)val;
    (void)workspace;
    #endif
}

#define fuzztest_serialize_(T, ...) fuzztest_serialize_n<T>(#T, __VA_ARGS__)
template<class T>
void fuzztest_serialize_n(const char* type_name, std::string *workspace, csubstr src)
{
    (void)type_name;
    printf("%s: enter. '%.*s'\n", type_name, (int)src.len, src.str);
    T val = {};
    if(scalar_deserialize(src, &val))
    {
        gcc_itoa_workaround(&val, workspace); // see comments above
        const size_t sz1 = scalar_serialize(c4::to_substr(*workspace), val);
        if(sz1 > workspace->size())
        {
            workspace->resize(sz1);
            const size_t sz2 = scalar_serialize(c4::to_substr(*workspace), val);
            ASSERT_FUZZ(sz2 <= sz1);
        }
    }
    printf("%s: exit\n", type_name);
}
} // namespace


inline int fuzztest_serialize(uint32_t case_number, csubstr src)
{
    std::string workspace;
    C4_UNUSED(case_number);
    C4_IF_EXCEPTIONS_(try, if(setjmp(jmp_env) == 0))
    {
        _if_dbg(dbg_printf_("in[{}]: [{}]~~~\n{}\n~~~\n", case_number, src.len, src); fflush(NULL));
        fuzztest_serialize_(uint8_t, &workspace, src);
        fuzztest_serialize_(uint16_t, &workspace, src);
        fuzztest_serialize_(uint32_t, &workspace, src);
        fuzztest_serialize_(uint64_t, &workspace, src);
        fuzztest_serialize_(int8_t, &workspace, src);
        fuzztest_serialize_(int16_t, &workspace, src);
        fuzztest_serialize_(int32_t, &workspace, src);
        fuzztest_serialize_(int64_t, &workspace, src);
        fuzztest_serialize_(int, &workspace, src);
        fuzztest_serialize_(float, &workspace, src);
        fuzztest_serialize_(double, &workspace, src);
        fuzztest_serialize_(std::string, &workspace, src);
    }
    C4_IF_EXCEPTIONS_(catch(std::exception const&), else)
    {
        // if an exception leaks from here, it is likely because of a greedy noexcept
        _if_dbg(fprintf(stdout, "err\n"); fflush(NULL));
        return 1;
    }
    return 0;
}


} // namespace yml
} // namespace c4

#endif /* TEST_FUZZ_SRLZ_HPP_ */
