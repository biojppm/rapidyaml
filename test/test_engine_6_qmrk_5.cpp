#include "./test_lib/test_engine.hpp"
C4_SUPPRESS_WARNING_MSVC_WITH_PUSH(4702)

// WARNING: don't use raw string literals -- g++4.8 cannot accept them
// as macro arguments

RYML_DEFINE_TEST_MAIN()

namespace c4 {
namespace yml {


//static constexpr const bool multiline = true;
static constexpr const bool singleline = false;


//-----------------------------------------------------------------------------

ENGINE_TEST_ERRLOC(QmrkRefWithTag, Location(1, 10), "? !t *ref\n")
ENGINE_TEST_ERRLOC(QmrkRefWithAnch, Location(1, 10), "? &a *ref\n")
ENGINE_TEST_ERRLOC(QmrkRefWithTagAnch, Location(1, 13), "? &a !t *ref\n")
ENGINE_TEST_ERRLOC(QmrkRefWithAnchTag, Location(1, 13), "? !t &a *ref\n")

ENGINE_TEST_ERRLOC(QmrkRefWithTag1, Location(2, 7), "? !t\n  *ref\n")
ENGINE_TEST_ERRLOC(QmrkRefWithAnch1, Location(2, 7), "? &a\n  *ref\n")
ENGINE_TEST_ERRLOC(QmrkRefWithTagAnch1, Location(2, 7), "? &a !t\n  *ref\n")
ENGINE_TEST_ERRLOC(QmrkRefWithAnchTag1, Location(2, 7), "? !t &a\n  *ref\n")

ENGINE_TEST(MapKeyBlock4Ref1_0, HAS_CONTAINER_KEYS,
            "? &mapanchor\n"
            "  *ref : bar\n"
            ": baz\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+MAP &mapanchor\n"
            "=ALI *ref\n"
            "=VAL :bar\n"
            "-MAP\n"
            "=VAL :baz\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("mapanchor"));
    ___(ps.begin_map_key_block());
    ___(ps.set_key_ref("*ref"));
    ___(ps.set_val_scalar_plain("bar"));
    ___(ps.end_map_block());
    ___(ps.set_val_scalar_plain("baz"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(MapKeyBlock4Ref1_1, HAS_CONTAINER_KEYS,
            "? !t\n"
            "  *ref : bar\n"
            ": baz\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+MAP <!t>\n"
            "=ALI *ref\n"
            "=VAL :bar\n"
            "-MAP\n"
            "=VAL :baz\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_tag("!t"));
    ___(ps.begin_map_key_block());
    ___(ps.set_key_ref("*ref"));
    ___(ps.set_val_scalar_plain("bar"));
    ___(ps.end_map_block());
    ___(ps.set_val_scalar_plain("baz"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(MapKeyBlock4Ref1_2, HAS_CONTAINER_KEYS,
            "? &a !t\n"
            "  *ref : bar\n"
            ": baz\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+MAP &a <!t>\n"
            "=ALI *ref\n"
            "=VAL :bar\n"
            "-MAP\n"
            "=VAL :baz\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a"));
    ___(ps.set_key_tag("!t"));
    ___(ps.begin_map_key_block());
    ___(ps.set_key_ref("*ref"));
    ___(ps.set_val_scalar_plain("bar"));
    ___(ps.end_map_block());
    ___(ps.set_val_scalar_plain("baz"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


//-----------------------------------------------------------------------------

ENGINE_TEST(MapKeyBlock5AllPlain,
            HAS_CONTAINER_KEYS,
            "? &mapanchor !maptag\n"
            "  &keyanchor !keytag foo: bar\n"
            ": baz\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+MAP &mapanchor <!maptag>\n"
            "=VAL &keyanchor <!keytag> :foo\n"
            "=VAL :bar\n"
            "-MAP\n"
            "=VAL :baz\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("mapanchor"));
    ___(ps.set_key_tag("!maptag"));
    ___(ps.begin_map_key_block());
    ___(ps.set_key_anchor("keyanchor"));
    ___(ps.set_key_tag("!keytag"));
    ___(ps.set_key_scalar_plain("foo"));
    ___(ps.set_val_scalar_plain("bar"));
    ___(ps.end_map_block());
    ___(ps.set_val_scalar_plain("baz"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(MapKeyBlock5AllSquo,
            HAS_CONTAINER_KEYS,
            "? &mapanchor !maptag\n"
            "  &keyanchor !keytag 'foo': bar\n"
            ": baz\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+MAP &mapanchor <!maptag>\n"
            "=VAL &keyanchor <!keytag> 'foo\n"
            "=VAL :bar\n"
            "-MAP\n"
            "=VAL :baz\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("mapanchor"));
    ___(ps.set_key_tag("!maptag"));
    ___(ps.begin_map_key_block());
    ___(ps.set_key_anchor("keyanchor"));
    ___(ps.set_key_tag("!keytag"));
    ___(ps.set_key_scalar_squoted("foo"));
    ___(ps.set_val_scalar_plain("bar"));
    ___(ps.end_map_block());
    ___(ps.set_val_scalar_plain("baz"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(MapKeyBlock5AllDquo,
            HAS_CONTAINER_KEYS,
            "? &mapanchor !maptag\n"
            "  &keyanchor !keytag \"foo\": bar\n"
            ": baz\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+MAP &mapanchor <!maptag>\n"
            "=VAL &keyanchor <!keytag> \"foo\n"
            "=VAL :bar\n"
            "-MAP\n"
            "=VAL :baz\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("mapanchor"));
    ___(ps.set_key_tag("!maptag"));
    ___(ps.begin_map_key_block());
    ___(ps.set_key_anchor("keyanchor"));
    ___(ps.set_key_tag("!keytag"));
    ___(ps.set_key_scalar_dquoted("foo"));
    ___(ps.set_val_scalar_plain("bar"));
    ___(ps.end_map_block());
    ___(ps.set_val_scalar_plain("baz"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


//-----------------------------------------------------------------------------

ENGINE_TEST(MapKeyBlock6_0_plain,
            "&ma !mt\n"
            "&ka1 !kt1 k: c\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP &ma <!mt>\n"
            "=VAL &ka1 <!kt1> :k\n"
            "=VAL :c\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.set_val_anchor("ma"));
    ___(ps.set_val_tag("!mt"));
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("ka1"));
    ___(ps.set_key_tag("!kt1"));
    ___(ps.set_key_scalar_plain("k"));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(MapKeyBlock6_0_squoted,
            "&ma !mt\n"
            "&ka1 !kt1 'k': c\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP &ma <!mt>\n"
            "=VAL &ka1 <!kt1> 'k\n"
            "=VAL :c\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.set_val_anchor("ma"));
    ___(ps.set_val_tag("!mt"));
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("ka1"));
    ___(ps.set_key_tag("!kt1"));
    ___(ps.set_key_scalar_squoted("k"));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(MapKeyBlock6_0_dquoted,
            "&ma !mt\n"
            "&ka1 !kt1 \"k\": c\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP &ma <!mt>\n"
            "=VAL &ka1 <!kt1> \"k\n"
            "=VAL :c\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.set_val_anchor("ma"));
    ___(ps.set_val_tag("!mt"));
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("ka1"));
    ___(ps.set_key_tag("!kt1"));
    ___(ps.set_key_scalar_dquoted("k"));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(MapKeyBlock6_0_flowseq,
            HAS_CONTAINER_KEYS,
            "&ma !mt\n"
            "&ka0 !kt0 []: b\n"
            ,
            "&ma !mt\n"
            "? &ka0 !kt0 []\n"
            ": b\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP &ma <!mt>\n"
            "+SEQ [] &ka0 <!kt0>\n"
            "-SEQ\n"
            "=VAL :b\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.set_val_anchor("ma"));
    ___(ps.set_val_tag("!mt"));
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("ka0"));
    ___(ps.set_key_tag("!kt0"));
    ___(ps.begin_seq_key_flow());
    ___(ps.end_seq_flow(singleline));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(MapKeyBlock6_0_flowmap,
            HAS_CONTAINER_KEYS,
            "&ma !mt\n"
            "&ka1 !kt1 {}: c\n"
            ,
            "&ma !mt\n"
            "? &ka1 !kt1 {}\n"
            ": c\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP &ma <!mt>\n"
            "+MAP {} &ka1 <!kt1>\n"
            "-MAP\n"
            "=VAL :c\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.set_val_anchor("ma"));
    ___(ps.set_val_tag("!mt"));
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("ka1"));
    ___(ps.set_key_tag("!kt1"));
    ___(ps.begin_map_key_flow());
    ___(ps.end_map_flow(singleline));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


//-----------------------------------------------------------------------------

ENGINE_TEST(MapKeyBlock6_1_plain,
            "? &ma !mt\n"
            "&ka !kt k: b\n"
            ,
            "&ma !mt : \n"
            "&ka !kt k: b\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL &ma <!mt> :\n"
            "=VAL :\n"
            "=VAL &ka <!kt> :k\n"
            "=VAL :b\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("ma"));
    ___(ps.set_key_tag("!mt"));
    ___(ps.set_key_scalar_plain_empty());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("ka"));
    ___(ps.set_key_tag("!kt"));
    ___(ps.set_key_scalar_plain("k"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(MapKeyBlock6_1_squoted,
            "? &ma !mt\n"
            "&ka !kt 'k': b\n"
            ,
            "&ma !mt : \n"
            "&ka !kt 'k': b\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL &ma <!mt> :\n"
            "=VAL :\n"
            "=VAL &ka <!kt> 'k\n"
            "=VAL :b\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("ma"));
    ___(ps.set_key_tag("!mt"));
    ___(ps.set_key_scalar_plain_empty());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("ka"));
    ___(ps.set_key_tag("!kt"));
    ___(ps.set_key_scalar_squoted("k"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(MapKeyBlock6_1_dquoted,
            "? &ma !mt\n"
            "&ka !kt \"k\": b\n"
            ,
            "&ma !mt : \n"
            "&ka !kt \"k\": b\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL &ma <!mt> :\n"
            "=VAL :\n"
            "=VAL &ka <!kt> \"k\n"
            "=VAL :b\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("ma"));
    ___(ps.set_key_tag("!mt"));
    ___(ps.set_key_scalar_plain_empty());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("ka"));
    ___(ps.set_key_tag("!kt"));
    ___(ps.set_key_scalar_dquoted("k"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(MapKeyBlock6_1_flowseq,
            HAS_CONTAINER_KEYS,
            "? &ma !mt\n"
            "&ka !kt []: b\n"
            ,
            "&ma !mt : \n"
            "? &ka !kt []\n"
            ": b\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL &ma <!mt> :\n"
            "=VAL :\n"
            "+SEQ [] &ka <!kt>\n"
            "-SEQ\n"
            "=VAL :b\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("ma"));
    ___(ps.set_key_tag("!mt"));
    ___(ps.set_key_scalar_plain_empty());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("ka"));
    ___(ps.set_key_tag("!kt"));
    ___(ps.begin_seq_key_flow());
    ___(ps.end_seq_flow(singleline));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(MapKeyBlock6_1_flowmap,
            HAS_CONTAINER_KEYS,
            "? &ma !mt\n"
            "&ka !kt {}: b\n"
            ,
            "&ma !mt : \n"
            "? &ka !kt {}\n"
            ": b\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL &ma <!mt> :\n"
            "=VAL :\n"
            "+MAP {} &ka <!kt>\n"
            "-MAP\n"
            "=VAL :b\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("ma"));
    ___(ps.set_key_tag("!mt"));
    ___(ps.set_key_scalar_plain_empty());
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("ka"));
    ___(ps.set_key_tag("!kt"));
    ___(ps.begin_map_key_flow());
    ___(ps.end_map_flow(singleline));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


//-----------------------------------------------------------------------------

ENGINE_TEST(MapKeyBlock6_2_plain,
            "? &ma !mt\n"
            ": &va !vt\n"
            "&ka !kt k: b\n"
            ,
            "&ma !mt : &va !vt \n"
            "&ka !kt k: b\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL &ma <!mt> :\n"
            "=VAL &va <!vt> :\n"
            "=VAL &ka <!kt> :k\n"
            "=VAL :b\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("ma"));
    ___(ps.set_key_tag("!mt"));
    ___(ps.set_key_scalar_plain_empty());
    ___(ps.set_val_anchor("va"));
    ___(ps.set_val_tag("!vt"));
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("ka"));
    ___(ps.set_key_tag("!kt"));
    ___(ps.set_key_scalar_plain("k"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(MapKeyBlock6_2_squoted,
            "? &ma !mt\n"
            ": &va !vt\n"
            "&ka !kt 'k': b\n"
            ,
            "&ma !mt : &va !vt \n"
            "&ka !kt 'k': b\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL &ma <!mt> :\n"
            "=VAL &va <!vt> :\n"
            "=VAL &ka <!kt> 'k\n"
            "=VAL :b\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("ma"));
    ___(ps.set_key_tag("!mt"));
    ___(ps.set_key_scalar_plain_empty());
    ___(ps.set_val_anchor("va"));
    ___(ps.set_val_tag("!vt"));
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("ka"));
    ___(ps.set_key_tag("!kt"));
    ___(ps.set_key_scalar_squoted("k"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(MapKeyBlock6_2_dquoted,
            "? &ma !mt\n"
            ": &va !vt\n"
            "&ka !kt \"k\": b\n"
            ,
            "&ma !mt : &va !vt \n"
            "&ka !kt \"k\": b\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL &ma <!mt> :\n"
            "=VAL &va <!vt> :\n"
            "=VAL &ka <!kt> \"k\n"
            "=VAL :b\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("ma"));
    ___(ps.set_key_tag("!mt"));
    ___(ps.set_key_scalar_plain_empty());
    ___(ps.set_val_anchor("va"));
    ___(ps.set_val_tag("!vt"));
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("ka"));
    ___(ps.set_key_tag("!kt"));
    ___(ps.set_key_scalar_dquoted("k"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(MapKeyBlock6_2_flowseq,
            HAS_CONTAINER_KEYS,
            "? &ma !mt\n"
            ": &va !vt\n"
            "&ka !kt []: b\n"
            ,
            "&ma !mt : &va !vt \n"
            "? &ka !kt []\n"
            ": b\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL &ma <!mt> :\n"
            "=VAL &va <!vt> :\n"
            "+SEQ [] &ka <!kt>\n"
            "-SEQ\n"
            "=VAL :b\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("ma"));
    ___(ps.set_key_tag("!mt"));
    ___(ps.set_key_scalar_plain_empty());
    ___(ps.set_val_anchor("va"));
    ___(ps.set_val_tag("!vt"));
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("ka"));
    ___(ps.set_key_tag("!kt"));
    ___(ps.begin_seq_key_flow());
    ___(ps.end_seq_flow(singleline));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(MapKeyBlock6_2_flowmap,
            HAS_CONTAINER_KEYS,
            "? &ma !mt\n"
            ": &va !vt\n"
            "&ka !kt {}: b\n"
            ,
            "&ma !mt : &va !vt \n"
            "? &ka !kt {}\n"
            ": b\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL &ma <!mt> :\n"
            "=VAL &va <!vt> :\n"
            "+MAP {} &ka <!kt>\n"
            "-MAP\n"
            "=VAL :b\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("ma"));
    ___(ps.set_key_tag("!mt"));
    ___(ps.set_key_scalar_plain_empty());
    ___(ps.set_val_anchor("va"));
    ___(ps.set_val_tag("!vt"));
    ___(ps.set_val_scalar_plain_empty());
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("ka"));
    ___(ps.set_key_tag("!kt"));
    ___(ps.begin_map_key_flow());
    ___(ps.end_map_flow(singleline));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


//-----------------------------------------------------------------------------

ENGINE_TEST(github759_0_plain, HAS_MULTILINE_SCALAR,
            "? &a !t a\n"
            "\n"
            "  b\n"
            ": c\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL &a <!t> :a\\nb\n"
            "=VAL :c\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n"
            "")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a"));
    ___(ps.set_key_tag("!t"));
    ___(ps.set_key_scalar_plain("a\nb"));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(github759_0_squo, HAS_MULTILINE_SCALAR,
            "? &a !t 'a\n"
            "\n"
            "  b'\n"
            ": c\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL &a <!t> 'a\\nb\n"
            "=VAL :c\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n"
            "")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a"));
    ___(ps.set_key_tag("!t"));
    ___(ps.set_key_scalar_squoted("a\nb"));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(github759_0_dquo, HAS_MULTILINE_SCALAR,
            "? &a !t \"a\n"
            "\n"
            "  b\"\n"
            ": c\n"
            ,
            "&a !t \"a\\nb\": c\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL &a <!t> \"a\\nb\n"
            "=VAL :c\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n"
            "")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a"));
    ___(ps.set_key_tag("!t"));
    ___(ps.set_key_scalar_dquoted("a\nb"));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(github759_1_plain, HAS_MULTILINE_SCALAR,
            "- ? &a !t a\n"
            "\n"
            "    b\n"
            "  : c\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+SEQ\n"
            "+MAP\n"
            "=VAL &a <!t> :a\\nb\n"
            "=VAL :c\n"
            "-MAP\n"
            "-SEQ\n"
            "-DOC\n"
            "-STR\n"
            "")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a"));
    ___(ps.set_key_tag("!t"));
    ___(ps.set_key_scalar_plain("a\nb"));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(github759_1_squo, HAS_MULTILINE_SCALAR,
            "- ? &a !t 'a\n"
            "\n"
            "    b'\n"
            "  : c\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+SEQ\n"
            "+MAP\n"
            "=VAL &a <!t> 'a\\nb\n"
            "=VAL :c\n"
            "-MAP\n"
            "-SEQ\n"
            "-DOC\n"
            "-STR\n"
            "")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a"));
    ___(ps.set_key_tag("!t"));
    ___(ps.set_key_scalar_squoted("a\nb"));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(github759_1_dquo, HAS_MULTILINE_SCALAR,
            "- ? &a !t \"a\n"
            "\n"
            "    b\"\n"
            "  : c\n"
            ,
            "- &a !t \"a\\nb\": c\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+SEQ\n"
            "+MAP\n"
            "=VAL &a <!t> \"a\\nb\n"
            "=VAL :c\n"
            "-MAP\n"
            "-SEQ\n"
            "-DOC\n"
            "-STR\n"
            "")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a"));
    ___(ps.set_key_tag("!t"));
    ___(ps.set_key_scalar_dquoted("a\nb"));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(github759_2_plain, HAS_MULTILINE_SCALAR,
            "- ? &a0 !t a\n"
            "\n"
            "    b\n"
            "  : c\n"
            "  ? &a1 !t A\n"
            "\n"
            "    B\n"
            "  : c\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+SEQ\n"
            "+MAP\n"
            "=VAL &a0 <!t> :a\\nb\n"
            "=VAL :c\n"
            "=VAL &a1 <!t> :A\\nB\n"
            "=VAL :c\n"
            "-MAP\n"
            "-SEQ\n"
            "-DOC\n"
            "-STR\n"
            "")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a0"));
    ___(ps.set_key_tag("!t"));
    ___(ps.set_key_scalar_plain("a\nb"));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("a1"));
    ___(ps.set_key_tag("!t"));
    ___(ps.set_key_scalar_plain("A\nB"));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(github759_2_squo, HAS_MULTILINE_SCALAR,
            "- ? &a0 !t 'a\n"
            "\n"
            "    b'\n"
            "  : c\n"
            "  ? &a1 !t 'A\n"
            "\n"
            "    B'\n"
            "  : c\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+SEQ\n"
            "+MAP\n"
            "=VAL &a0 <!t> 'a\\nb\n"
            "=VAL :c\n"
            "=VAL &a1 <!t> 'A\\nB\n"
            "=VAL :c\n"
            "-MAP\n"
            "-SEQ\n"
            "-DOC\n"
            "-STR\n"
            "")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a0"));
    ___(ps.set_key_tag("!t"));
    ___(ps.set_key_scalar_squoted("a\nb"));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("a1"));
    ___(ps.set_key_tag("!t"));
    ___(ps.set_key_scalar_squoted("A\nB"));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(github759_2_dquo, HAS_MULTILINE_SCALAR,
            "- ? &a0 !t \"a\n"
            "\n"
            "    b\"\n"
            "  : c\n"
            "  ? &a1 !t \"A\n"
            "\n"
            "    B\"\n"
            "  : c\n"
            ,
            "- &a0 !t \"a\\nb\": c\n"
            "  &a1 !t \"A\\nB\": c\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+SEQ\n"
            "+MAP\n"
            "=VAL &a0 <!t> \"a\\nb\n"
            "=VAL :c\n"
            "=VAL &a1 <!t> \"A\\nB\n"
            "=VAL :c\n"
            "-MAP\n"
            "-SEQ\n"
            "-DOC\n"
            "-STR\n"
            "")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a0"));
    ___(ps.set_key_tag("!t"));
    ___(ps.set_key_scalar_dquoted("a\nb"));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("a1"));
    ___(ps.set_key_tag("!t"));
    ___(ps.set_key_scalar_dquoted("A\nB"));
    ___(ps.set_val_scalar_plain("c"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(github759_3,
            "- &a\n"
            "  ? x\n"
            "  : v\n"
            ,
            "- &a\n"
            "  x: v\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+SEQ\n"
            "+MAP &a\n"
            "=VAL :x\n"
            "=VAL :v\n"
            "-MAP\n"
            "-SEQ\n"
            "-DOC\n"
            "-STR\n"
    )
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_anchor("a"));
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("x"));
    ___(ps.set_val_scalar_plain("v"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

} // namespace yml
} // namespace c4

C4_SUPPRESS_WARNING_MSVC_POP
