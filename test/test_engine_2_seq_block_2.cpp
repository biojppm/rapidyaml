#include "./test_lib/test_engine.hpp"
#ifndef RYML_SINGLE_HEADER
#include "c4/yml/parse.hpp"
#endif

// WARNING: don't use raw string literals -- g++4.8 cannot accept them
// as macro arguments

RYML_DEFINE_TEST_MAIN()

C4_SUPPRESS_WARNING_MSVC(4702) // unreachable code (false positive)

namespace c4 {
namespace yml {

static const bool singleline = false;

ENGINE_TEST_ERRLOC(NonFirstDashErr0, Location(1, 6),
                   "map: - a\n"
                   "     - b\n"
                   )

ENGINE_TEST_ERRLOC_(NonFirstDashErr1_1, HAS_CONTAINER_KEYS,
                    Location(2, 1),
                    "  - b\n"
                    "? - a\n"
                    )
ENGINE_TEST_ERRLOC_(NonFirstDashErr1_2, HAS_CONTAINER_KEYS,
                    Location(2, 3),
                    "  - b\n"
                    "  ? - a\n"
                    )
ENGINE_TEST_ERRLOC_(NonFirstDashErr1_3, HAS_CONTAINER_KEYS,
                    Location(2, 3),
                    "  - b\n"
                    "  ?- a\n"
                    )

ENGINE_TEST_ERRLOC(NonFirstDashErr2_0, Location(1, 4),
                   "&a - a\n"
                   "   - b\n"
                   )
ENGINE_TEST_ERRLOC(NonFirstDashErr2_1, Location(2, 4), // FIXME column
                   "   - b\n"
                   "&a - a\n"
                   )
ENGINE_TEST_ERRLOC(NonFirstDashErr2_2, Location(2, 4),
                   "   - b\n"
                   "   &a - a\n"
                   )
ENGINE_TEST_ERRLOC(NonFirstDashErr2_3, Location(2, 4),
                   "   - b\n"
                   "   &a- a\n"
                   )

ENGINE_TEST_ERRLOC(NonFirstDashErr3_0, Location(1, 6),
                   "!tag - a\n"
                   "     - b\n"
                   )
ENGINE_TEST_ERRLOC(NonFirstDashErr3_1, Location(2, 6), // FIXME column
                   "     - b\n"
                   "!tag - a\n"
                   )
ENGINE_TEST_ERRLOC(NonFirstDashErr3_2, Location(2, 6),
                   "     - b\n"
                   "     !tag - a\n"
                   )
ENGINE_TEST_ERRLOC(NonFirstDashErr3_3, Location(2, 6),
                   "     - b\n"
                   "     !tag- a\n"
                   )

ENGINE_TEST_ERRLOC(NonFirstDashErr4_0, Location(1, 7),
                   "&a !t - a\n"
                   "      - b\n"
                   )
ENGINE_TEST_ERRLOC(NonFirstDashErr4_1, Location(2, 4), // FIXME column
                   "      - b\n"
                   "&a !t - a\n"
                   )
ENGINE_TEST_ERRLOC(NonFirstDashErr4_2, Location(2, 7),
                   "      - b\n"
                   "      &a !t - a\n"
                   )
ENGINE_TEST_ERRLOC(NonFirstDashErr4_3, Location(2, 7),
                   "      - b\n"
                   "      &a !t- a\n"
                   )

ENGINE_TEST_ERRLOC(NonFirstDashErr5_0, Location(1, 7),
                   "&a !t - a\n"
                   "      - b\n"
                   )
ENGINE_TEST_ERRLOC(NonFirstDashErr5_1, Location(2, 4), // FIXME column
                   "      - b\n"
                   "&a !t - a\n"
                   )
ENGINE_TEST_ERRLOC(NonFirstDashErr5_2, Location(2, 7),
                   "      - b\n"
                   "      &a !t - a\n"
                   )
ENGINE_TEST_ERRLOC(NonFirstDashErr5_3, Location(2, 7),
                   "      - b\n"
                   "      &a !t- a\n"
                   )

ENGINE_TEST_ERRLOC(NonFirstDashErr6_0, Location(1, 4),
                   " \t - a\n"
                   "    - b\n"
                   )
ENGINE_TEST_ERRLOC(NonFirstDashErr6_1, Location(2, 1),
                   "    - b\n"
                   " \t - a\n"
                   )
ENGINE_TEST_ERRLOC(NonFirstDashErr6_2, Location(2, 5),
                   "    - b\n"
                   "    \t - a\n"
                   )
ENGINE_TEST_ERRLOC(NonFirstDashErr6_3, Location(2, 5),
                   "    - b\n"
                   "    \t- a\n"
                   )

ENGINE_TEST_ERRLOC(NonFirstDashErr7_0, Location(2, 3),
                   "  - a\n"
                   "  -a\n"
                   )
ENGINE_TEST_ERRLOC(NonFirstDashErr7_1, Location(2, 1),
                   "  - a\n"
                   " - a\n"
                   )

ENGINE_TEST(NonFirstDashOk0,
            "  - a\n"
            "  - b\n"
            ,
            "- a\n"
            "- b\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "=VAL :a"  "\n"
            "=VAL :b"  "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_scalar_plain("a"));
    ___(ps.add_sibling());
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


//-----------------------------------------------------------------------------

ENGINE_TEST(ContKeyErr0_0_SeqFlow, HAS_CONTAINER_KEYS,
            "- [a,1]: 2\n"
            ,
            "- ? [a,1]\n"
            "  : 2\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "+MAP"     "\n"
            "+SEQ []"  "\n"
            "=VAL :a"  "\n"
            "=VAL :1"  "\n"
            "-SEQ"     "\n"
            "=VAL :2"  "\n"
            "-MAP"     "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.begin_seq_key_flow());
    ___(ps.set_val_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_seq_flow(singleline));
    ___(ps.set_val_scalar_plain("2"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(ContKeyErr0_0_MapFlow, HAS_CONTAINER_KEYS,
            "- {a: 1}: 2\n"
            ,
            "- ? {a: 1}\n"
            "  : 2\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "+MAP"     "\n"
            "+MAP {}"  "\n"
            "=VAL :a"  "\n"
            "=VAL :1"  "\n"
            "-MAP"     "\n"
            "=VAL :2"  "\n"
            "-MAP"     "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.begin_map_key_flow());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_flow(singleline));
    ___(ps.set_val_scalar_plain("2"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


//-----------------------------------------------------------------------------

ENGINE_TEST(SeqBlckBomUTF8_0_0,
            "\xef\xbb\xbf\n"
            "- a\n"
            "- b\n"
            ,
            "- a\n"
            "- b\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "=VAL :a"  "\n"
            "=VAL :b"  "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_scalar_plain("a"));
    ___(ps.add_sibling());
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(SeqBlckBomUTF8_0_1,
            "\xef\xbb\xbf- a\n"
            "- b\n"
            ,
            "- a\n"
            "- b\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "=VAL :a"  "\n"
            "=VAL :b"  "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_scalar_plain("a"));
    ___(ps.add_sibling());
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


ENGINE_TEST(SeqBlckBomUTF8_1_0,
            "\xef\xbb\xbf\n"
            "- a: b\n"
            "- c: d\n"
            ,
            "- a: b\n"
            "- c: d\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "+MAP"     "\n"
            "=VAL :a"  "\n"
            "=VAL :b"  "\n"
            "-MAP"     "\n"
            "+MAP"     "\n"
            "=VAL :c"  "\n"
            "=VAL :d"  "\n"
            "-MAP"     "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_map_block());
    ___(ps.add_sibling());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("c"));
    ___(ps.set_val_scalar_plain("d"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(SeqBlckBomUTF8_1_1,
            "\xef\xbb\xbf- a: b\n"
            "- c: d\n"
            ,
            "- a: b\n"
            "- c: d\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "+MAP"     "\n"
            "=VAL :a"  "\n"
            "=VAL :b"  "\n"
            "-MAP"     "\n"
            "+MAP"     "\n"
            "=VAL :c"  "\n"
            "=VAL :d"  "\n"
            "-MAP"     "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_map_block());
    ___(ps.add_sibling());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("c"));
    ___(ps.set_val_scalar_plain("d"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(SeqBlckBomUTF8_2_1,
            "\xef\xbb\xbf- {a: b}\n"
            "- c: d\n"
            ,
            "- {a: b}\n"
            "- c: d\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "+MAP {}"  "\n"
            "=VAL :a"  "\n"
            "=VAL :b"  "\n"
            "-MAP"     "\n"
            "+MAP"     "\n"
            "=VAL :c"  "\n"
            "=VAL :d"  "\n"
            "-MAP"     "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_flow());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_map_flow(singleline));
    ___(ps.add_sibling());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("c"));
    ___(ps.set_val_scalar_plain("d"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(SeqBlckBomUTF8_3_1,
            "\xef\xbb\xbf- [a, b]\n"
            "- c: d\n"
            ,
            "- [a,b]\n"
            "- c: d\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "+SEQ []"  "\n"
            "=VAL :a"  "\n"
            "=VAL :b"  "\n"
            "-SEQ"     "\n"
            "+MAP"     "\n"
            "=VAL :c"  "\n"
            "=VAL :d"  "\n"
            "-MAP"     "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_seq_val_flow());
    ___(ps.set_val_scalar_plain("a"));
    ___(ps.add_sibling());
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_seq_flow(singleline));
    ___(ps.add_sibling());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("c"));
    ___(ps.set_val_scalar_plain("d"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(SeqBlckBomUTF8_4_1,
            "\xef\xbb\xbf- - a\n"
            "  - b\n"
            "- c: d\n"
            ,
            "- - a\n"
            "  - b\n"
            "- c: d\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "+SEQ"     "\n"
            "=VAL :a"  "\n"
            "=VAL :b"  "\n"
            "-SEQ"     "\n"
            "+MAP"     "\n"
            "=VAL :c"  "\n"
            "=VAL :d"  "\n"
            "-MAP"     "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_scalar_plain("a"));
    ___(ps.add_sibling());
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_seq_block());
    ___(ps.add_sibling());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("c"));
    ___(ps.set_val_scalar_plain("d"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(SeqBlckBomUTF8_4_2,
            "\xef\xbb\xbf- - a: b\n"
            "    a0: b0\n"
            "  - b\n"
            "- c: d\n"
            ,
            "- - a: b\n"
            "    a0: b0\n"
            "  - b\n"
            "- c: d\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "+SEQ"     "\n"
            "+MAP"     "\n"
            "=VAL :a"  "\n"
            "=VAL :b"  "\n"
            "=VAL :a0" "\n"
            "=VAL :b0" "\n"
            "-MAP"     "\n"
            "=VAL :b"  "\n"
            "-SEQ"     "\n"
            "+MAP"     "\n"
            "=VAL :c"  "\n"
            "=VAL :d"  "\n"
            "-MAP"     "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.add_sibling());
    ___(ps.set_key_scalar_plain("a0"));
    ___(ps.set_val_scalar_plain("b0"));
    ___(ps.end_map_block());
    ___(ps.add_sibling());
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_seq_block());
    ___(ps.add_sibling());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("c"));
    ___(ps.set_val_scalar_plain("d"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(SeqBlckBomUTF8_5_0, HAS_CONTAINER_KEYS,
            "- [a]: b\n"
            "  c: d\n"
            "- e: f\n"
            ,
            "- ? [a]\n"
            "  : b\n"
            "  c: d\n"
            "- e: f\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "+MAP"     "\n"
            "+SEQ []"  "\n"
            "=VAL :a"  "\n"
            "-SEQ"     "\n"
            "=VAL :b"  "\n"
            "=VAL :c"  "\n"
            "=VAL :d"  "\n"
            "-MAP"     "\n"
            "+MAP"     "\n"
            "=VAL :e"  "\n"
            "=VAL :f"  "\n"
            "-MAP"     "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.begin_seq_key_flow());
    ___(ps.set_val_scalar_plain("a"));
    ___(ps.end_seq_flow(singleline));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.add_sibling());
    ___(ps.set_key_scalar_plain("c"));
    ___(ps.set_val_scalar_plain("d"));
    ___(ps.end_map_block());
    ___(ps.add_sibling());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("e"));
    ___(ps.set_val_scalar_plain("f"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(SeqBlckBomUTF8_5_1, HAS_CONTAINER_KEYS,
            "\xef\xbb\xbf- [a]: b\n"
            "  c: d\n"
            "- e: f\n"
            ,
            "- ? [a]\n"
            "  : b\n"
            "  c: d\n"
            "- e: f\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "+MAP"     "\n"
            "+SEQ []"   "\n"
            "=VAL :a"  "\n"
            "-SEQ"     "\n"
            "=VAL :b"  "\n"
            "=VAL :c"  "\n"
            "=VAL :d"  "\n"
            "-MAP"     "\n"
            "+MAP"     "\n"
            "=VAL :e"  "\n"
            "=VAL :f"  "\n"
            "-MAP"     "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.begin_seq_key_flow());
    ___(ps.set_val_scalar_plain("a"));
    ___(ps.end_seq_flow(singleline));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.add_sibling());
    ___(ps.set_key_scalar_plain("c"));
    ___(ps.set_val_scalar_plain("d"));
    ___(ps.end_map_block());
    ___(ps.add_sibling());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("e"));
    ___(ps.set_val_scalar_plain("f"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(SeqBlckBomUTF8_6_0, HAS_CONTAINER_KEYS,
            "- {a: v}: b\n"
            "  c: d\n"
            "- e: f\n"
            ,
            "- ? {a: v}\n"
            "  : b\n"
            "  c: d\n"
            "- e: f\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "+MAP"     "\n"
            "+MAP {}"  "\n"
            "=VAL :a"  "\n"
            "=VAL :v"  "\n"
            "-MAP"     "\n"
            "=VAL :b"  "\n"
            "=VAL :c"  "\n"
            "=VAL :d"  "\n"
            "-MAP"     "\n"
            "+MAP"     "\n"
            "=VAL :e"  "\n"
            "=VAL :f"  "\n"
            "-MAP"     "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.begin_map_key_flow());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("v"));
    ___(ps.end_map_flow(singleline));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.add_sibling());
    ___(ps.set_key_scalar_plain("c"));
    ___(ps.set_val_scalar_plain("d"));
    ___(ps.end_map_block());
    ___(ps.add_sibling());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("e"));
    ___(ps.set_val_scalar_plain("f"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(SeqBlckBomUTF8_6_1, HAS_CONTAINER_KEYS,
            "\xef\xbb\xbf- {a: v}: b\n"
            "  c: d\n"
            "- e: f\n"
            ,
            "- ? {a: v}\n"
            "  : b\n"
            "  c: d\n"
            "- e: f\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "+MAP"     "\n"
            "+MAP {}"  "\n"
            "=VAL :a"  "\n"
            "=VAL :v"  "\n"
            "-MAP"     "\n"
            "=VAL :b"  "\n"
            "=VAL :c"  "\n"
            "=VAL :d"  "\n"
            "-MAP"     "\n"
            "+MAP"     "\n"
            "=VAL :e"  "\n"
            "=VAL :f"  "\n"
            "-MAP"     "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.begin_map_key_flow());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("v"));
    ___(ps.end_map_flow(singleline));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.add_sibling());
    ___(ps.set_key_scalar_plain("c"));
    ___(ps.set_val_scalar_plain("d"));
    ___(ps.end_map_block());
    ___(ps.add_sibling());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("e"));
    ___(ps.set_val_scalar_plain("f"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}



ENGINE_TEST(SeqBlckBomUTF8_7_1, HAS_MULTILINE_SCALAR,
            "\xef\xbb\xbf- |-\n"
            "- a\n"
            ,
            "- |-\n"
            "- a\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "=VAL |"   "\n"
            "=VAL :a"  "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_scalar_literal(""));
    ___(ps.add_sibling());
    ___(ps.set_val_scalar_plain("a"));
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(SeqBlckBomUTF8_7_2, HAS_MULTILINE_SCALAR,
            "\xef\xbb\xbf- >-\n"
            "- a\n"
            ,
            "- >-\n"
            "- a\n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+SEQ"     "\n"
            "=VAL >"   "\n"
            "=VAL :a"  "\n"
            "-SEQ"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_scalar_folded(""));
    ___(ps.add_sibling());
    ___(ps.set_val_scalar_plain("a"));
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


ENGINE_TEST(SeqBlckBomUTF8_8_1, HAS_CONTAINER_KEYS,
            "\xef\xbb\xbf? - ::\n"
            "? b\n"
            ,
            "?\n"
            "  - :: \n"
            ": \n"
            "b: \n"
            ,
            "+STR"     "\n"
            "+DOC"     "\n"
            "+MAP"     "\n"
            "+SEQ"     "\n"
            "+MAP"     "\n"
            "=VAL ::"  "\n"
            "=VAL :"   "\n"
            "-MAP"     "\n"
            "-SEQ"     "\n"
            "=VAL :"   "\n"
            "=VAL :b"  "\n"
            "=VAL :"   "\n"
            "-MAP"     "\n"
            "-DOC"     "\n"
            "-STR"     "\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.begin_seq_key_block());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain(":"));
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.add_sibling());
    ___(ps.set_key_scalar_plain("b"));
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(SeqBlckBomUTF8_9_1, HAS_CONTAINER_KEYS,
            "\xef\xbb\xbf- ? ? - - b\n"
            ,
            "- ?\n"
            "    ?\n"
            "      - - b\n"
            "    : \n"
            "  : \n"
            ,
            "+STR\n"
            "+DOC\n"
            "+SEQ\n"
            "+MAP\n"
            "+MAP\n"
            "+SEQ\n"
            "+SEQ\n"
            "=VAL :b\n"
            "-SEQ\n"
            "-SEQ\n"
            "=VAL :\n"
            "-MAP\n"
            "=VAL :\n"
            "-MAP\n"
            "-SEQ\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.begin_map_key_block());
    ___(ps.begin_seq_key_block());
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_seq_block());
    ___(ps.end_seq_block());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.end_map_block());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


ENGINE_TEST(SeqBlckBomUTF8_10_0, HAS_CONTAINER_KEYS,
            "- ? - -"
            ,
            "- ?\n"
            "    - - \n"
            "  : \n"
            ,
            "+STR\n"
            "+DOC\n"
            "+SEQ\n"
            "+MAP\n"
            "+SEQ\n"
            "+SEQ\n"
            "=VAL :\n"
            "-SEQ\n"
            "-SEQ\n"
            "=VAL :\n"
            "-MAP\n"
            "-SEQ\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.begin_seq_key_block());
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.end_seq_block());
    ___(ps.end_seq_block());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(SeqBlckBomUTF8_10_1, HAS_CONTAINER_KEYS,
            "\xef\xbb\xbf- ? - -"
            ,
            "- ?\n"
            "    - - \n"
            "  : \n"
            ,
            "+STR\n"
            "+DOC\n"
            "+SEQ\n"
            "+MAP\n"
            "+SEQ\n"
            "+SEQ\n"
            "=VAL :\n"
            "-SEQ\n"
            "-SEQ\n"
            "=VAL :\n"
            "-MAP\n"
            "-SEQ\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.begin_seq_key_block());
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.end_seq_block());
    ___(ps.end_seq_block());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(SeqBlckBomUTF8_11_0, HAS_CONTAINER_KEYS,
            "- ? - ? - -"
            ,
            "- ?\n"
            "    - ?\n"
            "        - - \n"
            "      : \n"
            "  : \n"
            ,
            "+STR\n"
            "+DOC\n"
            "+SEQ\n"
            "+MAP\n"
            "+SEQ\n"
            "+MAP\n"
            "+SEQ\n"
            "+SEQ\n"
            "=VAL :\n"
            "-SEQ\n"
            "-SEQ\n"
            "=VAL :\n"
            "-MAP\n"
            "-SEQ\n"
            "=VAL :\n"
            "-MAP\n"
            "-SEQ\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.begin_seq_key_block());
    ___(ps.begin_map_val_block());
    ___(ps.begin_seq_key_block());
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.end_seq_block());
    ___(ps.end_seq_block());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(SeqBlckBomUTF8_11_1, HAS_CONTAINER_KEYS,
            "\xef\xbb\xbf- ? - ? - -"
            ,
            "- ?\n"
            "    - ?\n"
            "        - - \n"
            "      : \n"
            "  : \n"
            ,
            "+STR\n"
            "+DOC\n"
            "+SEQ\n"
            "+MAP\n"
            "+SEQ\n"
            "+MAP\n"
            "+SEQ\n"
            "+SEQ\n"
            "=VAL :\n"
            "-SEQ\n"
            "-SEQ\n"
            "=VAL :\n"
            "-MAP\n"
            "-SEQ\n"
            "=VAL :\n"
            "-MAP\n"
            "-SEQ\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.begin_seq_key_block());
    ___(ps.begin_map_val_block());
    ___(ps.begin_seq_key_block());
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.end_seq_block());
    ___(ps.end_seq_block());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}



//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

struct TestNonFirstDashBOM : public testing::TestWithParam<bomspec> {};

template<class T>
static std::string namefor(testing::TestParamInfo<T> const& pinfo) // NOLINT
{
    return namefor(pinfo.param);
}
INSTANTIATE_TEST_SUITE_P(_, TestNonFirstDashBOM,
                         testing::ValuesIn(bomspecs.begin(), bomspecs.end()),
                         namefor<bomspec>);

static void test_non_first_dash_bom_success(csubstr fmt, csubstr bom)
{
    std::string src = formatrs<std::string>(fmt, bom);
    Tree t;
    ExpectError::check_success(&t, [&]{
        parse_in_place(to_substr(src), &t);
        ConstNodeRef r = t.rootref();
        EXPECT_TRUE(r.is_seq());
        EXPECT_EQ(r[0].val(), "a");
        EXPECT_EQ(r[1].val(), "b");
    });
}

static void test_non_first_dash_bom_error(csubstr fmt, csubstr bom, Location loc)
{
    std::string src = formatrs<std::string>(fmt, bom);
    Tree t;
    ExpectError::check_error_parse(&t, [&]{
        parse_in_place(to_substr(src), &t);
    }, loc);
}

TEST_P(TestNonFirstDashBOM, success_prevline)
{
    const bomspec p = GetParam();
    SCOPED_TRACE(p.name);
    csubstr fmt("{}\n"
                "- a\n"
                "- b\n");
    if(p.supported)
        test_non_first_dash_bom_success(fmt, p.bom);
    else
        test_non_first_dash_bom_error(fmt, p.bom, Location(1, 1));
}

TEST_P(TestNonFirstDashBOM, success_before_no_spaces)
{
    const bomspec p = GetParam();
    SCOPED_TRACE(p.name);
    csubstr fmt("{}- a\n"
                "- b\n");
    if(p.supported)
        test_non_first_dash_bom_success(fmt, p.bom);
    else
        test_non_first_dash_bom_error(fmt, p.bom, Location(1, 1));
}

TEST_P(TestNonFirstDashBOM, success_before_interleaved_spaces)
{
    const bomspec p = GetParam();
    SCOPED_TRACE(p.name);
    csubstr fmt("{}   - a\n"
                "   - b\n");
    if(p.supported)
        test_non_first_dash_bom_success(fmt, p.bom);
    else
        test_non_first_dash_bom_error(fmt, p.bom, Location(1, 1));
}

TEST_P(TestNonFirstDashBOM, err_after)
{
    const bomspec p = GetParam();
    if(p.name == "NOBOM")
        return;
    SCOPED_TRACE(p.name);
    csubstr fmt("   - b\n"
                "{}   - a\n");
    if(p.supported)
    {
        size_t expected_col = p.name == "UTF8" ? 7 : 1; // FIXME
        test_non_first_dash_bom_error(fmt, p.bom, Location(2, expected_col));
    }
    else
    {
        test_non_first_dash_bom_error(fmt, p.bom, Location(2, 1));
    }
}

TEST_P(TestNonFirstDashBOM, err_before)
{
    const bomspec p = GetParam();
    SCOPED_TRACE(p.name);
    csubstr fmt("{}&a - a\n"
                "   - b\n");
    size_t expected_col = p.supported ? p.bom.len + 4 : 1; // FIXME
    test_non_first_dash_bom_error(fmt, p.bom, Location(1, expected_col));
}

} // namespace yml
} // namespace c4
