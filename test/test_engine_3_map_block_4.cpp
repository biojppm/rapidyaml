#include "./test_lib/test_engine.hpp"
C4_SUPPRESS_WARNING_MSVC(4702) // unreachable code

// WARNING: don't use raw string literals -- g++4.8 cannot accept them
// as macro arguments

RYML_DEFINE_TEST_MAIN()

namespace c4 {
namespace yml {

static const bool singleline = false; // NOLINT

ENGINE_TEST(keyseq_0_0_unk, HAS_CONTAINER_KEYS,
            "[]: 1\n"
            ,
            "? []\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+SEQ []\n"
            "-SEQ\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.begin_seq_key_flow());
    ___(ps.end_seq_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(keyseq_0_1_actually, HAS_CONTAINER_KEYS,
            "[]: 1\n"
            ,
            "? []\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+SEQ []\n"
            "-SEQ\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_flow()); // actually later
    ___(ps.end_seq_flow(singleline));
    ___(ps.actually_val_is_first_key_of_new_map_block());
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(keyseq_1, HAS_CONTAINER_KEYS,
            "a: b\n"
            "[]: 1\n"
            ,
            "a: b\n"
            "? []\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :a\n"
            "=VAL :b\n"
            "+SEQ []\n"
            "-SEQ\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.add_sibling());
    ___(ps.begin_seq_key_flow());
    ___(ps.end_seq_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


ENGINE_TEST(keymap_0_0_unk, HAS_CONTAINER_KEYS,
            "{}: 1\n"
            ,
            "? {}\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+MAP {}\n"
            "-MAP\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.begin_map_key_flow());
    ___(ps.end_map_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(keymap_0_1_actually, HAS_CONTAINER_KEYS,
            "{}: 1\n"
            ,
            "? {}\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+MAP {}\n"
            "-MAP\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_flow()); // actually later
    ___(ps.end_map_flow(singleline));
    ___(ps.actually_val_is_first_key_of_new_map_block());
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(keymap_1, HAS_CONTAINER_KEYS,
            "a: b\n"
            "{}: 1\n"
            ,
            "a: b\n"
            "? {}\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :a\n"
            "=VAL :b\n"
            "+MAP {}\n"
            "-MAP\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.add_sibling());
    ___(ps.begin_map_key_flow());
    ___(ps.end_map_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


//-----------------------------------------------------------------------------

ENGINE_TEST(keyseq_tag_0_0_unk, HAS_CONTAINER_KEYS,
            "!t []: 1\n"
            ,
            "? !t []\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+SEQ <!t> []\n"
            "-SEQ\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_tag("!t"));
    ___(ps.begin_seq_key_flow());
    ___(ps.end_seq_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(keyseq_tag_0_1_actually, HAS_CONTAINER_KEYS,
            "!t []: 1\n"
            ,
            "? !t []\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+SEQ <!t> []\n"
            "-SEQ\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.set_val_tag("!t"));
    ___(ps.begin_seq_val_flow()); // actually later
    ___(ps.end_seq_flow(singleline));
    ___(ps.actually_val_is_first_key_of_new_map_block());
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(keyseq_tag_1, HAS_CONTAINER_KEYS,
            "a: b\n"
            "!t []: 1\n"
            ,
            "a: b\n"
            "? !t []\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :a\n"
            "=VAL :b\n"
            "+SEQ <!t> []\n"
            "-SEQ\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.add_sibling());
    ___(ps.set_key_tag("!t"));
    ___(ps.begin_seq_key_flow());
    ___(ps.end_seq_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


ENGINE_TEST(keymap_tag_0_0_unk, HAS_CONTAINER_KEYS,
            "!t {}: 1\n"
            ,
            "? !t {}\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+MAP <!t> {}\n"
            "-MAP\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_tag("!t"));
    ___(ps.begin_map_key_flow());
    ___(ps.end_map_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(keymap_tag_0_1_actually, HAS_CONTAINER_KEYS,
            "!t {}: 1\n"
            ,
            "? !t {}\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+MAP {}\n"
            "-MAP\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.set_val_tag("!t"));
    ___(ps.begin_map_val_flow()); // actually later
    ___(ps.end_map_flow(singleline));
    ___(ps.actually_val_is_first_key_of_new_map_block());
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(keymap_tag_1, HAS_CONTAINER_KEYS,
            "a: b\n"
            "!t {}: 1\n"
            ,
            "a: b\n"
            "? !t {}\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :a\n"
            "=VAL :b\n"
            "+MAP <!t> {}\n"
            "-MAP\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.add_sibling());
    ___(ps.set_key_tag("!t"));
    ___(ps.begin_map_key_flow());
    ___(ps.end_map_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


//-----------------------------------------------------------------------------

ENGINE_TEST(keyseq_anchor_0_0_unk, HAS_CONTAINER_KEYS,
            "&a []: 1\n"
            ,
            "? &a []\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+SEQ &a []\n"
            "-SEQ\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a"));
    ___(ps.begin_seq_key_flow());
    ___(ps.end_seq_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(keyseq_anchor_0_1_actually, HAS_CONTAINER_KEYS,
            "&a []: 1\n"
            ,
            "? &a []\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+SEQ &a []\n"
            "-SEQ\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.set_val_anchor("a"));
    ___(ps.begin_seq_val_flow()); // actually later
    ___(ps.end_seq_flow(singleline));
    ___(ps.actually_val_is_first_key_of_new_map_block());
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(keyseq_anchor_1, HAS_CONTAINER_KEYS,
            "a: b\n"
            "&a []: 1\n"
            ,
            "a: b\n"
            "? &a []\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :a\n"
            "=VAL :b\n"
            "+SEQ &a []\n"
            "-SEQ\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("a"));
    ___(ps.begin_seq_key_flow());
    ___(ps.end_seq_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


ENGINE_TEST(keymap_anchor_0_0_unk, HAS_CONTAINER_KEYS,
            "&a {}: 1\n"
            ,
            "? &a {}\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+MAP &a {}\n"
            "-MAP\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a"));
    ___(ps.begin_map_key_flow());
    ___(ps.end_map_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(keymap_anchor_0_1_actually, HAS_CONTAINER_KEYS,
            "&a {}: 1\n"
            ,
            "? &a {}\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+MAP {}\n"
            "-MAP\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.set_val_anchor("a"));
    ___(ps.begin_map_val_flow()); // actually later
    ___(ps.end_map_flow(singleline));
    ___(ps.actually_val_is_first_key_of_new_map_block());
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(keymap_anchor_1, HAS_CONTAINER_KEYS,
            "a: b\n"
            "&a {}: 1\n"
            ,
            "a: b\n"
            "? &a {}\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :a\n"
            "=VAL :b\n"
            "+MAP &a {}\n"
            "-MAP\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("a"));
    ___(ps.begin_map_key_flow());
    ___(ps.end_map_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


//-----------------------------------------------------------------------------

ENGINE_TEST(keyseq_anchor_tag_0_0_unk, HAS_CONTAINER_KEYS,
            "&a !t []: 1\n"
            ,
            "? &a !t []\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+SEQ &a <!t> []\n"
            "-SEQ\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a"));
    ___(ps.set_key_tag("!t"));
    ___(ps.begin_seq_key_flow());
    ___(ps.end_seq_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(keyseq_anchor_tag_0_1_actually, HAS_CONTAINER_KEYS,
            "&a !t []: 1\n"
            ,
            "? &a !t []\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+SEQ &a <!t> []\n"
            "-SEQ\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.set_val_anchor("a"));
    ___(ps.set_val_tag("!t"));
    ___(ps.begin_seq_val_flow()); // actually later
    ___(ps.end_seq_flow(singleline));
    ___(ps.actually_val_is_first_key_of_new_map_block());
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(keyseq_anchor_tag_1, HAS_CONTAINER_KEYS,
            "a: b\n"
            "&a !t []: 1\n"
            ,
            "a: b\n"
            "? &a !t []\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :a\n"
            "=VAL :b\n"
            "+SEQ &a <!t> []\n"
            "-SEQ\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("a"));
    ___(ps.set_key_tag("!t"));
    ___(ps.begin_seq_key_flow());
    ___(ps.end_seq_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


ENGINE_TEST(keymap_anchor_tag_0_0_unk, HAS_CONTAINER_KEYS,
            "&a !t {}: 1\n"
            ,
            "? &a !t {}\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+MAP &a <!t> {}\n"
            "-MAP\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a"));
    ___(ps.set_key_tag("!t"));
    ___(ps.begin_map_key_flow());
    ___(ps.end_map_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}
ENGINE_TEST(keymap_anchor_tag_0_1_actually, HAS_CONTAINER_KEYS,
            "&a !t {}: 1\n"
            ,
            "? &a !t {}\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "+MAP {}\n"
            "-MAP\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.set_val_anchor("a"));
    ___(ps.set_val_tag("!t"));
    ___(ps.begin_map_val_flow()); // actually later
    ___(ps.end_map_flow(singleline));
    ___(ps.actually_val_is_first_key_of_new_map_block());
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(keymap_anchor_tag_1, HAS_CONTAINER_KEYS,
            "a: b\n"
            "&a !t {}: 1\n"
            ,
            "a: b\n"
            "? &a !t {}\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP\n"
            "=VAL :a\n"
            "=VAL :b\n"
            "+MAP &a <!t> {}\n"
            "-MAP\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_block());
    ___(ps.set_key_scalar_plain("a"));
    ___(ps.set_val_scalar_plain("b"));
    ___(ps.add_sibling());
    ___(ps.set_key_anchor("a"));
    ___(ps.set_key_tag("!t"));
    ___(ps.begin_map_key_flow());
    ___(ps.end_map_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


//-----------------------------------------------------------------------------

ENGINE_TEST(keyseq_map_anchor_tag_0_1_unk, HAS_CONTAINER_KEYS,
            "&ma !mt\n"
            "&a !t []: 1\n"
            ,
            "&ma !mt\n"
            "? &a !t []\n"
            ": 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP &ma <!mt>\n"
            "+SEQ &a <!t> []\n"
            "-SEQ\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.set_val_anchor("ma"));
    ___(ps.set_val_tag("!mt"));
    ___(ps.begin_map_val_block());
    ___(ps.set_key_anchor("a"));
    ___(ps.set_key_tag("!t"));
    ___(ps.begin_seq_key_flow());
    ___(ps.end_seq_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}


//-----------------------------------------------------------------------------

ENGINE_TEST(mapflow_keyseq_anchor_tag_1, HAS_CONTAINER_KEYS,
            "{&a !t []: 1}"
            ,
            "{? &a !t []: 1}"
            ,
            "+STR\n"
            "+DOC\n"
            "+MAP {}\n"
            "+SEQ &a <!t> []\n"
            "-SEQ\n"
            "=VAL :1\n"
            "-MAP\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_map_val_flow());
    ___(ps.set_key_anchor("a"));
    ___(ps.set_key_tag("!t"));
    ___(ps.begin_seq_key_flow());
    ___(ps.end_seq_flow(singleline));
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_flow(singleline));
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(seqflow_keyseq_anchor_tag_1, HAS_CONTAINER_KEYS,
            "[&a !t []: 1]"
            ,
            "[{? &a !t []: 1}]"
            ,
            "+STR\n"
            "+DOC\n"
            "+SEQ []\n"
            "+MAP {}\n"
            "+SEQ &a <!t> []\n"
            "-SEQ\n"
            "=VAL :1\n"
            "-MAP\n"
            "-SEQ\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_flow());
    ___(ps.set_val_anchor("a"));
    ___(ps.set_val_tag("!t"));
    ___(ps.begin_seq_val_flow()); // actually later
    ___(ps.end_seq_flow(singleline));
    ___(ps.actually_val_is_first_key_of_new_map_flow());
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_flow(singleline));
    ___(ps.end_seq_flow(singleline));
    ___(ps.end_doc());
    ___(ps.end_stream());
}

ENGINE_TEST(seqblock_keyseq_anchor_tag_1, HAS_CONTAINER_KEYS,
            "- &a !t []: 1"
            ,
            "- ? &a !t []\n"
            "  : 1\n"
            ,
            "+STR\n"
            "+DOC\n"
            "+SEQ\n"
            "+MAP\n"
            "+SEQ &a <!t> []\n"
            "-SEQ\n"
            "=VAL :1\n"
            "-MAP\n"
            "-SEQ\n"
            "-DOC\n"
            "-STR\n")
{
    ___(ps.begin_stream());
    ___(ps.begin_doc());
    ___(ps.begin_seq_val_block());
    ___(ps.set_val_anchor("a"));
    ___(ps.set_val_tag("!t"));
    ___(ps.begin_seq_val_flow()); // actually later
    ___(ps.end_seq_flow(singleline));
    ___(ps.actually_val_is_first_key_of_new_map_block());
    ___(ps.set_val_scalar_plain("1"));
    ___(ps.end_map_block());
    ___(ps.end_seq_block());
    ___(ps.end_doc());
    ___(ps.end_stream());
}

} // namespace yml
} // namespace c4
