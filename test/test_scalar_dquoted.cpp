#include "./test_lib/test_utils.hpp"
#include "./test_lib/test_helpers_tree.hpp"
#include "./test_lib/tree_and_ints.hpp"
#ifndef RYML_SINGLE_HEADER
#include <c4/yml/parse_engine.def.hpp>
#include <c4/yml/emit.hpp>
#endif
#ifndef RYML_SINGLE_HEADER
#include "c4/yml/parse.hpp"
#include "c4/yml/parse_engine.hpp"
#include "c4/yml/parse_engine.def.hpp"
#include "c4/yml/parse_handler_tree.hpp"
#endif

C4_SUPPRESS_WARNING_GCC_CLANG_PUSH
C4_SUPPRESS_WARNING_GCC("-Wuseless-cast")
C4_SUPPRESS_WARNING_GCC_CLANG("-Wold-style-cast")

RYML_DEFINE_TEST_MAIN()

namespace c4 {
namespace yml {

struct dquoted_case
{
    csubstr input, output;
};


// double quoted filtering can result in an output larger than the input.
// so we ensure adequate test coverage by using different sizes.
// we also test cases where the destination string is not large
// enough to accomodate the filtered string.

/** when filtering from src to dst, specifying the dst sz is enough to
 * cover the different cases */
void test_filter_src_dst(csubstr input, csubstr expected, size_t dst_sz)
{
    RYML_TRACE_FMT("\nstr=[{}]~~~{}~~~\nexp=[{}]~~~{}~~~\nsz={}", input.len, input, expected.len, expected, dst_sz);
    // fill the dst buffer with a ref char to ensure there is no
    // write overflow.
    const size_t actual_sz = size_t(30) + (dst_sz > expected.len ? dst_sz : expected.len);
    std::string subject_;
    subject_.resize(actual_sz);
    const substr full = to_substr(subject_);
    // fill the canary region
    const char refchar = '`';
    full.sub(dst_sz).fill(refchar);
    // filter now
    const substr dst = full.first(dst_sz);
    Parser::handler_type event_handler = {};
    Parser proc(&event_handler);
    FilterResult result = proc.filter_scalar_dquoted(input, dst);
    // check the result
    EXPECT_EQ(result.required_len(), expected.len);
    if(result.valid())
    {
        const csubstr out = result.get();
        RYML_TRACE_FMT("\nout=[{}]~~~{}~~~", out.len, out);
        RYML_TRACE_FMT("\nout.str=[{}]{}\ndst.str=[{}]{}", out.len,(void const*)out.str, dst.len,(void const*)dst.str);
        EXPECT_TRUE(out.is_sub(dst));
        EXPECT_EQ(out, expected);
        // check the fill character in the canary region
        EXPECT_GT(full.sub(dst_sz).len, 0u);
    }
    EXPECT_EQ(full.sub(dst_sz).first_not_of(refchar), csubstr::npos);
}


void test_filter_inplace(csubstr input, csubstr expected, csubstr leading_input, csubstr leading_expected)
{
    // fill the dst buffer with a ref char to ensure there is no
    // write overflow.
    const size_t input_sz = leading_input.len + input.len;
    const size_t expected_sz = leading_expected.len + expected.len;
    const size_t max_sz = (input_sz > expected_sz ? input_sz : expected_sz);
    const size_t full_sz = max_sz + size_t(30);
    std::string expected_(leading_expected.str, leading_expected.len);
    expected_ += std::string(expected.str, expected.len);
    RYML_TRACE_FMT("\ninp=[{}]~~~{}~~~\nexp=[{}]~~~{}~~~\nlead=[{}]~~~{}~~~\nlead_exp=[{}]~~~{}~~~\nmax_sz={}", input.len, input, expected.len, expected, leading_input.len, leading_input, leading_expected.len, leading_expected, max_sz);
    auto run = [&](size_t cap){
        // create the string
        std::string subject_(leading_input.str, leading_input.len);
        subject_.append(input.str, input.len);
        std::string subject_2 = subject_;
        subject_.resize(full_sz);
        // fill the canary region
        const char refchar = '`';
        const substr full = to_substr(subject_);
        full.sub(max_sz).fill(refchar);
        substr dst = full.first(input_sz);
        // filter now
        Parser::handler_type event_handler1 = {};
        Parser parser1(&event_handler1);
        FilterResultMidExtending result = parser1.filter_scalar_dquoted_in_place(dst, cap);
        Parser::handler_type event_handler2 = {};
        Parser parser2(&event_handler2);
        Tree tree = parse_in_arena(&parser2, "file", "# set the tree in the parser");
        ASSERT_EQ(parser2.m_evt_handler, &event_handler2);
        parser2.m_evt_handler->m_tree = &tree;
        csubstr sresult = parser2._filter_scalar_dquot(to_substr(subject_2));
        EXPECT_GE(result.required_len(), expected_sz);
        EXPECT_EQ(sresult.len, result.str.len);
        if(result.valid())
        {
            const csubstr out = result.get();
            EXPECT_EQ(out, expected_);
            EXPECT_EQ(sresult, expected_);
            EXPECT_EQ(sresult, out);
            // check the fill character in the canary region.
            EXPECT_GT(full.sub(max_sz).len, 0u);
            EXPECT_EQ(full.first_not_of(refchar, max_sz), csubstr::npos);
        }
    };
    if(input_sz >= expected_sz)
    {
        RYML_TRACE_FMT("all good: input_sz={} >= expected_sz={}", input_sz, expected_sz);
        run(input_sz);
    }
    else // input_sz < expected_sz
    {
        RYML_TRACE_FMT("expanding: input_sz={} < expected_sz={}", input_sz, expected_sz);
        {
            RYML_TRACE_FMT("expanding.1: up to larger expected_sz={}", expected_sz);
            run(expected_sz);
        }
        // there is no room to filter if we pass input_sz as the capacity.
        {
            RYML_TRACE_FMT("expanding.2: up to smaller input_sz={}", input_sz);
            run(input_sz);
        }
    }
}


//-----------------------------------------------------------------------------

// some strings cannot be portably declared in double quotes in C++,
// so we use this helper macro, which creates an char array and
// associated csubstr.
#define DECLARE_CSUBSTR_FROM_CHAR_ARR(name, ...) \
    const char name##_[] = { __VA_ARGS__ }; \
    csubstr name = {name##_, C4_COUNTOF(name##_)}

C4_SUPPRESS_WARNING_MSVC_WITH_PUSH(4566) // 4566: character represented by universal-character-name '\u263A' cannot be represented in the current code page (1252)

DECLARE_CSUBSTR_FROM_CHAR_ARR(dqescparsed,
         '\\',
         '"',
         '\n',
         '\r',
         '\t',
         '\t',
         '/',
         ' ',
         '\0',
         '\b',
         '\f',
         '\a',
         '\v',
         INT8_C(0x1b),
          // \_
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x60, 0xa0),
         // \N
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x7b, 0x85),
         // \L
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
         // \P
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_underscore,
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x60, 0xa0),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_underscore2,
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x60, 0xa0),
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x60, 0xa0),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_underscore3,
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x60, 0xa0),
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x60, 0xa0),
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x60, 0xa0),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_underscore4,
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x60, 0xa0),
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x60, 0xa0),
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x60, 0xa0),
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x60, 0xa0),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_N,
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x7b, 0x85),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_N2,
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x7b, 0x85),
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x7b, 0x85),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_N3,
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x7b, 0x85),
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x7b, 0x85),
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x7b, 0x85),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_N4,
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x7b, 0x85),
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x7b, 0x85),
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x7b, 0x85),
         RYML_CHCONST_(-0x3e, 0xc2), RYML_CHCONST_(-0x7b, 0x85),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_L,
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_L2,
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_L3,
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_L4,
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_P,
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_P2,
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_P3,
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_P4,
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
    );

// declare double quoted test cases
dquoted_case test_cases_filter[] = {
    #define dqc(input, ...) dquoted_case{csubstr(input), csubstr(__VA_ARGS__)}
    // 0
    dqc("", ""),
    dqc(" ", " "),
    dqc("  ", "  "),
    dqc("   ", "   "),
    dqc("    ", "    "),
    // 5
    dqc("foo", "foo"),
    dqc("foo bar", "foo bar"),
    dqc("1 leading\n   \\ttab", "1 leading \ttab"),
    dqc("2 leading\n    \\	tab", "2 leading \ttab"),
    dqc("3 leading\n    	tab", "3 leading tab"),
    // 10
    dqc("4 leading\n    \\t  tab", "4 leading \t  tab"),
    dqc("5 leading\n    \\	  tab", "5 leading \t  tab"),
    dqc("6 leading\n    	  tab", "6 leading tab"),
    dqc("Empty line\n\n  as a line feed", "Empty line\nas a line feed"),
    dqc(R"(foo\nbar:baz\tx \\$%^&*()x)", "foo\nbar:baz\tx \\$%^&*()x"),
    // 15
    dqc(R"(\)", ""),
    dqc(R"(\\)", "\\"),
    dqc(R"(\\\)", "\\"),
    dqc(R"(\\\\)", "\\\\"),
    dqc(R"(\\\\\)", "\\\\"),
    // 20
    dqc(R"(\	)", "\t"),
    dqc(R"(\t)", "\t"),
    dqc(R"(\ )", " "),
    dqc(R"(\\ )", "\\ "),
    dqc(R"(\")", "\""),
    // 25
    dqc(R"(\"\")", "\"\""),
    dqc(R"(\n)", "\n"),
    dqc(R"(\r)", "\r"),
    dqc(R"(\t)", "\t"),
    dqc(R"(\0)", "\0"),
    // 30
    dqc(R"(\b)", "\b"),
    dqc(R"(\f)", "\f"),
    dqc(R"(\a)", "\a"),
    dqc(R"(\v)", "\v"),
    dqc(R"(\e)", "\x1b"),
    // 35
    dqc(R"(\_)", dqesc_underscore),
    dqc(R"(\_\_)", dqesc_underscore2),
    dqc(R"(\_\_\_)", dqesc_underscore3),
    dqc(R"(\_\_\_\_)", dqesc_underscore4),
    dqc(R"(\N)", dqesc_N),
    // 40
    dqc(R"(\N\N)", dqesc_N2),
    dqc(R"(\N\N\N)", dqesc_N3),
    dqc(R"(\N\N\N\N)", dqesc_N4),
    dqc(R"(\L)", dqesc_L),
    dqc(R"(\L\L)", dqesc_L2),
    // 45
    dqc(R"(\L\L\L)", dqesc_L3),
    dqc(R"(\L\L\L\L)", dqesc_L4),
    dqc(R"(\P)", dqesc_P),
    dqc(R"(\P\P)", dqesc_P2),
    dqc(R"(\P\P\P)", dqesc_P3),
    // 50
    dqc(R"(\P\P\P\P)", dqesc_P4),
    dqc(R"(\\\"\n\r\t\	\/\ \0\b\f\a\v\e\_\N\L\P)", dqescparsed),
    dqc(R"(\xE4)", R"(ä)"),
    dqc(R"(\xD7)", R"(×)"),
    dqc(R"(\xA9)", R"(©)"),
    // 55
    dqc(R"(\xB5)", R"(µ)"),
    dqc(R"(\xF7)", R"(÷)"),
    dqc(R"(\u263A)", R"(☺)"),
    dqc(R"(\u263a)", R"(☺)"),
    dqc(R"(\u2705)", R"(✅)"),
    // 60
    dqc(R"(\u2705\u2705)", R"(✅✅)"),
    dqc(R"(\u2705\u2705\u2705)", R"(✅✅✅)"),
    dqc(R"(\u2705\u2705\u2705\u2705)", R"(✅✅✅✅)"),
    dqc(R"(\U0001D11E)", R"(𝄞)"),
    dqc(R"(\U0001d11e)", R"(𝄞)"),
    // 65
    dqc(R"(\U0001d11e\U0001D11E)", R"(𝄞𝄞)"),
    dqc(R"(\U0001d11e\U0001D11E\U0001D11E)", R"(𝄞𝄞𝄞)"),
    dqc(R"(\U0001d11e\U0001D11E\U0001D11E\U0001D11E)", R"(𝄞𝄞𝄞𝄞)"),
    dqc(R"(\u263A\u2705\U0001D11E)", R"(☺✅𝄞)"),
    dqc(R"(\b1998\t1999\t2000\n)", "\b1998\t1999\t2000\n"),
    // 70
    dqc(R"(\x0d\x0a is \r\n)", "\r\n is \r\n"),
    dqc("\n  foo\n\n    bar\n\n  baz\n", " foo\nbar\nbaz "),
    dqc(" 1st non-empty\n\n 2nd non-empty \n 3rd non-empty ", " 1st non-empty\n2nd non-empty 3rd non-empty "),
    dqc(" 1st non-empty\n\n 2nd non-empty \n	3rd non-empty ", " 1st non-empty\n2nd non-empty 3rd non-empty "),
    dqc(" 1st non-empty\n\n 2nd non-empty 	\n 	3rd non-empty ", " 1st non-empty\n2nd non-empty 3rd non-empty "),
    // 75
    dqc(" 1st non-empty\n\n 2nd non-empty	 \n	3rd non-empty ", " 1st non-empty\n2nd non-empty 3rd non-empty "),
    dqc("\n  ", " "),
    dqc("  \n  ", " "),
    dqc("\n\n  ", "\n"),
    dqc("\n\n\n  ", "\n\n"),
    // 80
    dqc("folded \nto a space,	\n \nto a line feed, or 	\\\n \\ 	non-content", "folded to a space,\nto a line feed, or \t \tnon-content"),
    dqc("folded \nto a space,\n \nto a line feed, or 	\\\n \\ 	non-content", "folded to a space,\nto a line feed, or \t \tnon-content"),
    //dqc("	\n\ndetected\n\n", "\t\ndetected\n"), // this case cannot be prefixed with anything.
    dqc(R"(This is a key\nthat has multiple lines\n)", "This is a key\nthat has multiple lines\n"),
    dqc("This is a key\n\nthat has multiple lines\n\n", "This is a key\nthat has multiple lines\n"),
    dqc(R"( ---)",  " ---"),
    // 85
    dqc(R"( ...)",  " ..."),
    dqc(R"( --- )",  " --- "),
    dqc(R"( ... )",  " ... "),
    dqc(R"(  ---  )",  "  ---  "),
    dqc(R"(  ...  )",  "  ...  "),
    // 90
    dqc(" ---\n",  " --- "),
    dqc(" ...\n",  " ... "),
    dqc("\\_\\_\\_\r\r\r\r\r\0\r", dqesc_underscore3),
    dqc("\\N\\N\\N\r\r\r\r\r\0\r", dqesc_N3),
    dqc("\\L\\L\\L\r\r\r\r\r\0\r", dqesc_L3),
    // 95
    dqc("\\P\\P\\P\r\r\r\r\r\0\r", dqesc_P3),
    dqc("\r\r\r\\_\0\\_\0\\_\r\r\r\r\r\0", dqesc_underscore3),
    dqc("\r\r\r\\N\0\\N\0\\N\r\r\r\r\r\0", dqesc_N3),
    dqc("\r\r\r\\L\0\\L\0\\L\r\r\r\r\r\0", dqesc_L3),
    dqc("\r\r\r\\P\0\\P\0\\P\r\r\r\r\r\0", dqesc_P3),
    // 100
    dqc("\r\r\r\\_\r\\_\r\\_\r\r\r\r\r\0", dqesc_underscore3),
    dqc("\r\r\r\\N\r\\N\r\\N\r\r\r\r\r\0", dqesc_N3),
    dqc("\r\r\r\\L\r\\L\r\\L\r\r\r\r\r\0", dqesc_L3),
    dqc("\r\r\r\\P\r\\P\r\\P\r\r\r\r\r\0", dqesc_P3),
    dqc("a\\\n\nb", "a\nb"),
    // 105
    dqc("a\\\n  \n\n  b", "a\n\nb"),
    dqc("a \\\n \n b", "a \nb"),
    dqc("a\\\r\n\r\nb", "a\nb"),
    dqc("a\\\n\n", "a\n"),
    #undef dqc
};
C4_SUPPRESS_WARNING_MSVC_POP


//-----------------------------------------------------------------------------

TEST(double_quoted_filter, leading_tab)
{
}


//-----------------------------------------------------------------------------

struct DQuotedFilterSrcDstTest : public ::testing::TestWithParam<dquoted_case>
{
};


TEST_P(DQuotedFilterSrcDstTest, dst_is_same_size)
{
    dquoted_case dqc = GetParam();
    test_filter_src_dst(dqc.input, dqc.output, /*dst_sz*/dqc.output.len);
}

TEST_P(DQuotedFilterSrcDstTest, dst_is_larger_size)
{
    dquoted_case dqc = GetParam();
    test_filter_src_dst(dqc.input, dqc.output, /*sz*/dqc.output.len + 2u);
    test_filter_src_dst(dqc.input, dqc.output, /*sz*/dqc.output.len + 100u);
}

TEST_P(DQuotedFilterSrcDstTest, dst_is_smaller_size)
{
    dquoted_case dqc = GetParam();
    test_filter_src_dst(dqc.input, dqc.output, /*sz*/dqc.output.len / 2u);
}

TEST_P(DQuotedFilterSrcDstTest, dst_is_zero_size)
{
    dquoted_case dqc = GetParam();
    test_filter_src_dst(dqc.input, dqc.output, /*sz*/0u);
}



struct DQuotedFilterInplaceTest : public ::testing::TestWithParam<dquoted_case>
{
};


TEST_P(DQuotedFilterInplaceTest, dst_is_same_size)
{
    dquoted_case dqc = GetParam();
    test_filter_inplace(dqc.input, dqc.output, /*leading*/"", /*leading_expected*/"");
}

TEST_P(DQuotedFilterInplaceTest, dst_is_smaller_size)
{
    // test also with an expanding leading string ("\\L" expands from
    // two to three bytes). This ensures coverage of cases where
    // expected.len > capacity.
    dquoted_case dqc = GetParam();
    test_filter_inplace(dqc.input, dqc.output, /*leading*/"\\L\\L\\L\\L", /*leading_expected*/dqesc_L4);
}


INSTANTIATE_TEST_SUITE_P(double_quoted_filter,
                         DQuotedFilterSrcDstTest,
                         testing::ValuesIn(test_cases_filter));

INSTANTIATE_TEST_SUITE_P(double_quoted_filter,
                         DQuotedFilterInplaceTest,
                         testing::ValuesIn(test_cases_filter));


//-----------------------------------------------------------------------------

TEST(double_quoted, issue486)
{
    csubstr srcs[] = {
        "foo: \"test,\n bar\"" // ... this is valid
    };
    auto check = [](Tree const &t){
        ASSERT_TRUE(t.rootref().is_map());
        ASSERT_TRUE(t.rootref().has_child("foo"));
        ASSERT_TRUE(t["foo"].has_val());
        ASSERT_TRUE(t["foo"].is_val_dquo());
        ASSERT_EQ(t["foo"].val(), "test, bar");
    };
    for(csubstr src : srcs)
    {
        check(parse_in_arena(src));
        test_check_emit_check(src, check);
    }
}

TEST(double_quoted, leading_whitespace)
{
    csubstr val = "\n \tfoo";
    std::string emitted;
    {
        Tree t = parse_in_arena("\"\"");
        ASSERT_TRUE(t.rootref().is_val());
        ASSERT_TRUE(t.rootref().type().is_val_dquo());
        t.rootref().set_val(val);
        emitrs_yaml<std::string>(t, &emitted);
        _c4dbgpf("emitted: ~~~{}~~~", to_csubstr(emitted));
    }
    test_check_emit_check(to_csubstr(emitted), [&](Tree const &t){
        EXPECT_EQ(t.rootref().val(), val);
    });
}

TEST(double_quoted, escaped_chars)
{
    csubstr yaml = R"("\\\"\n\r\t\	\/\ \0\b\f\a\v\e\_\N\L\P")";
    Tree t = parse_in_arena(yaml);
    csubstr v = t.rootref().val();
    std::string actual = {v.str, v.len};
    // build the string like this because some of the characters are
    // filtered out under the double quotes
    EXPECT_EQ(actual, std::string(dqescparsed.str, dqescparsed.len));
}

TEST(double_quoted, test_suite_3RLN)
{
    csubstr yaml = R"(---
"1 leading
   \ttab"
---
"2 leading
    \	tab"
---
"3 leading
    	tab"
---
"4 leading
    \t  tab"
---
"5 leading
    \	  tab"
---
"6 leading
    	  tab"
)";
    test_check_emit_check(yaml, [](Tree const &t){
        EXPECT_EQ(t.docref(0).val(), "1 leading \ttab");
        EXPECT_EQ(t.docref(1).val(), "2 leading \ttab");
        EXPECT_EQ(t.docref(2).val(), "3 leading tab");
        EXPECT_EQ(t.docref(3).val(), "4 leading \t  tab");
        EXPECT_EQ(t.docref(4).val(), "5 leading \t  tab");
        EXPECT_EQ(t.docref(5).val(), "6 leading tab");
    });
}

TEST(double_quoted, test_suite_5GBF)
{
    csubstr yaml = R"(
Folding:
  "Empty line

  as a line feed"
Folding2:
  "Empty line

  as a line feed"
Folding3:
  "Empty line

  as a line feed"
)";
    test_check_emit_check(yaml, [](Tree const &t){
        ASSERT_TRUE(t.rootref().is_map());
        EXPECT_EQ(t["Folding"].val(), csubstr("Empty line\nas a line feed"));
        EXPECT_EQ(t["Folding2"].val(), csubstr("Empty line\nas a line feed"));
        EXPECT_EQ(t["Folding3"].val(), csubstr("Empty line\nas a line feed"));
    });
}

TEST(double_quoted, test_suite_6SLA)
{
    csubstr yaml = R"(
"foo\nbar:baz\tx \\$%^&*()x": 23
'x\ny:z\tx $%^&*()x': 24
)";
    test_check_emit_check(yaml, [](Tree const &t){
        ASSERT_TRUE(t.rootref().is_map());
        ASSERT_TRUE(t.rootref().has_child("foo\nbar:baz\tx \\$%^&*()x"));
        ASSERT_TRUE(t.rootref().has_child("x\\ny:z\\tx $%^&*()x"));
        ASSERT_EQ(t["foo\nbar:baz\tx \\$%^&*()x"].val(), csubstr("23"));
        ASSERT_EQ(t["x\\ny:z\\tx $%^&*()x"].val(), csubstr("24"));
    });
}

TEST(double_quoted, test_suite_6WPF)
{
    csubstr yaml = R"(
"
  foo 
 
    bar

  baz
"
)";
    test_check_emit_check(yaml, [](Tree const &t){
        ASSERT_TRUE(t.rootref().is_val());
        EXPECT_EQ(t.rootref().val(), csubstr(" foo\nbar\nbaz "));
    });
}

TEST(double_quoted, test_suite_9TFX)
{
    csubstr yaml = R"(
" 1st non-empty

 2nd non-empty 
 3rd non-empty "
)";
    test_check_emit_check(yaml, [](Tree const &t){
        ASSERT_TRUE(t.rootref().is_val());
        EXPECT_EQ(t.rootref().val(), csubstr(" 1st non-empty\n2nd non-empty 3rd non-empty "));
    });
}

TEST(double_quoted, test_suite_G4RS)
{
    csubstr yaml = R"(---
unicode: "\u263A\u2705\U0001D11E"
control: "\b1998\t1999\t2000\n"
hex esc: "\x0d\x0a is \r\n"
---
- "\x0d\x0a is \r\n"
---
{hex esc: "\x0d\x0a is \r\n"}
---
["\x0d\x0a is \r\n"]
)";
    test_check_emit_check(yaml, [](Tree const &t){
        EXPECT_EQ(t.docref(0)["unicode"].val(), csubstr(R"(☺✅𝄞)"));
        EXPECT_EQ(t.docref(0)["control"].val(), csubstr("\b1998\t1999\t2000\n"));
        EXPECT_EQ(t.docref(0)["hex esc"].val(), csubstr("\r\n is \r\n"));
        EXPECT_EQ(t.docref(1)[0].val(), csubstr("\r\n is \r\n"));
        EXPECT_EQ(t.docref(2)[0].val(), csubstr("\r\n is \r\n"));
        EXPECT_EQ(t.docref(3)[0].val(), csubstr("\r\n is \r\n"));
    });
}

TEST(double_quoted, test_suite_H2RW_0)
{
    std::string yaml = R"("a\n  \nb\n\nc\n\nd\n")";
    std::string emitted = R"("a\n  \nb\n\nc\n\nd\n"
)";
    test_check_emit_check(to_csubstr(yaml), [&](Tree const &t){
        ASSERT_EQ(t.rootref().val(), csubstr("a\n  \nb\n\nc\n\nd\n"));
        ASSERT_EQ(emitrs_yaml<std::string>(t), emitted);
    });
    test_check_emit_check(to_csubstr(emitted), [&](Tree const &t){
        ASSERT_EQ(t.rootref().val(), csubstr("a\n  \nb\n\nc\n\nd\n"));
        ASSERT_EQ(emitrs_yaml<std::string>(t), emitted);
    });
}

TEST(double_quoted, test_suite_KSS4)
{
    csubstr yaml = R"(
---
"quoted
string"
--- "quoted
string"
---
- "quoted
  string"
---
- "quoted
 string"
---
"quoted string": "quoted
  string"
)";
    test_check_emit_check(yaml, [](Tree const &t){
        EXPECT_EQ(t.docref(0).val(), "quoted string");
        EXPECT_EQ(t.docref(1).val(), "quoted string");
        EXPECT_EQ(t.docref(2)[0].val(), "quoted string");
        EXPECT_EQ(t.docref(3)[0].val(), "quoted string");
        EXPECT_EQ(t.docref(4)["quoted string"].val(), "quoted string");
    });
}

TEST(double_quoted, test_suite_NAT4)
{
    csubstr yaml = R"(
a: '
  '
b: '  
  '
c: "
  "
d: "  
  "
e: '

  '
f: "

  "
g: '


  '
h: "


  "
)";
    test_check_emit_check(yaml, [](Tree const &t){
        EXPECT_EQ(t["a"].val(), csubstr(" "));
        EXPECT_EQ(t["b"].val(), csubstr(" "));
        EXPECT_EQ(t["c"].val(), csubstr(" "));
        EXPECT_EQ(t["d"].val(), csubstr(" "));
        EXPECT_EQ(t["e"].val(), csubstr("\n"));
        EXPECT_EQ(t["f"].val(), csubstr("\n"));
        EXPECT_EQ(t["g"].val(), csubstr("\n\n"));
        EXPECT_EQ(t["h"].val(), csubstr("\n\n"));
    });
}

TEST(double_quoted, test_suite_NP9H)
{
    csubstr yaml = R"(
"folded 
to a space,	
 
to a line feed, or 	\
 \ 	non-content"
)";
    test_check_emit_check(yaml, [](Tree const &t){
        ASSERT_TRUE(t.rootref().is_val());
        EXPECT_EQ(t.rootref().val(), csubstr("folded to a space,\nto a line feed, or \t \tnon-content"));
    });
}

TEST(double_quoted, test_suite_Q8AD)
{
    csubstr yaml = R"(
"folded 
to a space,
 
to a line feed, or 	\
 \ 	non-content"
)";
    test_check_emit_check(yaml, [](Tree const &t){
        ASSERT_TRUE(t.rootref().is_val());
        EXPECT_EQ(t.rootref().val(), csubstr("folded to a space,\nto a line feed, or \t \tnon-content"));
    });
}

TEST(double_quoted, escaped_newline_followed_by_empty_lines)
{
    csubstr yaml = R"(
a: "a\

  b\


  c"
b: "d \
 
 e"
)";
    test_check_emit_check(yaml, [](Tree const &t){
        ASSERT_TRUE(t.rootref().is_map());
        EXPECT_EQ(t["a"].val(), csubstr("a\nb\n\nc"));
        EXPECT_EQ(t["b"].val(), csubstr("d \ne"));
    });
}

TEST(double_quoted, test_suite_R4YG)
{
    csubstr yaml = R"(
- "	

 detected

 "
)";
    test_check_emit_check(yaml, [](Tree const &t){
        EXPECT_EQ(t[0].val(), csubstr("\t\ndetected\n"));
    });
}

TEST(double_quoted, test_suite_L24T)
{
    csubstr yaml = R"(foo: "x\n \n")";
    std::string expected = "foo: \"x\\n \\n\"\n";
    test_check_emit_check(yaml, [&](Tree const &t){
        EXPECT_EQ(t["foo"].val(), csubstr("x\n \n"));
        EXPECT_EQ(emitrs_yaml<std::string>(t), expected);
    });
}


//-----------------------------------------------------------------------------

static void verify_error_is_reported(csubstr case_name, csubstr yaml, Location loc={})
{
    SCOPED_TRACE(case_name);
    SCOPED_TRACE(yaml);
    Tree tree;
    ExpectError::check_error_parse(&tree, [&](){
        parse_in_arena(yaml, &tree);
    }, loc);
}

TEST(double_quoted, fuzz_crash_0)
{
    verify_error_is_reported("short case",
                             "&1 !kt1 \"%':\n"
                             "\n"
                             " k\": c\n"
                             "",
                             Location(3, 6));
    verify_error_is_reported("full case",
                             "&1 !kt1 \"%':\n"
                             "\n"
                             "  '.':\n"
                             "\n"
                             "  ',':\n"
                             "\n"
                             "  '':\n"
                             "\n"
                             "  '':\n"
                             "\n"
                             "\n"
                             "k\": c\n"
                             "",
                             Location(12, 5));
}


//-----------------------------------------------------------------------------

TEST(double_quoted, error_on_unmatched_quotes)
{
    verify_error_is_reported("doc", R"(")");
    verify_error_is_reported("map block", R"(foo: "'
bar: "")");
    verify_error_is_reported("seq block", R"(- "'
- "")");
    verify_error_is_reported("map flow", R"({foo: "', bar: ""})");
    verify_error_is_reported("seq flow", R"(["', ""])");
}

TEST(double_quoted, error_on_unmatched_quotes_with_escapes)
{
    verify_error_is_reported("doc", R"("\")");
    verify_error_is_reported("map block", R"(foo: "\"'
bar: "")");
    verify_error_is_reported("seq block", R"(- "\"'
- "")");
    verify_error_is_reported("map flow", R"({foo: "\"', bar: ""})");
    verify_error_is_reported("seq flow", R"(["\"', ""])");
}

TEST(double_quoted, error_on_unmatched_quotes_at_end)
{
    verify_error_is_reported("map block", R"(foo: ""
bar: "')");
    verify_error_is_reported("seq block", R"(- ""
- "')");
    verify_error_is_reported("map flow", R"({foo: "", bar: "'})");
    verify_error_is_reported("seq flow", R"(["", "'])");
}

TEST(double_quoted, error_on_unmatched_quotes_at_end_with_escapes)
{
    verify_error_is_reported("map block", R"(foo: ""
bar: "\"')");
    verify_error_is_reported("seq block", R"(- ""
- "\"')");
    verify_error_is_reported("map flow", R"({foo: "", bar: "\"'})");
    verify_error_is_reported("seq flow", R"(["", "\"'])");
}

TEST(double_quoted, error_on_unclosed_quotes)
{
    verify_error_is_reported("map block", R"(foo: ",
bar: what)");
    verify_error_is_reported("seq block", R"(- "
- what)");
    verify_error_is_reported("map flow", R"({foo: ", bar: what})");
    verify_error_is_reported("seq flow", R"([", what])");
}

TEST(double_quoted, error_on_unclosed_quotes_with_escapes)
{
    verify_error_is_reported("map block", R"(foo: "\",
bar: what)");
    verify_error_is_reported("seq block", R"(- "\"
- what)");
    verify_error_is_reported("map flow", R"({foo: "\", bar: what})");
    verify_error_is_reported("seq flow", R"(["\", what])");
}

TEST(double_quoted, error_on_unclosed_quotes_at_end)
{
    verify_error_is_reported("map block", R"(foo: what
bar: ")");
    verify_error_is_reported("seq block", R"(- what
- ")");
    verify_error_is_reported("map flow", R"({foo: what, bar: "})");
    verify_error_is_reported("seq flow", R"([what, "])");
}

TEST(double_quoted, error_on_unclosed_quotes_at_end_with_escapes)
{
    verify_error_is_reported("map block", R"(foo: what
bar: "\")");
    verify_error_is_reported("seq block", R"(- what
- "\")");
    verify_error_is_reported("map flow", R"({foo: what, bar: "\"})");
    verify_error_is_reported("seq flow", R"([what, "\"])");
}

TEST(double_quoted, error_on_bad_utf_codepoints)
{
    verify_error_is_reported("incomplete \\x 0", R"(foo: "\x")");
    verify_error_is_reported("incomplete \\x 1", R"(foo: "\x1")");
    verify_error_is_reported("bad value  \\x"  , R"(foo: "\xko")");
    verify_error_is_reported("incomplete \\u 0", R"(foo: "\u")");
    verify_error_is_reported("incomplete \\u 1", R"(foo: "\u1")");
    verify_error_is_reported("incomplete \\u 2", R"(foo: "\u12")");
    verify_error_is_reported("incomplete \\u 3", R"(foo: "\u123")");
    verify_error_is_reported("bad value  \\u"  , R"(foo: "\ukoko")");
    verify_error_is_reported("incomplete \\U 0", R"(foo: "\U")");
    verify_error_is_reported("incomplete \\U 1", R"(foo: "\U1")");
    verify_error_is_reported("incomplete \\U 2", R"(foo: "\U12")");
    verify_error_is_reported("incomplete \\U 3", R"(foo: "\U123")");
    verify_error_is_reported("incomplete \\U 4", R"(foo: "\U1234")");
    verify_error_is_reported("incomplete \\U 5", R"(foo: "\U12345")");
    verify_error_is_reported("incomplete \\U 6", R"(foo: "\U123456")");
    verify_error_is_reported("incomplete \\U 7", R"(foo: "\U1234567")");
    verify_error_is_reported("bad value  \\U"  , R"(foo: "\Ukokokoko")");
}

TEST(double_quoted, github253)
{
    {
        Tree tree;
        NodeRef root = tree.rootref();
        root.set_map();
        root["t"].set_val("t't\\nt", VAL_DQUO);
        std::string s = emitrs_yaml<std::string>(tree);
        Tree tree2 = parse_in_arena(to_csubstr(s));
        EXPECT_EQ(tree2["t"].val(), tree["t"].val());
    }
    {
        Tree tree;
        NodeRef root = tree.rootref();
        root.set_map();
        root["t"].set_val("t't\\nt", VAL_SQUO);
        std::string s = emitrs_yaml<std::string>(tree);
        Tree tree2 = parse_in_arena(to_csubstr(s));
        EXPECT_EQ(tree2["t"].val(), tree["t"].val());
    }
    {
        Tree tree;
        NodeRef root = tree.rootref();
        root.set_map();
        root["s"].set_val("t\rt", VAL_DQUO);
        std::string s = emitrs_yaml<std::string>(tree);
        EXPECT_EQ(s, "s: \"t\\rt\"\n");
        test_emit_yaml_same_ints_(tree, s);
        Tree tree2 = parse_in_arena(to_csubstr(s));
        EXPECT_EQ(tree2["s"].val(), tree["s"].val());
    }
}

namespace {
// emit a key and a value with raw in the middle, and check that raw
// is written as esc in double quotes, and that it reads back.
void test_dquo_escape_(std::string const& raw, std::string const& esc, bool check_auto_style)
{
    RYML_TRACE_FMT("esc={}", to_csubstr(esc));
    const std::string key = "k" + raw + "z";
    const std::string val = "a" + raw + "b";
    const std::string kv = "\"k" + esc + "z\": \"a" + esc + "b\"";
    auto check = [&](bool flow, bool set_style){
        Tree t;
        t.rootref().set_map(flow ? FLOW_SL : BLOCK);
        NodeRef c = t.rootref().append_child();
        c.set_key(to_csubstr(key));
        c.set_val(to_csubstr(val));
        if(set_style)
        {
            c.set_key_style(KEY_DQUO);
            c.set_val_style(VAL_DQUO);
        }
        const std::string expected = flow ? "{" + kv + "}" : kv + "\n";
        test_emit_yaml_same_ints_(t, expected);
        Tree rt = parse_in_arena(to_csubstr(emitrs_yaml<std::string>(t)));
        ASSERT_EQ(rt.rootref().num_children(), 1u);
        EXPECT_EQ(rt.rootref().first_child().key(), to_csubstr(key));
        EXPECT_EQ(rt.rootref().first_child().val(), to_csubstr(val));
    };
    check(/*flow*/false, /*set_style*/true);
    if(check_auto_style)
    {
        check(/*flow*/false, /*set_style*/false);
        check(/*flow*/true, /*set_style*/false);
    }
}
} // namespace

TEST(double_quoted, emit_nonprintable_chars)
{
    // YAML 1.2.2 section 5.1 requires the characters outside
    // c-printable to be escaped on output. TAB and LF are printable,
    // so the emitter may choose other styles for them.
    const char *c0_esc[32] = {
        "\\0",   "\\x01", "\\x02", "\\x03", "\\x04", "\\x05", "\\x06", "\\a",
        "\\b",   "\t",    "\\n",   "\\v",   "\\f",   "\\r",   "\\x0e", "\\x0f",
        "\\x10", "\\x11", "\\x12", "\\x13", "\\x14", "\\x15", "\\x16", "\\x17",
        "\\x18", "\\x19", "\\x1a", "\\e",   "\\x1c", "\\x1d", "\\x1e", "\\x1f",
    };
    for(unsigned cp = 0; cp < 32u; ++cp)
        test_dquo_escape_(std::string(1, static_cast<char>(cp)), c0_esc[cp], cp != '\t' && cp != '\n');
    // DEL, and the C1 controls except NEL
    test_dquo_escape_("\x7f", "\\x7f", true);
    static constexpr const char hex[] = "0123456789abcdef";
    for(unsigned cp = 0x80u; cp <= 0x9fu; ++cp)
    {
        if(cp == 0x85u)
            continue; // NEL is printable
        const char utf8[] = {'\xc2', static_cast<char>(cp), '\0'};
        const char esc[] = {'\\', 'x', hex[cp >> 4u], hex[cp & 0xfu], '\0'};
        test_dquo_escape_(utf8, esc, true);
    }
    // the noncharacters U+FFFE and U+FFFF
    test_dquo_escape_("\xef\xbf\xbe", "\\ufffe", true);
    test_dquo_escape_("\xef\xbf\xbf", "\\uffff", true);
    // consecutive escapes, at the start and at the end of the scalar
    {
        const char raw_[] = "\x00\x7f\xc2\x80\xef\xbf\xbe\x01";
        const csubstr raw(raw_, sizeof(raw_) - 1);
        const std::string expected = "\"\\0\\x7f\\x80\\ufffe\\x01\"\n";
        Tree t;
        t.rootref().set_val(raw);
        test_emit_yaml_same_ints_(t, expected);
        Tree rt = parse_in_arena(to_csubstr(emitrs_yaml<std::string>(t)));
        EXPECT_EQ(rt.rootref().val(), raw);
    }
    // printable characters are written as they are, also those that
    // share a lead byte with an escaped character. YAML 1.1 parsers
    // take NEL, LS and PS as line breaks, but in YAML 1.2 they are
    // printable, and a BOM is allowed inside quotes. Escaping them
    // would also make some keys longer than the 1024 characters
    // allowed for implicit keys.
    {
        const char *printable[] = {
            "\xc2\x85",         // U+0085 NEL
            "\xc2\xa0",         // U+00A0 NBSP
            "\xc2\xa9",         // U+00A9 copyright sign
            "\xe2\x80\x94",     // U+2014 em dash
            "\xe2\x80\xa8",     // U+2028 LS
            "\xe2\x80\xa9",     // U+2029 PS
            "\xef\xbb\xbf",     // U+FEFF BOM
            "\xef\xbe\xbe",     // U+FFBE halfwidth hieuh
            "\xef\xbf\xbd",     // U+FFFD replacement character
            "\xf0\x9f\x98\x80", // U+1F600
        };
        for(const char *p : printable)
        {
            const std::string s = std::string("a") + p + "b";
            RYML_TRACE_FMT("printable={}", escaped_scalar(to_csubstr(s)));
            EXPECT_TRUE(scalar_style_query_squo(to_csubstr(s)));
            Tree t;
            t.rootref().set_map(FLOW_SL);
            t.rootref()["k"].set_val(to_csubstr(s), VAL_DQUO);
            const std::string expected = "{k: \"" + s + "\"}";
            test_emit_yaml_same_ints_(t, expected);
            Tree rt = parse_in_arena(to_csubstr(emitrs_yaml<std::string>(t)));
            EXPECT_EQ(rt["k"].val(), to_csubstr(s));
        }
    }
    // invalid UTF-8 is neither validated nor repaired: as before, its
    // bytes are written as they are, and the result is not valid YAML.
    // This only checks the output when a lead byte is truncated at the
    // end or followed by an ASCII character, and that a control byte
    // after an invalid lead byte is still escaped. The truncated scalars
    // are followed in memory by the byte which would complete an escaped
    // character: it must not be read.
    {
        struct InvalidCase { csubstr raw; const char *expected; bool squo; };
        const InvalidCase cases[] = {
            {csubstr("a\xc2\x80", 2),     "\"a\xc2\"\n",           true},
            {csubstr("a\xef\xbf\xbe", 3), "\"a\xef\xbf\"\n",       true},
            {"a\xc2""b",                   "\"a\xc2""b\"\n",          true},
            {"a\xc2\x01""b",              "\"a\xc2\\x01b\"\n",     false},
            {"a\xef\xbf\x01""b",          "\"a\xef\xbf\\x01b\"\n", false},
        };
        for(InvalidCase const& ic : cases)
        {
            RYML_TRACE_FMT("expected={}", to_csubstr(ic.expected));
            EXPECT_EQ(scalar_style_query_squo(ic.raw), ic.squo);
            Tree t;
            t.rootref().set_val(ic.raw, VAL_DQUO);
            test_emit_yaml_same_ints_(t, ic.expected);
        }
    }
}

TEST(double_quoted, emit_nonprintable_chars_at_each_position)
{
    // by default, scalars of 16 bytes or more are scanned one word (8
    // or 4 bytes) at a time, and the remaining bytes one at a time. Put
    // each character at each position of scalars of up to 33 bytes, so
    // that it is also split across two words, and is in the bytes after
    // the last word.
    struct PosCase { csubstr raw; csubstr esc; bool squo; };
    const PosCase cases[] = {
        {"\x01", "\\x01", false},
        {"\x1f", "\\x1f", false},
        {"\r", "\\r", false},
        {"\x7f", "\\x7f", false},
        {"\xc2\x80", "\\x80", false},
        {"\xc2\x9f", "\\x9f", false},
        {"\xef\xbf\xbe", "\\ufffe", false},
        {"\xef\xbf\xbf", "\\uffff", false},
        {"\"", "\\\"", true},
        {"\\", "\\\\", true},
        {"\n", "\\n", true},
        {" \n", " \\n", false},
        {"\n\t", "\\n\t", false},
        {"\t", "\t", true},
        // printable characters sharing a lead byte with one of the above
        {"\xc2\x85", "\xc2\x85", true},
        {"\xc2\xa0", "\xc2\xa0", true},
        {"\xef\xbe\xbe", "\xef\xbe\xbe", true},
        {"\xef\xbf\xbd", "\xef\xbf\xbd", true},
        // the borrow of the word test may also flag the bytes next to a
        // flagged one, toward the most significant byte of the word:
        // after it in memory on little-endian machines, before it on
        // big-endian ones. These are spaces next to a C0 control, and
        // bytes which differ from the value tested for only in the
        // lowest bit
        {"\x01 ", "\\x01 ", false},
        {" \x01", " \\x01", false},
        {"\x7f~", "\\x7f~", false},
        {"~\x7f", "~\\x7f", false},
        {"\"#", "\\\"#", true},
        {"#\"", "#\\\"", true},
        {"\\]", "\\\\]", true},
        {"]\\", "]\\\\", true},
        {"\xc2\xa0\xc3\xa9", "\xc2\xa0\xc3\xa9", true},
        {"\xef\xbc\x8c\xee\x80\x80", "\xef\xbc\x8c\xee\x80\x80", true},
        // a run of them can be flagged up to the end of the word
        {"\x01       ", "\\x01       ", false},
        {"       \x01", "       \\x01", false},
        // runs which are skipped, or which flag every byte of a word
        {"\xc2\xa9\xc2\xa9\xc2\xa9\xc2\xa9\xc2\xa9", "\xc2\xa9\xc2\xa9\xc2\xa9\xc2\xa9\xc2\xa9", true},
        {"\xc2\xa9\xc2\xa9\xc2\x80", "\xc2\xa9\xc2\xa9\\x80", false},
        {"\xc2\xa9\xef\xbf\xbe", "\xc2\xa9\\ufffe", false},
        {"\"\\\"\\\"\\\"\\", "\\\"\\\\\\\"\\\\\\\"\\\\\\\"\\\\", true},
        {"\n\n\n\n\n\n\n\n\x01", "\\n\\n\\n\\n\\n\\n\\n\\n\\x01", false},
        // invalid UTF-8: a lead byte followed by another one
        {"\xc2\xc2\x80", "\xc2\\x80", false},
        {"\xc2\xef\xbf\xbe", "\xc2\\ufffe", false},
        // several characters to escape, close to each other
        {"\x01\xc2\x80\xef\xbf\xbe\"\\", "\\x01\\x80\\ufffe\\\"\\\\", false},
        {"\xef\xbf\xbe\xef\xbf\xbf", "\\ufffe\\uffff", false},
        {"\"#\\]\x7f~", "\\\"#\\\\]\\x7f~", false},
    };
    for(PosCase const& pc : cases)
    {
        for(size_t len = pc.raw.len; len <= 33u; ++len)
        {
            for(size_t pos = 0; pos + pc.raw.len <= len; ++pos)
            {
                const size_t after = len - pos - pc.raw.len;
                std::string raw(pos, 'a');
                raw.append(pc.raw.str, pc.raw.len);
                raw.append(after, 'b');
                std::string expected = "\"" + std::string(pos, 'a');
                expected.append(pc.esc.str, pc.esc.len);
                expected += std::string(after, 'b') + "\"\n";
                RYML_TRACE_FMT("raw={} len={} pos={}", escaped_scalar(pc.raw), len, pos);
                EXPECT_EQ(scalar_style_query_squo(to_csubstr(raw)), pc.squo);
                Tree t;
                t.rootref().set_val(to_csubstr(raw), VAL_DQUO);
                test_emit_yaml_same_ints_(t, expected);
                if(testing::Test::HasFailure())
                    return;
            }
        }
    }
    // a lead byte truncated at the end of the scalar, in the bytes after
    // the last word or at the end of it. The scalar is followed in
    // memory by the byte which would complete an escaped character: it
    // must not be read.
    for(csubstr full : {csubstr("\xc2\x80"), csubstr("\xef\xbf\xbe")})
    {
        for(size_t len = full.len - 1u; len <= 33u; ++len)
        {
            std::string buf(len - (full.len - 1u), 'a');
            buf.append(full.str, full.len);
            const csubstr raw = to_csubstr(buf).first(len);
            RYML_TRACE_FMT("raw={}", escaped_scalar(raw));
            EXPECT_TRUE(scalar_style_query_squo(raw));
            Tree t;
            t.rootref().set_val(raw, VAL_DQUO);
            test_emit_yaml_same_ints_(t, "\"" + std::string(raw.str, raw.len) + "\"\n");
            if(testing::Test::HasFailure())
                return;
        }
    }
}

} // namespace yml
} // namespace c4

C4_SUPPRESS_WARNING_GCC_CLANG_POP
