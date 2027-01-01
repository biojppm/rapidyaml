#ifndef RYML_SINGLE_HEADER
#include "c4/yml/std/std.hpp"
#include "c4/yml/parse.hpp"
#include "c4/yml/emit.hpp"
#include <c4/format.hpp>
#include <c4/yml/detail/checks.hpp>
#include <c4/yml/detail/print.hpp>
#include <c4/yml/detail/dbgprint.hpp>
#include <c4/yml/escape_scalar.hpp>
#include <c4/yml/extra/ievt/ievt_event.hpp>
#endif
#include "./test_lib/test_helpers_tree.hpp"
#include "./test_lib/test_helpers_ints.hpp"
#include "./test_lib/callbacks_tester.hpp"

RYML_DEFINE_TEST_MAIN()

C4_SUPPRESS_WARNING_PUSH
C4_SUPPRESS_WARNING_MSVC(4996) // deprecated
C4_SUPPRESS_WARNING_GCC_CLANG("-Wold-style-cast")
C4_SUPPRESS_WARNING_GCC_CLANG("-Wdeprecated-declarations")
#if defined(__clang__) && (__clang_major__ >= 13)
C4_SUPPRESS_WARNING_CLANG("-Wreserved-identifier")
#endif
// NOLINTBEGIN(*-signed-bitwise)

namespace c4 {
namespace yml {

namespace {
struct scalar_style_spec
{
    csubstr scalar;
    NodeType style_initial;
    NodeType style_block;
    NodeType style_flow;
    NodeType style_json;
    int elm;
    int line;
    int entry;
    char namebuf[32]; // don't use this type as a std::string; gtest causes uninitialized access in valgrind
    scalar_style_spec(csubstr scalar_, NodeType initial_, NodeType block_, NodeType flow_, NodeType json_, int elm_, int line_, int entry_)
        : scalar(scalar_)
        , style_initial(initial_)
        , style_block(block_)
        , style_flow(flow_)
        , style_json(json_)
        , elm(elm_)
        , line(line_)
        , entry(entry_)
        , namebuf()
    {
        size_t len = c4::format(namebuf, "elm{}__line{}__entry{}", fmt::zpad(elm_, 3), fmt::zpad(line_, 3), entry_);
        RYML_CHECK_BASIC_(len < sizeof(namebuf));
    }
};
template<class T>
std::string namefor(testing::TestParamInfo<T> const& pinfo)
{
    return std::string(pinfo.param.namebuf);
}


csubstr mknullstr() { csubstr s; s.str = nullptr; s.len = 0; return s; }
const csubstr zerolen("", size_t(0));

const NodeType P = SCALAR_PLAIN;
const NodeType S = SCALAR_SQUO;
const NodeType D = SCALAR_DQUO;
const NodeType L = SCALAR_LITERAL;
const NodeType F = SCALAR_FOLDED;
int elmcount = 0;
int entrycount = 0;

const scalar_style_spec scalars[] = {
    #define _(block, flow, json, s) _i(NOTYPE, block, flow, json, s)
    #define __(block, flow, json, s) __i(NOTYPE, block, flow, json, s)
    #define ___(block, flow, json, s) ___i(NOTYPE, block, flow, json, s)
    #define _i(init, block, flow, json, s)   scalar_style_spec{csubstr(s), init, block, flow, json, elmcount++, __LINE__, entrycount++}
    #define __i(init, block, flow, json, s)  scalar_style_spec{csubstr(s), init, block, flow, json, elmcount++, __LINE__, (entrycount = 0, entrycount++)}
    #define ___i(init, block, flow, json, s) scalar_style_spec{        s , init, block, flow, json, elmcount++, __LINE__, entrycount++}
    // special
    ___(P, P, D, mknullstr()),
    ___(S, S, D, zerolen),
    // regular scalar
    __(P, P, D, "foo"),
    __(P, P, D, "foo"),
    __(P, P, D, "bar"),
    __(P, P, D, "foo space"),
    __(P, P, D, "bar space"),
    // whitespace
    __(S, S, D, " "),
    __(S, S, D, "\t"),
    __(S, S, D, "\n"),
    // whitespace next to a newline would be folded away
    __(D, D, D, "a\n b"), _(D, D, D, "a\n\tb"), _(D, D, D, "a\n\n b"),
    __(D, D, D, "a \nb"), _(D, D, D, "a\t\nb"), _(D, D, D, "a \n"),
    __(D, D, D, ">a\n b"), _(D, D, D, "- a\n b"), _(D, D, D, "#a \nb"),
    // a raw CR is a line break, which is normalized away when parsing
    __(D, D, D, "\r"), _(D, D, D, "\ra"), _(D, D, D, "a\rb"), _(D, D, D, "a\r\nb"), _(D, D, D, "a\r"),
    // characters outside the YAML printable set can only be written as
    // escape sequences, in double quotes
    ___(D, D, D, csubstr("a\0b", 3)),
    __(D, D, D, "a\x01""b"), _(D, D, D, "a\a""b"), _(D, D, D, "a\b""b"), _(D, D, D, "a\v""b"),
    __(D, D, D, "a\f""b"), _(D, D, D, "a\x1b""b"), _(D, D, D, "a\x1f""b"), _(D, D, D, "a\x7f""b"),
    __(D, D, D, "a\xc2\x80""b"), _(D, D, D, "a\xc2\x9f""b"),
    __(D, D, D, "a\xef\xbf\xbe""b"), _(D, D, D, "a\xef\xbf\xbf""b"),
    // printable characters, also those sharing a lead byte with the ones above
    __(P, P, D, "a\tb"), _(P, P, D, "a\xc2\x85""b"), _(P, P, D, "a\xc2\xa0""b"),
    __(P, P, D, "a\xe2\x80\xa8""b"), _(P, P, D, "a\xef\xbf\xbd""b"),
    // a leading BOM is read as an encoding mark unless quoted
    __(S, S, D, "\xef\xbb\xbf""a"), _(P, P, D, "a\xef\xbb\xbf"), _(P, P, D, "\xef\xbf\xbd""a"),
    __i(S, S, S, D, "\xef\xbb\xbf""a"), _i(D, S, S, D, "\xef\xbb\xbf""a"),
    // numbers
    __(P, P, P, "0"), _(P, P, D, "00"), _(P, P, D, "000"),
    __(P, P, P, "1"), _(P, P, D, "01"), _(P, P, D, "001"),
    __(P, P, P, "10"), _(P, P, D, "010"), _(P, P, D, "0010"),
    __(P, P, P, "0.1"), _(P, P, P, "-0.1"), _(P, P, D, "+0.1"),
    __(P, P, P, ".1"), _(P, P, P, "-.1"), _(P, P, D, "+.1"),
    __(P, P, D, "01"),  _(P, P, D, "0x1"), _(P, P, D, "0o1"), _(P, P, D, "0b1"), _(P, P, D, "0x1"), _(P, P, D, "0o1"), _(P, P, D, "0b1"),
    __(P, P, D, "01"),  _(P, P, D, "0X1"), _(P, P, D, "0O1"), _(P, P, D, "0B1"), _(P, P, D, "0X1"), _(P, P, D, "0O1"), _(P, P, D, "0B1"),
    __(P, P, D, "-01"), _(P, P, D, "-0x1"), _(P, P, D, "-0o1"), _(P, P, D, "-0b1"), _(P, P, D, "-0x1"), _(P, P, D, "-0o1"), _(P, P, D, "-0b1"),
    __(P, P, D, "-01"), _(P, P, D, "-0X1"), _(P, P, D, "-0O1"), _(P, P, D, "-0B1"), _(P, P, D, "-0X1"), _(P, P, D, "-0O1"), _(P, P, D, "-0B1"),
    __(P, P, D, "+01"), _(P, P, D, "+0x1"), _(P, P, D, "+0o1"), _(P, P, D, "+0b1"), _(P, P, D, "+0x1"), _(P, P, D, "+0o1"), _(P, P, D, "+0b1"),
    __(P, P, D, "+01"), _(P, P, D, "+0X1"), _(P, P, D, "+0O1"), _(P, P, D, "+0B1"), _(P, P, D, "+0X1"), _(P, P, D, "+0O1"), _(P, P, D, "+0B1"),
    __(P, P, P, "2.35e-10"),
    __(P, P, P, "-2.35e-10"),
    __(P, P, D, "+2.35e-10"),
    __(P, P, P, "0.034"),
    __(P, P, P, "0.034"),
    __(P, P, P, "-0.034"),
    __(P, P, P, "-0.034"),
    __(P, P, D, "+0.034"),
    __(P, P, D, "+0.034"),
    __(P, P, D, ".034x"),
    __(P, P, P, "-.0123"),
    __(P, P, D, "+.0123"),
    __(P, P, D, "-.034x"),
    __(P, P, D, "+.034x"),
    // inf
    __(P, P, P, ".inf"), _(P, P, P, ".INF"), _(P, P, P, ".Inf"),
    __(P, P, P, "-.inf"), _(P, P, P, "-.INF"), _(P, P, P, "-.Inf"),
    __(P, P, P, "+.inf"), _(P, P, P, "+.INF"), _(P, P, P, "+.Inf"),
    __(P, P, D, ".infnot"), _(P, P, D, ".INFnot"), _(P, P, D, ".Infnot"),
    __(P, P, D, "-.infnot"), _(P, P, D, "-.INFnot"), _(P, P, D, "-.Infnot"),
    __(P, P, D, "+.infnot"), _(P, P, D, "+.INFnot"), _(P, P, D, "+.Infnot"),
    __(P, P, D, ".notinf"), _(P, P, D, ".NOTINF"), _(P, P, D, ".NotInf"),
    __(P, P, D, "-.notinf"), _(P, P, D, "-.NOTINF"), _(P, P, D, "-.NotInf"),
    __(P, P, D, "+.notinf"), _(P, P, D, "+.NOTINF"), _(P, P, D, "+.NotInf"),
    __(P, P, D, ".not"), _(P, P, D, ".NOT"), _(P, P, D, ".Not"),
    __(P, P, D, ".oot"), _(P, P, D, ".OOT"), _(P, P, D, ".Oot"),
    // nan
    __(P, P, P, ".nan"), _(P, P, P, ".NAN"), _(P, P, P, ".Nan"), _(P, P, P, ".NaN"),
    __(P, P, D, "-.nan"), _(P, P, D, "-.NAN"), _(P, P, D, "-.Nan"), _(P, P, D, "-.NaN"),
    __(P, P, D, "+.nan"), _(P, P, D, "+.NAN"), _(P, P, D, "+.Nan"), _(P, P, D, "+.NaN"),
    __(P, P, D, ".nannot"), _(P, P, D, ".NANnot"), _(P, P, D, ".Nannot"),
    __(P, P, D, ".notnan"), _(P, P, D, ".NOTNAN"), _(P, P, D, ".NotNan"), _(P, P, D, ".NoTNaN"),
    __(P, P, D, "-.notnan"), _(P, P, D, "-.NOTNAN"), _(P, P, D, "-.NotNan"), _(P, P, D, "-.NoTNaN"),
    __(P, P, D, "+.notnan"), _(P, P, D, "+.NOTNAN"), _(P, P, D, "+.NotNan"), _(P, P, D, "+.NoTNaN"),
    // bool
    __(P, P, P, "true"),
    __(P, P, P, "false"),
    __(P, P, D, "True"),
    __(P, P, D, "False"),
    // dubious
    __(P, P, D, "+.notinf"), _(S, S, D, "+.:"),
    __(P, P, D, "-.notinf"), _(S, S, D, "-:"),
    __(S, S, D, ":"), _(S, S, D, ": "), _(S, S, D, ":\t"), _(S, S, D, ":\n"), _(S, S, D, ":\na"), _(S, S, D, ":\n\na"), _(D, D, D, ":\r\n"),
    __(S, S, D, "-"), _(S, S, D, "- "), _(S, S, D, "-\t"), _(S, S, D, "-\n"), _(S, S, D, "-\na"), _(S, S, D, "-\n\na"), _(D, D, D, "-\r\n"),
    __(S, S, D, "?"), _(S, S, D, "? "), _(S, S, D, "?\t"), _(S, S, D, "?\n"), _(S, S, D, "?\na"), _(S, S, D, "?\n\na"), _(D, D, D, "?\r\n"),
    __(P, P, D, ":a"), _(P, P, D, ":ab"), _(P, P, D, ":a b"), _(P, P, D, ":a\tb"),
    __(P, P, D, "-a"), _(P, P, D, "-ab"), _(P, P, D, "-a b"), _(P, P, D, "-a\tb"),
    __(P, P, D, "?a"), _(P, P, D, "?ab"), _(P, P, D, "?a b"), _(P, P, D, "?a\tb"),
    __(P, S, D, ":a,"), _(P, S, D, ":ab,"), _(P, S, D, ":a\tb,"),
    __(P, S, D, "-a,"), _(P, S, D, "-ab,"), _(P, S, D, "-a\tb,"),
    __(P, S, D, "?a,"), _(P, S, D, "?ab,"), _(P, S, D, "?a\tb,"),
    __(P, S, D, "b[c]d"), _(P, S, D, "b{c}d"), _(P, S, D, "b,c,d"),
    __(P, S, D, "(0,1)"), _(P, S, D, "-0,1"),
    __(S, S, D, "::"), _(S, S, D, ":: "), _(S, S, D, "::\t"),
    __(P, P, D, "--"), _(S, S, D, "-- "), _(S, S, D, "--\t"),
    __(P, P, D, "??"), _(S, S, D, "?? "), _(S, S, D, "??\t"),
    // tags
    __(S, S, D, "!!str"),
    __(S, S, D, "!str"),
    __(S, S, D, "!<!foo>"),
    __(P, P, D, "<!foo>"),
    __(P, P, D, "<!foo> scalar"),
    // anchors
    __(S, S, D, "&notanchor"),
    // invalid characters at beginning
    __(S, S, D, "%invalidplain"), _(P, P, D, "but%validplain"),
    __(S, S, D, "`invalidplain"), _(P, P, D, "but`validplain"),
    __(S, S, D, "@invalidplain"), _(P, P, D, "but@validplain"),
    __(S, S, D, "#invalidplain"), _(P, P, D, "but#validplain"),
    __(S, S, D, ",invalidplain"), _(P, S, D, "but,validplain"),
    __(S, S, D, "- invalidplain"), _(P, P, D, "but- validplain"    ), _(P, P, D, "and -validplain"),
    /*                          */__(P, P, D, "but-\nvalidplain"   ), _(P, P, D, "and\n-validplain"),
    __(S, S, D, ": invalidplain"), _(S, S, D, "also: invalidplain" ), _(P, P, D, "while :validplain"),
    /*                          */__(S, S, D, "also:\ninvalidplain"), _(P, P, D, "while\n:validplain"),
    __(S, S, D, "? invalidplain"), _(P, P, D, "but? validplain"    ), _(P, P, D, "also ?validplain"),
    /*                          */__(P, P, D, "but?\nvalidplain"   ), _(P, P, D, "also\n?validplain"),
    __(S, S, D, "# invalidplain"), _(P, P, D, "but# validplain"    ), _(S, S, D, "while #invalidplain"),
    /*                          */__(P, P, D, "but#\nvalidplain"   ), _(S, S, D, "while\n#invalidplain"),
    //
    // fixed styles (set initially) -----------------------------------------------------------
    //
    // these cases were copied over from the filter tests, and should
    // be able to round-trip both with the style_initial, and without
    // it, like the cases above.
    //
    // fixed dquoted:
    __i(S, S, S, D, ""),
    __i(S, S, S, D, " "),
    __i(S, S, S, D, "  "),
    __i(S, S, S, D, "   "),
    __i(S, S, S, D, "    "),
    __i(S, S, S, D, "'foo'"), // scalar contains the single quotes
    __i(S, P, P, D, "foo"),
    __i(S, P, P, D, "quoted string"),
    __i(S, P, P, D, "quoted\nstring"),
    __i(S, P, P, D, "quoted\n\nstring"),
    __i(S, P, P, D, "quoted\n\n\nstring"),
    __i(S, S, S, D, "\"Howdy!\" he cried."),
    __i(S, S, S, D, " # Not a 'comment'."),
    __i(S, S, S, D, "|\\-*-/|"),
    __i(S, D, D, D, "\t\ndetected\n"),
    __i(S, S, S, D, " 1st non-empty\n2nd non-empty 3rd non-empty "),
    __i(S, S, S, D, " 1st non-empty\n2nd non-empty 3rd non-empty "),
    __i(S, S, S, D, " 1st non-empty\n2nd non-empty 3rd non-empty "),
    __i(S, P, S, D, "Several lines of text, containing 'single quotes' and \"double quotes\". Escapes (like \\n) don't do anything.\nNewlines can be added by leaving a blank line. Leading whitespace on lines is ignored."),
    __i(S, P, P, D, "Some text 'with single quotes' \"and double quotes\"."),
    __i(S, P, P, D, "Some text with escapes \\n \\r \\t"),
    __i(S, S, S, D, "'"),
    __i(S, S, S, D, "''"),
    __i(S, S, S, D, "'''"),
    __i(S, S, S, D, "''''"),
    __i(S, S, S, D, "'''''"),
    __i(S, S, S, D, "''''''"),
    __i(S, S, S, D,  "a aaaa "),
    __i(S, S, S, D,  "a aaaa  "),
    __i(S, S, S, D,  "a aaaa   "),
    __i(S, S, S, D,  "a aaaa    "),
    __i(S, S, S, D,  "a aaaa     "),
    __i(S, S, S, D,  " a aaaa"),
    __i(S, S, S, D,  "  a aaaa"),
    __i(S, S, S, D,  "   a aaaa"),
    __i(S, S, S, D,  "    a aaaa"),
    __i(S, S, S, D,  "     a aaaa"),
    __i(S, S, S, D,  " a aaaa "),
    __i(S, S, S, D,  "  a aaaa  "),
    __i(S, S, S, D,  "   a aaaa   "),
    __i(S, S, S, D,  "    a aaaa    "),
    __i(S, S, S, D,  "     a aaaa     "),
    __i(S, P, P, D, "x\\ny:z\\tx $%^&*()x"),
    __i(S, S, S, D,  " ---"),
    __i(S, S, S, D,  " ..."),
    __i(S, S, S, D,  " --- "),
    __i(S, S, S, D,  " ... "),
    __i(S, S, S, D,  "  ---  "),
    __i(S, S, S, D,  "  ...  "),
    __i(S, S, S, D,  " --- "),
    __i(S, S, S, D,  " ... "),
    __i(S, S, S, D,  "0123456789012345678901234567890123456789\n"
                     "large scalar (to use SWAR): now quote' and newl\n"
                     "and multiple''\n\n\n''aa\n\naa\n\naa\n\ninterleaved\n"
                     "and also at the end\n\n\n\n''''\n"),
    __i(S, S, S, D,  "0123456789012345678901234567890123456789\n"
                     "large scalar (to use SWAR): now quote' and newl\n"
                     "and multiple''\n\n\n''aa\n\naa\n\naa\n\ninterleaved\n"
                     "and also at the end''''\n\n\n"),
    //
    // fixed dquoted:
    __i(D, P, P, D, "1 leading \ttab"),
    __i(D, P, P, D, "4 leading \t  tab"),
    __i(D, P, P, D, "Empty line\nas a line feed"),
    __i(D, P, P, D, "foo\nbar:baz\tx \\$%^&*()x"),
    __i(D, S, S, D, ""),
    __i(D, P, P, D, "\\"),
    __i(D, P, P, D, "\\\\"),
    __i(D, S, S, D, "\t"),
    __i(D, S, S, D, " "),
    __i(D, S, S, D, "\\ "),
    __i(D, S, S, D, "\""),
    __i(D, S, S, D, "\"\""),
    __i(D, S, S, D, "\n"),
    __i(D, D, D, D, "\r"),
    __i(D, S, S, D, "\t"),
    __i(D, D, D, D, "\0"),
    __i(D, D, D, D, "\b"),
    __i(D, D, D, D, "\f"),
    __i(D, D, D, D, "\a"),
    __i(D, D, D, D, "\v"),
    __i(D, D, D, D, "\x1b"),
    __i(D, P, P, D, "ä"),
    __i(D, P, P, D, "×"),
    __i(D, P, P, D, "©"),
    __i(D, P, P, D, "µ"),
    __i(D, P, P, D, "÷"),
    __i(D, P, P, D, "☺"),
    __i(D, P, P, D, "✅"),
    __i(D, P, P, D, "✅✅"),
    __i(D, P, P, D, "✅✅✅"),
    __i(D, P, P, D, "✅✅✅✅"),
    __i(D, P, P, D, "𝄞"),
    __i(D, P, P, D, "𝄞𝄞"),
    __i(D, P, P, D, "𝄞𝄞𝄞"),
    __i(D, P, P, D, "𝄞𝄞𝄞𝄞"),
    __i(D, P, P, D, "☺✅𝄞"),
    __i(D, D, D, D, "\b1998\t1999\t2000\n"),
    __i(D, D, D, D, "\r\n is \r\n"),
    __i(D, S, S, D, " foo\nbar\nbaz "),
    __i(D, S, S, D, " 1st non-empty\n2nd non-empty 3rd non-empty "),
    __i(D, S, S, D, "  "),
    __i(D, D, D, D, "\r\r"),
    __i(D, S, S, D, "\n\n"),
    __i(D, P, S, D, "folded to a space,\nto a line feed, or \t \tnon-content"),
    __i(D, D, D, D, "\t\ndetected\n"),
    __i(D, S, S, D, "This is a key\nthat has multiple lines\n"),
    __i(D, S, S, D, " ---"),
    __i(D, S, S, D, " ..."),
    __i(D, S, S, D, " --- "),
    __i(D, S, S, D, " ... "),
    __i(D, S, S, D, "  ---  "),
    __i(D, S, S, D, "  ...  "),
    //
    // folded + literal :
    __i(F, D, D, D, "a\n b\nc\n d")   , _i(L, D, D, D, "a\n b\nc\n d"),
    __i(F, D, D, D, "a\n b\nc\n d\n") , _i(L, D, D, D, "a\n b\nc\n d\n"),
    __i(F, D, D, D, "a\n b\n\nc\n d") , _i(L, D, D, D, "a\n b\n\nc\n d"),
    __i(F, D, D, D, "a\n\tb\nc\n\td") , _i(L, D, D, D, "a\n\tb\nc\n\td"),
    __i(F, D, D, D, "a\n b\n\tb\n c") , _i(L, D, D, D, "a\n b\n\tb\n c"),
    __i(F, D, D, D, " a\n\n b")       , _i(L, D, D, D, " a\n\n b"),
    __i(F, D, D, D, " a\n\n b\n")     , _i(L, D, D, D, " a\n\n b\n"),
    __i(F, S, S, D, " b\n\n\na")      , _i(L, S, S, D, " b\n\n\na"),
    __i(F, S, S, D, " b\n\n\na\n")    , _i(L, S, S, D, " b\n\n\na\n"),
    __i(F, D, D, D, "\n b\na\n b")    , _i(L, D, D, D, "\n b\na\n b"),
    __i(F, D, D, D, "\n\n\tb\n b")    , _i(L, D, D, D, "\n\n\tb\n b"),
    __i(F, D, D, D, "a\n \nb")        , _i(L, D, D, D, "a\n \nb"),
    __i(F, D, D, D, "a\n b\n\n c\n\n"), _i(L, D, D, D, "a\n b\n\n c\n\n"),
    __i(F, D, D, D, "\n\nliteral\n \n\ntext\n"), _i(L, D, D, D, "\n\nliteral\n \n\ntext\n"),
    __i(F, S, S, D, "\n\n# child1\n") , _i(L, S, S, D, "\n\n# child1\n"),
    __i(F, S, S, D, "Sammy Sosa completed another fine season with great stats.\n"
                    "63 Home Runs 0.288 Batting Average\n"
                    "What a year!\n"),
    __i(F, D, D, D, "Sammy Sosa completed another fine season with great stats.\n"
                    "  63 Home Runs\n"
                    "  0.288 Batting Average\n"
                    "What a year!\n"),
    __i(F, D, D, D, "Sammy Sosa completed another fine season with great stats.\n"
                    "\n"
                    "  63 Home Runs\n"
                    "  0.288 Batting Average\n"
                    "\n"
                    "What a year!\n"),
    __i(F, D, D, D, "Sammy Sosa completed another fine season with great stats.\n"
                    "\n"
                    "\n"
                    "  63 Home Runs\n"
                    "  0.288 Batting Average\n"
                    "\n"
                    "\n"
                    "What a year!\n"),
    __i(F, D, D, D, "Sammy Sosa completed another fine season with great stats.\n"
                    "\n"
                    "\n"
                    "\n"
                    "  63 Home Runs\n"
                    "  0.288 Batting Average\n"
                    "\n"
                    "\n"
                    "\n"
                    "What a year!\n"),
    // multiline
    __i(P, P, P, D, "key 1 key 2"),
    __i(S, P, P, D, "key 1 key 2"),
    __i(D, P, P, D, "key 1 key 2"),
    __i(P, P, P, D, "key 1  key 2"),
    __i(S, P, P, D, "key 1  key 2"),
    __i(D, P, P, D, "key 1  key 2"),
    __i(P, P, P, D, "key 1\nkey 2"),
    __i(S, P, P, D, "key 1\nkey 2"),
    __i(D, P, P, D, "key 1\nkey 2"),
    //__i(P, S, S, D, "\nkey 1\nkey 2\n"), // cannot roundtrip as plain!
    __i(S, S, S, D, "\nkey 1\nkey 2\n"),
    __i(D, S, S, D, "\nkey 1\nkey 2\n"),
    //__i(P, S, S, D, "'key 1  key 2'"), // cannot roundtrip as plain!
    __i(S, S, S, D, "'key 1  key 2'"),
    __i(D, S, S, D, "'key 1  key 2'"),
    //__i(P, S, S, D, "\"key 1  key 2\""), // cannot roundtrip as plain!
    __i(S, S, S, D, "\"key 1  key 2\""),
    __i(D, S, S, D, "\"key 1  key 2\""),
    //__i(P, D, D, D, "key 1\n  key 2"), // cannot roundtrip as plain!
    //__i(S, D, D, D, "key 1\n  key 2"), // cannot roundtrip as squot!
    __i(D, D, D, D, "key 1\n  key 2"),
    //__i(P, D, D, D, "'key 1\n  key 2'"), // cannot roundtrip as plain!
    //__i(S, D, D, D, "'key 1\n  key 2'"), // cannot roundtrip as squot!
    __i(D, D, D, D, "'key 1\n  key 2'"),
    //__i(P, D, D, D, "\"key 1\n  key 2\""), // cannot roundtrip as plain!
    //__i(S, D, D, D, "\"key 1\n  key 2\""), // cannot roundtrip as squot!
    __i(D, D, D, D, "\"key 1\n  key 2\""),
    //__i(P, D, D, D, "key 1\n\n  key 2"), // cannot roundtrip as plain!
    //__i(S, D, D, D, "key 1\n\n  key 2"), // cannot roundtrip as squot!
    __i(D, D, D, D, "key 1\n\n  key 2"),
    //__i(P, D, D, D, "'key 1\n\n  key 2'"), // cannot roundtrip as plain!
    //__i(S, D, D, D, "'key 1\n\n  key 2'"), // cannot roundtrip as squot!
    __i(D, D, D, D, "'key 1\n\n  key 2'"),
    //__i(P, D, D, D, "\"key 1\n\n  key 2\""), // cannot roundtrip as plain!
    //__i(S, D, D, D, "\"key 1\n\n  key 2\""), // cannot roundtrip as squot!
    __i(D, D, D, D, "\"key 1\n\n  key 2\""),
};


struct TestScalarStyle : public testing::TestWithParam<scalar_style_spec> {};

INSTANTIATE_TEST_SUITE_P(_, TestScalarStyle, testing::ValuesIn(scalars), namefor<scalar_style_spec>);


struct showtype_ { NodeType ty; };
showtype_ showtype(NodeType ty) { return {ty}; }
size_t to_chars(substr buf, showtype_ s)
{
    size_t pos = s.ty.type_str(buf);
    buf = buf.sub(pos < buf.len ? pos : buf.len);
    pos += format(buf, "({})", s.ty.m_bits);
    return pos;
}

const csubstr plain_flow_invalid_at_beginning[] = {
    csubstr(" "), csubstr("\t"), csubstr("\r"), csubstr("\n"),
    csubstr("!"), csubstr("&"), csubstr("*"), csubstr(","),
    csubstr("\""), csubstr("'"), csubstr("{"), csubstr("}"),
};
const csubstr plain_flow_invalid_in_bulk[] = {
    csubstr(": "), csubstr(":\t"), csubstr(":\n"), csubstr(":\r"),
    csubstr(" #"), csubstr("\t#"), csubstr("\n#"), csubstr("\r#"),
    csubstr("\r\n:"), csubstr("#\r"),
    csubstr(","), csubstr("{"), csubstr("}"), csubstr("["), csubstr("]"),
};
const csubstr plain_flow_valid_in_bulk[] = {
    csubstr(" :"), csubstr("\t:"), csubstr("\n:"),
    csubstr("# "), csubstr("#\t"), csubstr("#\n"),
};
const csubstr plain_flow_invalid_at_end[] = {
    csubstr(" "), csubstr("\t"), csubstr("\r\n"), csubstr("\n"),
    csubstr(","), csubstr("{"), csubstr("}"), csubstr("["), csubstr("]"),
    csubstr("# "), csubstr("#\t"), csubstr("#"),
    csubstr(": "), csubstr(":\t"), csubstr(":"),
};

const csubstr plain_block_invalid_at_beginning[] = {
    csubstr(" "), csubstr("\t"), csubstr("\r"), csubstr("\n"),
    csubstr("!"), csubstr("&"), csubstr("*"), csubstr(","),
    csubstr("\""), csubstr("'"), csubstr("{"), csubstr("}"),
};
const csubstr plain_block_invalid_in_bulk[] = {
    csubstr(": "), csubstr(":\t"), csubstr(":\n"), csubstr(":\r"),
    csubstr(" #"), csubstr("\t#"), csubstr("\n#"), csubstr("\r#"),
    csubstr("\r:"), csubstr("#\r"),
};
const csubstr plain_block_valid_in_bulk[] = {
    csubstr(" :"), csubstr("\t:"), csubstr("\n:"),
    csubstr("# "), csubstr("#\t"), csubstr("#\n"),
};
const csubstr plain_block_invalid_at_end[] = {
    csubstr(" "), csubstr("\t"), csubstr("\r"), csubstr("\n"),
    csubstr("# "), csubstr("#\t"), csubstr("#"),
    csubstr(": "), csubstr(":\t"), csubstr(":"),
};


using ScalarBuildFn = bool (*)(std::string *buf, csubstr str, csubstr scalar, bool expect_valid);

bool make_case_at_beginning(std::string *buf, csubstr str, csubstr scalar, bool expect_valid)
{
    (void)expect_valid;
    catrs(buf, str, scalar);
    return true;
}

bool make_case_in_bulk(std::string *buf, csubstr str, csubstr scalar, bool expect_valid)
{
    (void)expect_valid;
    catrs(buf, scalar, str, scalar);
    return true;
}

bool make_case_at_end(std::string *buf, csubstr str, csubstr scalar, bool expect_valid)
{
    (void)expect_valid;
    catrs(buf, scalar, str);
    return true;
}


#define SHOWPARAM(p, fmt, ...)                                      \
    RYML_TRACE_FMT("test\n"                                         \
                   "{}:{}: scalar=[{}]~~~{}~~~\n"                   \
                   "{}:{}: " fmt,                                   \
                   to_csubstr(__FILE__), (p).line,                  \
                   (p).scalar.len, escaped_scalar((p).scalar),      \
                   to_csubstr(__FILE__), (p).line, __VA_ARGS__)

void test_plain_valid(scalar_style_spec const& p, bool flow, cspan<csubstr> cases, bool expected, ScalarBuildFn fn)
{
    if(p.style_flow != P || !p.scalar.len || p.scalar.first_not_of(" \n\t\r") == npos)
        return;
    SHOWPARAM(p, "expected_flow={}", showtype(p.style_flow.m_bits));
    std::string buf;
    size_t i = 0;
    for(csubstr c : cases)
    {
        if(!fn(&buf, c, p.scalar, expected))
            continue;
        csubstr str = to_csubstr(buf);
        bool ok = (expected == flow ? scalar_style_query_plain_flow(str)
                   : scalar_style_query_plain_block(str));
        ok = ok && (expected == scalar_style_query_plain(str, flow));
        if(ok)
            continue;
        RYML_TRACE_FMT("case[{}/{}]='{}' scalar='{}' str='{}'", i++, cases.size(), escaped_scalar(c), escaped_scalar(p.scalar), escaped_scalar(str));
        if(flow)
        {
            EXPECT_EQ(scalar_style_query_plain_flow(str), expected);
            EXPECT_EQ(scalar_style_query_plain_flow(str),
                      scalar_style_query_plain(str, flow));
        }
        else
        {
            EXPECT_EQ(scalar_style_query_plain_block(str), expected);
            EXPECT_EQ(scalar_style_query_plain_block(str),
                      scalar_style_query_plain(str, !flow));
        }
        break;
    }
}

void compare_scalar(csubstr expected, csubstr actual)
{
    if(expected != actual)
    {
        RYML_TRACE_FMT("actual  ={}", escaped_scalar(actual));
        RYML_TRACE_FMT("expected={}", escaped_scalar(expected));
        EXPECT_EQ(expected, actual);
    }
}

using namespace extra;
ievt::evt_bits to_ievt(NodeType ty)
{
    if(ty == P || (ty & (KEY_PLAIN|VAL_PLAIN)))
        return ievt::PLAI;
    else if(ty == D || (ty & (KEY_DQUO|VAL_DQUO)))
        return ievt::DQUO;
    else if(ty == S || (ty & (KEY_SQUO|VAL_SQUO)))
        return ievt::SQUO;
    else if(ty == L || (ty & (KEY_LITERAL|VAL_LITERAL)))
        return ievt::LITL;
    else if(ty == F || (ty & (KEY_FOLDED|VAL_FOLDED)))
        return ievt::FOLD;
    RYML_ERR_BASIC_("unknown type");
}


using pfn_ints_check = std::function<void(ievt::TestBuffers const&)>;
void test_ints_roundtrip(txtbuf const& emitted, pfn_ints_check const& check)
{
    SCOPED_TRACE("ints");
    txtbuf orig_buf = emitted;
    ievt::TestBuffers orig = {};
    parse_ints(orig_buf, &orig);
    SCOPED_CALL(orig.test_invariants, ());
    SCOPED_CALL(check, (orig));
    if(testing::Test::HasFailure())
    {
        printf("emitted=~~~\n%s\n~~~\n", catrs<txtbuf>(escaped_scalar(emitted)).c_str());
        orig.print();
        return;
    }
    const txtbuf roundtrip_buf = orig.emitrs_yaml<txtbuf>();
    txtbuf roundtrip_parsed = roundtrip_buf;
    ievt::TestBuffers roundtrip;
    parse_ints(roundtrip_parsed, &roundtrip);
    SCOPED_CALL(roundtrip.test_invariants, ());
    SCOPED_CALL(check, (roundtrip));
    SCOPED_CALL(roundtrip.test_compare, (orig));
    if(testing::Test::HasFailure())
    {
        printf("emitted=~~~\n%s\n~~~\n", catrs<txtbuf>(escaped_scalar(emitted)).c_str());
        orig.print();
        printf("roundtrip=~~~\n%s\n~~~\n", roundtrip_buf.c_str());
        roundtrip.print();
        return;
    }
}

void test_scalar_roundtrip_as_root_(scalar_style_spec const& p, NodeType expected_style,
                                    bool anchor, bool tag)
{
    SHOWPARAM(p, "roundtrip_as_root", 0);
    csubstr scalar = p.scalar;
    if(!scalar.str || !scalar.len || scalar.first_not_of(" \n\t\r") == npos)
        return;
    txtbuf emitted;
    if(p.style_initial != NOTYPE)
        expected_style = p.style_initial & VAL_STYLE;
    {
        SCOPED_TRACE("tree");
        Tree orig;
        {
            NodeRef r = orig;
            orig.rootref().set_val(scalar);
            EXPECT_FALSE(r.type().is_val_styled()); // no style is set
            if(p.style_initial != NOTYPE)
                r.set_val_style(p.style_initial & VAL_STYLE);
            if(anchor)
                r.set_val_anchor("a");
            if(tag)
                r.set_val_tag("!t");
        }
        emitted = emitrs_yaml<txtbuf>(orig);
        const Tree parsed = parse_in_arena(to_csubstr(emitted));
        ConstNodeRef r = parsed.rootref();
        bool fail = !r.has_val();
        if(!fail)
        {
            compare_scalar(scalar, r.val());
            EXPECT_TRUE(r.type().is_val_styled()); // style is set on the roundtrip
            NodeType actual_style = r.type() & SCALAR_STYLE;
            RYML_COMPARE_NODE_TYPE(expected_style, actual_style, ==, EQ);
        }
        if(anchor)
        {
            ASSERT_TRUE(r.has_val_anchor());
            EXPECT_EQ(r.val_anchor(), "a");
        }
        if(tag)
        {
            ASSERT_TRUE(r.has_val_tag());
            EXPECT_EQ(r.val_tag(), "!t");
        }
        if(fail || testing::Test::HasFailure())
        {
            print_tree("orig", orig);
            printf("emitted=~~~\n%s\n~~~\n", emitted.c_str());
            print_tree("roundtrip", parsed);
        }
        if(fail)
            FAIL() << "not a val: ~~~" << emitted << "~~~";
    }
    if(testing::Test::HasFailure())
        return;
    {
        SCOPED_TRACE("ints");
        auto check = [&](ievt::TestBuffers const& ints){
            using namespace ievt;
            ievt::evt_bits ievt_expected = to_ievt(expected_style);
            ASSERT_EQ(ints.evts.len, 7 + (3 * (!!anchor + !!tag)));
            if(anchor)
            {
                SCOPED_TRACE("anchor");
                const evt_size pos = 2;
                RYML_TRACE_FMT("pos={}", pos);
                ASSERT_EQ(ints.evts.ptr[pos] & ievt::ANCH, ievt::ANCH);
                SCOPED_CALL(compare_scalar, ("a", ints.getstr(pos)));
            }
            if(tag)
            {
                SCOPED_TRACE("tag");
                const evt_size pos = 2 + (3 * (!!anchor));
                RYML_TRACE_FMT("pos={}", pos);
                ASSERT_EQ(ints.evts.ptr[pos] & ievt::TAG_, ievt::TAG_);
                SCOPED_CALL(compare_scalar, ("!t", ints.getstr(pos)));
            }
            {
                SCOPED_TRACE("scalar");
                const evt_size pos = 2 + (3 * (!!anchor + !!tag));
                RYML_TRACE_FMT("pos={}", pos);
                ASSERT_EQ(ints.evts.ptr[pos] & ievt::SCLR, ievt::SCLR);
                ASSERT_EQ(ints.evts.ptr[pos] & ievt_expected, ievt_expected);
                SCOPED_CALL(compare_scalar, (scalar, ints.getstr(pos)));
            }
        };
        SCOPED_CALL(test_ints_roundtrip, (emitted, check));
    }
}
void test_scalar_roundtrip_as_root(scalar_style_spec p,
                                  NodeType expected_style,
                                  bool anchor=false,
                                  bool tag=false)
{
    if(p.style_initial != NOTYPE)
    {
        SCOPED_TRACE("with initial style");
        test_scalar_roundtrip_as_root_(p, expected_style, anchor, tag);
    }
    {
        SCOPED_TRACE("no initial style");
        p.style_initial = NOTYPE;
        test_scalar_roundtrip_as_root_(p, expected_style, anchor, tag);
    }
}



void test_scalar_roundtrip_on_seq_(scalar_style_spec const& p,
                                   NodeType seq_style,
                                   NodeType expected_style,
                                   bool anchor,
                                   bool tag)
{
    csubstr scalar = p.scalar;
    if(!scalar.len)
        return;
    SHOWPARAM(p, "roundtrip_on_seq", 0);
    size_t num_vals = 4;
    csubstr anchors[] = {csubstr("a0"), csubstr("a1"), csubstr("a2"), csubstr("a3")};
    txtbuf emitted;
    if(p.style_initial != NOTYPE)
    {
        expected_style = p.style_initial & VAL_STYLE;
        if((expected_style & (VAL_FOLDED|VAL_LITERAL)) && (seq_style & (FLOW_SL|FLOW_MLX)))
            expected_style = p.style_flow & VAL_STYLE;
    }
    {
        SCOPED_TRACE("tree");
        Tree orig;
        NodeRef r = orig;
        r.set_seq(seq_style);
        for(size_t i = 0; i < num_vals; ++i)
        {
            NodeRef ch = r.append_child();
            ch.set_val(scalar);
            EXPECT_FALSE(ch.is_val_styled()); // no style is set
            if(p.style_initial != NOTYPE)
                ch.set_val_style(p.style_initial);
            if(anchor)
                ch.set_val_anchor(anchors[i]);
            if(tag)
                ch.set_val_tag("!t");
        }
        emitted = emitrs_yaml<txtbuf>(orig);
        const Tree roundtrip = parse_in_arena(to_csubstr(emitted));
        size_t i = 0;
        for(ConstNodeRef ch : roundtrip.rootref().children())
        {
            compare_scalar(scalar, ch.val());
            EXPECT_TRUE(ch.type().is_val_styled()); // style is set on the roundtrip
            NodeType actual_style = ch.type() & SCALAR_STYLE;
            RYML_COMPARE_NODE_TYPE(expected_style, actual_style, ==, EQ);
            RYML_COMPARE_NODE_TYPE(expected_style, ch.type().val_style() & expected_style, ==, EQ);
            RYML_COMPARE_NODE_TYPE(expected_style, roundtrip.type(ch.id()).val_style() & expected_style, ==, EQ);
            RYML_COMPARE_NODE_TYPE(expected_style, roundtrip.val_style(ch.id()) & expected_style, ==, EQ);
            if(anchor)
            {
                ASSERT_TRUE(ch.has_val_anchor());
                EXPECT_EQ(ch.val_anchor(), anchors[i]);
            }
            if(tag)
            {
                ASSERT_TRUE(ch.has_val_tag());
                EXPECT_EQ(ch.val_tag(), "!t");
            }
            ++i;
            if(testing::Test::HasFailure())
                break;
        }
        if(testing::Test::HasFailure())
        {
            print_tree("orig", orig);
            printf("emitted=~~~\n%s\n~~~\n", catrs<txtbuf>(escaped_scalar(to_csubstr(emitted))).c_str());
            print_tree("roundtrip", roundtrip);
        }
    }
    if(testing::Test::HasFailure())
        return;
    {
        SCOPED_TRACE("ints");
        auto check = [&](ievt::TestBuffers const& ints){
            ASSERT_EQ(ints.evts.len, 18 + ((int)num_vals * (3 * (!!anchor + !!tag))));
            ASSERT_EQ(ints.evts.ptr[2] & ievt::BSEQ, ievt::BSEQ);
            using namespace ievt;
            const evt_size first_elm = 3;
            const evt_size num_per_elm = 3 * (1 + !!anchor + !!tag);
            const evt_size elm_scalar_offset = 3 * (!!anchor + !!tag);
            for(evt_size i = 0; i < (evt_size)num_vals; ++i)
            {
                if(anchor)
                {
                    const evt_size pos = first_elm + (i * num_per_elm);
                    const evt_bits evt = ints.evts.ptr[pos];
                    RYML_TRACE_FMT("pos={} evt={}", pos, evt);
                    ASSERT_EQ(evt & ievt::ANCH, ievt::ANCH);
                    SCOPED_CALL(compare_scalar, (anchors[i], ints.getstr(pos)));
                }
                if(tag)
                {
                    const evt_size pos = first_elm + (i * num_per_elm) + (3 * !!anchor);
                    const evt_bits evt = ints.evts.ptr[pos];
                    RYML_TRACE_FMT("pos={} evt={}", pos, evt);
                    ASSERT_EQ(evt & ievt::TAG_, ievt::TAG_);
                    SCOPED_CALL(compare_scalar, ("!t", ints.getstr(pos)));
                }
                // scalar
                {
                    const evt_size pos = first_elm + ((i * num_per_elm) + elm_scalar_offset);
                    const evt_bits evt = ints.evts.ptr[pos];
                    const evt_bits expected_bits = to_ievt(expected_style);
                    RYML_TRACE_FMT("pos={} evt={}", pos, evt);
                    ASSERT_EQ(evt & ievt::SCLR, ievt::SCLR);
                    EXPECT_EQ(evt & ~(ievt::KEY_|ievt::VAL_|ievt::SCLR|ievt::PEX2), expected_bits);
                    SCOPED_CALL(compare_scalar, (scalar, ints.getstr(pos)));
                }
            }
        };
        SCOPED_CALL(test_ints_roundtrip, (emitted, check));
    }
}
void test_scalar_roundtrip_on_seq(scalar_style_spec p,
                                  NodeType seq_style,
                                  NodeType expected_style,
                                  bool anchor=false,
                                  bool tag=false)
{
    if(p.style_initial != NOTYPE)
    {
        SCOPED_TRACE("with initial style");
        test_scalar_roundtrip_on_seq_(p, seq_style, expected_style, anchor, tag);
    }
    {
        SCOPED_TRACE("no initial style");
        p.style_initial = NOTYPE;
        test_scalar_roundtrip_on_seq_(p, seq_style, expected_style, anchor, tag);
    }
}



void test_scalar_roundtrip_on_map_(scalar_style_spec const& p,
                                   NodeType map_style,
                                   NodeType expected_style_key,
                                   NodeType expected_style_val,
                                   bool anchor,
                                   bool tag)
{
    csubstr scalar = p.scalar;
    if(!scalar.str)
        return;
    SHOWPARAM(p, "roundtrip_on_map", 0);
    csubstr names[] = {"0", "1", "2", "3"};
    csubstr kanch[] = {"ak0", "ak1", "ak2", "ak3"};
    csubstr vanch[] = {"av0", "av1", "av2", "av3"};
    if(p.style_initial != NOTYPE)
    {
        expected_style_key = p.style_initial & KEY_STYLE;
        expected_style_val = p.style_initial & VAL_STYLE;
        if((expected_style_key & (KEY_FOLDED|KEY_LITERAL)) && (map_style & (FLOW_SL|FLOW_MLX)))
            expected_style_key = p.style_flow & KEY_STYLE;
        if((expected_style_val & (VAL_FOLDED|VAL_LITERAL)) && (map_style & (FLOW_SL|FLOW_MLX)))
            expected_style_val = p.style_flow & VAL_STYLE;
    }
    txtbuf emitted;
    {
        Tree orig;
        NodeRef r = orig;
        r.set_map(map_style);
        NodeRef vals = r["vals"];
        NodeRef keys = r["keys"];
        vals.set_map(map_style);
        keys.set_map(map_style);
        size_t i = 0;
        for(csubstr name : names)
        {
            NodeRef k = keys.append_child();
            NodeRef v = vals.append_child();
            k.set_key(scalar);
            v.set_key(name);
            k.set_val(name);
            v.set_val(scalar);
            if(anchor)
            {
                k.set_key_anchor(kanch[i]);
                k.set_val_anchor(vanch[i]);
                v.set_key_anchor(kanch[i]);
                v.set_val_anchor(vanch[i]);
            }
            if(tag)
            {
                k.set_key_tag("!kt");
                k.set_val_tag("!vt");
                v.set_key_tag("!kt");
                v.set_val_tag("!vt");
            }
            EXPECT_FALSE(k.type().is_key_styled()); // no style is set
            EXPECT_FALSE(v.type().is_val_styled()); // no style is set
            if(p.style_initial != NOTYPE)
            {
                k.set_key_style(p.style_initial);
                v.set_val_style(p.style_initial);
            }
            ++i;
        }
        emitted = emitrs_yaml<txtbuf>(orig);
        Tree parsed_;
        RYML_EXPECT_ERROR(check_success(&parsed_, [&]{
            parse_in_arena(to_csubstr(emitted), &parsed_);
        }));
        if(testing::Test::HasFailure())
        {
            printf("scalar=~~~\n%s\n~~~\n", catrs<txtbuf>(escaped_scalar(scalar)).c_str());
            printf("emitted=~~~\n%s\n~~~\n", catrs<txtbuf>(escaped_scalar(to_csubstr(emitted))).c_str());
            return;
        }
        Tree const& parsed = parsed_;
        i = 0;
        for(ConstNodeRef ch : parsed["keys"].children())
        {
            // scalar
            {
                compare_scalar(scalar, ch.key());
                EXPECT_TRUE(ch.type().is_key_styled()); // style is set on the roundtrip
                const NodeType actual_style = ch.type() & KEY_STYLE;
                RYML_COMPARE_NODE_TYPE(expected_style_key, actual_style, ==, EQ);
                RYML_COMPARE_NODE_TYPE(expected_style_key, ch.type().key_style() & expected_style_key, ==, EQ);
                RYML_COMPARE_NODE_TYPE(expected_style_key, parsed.type(ch.id()).key_style() & expected_style_key, ==, EQ);
                RYML_COMPARE_NODE_TYPE(expected_style_key, parsed.key_style(ch.id()) & expected_style_key, ==, EQ);
            }
            if(anchor)
            {
                ASSERT_TRUE(ch.has_key_anchor());
                ASSERT_TRUE(ch.has_val_anchor());
                EXPECT_EQ(ch.key_anchor(), kanch[i]);
                EXPECT_EQ(ch.val_anchor(), vanch[i]);
            }
            if(tag)
            {
                ASSERT_TRUE(ch.has_key_tag());
                ASSERT_TRUE(ch.has_val_tag());
                EXPECT_EQ(ch.key_tag(), "!kt");
                EXPECT_EQ(ch.val_tag(), "!vt");
            }
            if(testing::Test::HasFailure())
                break;
            ++i;
        }
        i = 0;
        for(ConstNodeRef ch : parsed["vals"].children())
        {
            // scalar
            {
                compare_scalar(scalar, ch.val());
                EXPECT_TRUE(ch.type().is_val_styled()); // style is set on the roundtrip
                const NodeType actual_style = ch.type() & VAL_STYLE;
                RYML_COMPARE_NODE_TYPE(expected_style_val, actual_style, ==, EQ);
                RYML_COMPARE_NODE_TYPE(expected_style_val, ch.type().val_style() & expected_style_val, ==, EQ);
                RYML_COMPARE_NODE_TYPE(expected_style_val, parsed.type(ch.id()).val_style() & expected_style_val, ==, EQ);
                RYML_COMPARE_NODE_TYPE(expected_style_val, parsed.val_style(ch.id()) & expected_style_val, ==, EQ);
            }
            if(anchor)
            {
                ASSERT_TRUE(ch.has_key_anchor());
                ASSERT_TRUE(ch.has_val_anchor());
                EXPECT_EQ(ch.key_anchor(), kanch[i]);
                EXPECT_EQ(ch.val_anchor(), vanch[i]);
            }
            if(tag)
            {
                ASSERT_TRUE(ch.has_key_tag());
                ASSERT_TRUE(ch.has_val_tag());
                EXPECT_EQ(ch.key_tag(), "!kt");
                EXPECT_EQ(ch.val_tag(), "!vt");
            }
            ++i;
            if(testing::Test::HasFailure())
                break;
        }
        if(testing::Test::HasFailure())
        {
            printf("scalar=~~~\n%s\n~~~\n", catrs<txtbuf>(escaped_scalar(scalar)).c_str());
            print_tree("orig", orig);
            printf("emitted=~~~\n%s\n~~~\n", catrs<txtbuf>(escaped_scalar(to_csubstr(emitted))).c_str());
            print_tree("roundtrip", parsed);
        }
    }
    if(testing::Test::HasFailure())
        return;
    {
        SCOPED_TRACE("ints");
        using namespace ievt;
        const evt_size num_per_elm = 6 * (1 + !!anchor + !!tag);
        const evt_size key_scalar_offset = 3 * (!!anchor + !!tag);
        const evt_size val_scalar_offset = 3 * (1 + (2 * (!!anchor + !!tag)));
        auto check_scalars_on_map = [&](ievt::TestBuffers const& ints,
                                        evt_size pos_map,
                                        evt_bits key_or_val,
                                        NodeType expected_style){
            RYML_TRACE_FMT("pos_map={}", pos_map);
            ASSERT_EQ(ints.evts.ptr[pos_map] & ievt::BMAP, ievt::BMAP);
            bool toval = key_or_val & ievt::VAL_;
            evt_size i = 0;
            for(csubstr name : names)
            {
                // scalar
                {
                    const evt_size offs = toval ? val_scalar_offset : key_scalar_offset;
                    evt_size pos = pos_map + 1 + (i * num_per_elm) + offs;
                    evt_bits evt = ints.evts.ptr[pos];
                    evt_bits expected_bits = to_ievt(expected_style);
                    csubstr expected_scalar = scalar;
                    RYML_TRACE_FMT("pos={} evt={} name={} expected={}", pos, evt, name, expected_scalar);
                    ASSERT_EQ(evt & (key_or_val|ievt::SCLR), key_or_val|ievt::SCLR);
                    EXPECT_EQ(evt & ~(key_or_val|ievt::SCLR|ievt::PEX2), expected_bits);
                    SCOPED_CALL(compare_scalar, (expected_scalar, ints.getstr(pos)));
                }
                if(anchor)
                {
                    {
                        SCOPED_TRACE("key");
                        const evt_size pos = (pos_map + 1) + (i * num_per_elm);
                        const evt_bits evt = ints.evts.ptr[pos];
                        RYML_TRACE_FMT("pos={} evt={}", pos, evt);
                        ASSERT_EQ(evt & ievt::ANCH, ievt::ANCH);
                        SCOPED_CALL(compare_scalar, (kanch[i], ints.getstr(pos)));
                    }
                    {
                        SCOPED_TRACE("val");
                        const evt_size pos = (pos_map + 1) + (i * num_per_elm) + (3 * (1 + !!anchor + !!tag));
                        const evt_bits evt = ints.evts.ptr[pos];
                        RYML_TRACE_FMT("pos={} evt={}", pos, evt);
                        ASSERT_EQ(evt & ievt::ANCH, ievt::ANCH);
                        SCOPED_CALL(compare_scalar, (vanch[i], ints.getstr(pos)));
                    }
                }
                if(tag)
                {
                    {
                        SCOPED_TRACE("key");
                        const evt_size pos = (pos_map + 1) + (i * num_per_elm) + (3 * !!anchor);
                        const evt_bits evt = ints.evts.ptr[pos];
                        RYML_TRACE_FMT("pos={} evt={}", pos, evt);
                        ASSERT_EQ(evt & ievt::TAG_, ievt::TAG_);
                        SCOPED_CALL(compare_scalar, ("!kt", ints.getstr(pos)));
                    }
                    {
                        SCOPED_TRACE("val");
                        const evt_size pos = (pos_map + 1) + (i * num_per_elm) + (3 * (1 + !!anchor + !!tag + !!anchor));
                        const evt_bits evt = ints.evts.ptr[pos];
                        RYML_TRACE_FMT("pos={} evt={}", pos, evt);
                        ASSERT_EQ(evt & ievt::TAG_, ievt::TAG_);
                        SCOPED_CALL(compare_scalar, ("!vt", ints.getstr(pos)));
                    }
                }
                ++i;
                if(testing::Test::HasFailure())
                    break;
            }
        };
        auto check = [&](ievt::TestBuffers const& ints){
            ASSERT_EQ(ints.evts.len, 16 + (8 * num_per_elm));
            evt_size pos_map0 = 6;
            evt_size pos_map1 = pos_map0 + (4 * num_per_elm) + 1/*EMAP*/ + 3/*KEY|SCLR*/ + 1/*BMAP*/;
            SCOPED_CALL(check_scalars_on_map, (ints, pos_map0, ievt::VAL_, expected_style_val));
            SCOPED_CALL(check_scalars_on_map, (ints, pos_map1, ievt::KEY_, expected_style_key));
        };
        SCOPED_CALL(test_ints_roundtrip, (emitted, check));
    }
}
void test_scalar_roundtrip_on_map(scalar_style_spec p,
                                  NodeType map_style,
                                  NodeType expected_style_key,
                                  NodeType expected_style_val,
                                  bool anchor=false,
                                  bool tag=false)
{
    if(p.style_initial != NOTYPE)
    {
        SCOPED_TRACE("with initial style");
        test_scalar_roundtrip_on_map_(p, map_style, expected_style_key, expected_style_val, anchor, tag);
    }
    {
        SCOPED_TRACE("no initial style");
        p.style_initial = NOTYPE;
        test_scalar_roundtrip_on_map_(p, map_style, expected_style_key, expected_style_val, anchor, tag);
    }
}

bool flow = true;
bool block = false;
} // namespace


//-----------------------------------------------------------------------------

TEST_P(TestScalarStyle, query_plain_flow)
{
    scalar_style_spec const& p = GetParam();
    SHOWPARAM(p, "expected_flow={}", showtype(p.style_flow.m_bits));
    EXPECT_EQ(scalar_style_query_plain_flow(p.scalar), p.style_flow == P);
    EXPECT_EQ(scalar_style_query_plain_flow(p.scalar),
              scalar_style_query_plain(p.scalar, flow));
}

TEST_P(TestScalarStyle, query_plain_flow_invalid_at_beginning)
{
    test_plain_valid(GetParam(), flow, plain_flow_invalid_at_beginning, false,
                     make_case_at_beginning);
}

TEST_P(TestScalarStyle, query_plain_flow_invalid_in_bulk)
{
    test_plain_valid(GetParam(), flow, plain_flow_invalid_in_bulk, false,
                     make_case_in_bulk);
}

TEST_P(TestScalarStyle, query_plain_flow_valid_in_bulk)
{
    test_plain_valid(GetParam(), flow, plain_flow_valid_in_bulk, true,
                     make_case_in_bulk);
}

TEST_P(TestScalarStyle, query_plain_flow_invalid_at_end)
{
    test_plain_valid(GetParam(), flow, plain_flow_invalid_at_end, false,
                     make_case_at_end);
}


//-----------------------------------------------------------------------------
// block

TEST_P(TestScalarStyle, query_plain_block)
{
    scalar_style_spec const& p = GetParam();
    SHOWPARAM(p, "expected_block={}", showtype(p.style_block.m_bits));
    EXPECT_EQ(scalar_style_query_plain_block(p.scalar), p.style_block == P);
    EXPECT_EQ(scalar_style_query_plain_block(p.scalar),
              scalar_style_query_plain(p.scalar, block));
}

TEST_P(TestScalarStyle, query_plain_block_invalid_at_beginning)
{
    test_plain_valid(GetParam(), block, plain_block_invalid_at_beginning, false,
                     make_case_at_beginning);
}

TEST_P(TestScalarStyle, query_plain_block_invalid_in_bulk)
{
    test_plain_valid(GetParam(), block, plain_block_invalid_in_bulk, false,
                     make_case_in_bulk);
}

TEST_P(TestScalarStyle, query_plain_block_valid_in_bulk)
{
    test_plain_valid(GetParam(), block, plain_block_valid_in_bulk, true,
                     make_case_in_bulk);
}

TEST_P(TestScalarStyle, query_plain_block_invalid_at_end)
{
    test_plain_valid(GetParam(), block, plain_block_invalid_at_end, false,
                     make_case_at_end);
}


//-----------------------------------------------------------------------------
// choose

TEST_P(TestScalarStyle, choose_block)
{
    scalar_style_spec const& p = GetParam();
    NodeType actual = scalar_style_choose_block(p.scalar);
    NodeType expected = p.style_block.m_bits;
    SHOWPARAM(p, "\n  actual  ={}\n  expected={}", showtype(actual), showtype(expected));
    RYML_COMPARE_NODE_TYPE(actual, expected, ==, EQ);
    EXPECT_EQ(extra::ievt::detail::scalar_style_choose_block_ievt(p.scalar),
              to_ievt(p.style_block));
}

TEST_P(TestScalarStyle, choose_flow)
{
    scalar_style_spec const& p = GetParam();
    NodeType actual = scalar_style_choose_flow(p.scalar);
    NodeType expected = p.style_flow.m_bits;
    SHOWPARAM(p, "\n  actual  ={}\n  expected={}", showtype(actual), showtype(expected));
    RYML_COMPARE_NODE_TYPE(actual, expected, ==, EQ);
    EXPECT_EQ(extra::ievt::detail::scalar_style_choose_flow_ievt(p.scalar),
              to_ievt(p.style_flow));
}

TEST_P(TestScalarStyle, choose_json)
{
    scalar_style_spec const& p = GetParam();
    NodeType actual = scalar_style_json_choose(p.scalar);
    NodeType expected = p.style_json.m_bits;
    SHOWPARAM(p, "\n  actual  ={}\n  expected={}", showtype(actual), showtype(expected));
    RYML_COMPARE_NODE_TYPE(actual, expected, ==, EQ);
    EXPECT_EQ(extra::ievt::detail::scalar_style_choose_json_ievt(p.scalar),
              to_ievt(p.style_json));
}


//-----------------------------------------------------------------------------
// roundtrip

namespace {
const bool wanchor = true;
const bool noanchor = false;
const bool wtag = true;
} // namespace


TEST_P(TestScalarStyle, roundtrip_as_root)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_as_root(p, p.style_block & VAL_STYLE);
}
TEST_P(TestScalarStyle, roundtrip_as_root_anchor)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_as_root(p, p.style_block & VAL_STYLE, wanchor);
}
TEST_P(TestScalarStyle, roundtrip_as_root_tag)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_as_root(p, p.style_block & VAL_STYLE, noanchor, wtag);
}
TEST_P(TestScalarStyle, roundtrip_as_root_anchor_tag)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_as_root(p, p.style_block & VAL_STYLE, wanchor, wtag);
}


TEST_P(TestScalarStyle, roundtrip_seq_flow_sl)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_seq(p, FLOW_SL, p.style_flow & VAL_STYLE);
}
TEST_P(TestScalarStyle, roundtrip_seq_flow_sl_anchor)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_seq(p, FLOW_SL, p.style_flow & VAL_STYLE, wanchor);
}
TEST_P(TestScalarStyle, roundtrip_seq_flow_sl_tag)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_seq(p, FLOW_SL, p.style_flow & VAL_STYLE, noanchor, wtag);
}
TEST_P(TestScalarStyle, roundtrip_seq_flow_sl_anchor_tag)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_seq(p, FLOW_SL, p.style_flow & VAL_STYLE, wanchor, wtag);
}


TEST_P(TestScalarStyle, roundtrip_seq_flow_ml)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_seq(p, FLOW_ML, p.style_flow & VAL_STYLE);
}
TEST_P(TestScalarStyle, roundtrip_seq_flow_ml_anchor)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_seq(p, FLOW_ML, p.style_flow & VAL_STYLE, wanchor);
}
TEST_P(TestScalarStyle, roundtrip_seq_flow_ml_tag)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_seq(p, FLOW_ML, p.style_flow & VAL_STYLE, noanchor, wtag);
}
TEST_P(TestScalarStyle, roundtrip_seq_flow_ml_anchor_tag)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_seq(p, FLOW_ML, p.style_flow & VAL_STYLE, wanchor, wtag);
}


TEST_P(TestScalarStyle, roundtrip_seq_block)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_seq(p, BLOCK, p.style_block & VAL_STYLE);
}
TEST_P(TestScalarStyle, roundtrip_seq_block_anchor)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_seq(p, BLOCK, p.style_block & VAL_STYLE, wanchor);
}
TEST_P(TestScalarStyle, roundtrip_seq_block_tag)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_seq(p, BLOCK, p.style_block & VAL_STYLE, noanchor, wtag);
}
TEST_P(TestScalarStyle, roundtrip_seq_block_anchor_tag)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_seq(p, BLOCK, p.style_block & VAL_STYLE, wanchor, wtag);
}


TEST_P(TestScalarStyle, roundtrip_map_flow_sl)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_map(p, FLOW_SL,
                                 p.style_flow & KEY_STYLE,
                                 p.style_flow & VAL_STYLE);
}
TEST_P(TestScalarStyle, roundtrip_map_flow_sl_anchor)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_map(p, FLOW_SL,
                                 p.style_flow & KEY_STYLE,
                                 p.style_flow & VAL_STYLE,
                                 wanchor);
}
TEST_P(TestScalarStyle, roundtrip_map_flow_sl_tag)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_map(p, FLOW_SL,
                                 p.style_flow & KEY_STYLE,
                                 p.style_flow & VAL_STYLE,
                                 noanchor,
                                 wtag);
}
TEST_P(TestScalarStyle, roundtrip_map_flow_sl_anchor_tag)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_map(p, FLOW_SL,
                                 p.style_flow & KEY_STYLE,
                                 p.style_flow & VAL_STYLE,
                                 wanchor,
                                 wtag);
}


TEST_P(TestScalarStyle, roundtrip_map_flow_ml)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_map(p, FLOW_ML,
                                 p.style_flow & KEY_STYLE,
                                 p.style_flow & VAL_STYLE);
}
TEST_P(TestScalarStyle, roundtrip_map_flow_ml_anchor)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_map(p, FLOW_ML,
                                 p.style_flow & KEY_STYLE,
                                 p.style_flow & VAL_STYLE,
                                 wanchor);
}
TEST_P(TestScalarStyle, roundtrip_map_flow_ml_tag)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_map(p, FLOW_ML,
                                 p.style_flow & KEY_STYLE,
                                 p.style_flow & VAL_STYLE,
                                 noanchor,
                                 wtag);
}
TEST_P(TestScalarStyle, roundtrip_map_flow_ml_anchor_tag)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_map(p, FLOW_ML,
                                 p.style_flow & KEY_STYLE,
                                 p.style_flow & VAL_STYLE,
                                 wanchor,
                                 wtag);
}


TEST_P(TestScalarStyle, roundtrip_map_block)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_map(p, BLOCK,
                                 p.style_block & KEY_STYLE,
                                 p.style_block & VAL_STYLE);
}
TEST_P(TestScalarStyle, roundtrip_map_block_anchor)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_map(p, BLOCK,
                                 p.style_block & KEY_STYLE,
                                 p.style_block & VAL_STYLE,
                                 wanchor);
}
TEST_P(TestScalarStyle, roundtrip_map_block_tag)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_map(p, BLOCK,
                                 p.style_block & KEY_STYLE,
                                 p.style_block & VAL_STYLE,
                                 noanchor,
                                 wtag);
}
TEST_P(TestScalarStyle, roundtrip_map_block_anchor_tag)
{
    scalar_style_spec const& p = GetParam();
    test_scalar_roundtrip_on_map(p, BLOCK,
                                 p.style_block & KEY_STYLE,
                                 p.style_block & VAL_STYLE,
                                 wanchor,
                                 wtag);
}

} // namespace yml
} // namespace c4

// NOLINTEND(*-signed-bitwise)
C4_SUPPRESS_WARNING_POP
