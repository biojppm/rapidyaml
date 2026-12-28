#include "./test_lib/tree_and_ints.hpp"
#ifndef RYML_SINGLE_HEADER
#include "c4/yml/std/string.hpp"
#include "c4/yml/emit.hpp"
#include "c4/yml/parse.hpp"
#endif

RYML_DEFINE_TEST_MAIN()

namespace c4 {
namespace yml {

C4_SUPPRESS_WARNING_GCC_CLANG("-Wold-style-cast")

TEST(qmrk, test_suite_5WE3)
{
    csubstr yaml = R"(
? explicit key # Empty value
? |
  block key
: - one # Explicit compact
  - two # block value
)";
    test_check_emit_check(yaml, [](Tree const &t){
        ASSERT_TRUE(t.rootref().is_map());
        ASSERT_NE(t.find_child(t.root_id(), "explicit key"), (size_t)NONE);
        ASSERT_NE(t.find_child(t.root_id(), "block key\n"), (size_t)NONE);
        EXPECT_EQ(t["explicit key"].val(), csubstr{});
        EXPECT_TRUE(t["block key\n"].is_seq());
        EXPECT_EQ(t["block key\n"][0].val(), csubstr("one"));
        EXPECT_EQ(t["block key\n"][1].val(), csubstr("two"));
    });
}
TEST(qmrk, test_suite_5WE3_with_leading_space)
{
    csubstr yaml = R"(
? key
:   - one # Explicit compact
    - two # block value
)";
    Tree tree = parse_in_arena(yaml);
    EXPECT_TRUE(tree["key"].is_seq());
    EXPECT_EQ(tree["key"][0].val(), "one");
    EXPECT_EQ(tree["key"][1].val(), "two");
}
TEST(qmrk, test_suite_5WE3_with_leading_tab)
{
    csubstr yaml = R"(
? key
: \t - one # Explicit compact
    - two # block value
)";
    Tree tree;
    ExpectError::check_error_parse(&tree, [&]{
        parse_in_arena(yaml, &tree);
    }, Location(4, 5));
}

TEST(qmrk, test_suite_652Z)
{
    csubstr yaml = R"(
?foo: bar  # not an explicit key in RUNK
?bar: 42   # not an explicit key in RMAP|RKEY
?baz:
   ?bat: 24  # not an explicit key in RMAP|RVAL
)";
    test_check_emit_check(yaml, [](Tree const &t){
        ConstNodeRef r = t.rootref();
        ASSERT_TRUE(r.has_child("?foo"));
        ASSERT_TRUE(r.has_child("?bar"));
        ASSERT_TRUE(r.has_child("?baz"));
        EXPECT_EQ(r["?foo"].val(), "bar");
        EXPECT_EQ(r["?bar"].val(), "42");
        ASSERT_TRUE(r["?baz"].has_child("?bat"));
        ASSERT_EQ(r["?baz"]["?bat"].val(), "24");
    });
}


TEST(qmrk, test_suite_DFF7_v1)
{
    csubstr yaml = R"(
{
? explicit: entry,
implicit: entry,
?
}
)";
    test_check_emit_check(yaml, [](Tree const &t){
        ASSERT_TRUE(t.rootref().is_map());
        ASSERT_EQ(t.rootref().num_children(), 3u);
        ASSERT_TRUE(t.rootref().has_child("explicit"));
        EXPECT_EQ(t["explicit"].val(), csubstr("entry"));
        ASSERT_TRUE(t.rootref().has_child("implicit"));
        EXPECT_EQ(t["explicit"].val(), csubstr("entry"));
        ASSERT_TRUE(t.rootref().has_child(csubstr{}));
        EXPECT_EQ(t[csubstr{}].val(), csubstr{});
    });
}

TEST(qmrk, test_suite_DFF7_v2)
{
    csubstr yaml = R"(
{
?
  key on next line
:
  val on next line
,
?
  # no key
:
  val on next line
}
)";
    test_check_emit_check(yaml, [](Tree const &t){
        ASSERT_TRUE(t.rootref().is_map());
        ASSERT_EQ(t.rootref().num_children(), 2u);
        ASSERT_TRUE(t.rootref().has_child("key on next line"));
        EXPECT_EQ(t[0].key(), "key on next line");
        EXPECT_EQ(t[0].val(), "val on next line");
        EXPECT_EQ(t[1].key(), csubstr{});
        EXPECT_EQ(t[1].val(), "val on next line");
    });
}


TEST(qmrk, test_suite_FRK4)
{
    csubstr yaml = R"(
{
  ? foo :,
  : bar,
}
)";
    test_check_emit_check(yaml, [](Tree const &t){
        ASSERT_TRUE(t.rootref().is_map());
        ASSERT_TRUE(t.rootref().has_child("foo"));
        EXPECT_EQ(t["foo"].val(), csubstr{});
        ASSERT_TRUE(t.rootref().has_child(csubstr{}));
        EXPECT_EQ(t[csubstr{}].val(), csubstr("bar"));
    });
}


//-----------------------------------------------------------------------------

namespace {

namespace xievt = extra::ievt;

// check that parsing the yaml gives a map with this key, which both
// emitters write back in the same way, also when they start at the key
void test_explicit_key_roundtrip(std::string const& yaml, csubstr key)
{
    TreeAndInts ti(to_csubstr(yaml));
    ConstNodeRef child = ti.tree.rootref().last_child();
    ASSERT_TRUE(child.readable());
    EXPECT_EQ(child.key(), key);
    test_emit_yaml_(ti, yaml);
    ASSERT_EQ(ti.tree.rootref().num_children(), 1u);
    const EmitOptions opts = EmitOptions{}.emit_nonroot_key(true);
    test_emit_yaml_tree_(child, yaml, opts);
    xievt::evt_size keypos = 0;
    while(!(ti.ints.evts.ptr[keypos] & xievt::KEY_))
    {
        keypos = xievt::nextpos(ti.ints.evts.ptr, keypos);
        ASSERT_LT(keypos, ti.ints.evts.len);
    }
    test_emit_yaml_ints_(ti.ints, keypos, yaml, opts);
}
#define test_explicit_key_roundtrip_(...) SCOPED_CALL(test_explicit_key_roundtrip, (__VA_ARGS__))

} // namespace


TEST(qmrk, emit_before_anchor_and_tag)
{
    for(const char *props : {"", "&a ", "!t ", "&a !t "})
    {
        for(const char *scalar : {"|\n  key\n", ">\n  key\n", "|-\n  key\n"})
        {
            const csubstr key = csubstr("key\n").first(to_csubstr(scalar).begins_with("|-") ? 3 : 4);
            for(const char *val : {" v\n", " &b !u v\n", "\n  a: b\n", " &b !u\n  - a\n", " {a: b}\n"})
            {
                const std::string yaml = std::string("? ") + props + scalar + ":" + val;
                RYML_TRACE_FMT("yaml=[[[\n{}]]]", to_csubstr(yaml));
                TreeAndInts ti(to_csubstr(yaml));
                EXPECT_EQ(ti.tree.rootref().first_child().key(), key);
                test_emit_yaml_(ti, yaml);
                // also when nested
                std::string nested = "- - ";
                for(char c : yaml)
                {
                    nested += c;
                    if(c == '\n')
                        nested += "    ";
                }
                nested.resize(nested.size() - 4);
                TreeAndInts tin(to_csubstr(nested));
                EXPECT_EQ(tin.tree[0][0].first_child().key(), key);
                test_emit_yaml_(tin, nested);
            }
        }
        for(const char *scalar : {"|\n  key\n", ">\n  key\n"})
            test_explicit_key_roundtrip_(std::string("? ") + props + scalar + ": v\n", "key\n");
    }
}

TEST(qmrk, missing_val_before_key_starting_with_token_character)
{
    for(csubstr key : {csubstr(":b"), csubstr("?b"), csubstr("-b"), csubstr("-1"), csubstr("::"), csubstr(".b"), csubstr("--b")})
    {
        const std::string k(key.str, key.len);
        for(const char *first : {"? a\n", "? 'a'\n", "? \"a\"\n", "? a # comment\n\n", "? &x !t a\n"})
        {
            const std::string yaml = first + k + ": c\n";
            RYML_TRACE_FMT("yaml=[[[\n{}]]]", to_csubstr(yaml));
            test_check_emit_check(to_csubstr(yaml), [&](Tree const& t){
                ConstNodeRef root = t.rootref();
                ASSERT_EQ(root.num_children(), 2u);
                EXPECT_EQ(root[0].key(), "a");
                ASSERT_TRUE(root[0].has_val());
                EXPECT_EQ(root[0].val(), "");
                EXPECT_EQ(root[1].key(), key);
                EXPECT_EQ(root[1].val(), "c");
            });
        }
        // also when nested
        const std::string nested = "- ? a\n  " + k + ": c\n";
        RYML_TRACE_FMT("yaml=[[[\n{}]]]", to_csubstr(nested));
        test_check_emit_check(to_csubstr(nested), [&](Tree const& t){
            ConstNodeRef map = t[0];
            ASSERT_EQ(map.num_children(), 2u);
            EXPECT_EQ(map[0].key(), "a");
            EXPECT_EQ(map[0].val(), "");
            EXPECT_EQ(map[1].key(), key);
            EXPECT_EQ(map[1].val(), "c");
        });
        TreeAndInts ti(to_csubstr(nested));
        const std::string expected = "- a: \n  " + k + ": c\n";
        test_emit_yaml_(ti, expected);
        test_emit_yaml_same_ints_(ti.tree, expected);
    }
    // these are not keys
    for(csubstr yaml : {csubstr("? a\n- b\n"), csubstr("? a\n-\n"), csubstr("? a\n:b\n"), csubstr("? 'a' -b: c\n")})
    {
        RYML_TRACE_FMT("yaml=[[[\n{}]]]", yaml);
        test_parse_err_yaml_(yaml);
    }
}

TEST(qmrk, emit_multiline_plain_and_squo_keys)
{
    // an implicit key must fit in one line
    const csubstr key = "key 1\nkey 2";
    for(const char *scalar : {"'key 1\n\n  key 2'\n", "key 1\n\n  key 2\n"})
    {
        for(const char *val : {" v\n", " &b !u v\n", "\n  a: b\n", " &b !u\n  - a\n", " {a: b}\n"})
        {
            const std::string yaml = std::string("? ") + scalar + ":" + val;
            RYML_TRACE_FMT("yaml=[[[\n{}]]]", to_csubstr(yaml));
            TreeAndInts ti(to_csubstr(yaml));
            EXPECT_EQ(ti.tree.rootref().first_child().key(), key);
            test_emit_yaml_(ti, yaml);
        }
        test_explicit_key_roundtrip_(std::string("? ") + scalar + ": v\n", key);
    }
    // also when nested
    {
        const std::string yaml = "- a: b\n  ? 'key 1\n\n    key 2'\n  :\n    ? key 1\n\n      key 2\n    : v\n  c: d\n";
        TreeAndInts ti(to_csubstr(yaml));
        EXPECT_EQ(ti.tree[0][1].key(), key);
        EXPECT_EQ(ti.tree[0][1][0].key(), key);
        test_emit_yaml_(ti, yaml);
    }
    // the '?' comes before the anchor and the tag
    {
        Tree tree = parse_in_arena("? 'key 1\n\n  key 2'\n: v\n");
        tree[0].set_key_anchor("a");
        tree[0].set_key_tag("!t");
        test_emit_yaml_tree_(tree, "? &a !t 'key 1\n\n  key 2'\n: v\n");
    }
    // double-quoted keys have the newline escaped, and need no '?'
    {
        TreeAndInts ti("? \"key 1\n\n  key 2\"\n: v\n");
        test_emit_yaml_(ti, "\"key 1\\nkey 2\": v\n");
    }
    // flow maps can have multiline implicit keys
    {
        TreeAndInts ti("{'key 1\n\n  key 2': v}");
        EXPECT_EQ(ti.tree.rootref().first_child().key(), "key 1\nkey 2");
        test_emit_yaml_(ti, "{\n  'key 1\n\n    key 2': v\n}\n");
    }
}

TEST(qmrk, emit_multiline_keys_without_style)
{
    for(csubstr key : {csubstr("key 1\nkey 2"), csubstr("key\n"), csubstr("\nkey"), csubstr("\n"), csubstr("key 1: \\\nkey 2")})
    {
        RYML_TRACE_FMT("key=[[[{}]]]", key);
        Tree tree;
        NodeRef root = tree.rootref();
        root.set_map();
        root[key].set_val("v");
        root["other"].set_map();
        root["other"][key].set_seq();
        root["other"][key].append_child().set_val("v");
        const std::string yaml = emitrs_yaml<std::string>(tree);
        RYML_TRACE_FMT("yaml=[[[\n{}]]]", to_csubstr(yaml));
        const Tree result = parse_in_arena(to_csubstr(yaml));
        ConstNodeRef rroot = result.rootref();
        ASSERT_EQ(rroot.num_children(), 2u);
        EXPECT_EQ(rroot[0].key(), key);
        EXPECT_EQ(rroot[0].val(), "v");
        ASSERT_EQ(rroot[1].num_children(), 1u);
        EXPECT_EQ(rroot[1][0].key(), key);
        EXPECT_EQ(rroot[1][0][0].val(), "v");
    }
}

} // namespace yml
} // namespace c4
