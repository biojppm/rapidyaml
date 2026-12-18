#pragma once
#ifndef TEST_FUZZ_SRLZ_HPP_
#define TEST_FUZZ_SRLZ_HPP_

#include "./test_fuzz_common.hpp"

namespace c4 {
namespace yml {


namespace {

#define fuzztest_serialize_(T, ...) fuzztest_serialize_impl<T>(#T, __VA_ARGS__)
template<class T>
void fuzztest_serialize_impl(const char* type_name, csubstr src, std::vector<char> *workspace)
{
    (void)type_name;
    T val = {};
    if(scalar_deserialize(src, &val))
    {
        // start empty to fuzz the unhappy path as well
        const size_t sz1 = scalar_serialize(c4::substr{}, val);
        workspace->resize(sz1);
        const size_t sz2 = scalar_serialize(c4::to_substr(*workspace), val);
        ASSERT_FUZZ(sz2 <= sz1); // must always hold!
    }
}
} // namespace


inline int fuzztest_serialize(uint32_t case_number, csubstr src)
{
    std::vector<char> workspace;
    C4_UNUSED(case_number);
    C4_IF_EXCEPTIONS_(try, if(setjmp(jmp_env) == 0))
    {
        _if_dbg(dbg_printf_("in[{}]: [{}]~~~\n{}\n~~~\n", case_number, src.len, src); fflush(NULL));
        fuzztest_serialize_(uint8_t, src, &workspace);
        fuzztest_serialize_(uint16_t, src, &workspace);
        fuzztest_serialize_(uint32_t, src, &workspace);
        fuzztest_serialize_(uint64_t, src, &workspace);
        fuzztest_serialize_(int8_t, src, &workspace);
        fuzztest_serialize_(int16_t, src, &workspace);
        fuzztest_serialize_(int32_t, src, &workspace);
        fuzztest_serialize_(int64_t, src, &workspace);
        fuzztest_serialize_(int, src, &workspace);
        fuzztest_serialize_(float, src, &workspace);
        fuzztest_serialize_(double, src, &workspace);
        fuzztest_serialize_(std::string, src, &workspace);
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
