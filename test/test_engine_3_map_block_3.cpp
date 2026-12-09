#include "./test_lib/test_engine.hpp"
C4_SUPPRESS_WARNING_MSVC(4702) // unreachable code

// WARNING: don't use raw string literals -- g++4.8 cannot accept them
// as macro arguments

RYML_DEFINE_TEST_MAIN()

namespace c4 {
namespace yml {

static const bool singleline = false; // NOLINT
using Loc = Location;

ENGINE_TEST(Ind0ScalarOk,
            "map:\n a\n"
            ,
            "map: a\n"
            ,
            ""
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :map\n"
            "=VAL :a\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("map"));
    ___(ps.set_val_scalar_plain("a"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST_ERRLOC(Ind0Scalar, Loc(2, 2), "map:\na")
ENGINE_TEST_ERRLOC(Ind0Anch, Loc(3, 1), "map:\n&a")
ENGINE_TEST_ERRLOC(Ind0AnchTag, Loc(3, 1), "map:\n&a !t")
ENGINE_TEST_ERRLOC(Ind0AnchTag1, Loc(4, 1), "map:\n&a\n!t")
ENGINE_TEST_ERRLOC(Ind0TagAnch, Loc(3, 1), "map:\n!t &a")
ENGINE_TEST_ERRLOC(Ind0TagAnch1, Loc(4, 1), "map:\n!t\n&a")
ENGINE_TEST_ERRLOC(Ind0AnchScalar, Loc(2, 5), "map:\n&a v")
ENGINE_TEST_ERRLOC(Ind0AnchScalar1, Loc(3, 2), "map:\n&a\nv")
ENGINE_TEST_ERRLOC(Ind0TagScalar, Loc(2, 5), "map:\n!t v")
ENGINE_TEST_ERRLOC(Ind0TagScalar1, Loc(3, 2), "map:\n!t\nv")
ENGINE_TEST_ERRLOC(Ind0AnchTagScalar, Loc(2, 8), "map:\n&a !t v")
ENGINE_TEST_ERRLOC(Ind0TagAnchScalar, Loc(2, 8), "map:\n!t &a v")
ENGINE_TEST_ERRLOC(Ind0AnchTagScalar1, Loc(4, 2), "map:\n&a\n!t\nv")
ENGINE_TEST_ERRLOC(Ind0TagAnchScalar1, Loc(4, 2), "map:\n!t\n&a\nv")

ENGINE_TEST_ERRLOC(Ind0ScalarDoc, Loc(2, 2), "map:\na\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0AnchDoc, Loc(3, 1), "map:\n&a\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0AnchTagDoc, Loc(3, 1), "map:\n&a !t\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0TagAnchDoc, Loc(3, 1), "map:\n!t &a\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0AnchTagDoc1, Loc(4, 1), "map:\n&a\n!t\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0TagAnchDoc1, Loc(4, 1), "map:\n!t\n&a\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0AnchScalarDoc, Loc(2, 5), "map:\n&a v\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0TagScalarDoc, Loc(3, 1), "map:\n!t v--- a\n")
ENGINE_TEST_ERRLOC(Ind0AnchScalarDoc1, Loc(3, 2), "map:\n&a\nv\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0TagScalarDoc1, Loc(4, 1), "map:\n!t\nv--- a\n")
ENGINE_TEST_ERRLOC(Ind0AnchTagScalarDoc, Loc(3, 1), "map:\n&a !t v--- a\n")
ENGINE_TEST_ERRLOC(Ind0TagAnchScalarDoc, Loc(3, 1), "map:\n!t &a v--- a\n")
ENGINE_TEST_ERRLOC(Ind0AnchTagScalarDoc1, Loc(5, 1), "map:\n&a\n!t\nv--- a\n")
ENGINE_TEST_ERRLOC(Ind0TagAnchScalarDoc1, Loc(5, 1), "map:\n!t\n&a\nv--- a\n")


ENGINE_TEST(Ind0Map,
            "map:\n a: b\n"
            ,
            "map:\n  a: b\n"
            ,
            ""
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :map\n"
            "+MAP\n"
            "=VAL :a\n"
            "=VAL :b\n"
            "-MAP\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("map"));
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_map_block());
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST_ERRLOC(Ind0AnchMap, Loc(3, 2), "map:\n&a\na:\n")
ENGINE_TEST_ERRLOC(Ind0TagMap, Loc(3, 2), "map:\n!t\na:\n")
ENGINE_TEST_ERRLOC(Ind0AnchTagMap, Loc(3, 2), "map:\n&a !t\na:\n")
ENGINE_TEST_ERRLOC(Ind0TagAnchMap, Loc(3, 2), "map:\n!t &a\na:\n")
ENGINE_TEST_ERRLOC(Ind0AnchTagMap1, Loc(4, 2), "map:\n&a\n!t\na:\n")
ENGINE_TEST_ERRLOC(Ind0TagAnchMap1, Loc(4, 2), "map:\n!t\n&a\na:\n")

ENGINE_TEST_ERRLOC(Ind0AnchMapDoc, Loc(3, 2), "map:\n&a\na:\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0TagMapDoc, Loc(3, 2), "map:\n!t\na:\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0AnchTagMapDoc, Loc(3, 2), "map:\n&a !t\na:\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0TagAnchMapDoc, Loc(3, 2), "map:\n!t &a\na:\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0AnchTagMap1Doc, Loc(4, 2), "map:\n&a\n!t\na:\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0TagAnchMap1Doc, Loc(4, 2), "map:\n!t\n&a\na:\n--- a\n")


ENGINE_TEST(Ind0IndlSeq,
            "map:\n- a\n"
            ,
            "map:\n  - a\n"
            ,
            ""
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :map\n"
            "+SEQ\n"
            "=VAL :a\n"
            "-SEQ\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("map"));
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_scalar_plain("a"));
    ___(ps.end_seq_block());
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST_ERRLOC(Ind0AnchIndlSeq, Loc(3, 1), "map:\n&a\n- a\n")
ENGINE_TEST_ERRLOC(Ind0TagIndlSeq, Loc(3, 1), "map:\n!t\n- a\n")
ENGINE_TEST_ERRLOC(Ind0AnchTagIndlSeq, Loc(3, 1), "map:\n&a !t\n- a\n")
ENGINE_TEST_ERRLOC(Ind0AnchTagIndlSeq1, Loc(4, 1), "map:\n&a\n!t\n- a\n")
ENGINE_TEST_ERRLOC(Ind0TagAnchIndlSeq, Loc(3, 1), "map:\n!t &a\n- a\n")
ENGINE_TEST_ERRLOC(Ind0TagAnchIndlSeq1, Loc(4, 1), "map:\n!t\n&a\n- a\n")
ENGINE_TEST_ERRLOC(Ind0AnchIndlSeqDoc, Loc(3, 1), "map:\n&a\n- a\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0TagIndlSeqDoc, Loc(3, 1), "map:\n!t\n- a\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0AnchTagIndlSeqDoc, Loc(3, 1), "map:\n&a !t\n- a\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0AnchTagIndlSeq1Doc, Loc(4, 1), "map:\n&a\n!t\n- a\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0TagAnchIndlSeqDoc, Loc(3, 1), "map:\n!t &a\n- a\n--- a\n")
ENGINE_TEST_ERRLOC(Ind0TagAnchIndlSeq1Doc, Loc(4, 1), "map:\n!t\n&a\n- a\n--- a\n")


ENGINE_TEST(Ind0AnchIndlSeqOk,
            "map:\n &a\n - a\n"
            ,
            "map: &a\n  - a\n"
            ,
            ""
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :map\n"
            "+SEQ &a\n"
            "=VAL :a\n"
            "-SEQ\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("map"));
    ___(ps.set_val_anchor("a"));
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_scalar_plain("a"));
    ___(ps.end_seq_block());
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(Ind0AnchTagIndlSeqOk,
            "map:\n &a !t\n - a\n"
            ,
            "map: &a !t\n  - a\n"
            ,
            ""
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :map\n"
            "+SEQ &a <!t>\n"
            "=VAL :a\n"
            "-SEQ\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("map"));
    ___(ps.set_val_anchor("a"));
    ___(ps.set_val_tag("!t"));
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_scalar_plain("a"));
    ___(ps.end_seq_block());
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(Ind0TagAnchIndlSeqOk,
            "map:\n !t\n &a\n - a\n"
            ,
            "map: &a !t\n  - a\n"
            ,
            ""
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :map\n"
            "+SEQ &a <!t>\n"
            "=VAL :a\n"
            "-SEQ\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("map"));
    ___(ps.set_val_anchor("a"));
    ___(ps.set_val_tag("!t"));
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_scalar_plain("a"));
    ___(ps.end_seq_block());
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


//-----------------------------------------------------------------------------
ENGINE_TEST(UnkToMapDoubleAnnot0_0,
            "!t\n&a !t k: v\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP <!t>\n"
            "=VAL &a <!t> :k\n"
            "=VAL :v\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.set_val_tag("!t"));
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a"));
    ___(ps.set_key_tag("!t"));
    ___(ps.set_key_scalar_plain("k"));
    ___(ps.set_val_scalar_plain("v"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(UnkToMapDoubleAnnot0_1,
            "map: !t\n  &a !t k: v\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :map\n"
            "+MAP <!t>\n"
            "=VAL &a <!t> :k\n"
            "=VAL :v\n"
            "-MAP\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("map"));
    ___(ps.set_val_tag("!t"));
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a"));
    ___(ps.set_key_tag("!t"));
    ___(ps.set_key_scalar_plain("k"));
    ___(ps.set_val_scalar_plain("v"));
    ___(ps.end_map_block());
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(UnkToMapDoubleAnnot0_2,
            "!t\n&!a !t k: v\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP <!t>\n"
            "=VAL &!a <!t> :k\n"
            "=VAL :v\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.set_val_tag("!t"));
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("!a"));
    ___(ps.set_key_tag("!t"));
    ___(ps.set_key_scalar_plain("k"));
    ___(ps.set_val_scalar_plain("v"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


//-----------------------------------------------------------------------------

ENGINE_TEST_ERRLOC(ErrDoubleColon0_1, Loc(1, 16),
                   "- &a vv : w  : w2")
ENGINE_TEST_ERRLOC(ErrDoubleColon0_2, Loc(1, 11),
                   "- &a *v : w  : w2")
ENGINE_TEST_ERRLOC(ErrDoubleColon0_3, Loc(1, 16),
                   "- *aavv : w  : w2")
ENGINE_TEST_ERRLOC(ErrDoubleColon0_4, Loc(2, 13),
                   "- &a\n"
                   "  *a : w  : w2")
ENGINE_TEST(ErrDoubleColon0_5,
            "- &a\n"
            "  *a : w\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+SEQ <!t>\n"
            "+MAP &a\n"
            "=ALI *a\n"
            "=VAL :w\n"
            "-MAP\n"
            "-SEQ\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_anchor("a"));
    ___(ps.begin_map_val_block());
    ___(ps.set_key_ref("*a"));
    ___(ps.set_val_scalar_plain("w"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


//-----------------------------------------------------------------------------

ENGINE_TEST_ERRLOC(BlockSameLine0Err, Location(5+1,1,6+1), "a: b: c")
ENGINE_TEST_ERRLOC(BlockSameLine1Err, Location(5+1,1,6+1), "a: b: ")
ENGINE_TEST_ERRLOC(BlockSameLine2Err, Location(5,1,6), "a: b:")
ENGINE_TEST_ERRLOC(BlockSameLine3Err, Location(2,1,3), ": : :")
ENGINE_TEST_ERRLOC(BlockSameLine4Err, Location(2,1,3), ": : : :")
ENGINE_TEST_ERRLOC(BlockSameLine5Err, Location(9+1,1,10+1), "'a': 'b': 'c'")
ENGINE_TEST_ERRLOC(BlockSameLine6Err, Location(9+1,1,10+1), "\"a\": \"b\": \"c\"")
ENGINE_TEST(BlockSameLine7, HAS_MULTILINE_SCALAR,
            ""
            "? |-\n"
            " a\n"
            ": b: c\n"
            ""
            ,
            ""
            "? |-\n"
            "  a\n"
            ":\n"
            "  b: c\n"
            ""
            ,
            ""
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL |a\n"
            "+MAP\n"
            "=VAL :b\n"
            "=VAL :c\n"
            "-MAP\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_literal("a"));
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("b"));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.end_map_block());
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST_ERRLOC(ErrDoubleColon4_0, Location(1, 4),
                   "a: ? b\n"
                   "")
ENGINE_TEST_ERRLOC(ErrDoubleColon4_1, Location(1, 4),
                   "a: ? b: 1\n"
                   "")
ENGINE_TEST(ErrDoubleColon4_2, HAS_CONTAINER_KEYS,
            "a:\n"
            "  ? b: 1\n"
            ,
            "a:\n"
            "  ?\n"
            "    b: 1\n"
            "  : \n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :a\n"
            "+MAP\n"
            "+MAP\n"
            "=VAL :b\n"
            "=VAL :1\n"
            "-MAP\n"
            "=VAL :\n"
            "-MAP\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n"
            "")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.begin_map_val_block());
    ___(ps.begin_map_key_block());
    ___(ps.set_key_scalar_plain("b"));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.end_map_block());
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


ENGINE_TEST_ERRLOC(ErrMultilineKey0_0u, Location(2, 6),
                   "a\n"
                   "  b c: scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey0_1u, Location(2, 9),
                   "'a\n"
                   "  b c': scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey0_2u, Location(2, 9),
                   "\"a\n"
                   "  b c\": scalarrrr\n")

ENGINE_TEST_ERRLOC(ErrMultilineKey0_0mb, Location(3, 6),
                   "k: v\n"
                   "a\n"
                   "  b c: scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey0_1mb, Location(3, 1),
                   "k: v\n"
                   "'a\n"
                   "  b c': scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey0_2mb, Location(3, 1),
                   "k: v\n"
                   "\"a\n"
                   "  b c\": scalarrrr\n")


ENGINE_TEST_ERRLOC(ErrMultilineKey1_0s, Location(1, 9),
                   "a: b c: scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey1_0, Location(2, 4),
                   "a: b\n"
                   "  c: scalarrrr\n")

ENGINE_TEST_ERRLOC(ErrMultilineKey1_1s, Location(1, 11),
                   "a: 'b c': scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey1_1, Location(2, 7),
                   "a: 'b\n"
                   "  c': scalarrrr\n")

ENGINE_TEST_ERRLOC(ErrMultilineKey1_2s, Location(1, 11),
                   "a: \"b c\": scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey1_2, Location(2, 7),
                   "a: \"b\n"
                   "  c\": scalarrrr\n")

ENGINE_TEST_ERRLOC(ErrMultilineKey1_3s, Location(1, 7),
                   "a: *b c: scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey1_3, Location(2, 3),
                   "a: *b\n"
                   "  c: scalarrrr\n")


ENGINE_TEST_ERRLOC(ErrMultilineKey1sq_0s, Location(1, 11),
                   "'a': b c: scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey1sq_0, Location(2, 4),
                   "'a': b\n"
                   "  c: scalarrrr\n")

ENGINE_TEST_ERRLOC(ErrMultilineKey1sq_1s, Location(1, 13),
                   "'a': 'b c': scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey1sq_1, Location(2, 7),
                   "'a': 'b\n"
                   "  c': scalarrrr\n")

ENGINE_TEST_ERRLOC(ErrMultilineKey1sq_2s, Location(1, 13),
                   "'a': \"b c\": scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey1sq_2, Location(2, 7),
                   "'a': \"b\n"
                   "  c\": scalarrrr\n")

ENGINE_TEST_ERRLOC(ErrMultilineKey1sq_3s, Location(1, 9),
                   "'a': *b c: scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey1sq_3, Location(2, 3),
                   "'a': *b\n"
                   "  c: scalarrrr\n")


ENGINE_TEST_ERRLOC(ErrMultilineKey1dq_0s, Location(1, 11),
                   "\"a\": b c: scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey1dq_0, Location(2, 4),
                   "\"a\": b\n"
                   "  c: scalarrrr\n")

ENGINE_TEST_ERRLOC(ErrMultilineKey1dq_1s, Location(1, 13),
                   "\"a\": \"b c\": scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey1dq_1, Location(2, 7),
                   "\"a\": \"b\n"
                   "  c\": scalarrrr\n")

ENGINE_TEST_ERRLOC(ErrMultilineKey1dq_2s, Location(1, 13),
                   "\"a\": \"b c\": scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey1dq_2, Location(2, 7),
                   "\"a\": \"b\n"
                   "  c\": scalarrrr\n")

ENGINE_TEST_ERRLOC(ErrMultilineKey1dq_3s, Location(1, 9),
                   "\"a\": *b c: scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey1dq_3, Location(2, 3),
                   "\"a\": *b\n"
                   "  c: scalarrrr\n")


ENGINE_TEST_ERRLOC(ErrMultilineKey2_0, Location(2, 4),
                   "? b\n"
                   "  c: scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey2_1, Location(2, 7),
                   "? 'b\n"
                   "  c': scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey2_2, Location(2, 7),
                   "? \"b\n"
                   "  c\": scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey2_3, Location(2, 1),
                   "? *b\n"
                   "  c: scalarrrr\n")

ENGINE_TEST_ERRLOC(ErrMultilineKey3_0, Location(3, 4+2),
                   "a:\n"
                   "  ? b\n"
                   "    c: scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey3_1, Location(3, 7+2),
                   "a:\n"
                   "  ? 'b\n"
                   "    c': scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey3_2, Location(3, 7+2),
                   "a:\n"
                   "  ? \"b\n"
                   "    c\": scalarrrr\n")
ENGINE_TEST_ERRLOC(ErrMultilineKey3_3, Location(3, 4+2),
                   "a:\n"
                   "  ? b\n"
                   "    c: scalarrrr\n")


//-----------------------------------------------------------------------------

ENGINE_TEST(IndentlessSeqActuallyRemovesIndl, HAS_CONTAINER_KEYS,
            "indentless:\n"
            "- {}:\n"
            "  : val0\n"
            "  ? -\n"
            "  : val1\n"
            ,
            "indentless:\n"
            "  - ? {}\n"
            "    : \n"
            "    : val0\n"
            "    ?\n"
            "      - \n"
            "    : val1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :indentless\n"
            "+SEQ\n"
            "+MAP\n"
            "+MAP {}\n"
            "-MAP\n"
            "=VAL :\n"
            "=VAL :\n"
            "=VAL :val0\n"
            "+SEQ\n"
            "=VAL :\n"
            "-SEQ\n"
            "=VAL :val1\n"
            "-MAP\n"
            "-SEQ\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n"
            "")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("indentless"));
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.begin_map_key_flow());
    ___(ps.end_map_flow(singleline));
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.add_sibling());
    ___(ps.set_key_scalar_plain_empty());
    ___(ps.set_val_scalar_plain("val0"));
    ___(ps.add_sibling());
    ___(ps.begin_seq_key_block());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.end_seq_block());
    ___(ps.set_val_scalar_plain("val1"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

} // namespace yml
} // namespace c4
