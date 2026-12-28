#include "./test_lib/tree_and_ints.hpp"
#ifndef C4_YML_TREE_RESOLVER_HPP_
#include "c4/yml/tree_resolver.hpp"
#endif
#ifndef C4_YML_PARSE_HPP_
#include "c4/yml/parse.hpp"
#endif
#ifndef C4_YML_EMIT_HPP_
#include "c4/yml/emit.hpp"
#endif

RYML_DEFINE_TEST_MAIN()

namespace c4 {
namespace yml {

TEST(anchors, node_scalar_set_ref_when_empty)
{
    {
        NodeScalar ns;
        ns.set_ref_maybe_replacing_scalar("foo", /*has_scalar*/false);
        EXPECT_EQ(ns.scalar, "foo");
        EXPECT_EQ(ns.anchor, "foo");
    }
    {
        NodeScalar ns;
        ns.set_ref_maybe_replacing_scalar("*foo", /*has_scalar*/false);
        EXPECT_EQ(ns.scalar, "*foo");
        EXPECT_EQ(ns.anchor, "foo");
    }
}

TEST(anchors, node_scalar_set_ref_when_non_empty)
{
    {
        NodeScalar ns;
        ns.scalar = "whatever";
        ns.set_ref_maybe_replacing_scalar("foo", /*has_scalar*/true);
        EXPECT_EQ(ns.scalar, "foo");
        EXPECT_EQ(ns.anchor, "foo");
    }
    {
        NodeScalar ns;
        ns.scalar = "whatever";
        ns.set_ref_maybe_replacing_scalar("*foo", /*has_scalar*/true);
        EXPECT_EQ(ns.scalar, "*foo");
        EXPECT_EQ(ns.anchor, "foo");
        ns.set_ref_maybe_replacing_scalar("foo", /*has_scalar*/true);
        EXPECT_EQ(ns.scalar, "*foo"); // keep the previous as it is well formed
        EXPECT_EQ(ns.anchor, "foo");
        ns.set_ref_maybe_replacing_scalar("bar", /*has_scalar*/true);
        EXPECT_EQ(ns.scalar, "bar"); // replace previous as it is not well formed
        EXPECT_EQ(ns.anchor, "bar");
    }
}

TEST(anchors, no_ambiguity_when_key_scalars_begin_with_star)
{
    TreeAndInts ti("{foo: &foo: 1, *foo: : 2, '*foo:': 3}");
    Tree &t = ti.tree;
    EXPECT_TRUE(t[1].is_key_ref());
    EXPECT_FALSE(t[2].is_key_ref());
    EXPECT_FALSE(t[1].is_key_quoted());
    EXPECT_TRUE(t[2].is_key_quoted());
    EXPECT_EQ(t[1].key(), "*foo:");
    EXPECT_EQ(t[1].key_ref(), "foo:");
    EXPECT_EQ(t[2].key(), "*foo:");
    SCOPED_CALL(test_emit_yaml, (ti, R"({foo: &foo: 1,*foo: : 2,'*foo:': 3})"));
    SCOPED_CALL(test_resolve, (ti));
    SCOPED_CALL(test_emit_yaml, (ti, R"({foo: 1,1: 2,'*foo:': 3})"));
}

TEST(anchors, no_ambiguity_when_val_scalars_begin_with_star)
{
    TreeAndInts ti("{foo: &foo: 1, ref: *foo:, quo: '*foo:'}");
    Tree &t = ti.tree;
    EXPECT_TRUE(t["ref"].is_val_ref());
    EXPECT_FALSE(t["quo"].is_val_ref());
    EXPECT_FALSE(t["ref"].is_val_quoted());
    EXPECT_TRUE(t["quo"].is_val_quoted());
    EXPECT_EQ(t["ref"].val_ref(), "foo:");
    EXPECT_EQ(t["ref"].val(), "*foo:");
    EXPECT_EQ(t["quo"].val(), "*foo:");
    SCOPED_CALL(test_emit_yaml, (ti, R"({foo: &foo: 1,ref: *foo:,quo: '*foo:'})"));
    SCOPED_CALL(test_resolve, (ti));
    SCOPED_CALL(test_emit_yaml, (ti, R"({foo: 1,ref: 1,quo: '*foo:'})"));
}

TEST(anchors, no_ambiguity_with_inheritance)
{
    TreeAndInts ti(R"({
foo: &foo {a: 1, b: 2},
bar: {<<: *foo},
 sq: {'<<': haha},
 dq: {"<<": hehe}
})");
    Tree const& t = ti.tree;
    _c4dbg_tree("parsed tree", t);
    EXPECT_TRUE(t["bar"].has_child("<<"));
    EXPECT_FALSE(t["bar"]["<<"].is_key_ref());
    EXPECT_TRUE(t["bar"]["<<"].is_val_ref());
    EXPECT_TRUE(t["sq"]["<<"].is_key_quoted());
    EXPECT_TRUE(t["dq"]["<<"].is_key_quoted());
    EXPECT_FALSE(t["sq"]["<<"].is_key_ref());
    EXPECT_FALSE(t["dq"]["<<"].is_key_ref());
    EXPECT_EQ(t["sq"]["<<"].key(), "<<");
    EXPECT_EQ(t["dq"]["<<"].key(), "<<");
    EXPECT_EQ(t["bar"]["<<"].key(), "<<");
    EXPECT_EQ(t["bar"]["<<"].val(), "*foo");
    //EXPECT_EQ(t["bar"]["<<"].key_ref(), "<<"); // not a ref!
    EXPECT_EQ(t["bar"]["<<"].val_ref(), "foo");
    SCOPED_CALL(test_emit_yaml, (ti, ""
                                 "{\n"
                                 "  foo: &foo {a: 1,b: 2},\n"
                                 "  bar: {<<: *foo},\n"
                                 "  sq: {'<<': haha},\n"
                                 "  dq: {\"<<\": hehe}\n"
                                 "}\n"
                                 ""));
    SCOPED_CALL(test_resolve, (ti));
    SCOPED_CALL(test_emit_yaml, (ti,
                                 "{\n"
                                 "  foo: {a: 1,b: 2},\n"
                                 "  bar: {a: 1,b: 2},\n"
                                 "  sq: {'<<': haha},\n"
                                 "  dq: {\"<<\": hehe}\n"
                                 "}\n"
                                 ""));
}

TEST(anchors, programatic_key_ref)
{
    Tree t = parse_in_arena("{}");
    t._rem_flags(t.root_id(), CONTAINER_STYLE);
    t._add_flags(t.root_id(), BLOCK);
    NodeRef r = t.rootref();
    r["kanchor"].set_val("2");
    r["kanchor"].set_key_anchor("kanchor");
    r["vanchor"].set_val("3");
    r["vanchor"].set_val_anchor("vanchor");
    r["*kanchor"].set_val("4");
    r["*vanchor"].set_val("5");
    NodeRef ch = r.append_child();
    ch.set_key_ref("kanchor");
    ch.set_val("6");
    ch = r.append_child();
    ch.set_key_ref("vanchor");
    ch.set_val("7");
    _c4dbg_tree(t);
    EXPECT_EQ(emitrs_yaml<std::string>(t), R"(&kanchor kanchor: 2
vanchor: &vanchor 3
'*kanchor': 4
'*vanchor': 5
*kanchor : 6
*vanchor : 7
)");
    t.resolve();
    EXPECT_EQ(emitrs_yaml<std::string>(t), R"(kanchor: 2
vanchor: 3
'*kanchor': 4
'*vanchor': 5
kanchor: 6
3: 7
)");
}

TEST(anchors, resolved_plain_scalars_are_quoted_when_needed)
{
    // these cannot be plain in a flow container; some of them also not
    // as the value of an explicit key
    struct PlainCase { const char *scalar; bool quoted_in_block; };
    const PlainCase cases[] = {
        {"x, y", false}, {"x[0]", false}, {"x{0}", false}, {"x]", false}, {"x}", false},
        {"?x", false}, {":x", false}, {"x:?y", false},
        {"x:", true}, {"-", true}, {"?", true},
    };
    for(PlainCase const& c : cases)
    {
        RYML_TRACE_FMT("scalar={}", to_csubstr(c.scalar));
        const std::string s = c.scalar, q = "'" + s + "'";
        const std::string yaml = "&k " + s + ": v\nseq: [*k]\nmap: {a: *k}\n? |\n  b\n: *k\n";
        const std::string resolved = s + ": v\nseq: [" + q + "]\nmap: {a: " + q + "}\n? |\n  b\n: " + (c.quoted_in_block ? q : s) + "\n";
        test_resolve_with_options0(yaml, resolved);
    }
    // the anchor can be in a key or in a value, and likewise for the alias
    test_resolve_with_options0("&k x, y: &v u, v\na: [*k,*v]\nb: {*k : *v,*v : *k}\n",
                               "x, y: u, v\na: ['x, y','u, v']\nb: {'x, y': 'u, v','u, v': 'x, y'}\n");
    // multiline
    test_resolve_with_options0("a: &k x\n\n  y\nb: {*k : v}\n", "a: x\n\n  y\nb: {\"x\\ny\": v}\n");
    test_resolve_with_options0("a: &k x,\n\n  y\nb: [*k]\n", "a: x,\n\n  y\nb: [\"x,\\ny\"]\n");
}

TEST(anchors, block_maps_merged_into_flow)
{
    const std::string m = "\n  x, y: u, v\n  w:: '1'\n  n: \n  s: t]\n", f = "'x, y': 'u, v',w:: '1',n: ,s: 't]'";
    test_resolve_with_options0("m: &m" + m + "b: {<<: *m}\nc: {<<: *m}\n", "m:" + m + "b: {" + f + "}\nc: {" + f + "}\n");
    // with other keys
    test_resolve_with_options0("m: &m" + m + "b: {a: b,<<: *m,s: 1}\n", "m:" + m + "b: {a: b,'x, y': 'u, v',w:: '1',n: ,s: 1}\n");
    test_resolve_with_options0("m: &m" + m + "l: &l\n  o: p]\nb: {<<: [*m,*l]}\n", "m:" + m + "l:\n  o: p]\nb: {" + f + ",o: 'p]'}\n");
    // nested merges
    test_resolve_with_options0("m: &m" + m + "l: &l\n  <<: *m\n  o: p]\nb: {<<: *l}\nc: *l\n", "m:" + m + "l:" + m + "  o: p]\nb: {" + f + ",o: 'p]'}\nc:" + m + "  o: p]\n");
    test_resolve_with_options0("m: &m" + m + "k: &k\n  o: p]\nl: &l\n  <<: [*m,*k]\nb: {<<: *l}\n", "m:" + m + "k:\n  o: p]\nl:" + m + "  o: p]\nb: {" + f + ",o: 'p]'}\n");
    // scalars from flow containers do not change
    test_resolve_with_options0("m: &m\n  a: [x:?y]\nb: {<<: *m}\n", "m:\n  a: [x:?y]\nb: {a: [x:?y]}\n");
    test_resolve_with_options0("m: &m\n  a: [x:?y]\n  s: t]\nb: {<<: *m}\n", "m:\n  a: [x:?y]\n  s: t]\nb: {a: [x:?y],s: 't]'}\n");
    // aliases without anchor
    test_resolve_with_options_("m: &m\n  a: *x\n  s: t]\nb: {<<: *m}\n", ResolveOptions{}.ignore_missing_anchors(true),
                               "m:\n  a: *x\n  s: t]\nb: {a: *x,s: 't]'}\n");
    // the quotes are only for the flow map
    test_resolve_with_options0("m: &m" + m + "b: {<<: *m}\nc:\n  <<: *m\nd: *m\n", "m:" + m + "b: {" + f + "}\nc:" + m + "d:" + m);
    test_resolve_with_options0("m: &m" + m + "b:\n  <<: *m\n  n: 1\n", "m:" + m + "b:\n  x, y: u, v\n  w:: '1'\n  n: 1\n  s: t]\n");
    const ResolveOptions keep = ResolveOptions{}.keep_repeated_keys(true);
    test_resolve_with_options_("m: &m" + m + "b: {<<: *m,s: 1}\nc: *m\n", keep, "m:" + m + "b: {" + f + ",s: 1}\nc:" + m);
}

TEST(anchors, block_maps_merged_into_flow_many_times)
{
    // each map must have the quotes it needs, also when a previous copy
    // of the same map is reused
    const std::string m = "\n  a: 1\n  b: 2\n", f = "a: 1,b: 2";
    const std::string q = "\n  a: 1\n  b: x, y\n", g = "a: 1,b: 'x, y'";
    for(bool keep : {false, true})
    {
        const ResolveOptions opts = ResolveOptions{}.keep_repeated_keys(keep);
        // no quotes
        test_resolve_with_options_("m: &m" + m + "s: [{<<: *m},{<<: *m,c: 3},{<<: *m}]\nt:\n  <<: *m\n", opts,
                                   "m:" + m + "s: [{" + f + "},{" + f + ",c: 3},{" + f + "}]\nt:" + m);
        // quotes, before and after merging into a block map
        test_resolve_with_options_("m: &m" + q + "s: [{<<: *m},{<<: *m}]\nt:\n  <<: *m\nu: [{<<: *m},{<<: *m}]\n", opts,
                                   "m:" + q + "s: [{" + g + "},{" + g + "}]\nt:" + q + "u: [{" + g + "},{" + g + "}]\n");
        test_resolve_with_options_("m: &m" + q + "t:\n  <<: *m\nu: {<<: *m}\nv:\n  <<: *m\n", opts,
                                   "m:" + q + "t:" + q + "u: {" + g + "}\nv:" + q);
        // quotes needed only by a nested merge
        test_resolve_with_options_("m: &m" + q + "l: &l\n  <<: *m\n  c: 3\nt: {<<: *l}\nu: {<<: [*l]}\nv:\n  <<: *l\n", opts,
                                   "m:" + q + "l:" + q + "  c: 3\nt: {" + g + ",c: 3}\nu: {" + g + ",c: 3}\nv:" + q + "  c: 3\n");
        // quotes needed only by an alias, in a value or in a key
        test_resolve_with_options_("n: &n x, y\nm: &m\n  a: 1\n  b: *n\nt: {<<: *m}\nu: {<<: *m}\n", opts,
                                   "n: x, y\nm:" + q + "t: {" + g + "}\nu: {" + g + "}\n");
        test_resolve_with_options_("n: &n x, y\nm: &m\n  *n : 1\nt: {<<: *m}\nu: {<<: *m}\n", opts,
                                   "n: x, y\nm:\n  x, y: 1\nt: {'x, y': 1}\nu: {'x, y': 1}\n");
    }
}

TEST(anchors, resolved_plain_scalars_are_quoted_at_any_position)
{
    // several characters are examined at once
    for(size_t len = 1; len <= 20; ++len)
    {
        for(size_t pos = 0; pos < len; ++pos)
        {
            for(char c : {',', '[', ']', '{', '}', '?', ':', '|', ';', '\\'})
            {
                std::string s(len, 'x');
                s[pos] = c;
                const bool indicator = c == '?' || c == ':';
                const bool other = c == '|' || c == ';' || c == '\\';
                if(pos == 0 && ((c != ';' && c != '\\' && !indicator) || len == 1))
                    continue; // not plain in block
                if(c == ':' && pos + 1 == len)
                    continue; // this is a map
                RYML_TRACE_FMT("scalar={}", to_csubstr(s));
                const bool quote = indicator ? pos == 0 : !other;
                const std::string q = quote ? "'" + s + "'" : s;
                test_resolve_with_options0("a: &k " + s + "\nb: [*k]\n", "a: " + s + "\nb: [" + q + "]\n");
            }
        }
    }
}

TEST(anchors, flow_maps_merged_into_flow)
{
    // some parsers read "?x" as an explicit key, so do not add quotes
    test_resolve_with_options0("m: &m {?x: v,s: 1}\nb: {<<: *m}\nc: {<<: *m,s: 2}\n",
                               "m: {?x: v,s: 1}\nb: {?x: v,s: 1}\nc: {?x: v,s: 2}\n");
    // but they are needed when it comes from a block map
    test_resolve_with_options0("m: &m {?x: v}\nn: &n\n  <<: *m\nb: {<<: *n}\n", "m: {?x: v}\nn:\n  ?x: v\nb: {'?x': v}\n");
    test_resolve_with_options0("m: &m\n  ?x: v\n  s: 1\nb: {<<: *m}\nc: {<<: *m,s: 2}\n",
                               "m:\n  ?x: v\n  s: 1\nb: {'?x': v,s: 1}\nc: {'?x': v,s: 2}\n");
}

TEST(anchors, resolved_plain_scalars_stay_plain_when_possible)
{
    test_resolve_with_options0("&k abc: &v d e\na: [*k,*v]\nb: *k\n*v : {*k : *v}\n",
                               "abc: d e\na: [abc,d e]\nb: abc\nd e: {abc: d e}\n");
    // block keys
    test_resolve_with_options0("&k x, y:: v\nb:\n  *k : v\n", "x, y:: v\nb:\n  x, y:: v\n");
}

TEST(anchors, programatic_val_ref)
{
    Tree t = parse_in_arena("{}");
    t._rem_flags(t.root_id(), CONTAINER_STYLE);
    t._add_flags(t.root_id(), BLOCK);
    t["kanchor"].set_val("2");
    t["kanchor"].set_key_anchor("kanchor");
    t["vanchor"].set_val("3");
    t["vanchor"].set_val_anchor("vanchor");
    t["kref"].set_val_ref("kanchor");
    t["vref"].set_val_ref("vanchor");
    EXPECT_EQ(emitrs_yaml<std::string>(t), R"(&kanchor kanchor: 2
vanchor: &vanchor 3
kref: *kanchor
vref: *vanchor
)");
    t.resolve();
    EXPECT_EQ(emitrs_yaml<std::string>(t), R"(kanchor: 2
vanchor: 3
kref: kanchor
vref: 3
)");
}

TEST(anchors, programatic_inheritance)
{
    Tree t = parse_in_arena(R"(orig: &orig {foo: bar, baz: bat}
copy: {}
notcopy: {}
notref: {}
)");
    _c4dbg_tree(t);
    t["copy"]["<<"].set_val_ref("orig");
    t["notcopy"]["test"].set_val_ref("orig");
    t["notcopy"]["<<"].set_val_ref("orig");
    t["notref"]["<<"].set_val("*orig");
    _c4dbg_tree(t);
    test_emit_yaml_tree_(
        t,
        "orig: &orig {foo: bar,baz: bat}\n"
        "copy: {<<: *orig}\n"
        "notcopy: {test: *orig,<<: *orig}\n"
        "notref: {<<: '*orig'}\n"
        "");
    test_resolve_tree_(t);
    test_emit_yaml_tree_(
        t,
        "orig: {foo: bar,baz: bat}\n"
        "copy: {foo: bar,baz: bat}\n"
        "notcopy: {test: {foo: bar,baz: bat},foo: bar,baz: bat}\n"
        "notref: {<<: '*orig'}\n"
        "");
}

TEST(anchors, programatic_multiple_inheritance)
{
    Tree t = parse_in_arena(R"(orig1: &orig1 {foo: bar}
orig2: &orig2 {baz: bat}
orig3: &orig3 {and: more}
copy: {}
)");
    NodeRef seq = t["copy"]["<<"];
    seq.set_seq();
    seq.append_child().set_val_ref("orig1");
    seq.append_child().set_val_ref("orig2");
    seq.append_child().set_val_ref("orig3");
    EXPECT_EQ(emitrs_yaml<std::string>(t), R"(orig1: &orig1 {foo: bar}
orig2: &orig2 {baz: bat}
orig3: &orig3 {and: more}
copy: {<<: [*orig1,*orig2,*orig3]}
)");
    t.resolve();
    EXPECT_EQ(emitrs_yaml<std::string>(t), R"(orig1: {foo: bar}
orig2: {baz: bat}
orig3: {and: more}
copy: {foo: bar,baz: bat,and: more}
)");
}

TEST(anchors, set_anchor_leading_ampersand_is_optional)
{
    Tree t = parse_in_arena("{without: 0, with: 1}");

    t["without"].set_key_anchor("without");
    t["with"].set_key_anchor("&with");
    EXPECT_EQ(t["without"].key_anchor(), "without");
    EXPECT_EQ(t["with"].key_anchor(), "with");
    EXPECT_EQ(emitrs_yaml<std::string>(t), R"({&without without: 0,&with with: 1})");

    t["without"].set_val_anchor("without");
    t["with"].set_val_anchor("&with");
    EXPECT_EQ(t["without"].val_anchor(), "without");
    EXPECT_EQ(t["with"].val_anchor(), "with");
    EXPECT_EQ(emitrs_yaml<std::string>(t), R"({&without without: &without 0,&with with: &with 1})");
}

TEST(anchors, set_ref_leading_star_is_optional)
{
    Tree t = parse_in_arena("{}");

    t["*without"].set_val("0");
    t["*with"].set_val("1");
    EXPECT_EQ(emitrs_yaml<std::string>(t), R"({'*without': 0,'*with': 1})");

    t["*without"].set_key_ref("without");
    t["*with"].set_key_ref("*with");
    EXPECT_EQ(t["*without"].key_ref(), "without");
    EXPECT_EQ(t["*with"].key_ref(), "with");
    EXPECT_EQ(emitrs_yaml<std::string>(t), R"({*without : 0,*with : 1})");

    t["*without"].set_val_ref("without");
    t["*with"].set_val_ref("*with");
    EXPECT_EQ(t["*without"].val_ref(), "without");
    EXPECT_EQ(t["*with"].val_ref(), "with");
    EXPECT_EQ(emitrs_yaml<std::string>(t), R"({*without : *without,*with : *with})");
}

TEST(anchors, set_key_ref_also_sets_the_key_when_none_exists)
{
    Tree t = parse_in_arena("{}");
    NodeRef root = t.rootref();
    NodeRef without = root.append_child();
    NodeRef with = root.append_child();
    ASSERT_FALSE(without.has_key());
    ASSERT_FALSE(with.has_key());
    without.set_key_ref("without");
    with.set_key_ref("*with");
    without.set_val("0");
    with.set_val("1");
    ASSERT_TRUE(without.has_key());
    ASSERT_TRUE(with.has_key());
    EXPECT_EQ(without.key(), "without");
    EXPECT_EQ(with.key(), "*with");
    EXPECT_EQ(without.key_ref(), "without");
    EXPECT_EQ(with.key_ref(), "with");
    EXPECT_EQ(emitrs_yaml<std::string>(t), R"({*without : 0,*with : 1})");
}

TEST(anchors, set_val_ref_also_sets_the_val_when_none_exists)
{
    Tree t = parse_in_arena("{}");
    NodeRef root = t.rootref();
    NodeRef without = root.append_child();
    NodeRef with = root.append_child();
    without.set_key("without");
    with.set_key("with");
    ASSERT_FALSE(without.has_val());
    ASSERT_FALSE(with.has_val());
    without.set_val_ref("without");
    with.set_val_ref("*with");
    ASSERT_TRUE(without.has_val());
    ASSERT_TRUE(with.has_val());
    EXPECT_EQ(without.val(), "without");
    EXPECT_EQ(with.val(), "*with");
    EXPECT_EQ(without.val_ref(), "without");
    EXPECT_EQ(with.val_ref(), "with");
    EXPECT_EQ(emitrs_yaml<std::string>(t), R"({without: *without,with: *with})");
}

TEST(anchors, set_key_ref_replaces_existing_key)
{
    Tree t = parse_in_arena("{*foo : bar}");
    NodeRef root = t.rootref();
    EXPECT_TRUE(root.has_child("*foo"));
    root["*foo"].set_key_ref("notfoo");
    EXPECT_FALSE(root.has_child("*foo"));
    EXPECT_FALSE(root.has_child("*notfoo"));
    EXPECT_TRUE(root.has_child("notfoo"));
    EXPECT_EQ(emitrs_yaml<std::string>(t), "{*notfoo : bar}");
}

TEST(anchors, set_val_ref_replaces_existing_key)
{
    Tree t = parse_in_arena("{foo : *bar}");
    NodeRef root = t.rootref();
    root["foo"].set_val_ref("notbar");
    EXPECT_EQ(root["foo"].val(), "notbar");
    root["foo"].set_val_ref("*notfoo");
    EXPECT_EQ(root["foo"].val(), "*notfoo");
    EXPECT_EQ(emitrs_yaml<std::string>(t), "{foo: *notfoo}");
}


TEST(anchors, github529)
{
    std::string unresolved = R"(
dimensions: 3
type: EXPRESSION
variables:
  "<<":
    - biomes/abstract/carving/carving_land.yml:carving.sampler.variables
  carvingMaxHeight: 40
expression: $biomes/abstract/carving/carving_land.yml:carving.sampler.expression
samplers: $biomes/abstract/carving/carving_land.yml:carving.sampler.samplers
<<: not a reference
tpl: &anchor
  it: works
<<: *anchor
 )";
    TreeAndInts ti(to_csubstr(unresolved));
    Tree const& tree = ti.tree;
    extra::ievt::cievtbuf const& evt = ti.ints.evts;
    //print_tree(tree);
    EXPECT_FALSE(tree["variables"]["<<"].is_val_ref());
    EXPECT_TRUE(tree["variables"]["<<"].is_key_quoted());
    EXPECT_EQ(tree[5].key(), "<<");
    EXPECT_FALSE(tree[5].is_val_ref());
    EXPECT_FALSE(tree[5].is_key_quoted());
    EXPECT_EQ(tree[7].key(), "<<");
    EXPECT_TRUE(tree[7].is_val_ref());
    EXPECT_FALSE(tree[7].is_key_quoted());
    //
    SCOPED_CALL(test_resolve, (ti));
    EXPECT_EQ(tree["variables"]["<<"][0].val(), "biomes/abstract/carving/carving_land.yml:carving.sampler.variables");
    EXPECT_EQ(ti.ints.getstr(23), "biomes/abstract/carving/carving_land.yml:carving.sampler.variables");
    EXPECT_EQ(tree["<<"].val(), "not a reference");
    ASSERT_TRUE(evt.ptr[49] & extra::ievt::WSTR);
    EXPECT_EQ(ti.ints.getstr(49), "not a reference");
    EXPECT_EQ(tree["it"].val(), "works");
    ASSERT_TRUE(evt.ptr[56] & extra::ievt::WSTR);
    EXPECT_EQ(ti.ints.getstr(56), "it");
    ASSERT_TRUE(evt.ptr[56] & extra::ievt::WSTR);
    EXPECT_EQ(ti.ints.getstr(59), "works");
    ASSERT_TRUE(evt.ptr[63] & extra::ievt::RREF);
    EXPECT_EQ(evt.ptr[63 + 1], 56);
    EXPECT_EQ(evt.ptr[63 + 2], 62);
}


//-----------------------------------------------------------------------------

Tree github566_make_map(NodeType root_style)
{
    Tree tree;
    NodeRef root = tree.rootref();
    root.set_map(root_style);
    root.set_val_anchor("ref0");
    root["a"].set_val("1");
    NodeRef self = root["self"];
    self.set_val("*ref0");
    self.set_val_ref("ref0");
    return tree;
}

Tree github566_make_seq(NodeType root_style)
{
    Tree tree;
    NodeRef root = tree.rootref();
    root.set_seq(root_style);
    root.set_val_anchor("ref0");
    root[0].set_val("1");
    root[1].set_val("*ref0");
    root[1].set_val_ref("ref0");
    return tree;
}

void github566_cmp(type_bits mask, Tree const& orig, std::string const& expected)
{
    const Tree parsed = parse_in_arena(to_csubstr(expected));
    test_compare(orig, parsed, "orig", "parsed", mask);
    EXPECT_EQ(expected, emitrs_yaml<std::string>(parsed));
    EXPECT_EQ(expected, emitrs_yaml<std::string>(orig));
}

TEST(anchors, github566_map_NOSTYLE)
{
    const Tree orig = github566_make_map(NOTYPE);
    github566_cmp(TYMASK_, orig, R"(&ref0
a: 1
self: *ref0
)");
}
TEST(anchors, github566_map_BLOCK)
{
    const Tree orig = github566_make_map(BLOCK);
    github566_cmp(0xffffffff, orig, R"(&ref0
a: 1
self: *ref0
)");
}
TEST(anchors, github566_map_FLOW_ML)
{
    const Tree orig = github566_make_map(FLOW_ML1);
    github566_cmp(0xffffffff, orig, R"(&ref0 {
  a: 1,
  self: *ref0
}
)");
}
TEST(anchors, github566_map_FLOW_SL)
{
    const Tree orig = github566_make_map(FLOW_SL);
    github566_cmp(0xffffffff, orig, R"(&ref0 {a: 1,self: *ref0})");
}


TEST(anchors, github566_seq_NOSTYLE)
{
    const Tree orig = github566_make_seq(NOTYPE);
    github566_cmp(TYMASK_, orig, R"(&ref0
- 1
- *ref0
)");
}
TEST(anchors, github566_seq_BLOCK)
{
    const Tree orig = github566_make_seq(BLOCK);
    github566_cmp(0xffffffff, orig, R"(&ref0
- 1
- *ref0
)");
}
TEST(anchors, github566_seq_FLOW_ML1)
{
    const Tree orig = github566_make_seq(FLOW_ML1);
    github566_cmp(0xffffffff, orig, R"(&ref0 [
  1,
  *ref0
]
)");
}
TEST(anchors, github566_seq_FLOW_SL)
{
    const Tree orig = github566_make_seq(FLOW_SL);
    github566_cmp(0xffffffff, orig, R"(&ref0 [1,*ref0])");
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

TEST(anchors, weird_anchor_cases_from_suite_2SXE)
{
    TreeAndInts ti(R"(&a: key: &a value
foo:
  *a:
)");
    test_resolve_(ti);
    test_emit_yaml_(ti, "key: value\nfoo: key\n");
}


TEST(anchors, merge_elm_with_tag)
{
    test_resolve_(
        "map: &map\n"
        "  a: b\n"
        "merged:\n"
        "  <<: !tag [*map]\n"
        "",
        ""
        "map:\n"
        "  a: b\n"
        "merged:\n"
        "  a: b\n"
        "");
}

TEST(anchors, merge_elm_with_anchor)
{
    test_resolve_(
        "map: &map\n"
        "  a: b\n"
        "merged:\n"
        "  <<: &anch [*map]\n"
        "",
        ""
        "map:\n"
        "  a: b\n"
        "merged:\n"
        "  a: b\n"
        "");
}

TEST(anchors, merge_elm_with_anchor_tag)
{
    test_resolve_(
        "map: &map\n"
        "  a: b\n"
        "merged:\n"
        "  <<: &anch !tag [*map]\n"
        "",
        ""
        "map:\n"
        "  a: b\n"
        "merged:\n"
        "  a: b\n"
        "");
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

TEST(anchors, resolve_works_on_an_empty_tree)
{
    TreeAndInts ti;
    ti.tree = Tree(0);
    ASSERT_EQ(ti.tree.capacity(), 0);
    test_resolve_(ti);
    EXPECT_TRUE(ti.tree.empty());
    ASSERT_EQ(ti.tree.capacity(), 0);
}

TEST(anchors, resolve_works_on_a_tree_without_refs)
{
    TreeAndInts ti("[a, b, c, d, e, f]");
    id_type size_before_tree = ti.tree.size();
    extra::ievt::evt_size size_before_ints = ti.ints.evts.len;
    test_resolve_(ti);
    EXPECT_EQ(ti.tree.size(), size_before_tree);
    EXPECT_EQ(ti.ints.evts.len, size_before_ints);
    test_emit_yaml_(ti, "[a,b,c,d,e,f]");
}

TEST(anchors, resolve_works_on_keyrefvalref)
{
    TreeAndInts ti("{&a a: &b b, *b : *a}");
    Tree const& t = ti.tree;
    EXPECT_EQ(t["a"].has_key_anchor(), true);
    EXPECT_EQ(t["a"].has_val_anchor(), true);
    EXPECT_EQ(t["a"].key_anchor(), "a");
    EXPECT_EQ(t["a"].val_anchor(), "b");
    EXPECT_EQ(t["*b"].is_key_ref(), true);
    EXPECT_EQ(t["*b"].is_val_ref(), true);
    EXPECT_EQ(t["*b"].key_ref(), "b");
    EXPECT_EQ(t["*b"].val_ref(), "a");
    test_emit_yaml_(ti, "{&a a: &b b,*b : *a}");
    test_resolve_(ti);
    EXPECT_EQ(t["a"].val(), "b");
    EXPECT_EQ(t["b"].val(), "a");
    test_emit_yaml_(ti, "{a: b,b: a}");
}

TEST(anchors, anchors_of_first_child_key_implicit)
{
    csubstr yaml = R"(&anchor0
&anchor4 top4:
  key4: scalar4
top5: &anchor5
  key5: scalar5
top6:
  &anchor6 key6: scalar6
top61:
  &anchor61 key61:
      scalar61
top62:
  &anchor62
  key62:
      scalar62
)";
    Tree t = parse_in_arena(yaml);
    EXPECT_EQ(t.rootref().has_val_anchor(), true);
    EXPECT_EQ(t.rootref().val_anchor(), "anchor0");
    EXPECT_EQ(t["top4"].has_key_anchor(), true);
    EXPECT_EQ(t["top4"].has_val_anchor(), false);
    EXPECT_EQ(t["top4"].key_anchor(), "anchor4");
    EXPECT_EQ(t["top4"]["key4"].val(), "scalar4");
    EXPECT_EQ(t["top4"]["key4"].has_key_anchor(), false);
    EXPECT_EQ(t["top5"].has_key_anchor(), false);
    EXPECT_EQ(t["top5"].has_val_anchor(), true);
    EXPECT_EQ(t["top5"].val_anchor(), "anchor5");
    EXPECT_EQ(t["top5"]["key5"].val(), "scalar5");
    EXPECT_EQ(t["top5"]["key5"].has_key_anchor(), false);
    EXPECT_EQ(t["top6"].has_key_anchor(), false);
    EXPECT_EQ(t["top6"].has_val_anchor(), false);
    EXPECT_EQ(t["top6"]["key6"].val(), "scalar6");
    ASSERT_EQ(t["top6"]["key6"].has_key_anchor(), true);
    EXPECT_EQ(t["top6"]["key6"].key_anchor(), "anchor6");
    EXPECT_EQ(t["top61"].has_key_anchor(), false);
    EXPECT_EQ(t["top61"].has_val_anchor(), false);
    EXPECT_EQ(t["top61"]["key61"].val(), "scalar61");
    ASSERT_EQ(t["top61"]["key61"].has_key_anchor(), true);
    EXPECT_EQ(t["top61"]["key61"].key_anchor(), "anchor61");
    EXPECT_EQ(t["top62"].has_key_anchor(), false);
    EXPECT_EQ(t["top62"].has_val_anchor(), true);
    EXPECT_EQ(t["top62"].val_anchor(), "anchor62");
    EXPECT_EQ(t["top62"]["key62"].val(), "scalar62");
    ASSERT_EQ(t["top62"]["key62"].has_key_anchor(), false);
}

TEST(anchors, issue_400)
{
    txtbuf yaml = ""
        "a: &a\n"
        "  x: 1\n"
        "b: &b\n"
        "  ref: *a\n"
        "c:\n"
        "  ref: *b\n"
        "";
    test_resolve_(yaml,
                  "a:\n"
                  "  x: 1\n"
                  "b:\n"
                  "  ref:\n"
                  "    x: 1\n"
                  "c:\n"
                  "  ref:\n"
                  "    ref:\n"
                  "      x: 1\n"
                  "");
}

TEST(anchors, resolve_nested)
{
    txtbuf yaml = R"(a: &a
  b:
    <<: *a
)";
    test_emit_yaml_(TreeAndInts(yaml), yaml);
    test_resolve_err_(yaml, ResolveOptions{}.clear_anchors(true));
    test_resolve_err_(yaml, ResolveOptions{}.clear_anchors(false));
}

TEST(anchors, resolve_nested_2)
{
    txtbuf yaml =
        "a0: &a0\n"
        "  b0: &b0\n"
        "    c0: &c0 v0\n"
        "a1: &a1\n"
        "  ref: *a0\n"
        "a2: &a2\n"
        "  ref: *a1\n"
        "a3: &a3\n"
        "  ref: *a2\n"
        "a4: &a4\n"
        "  ref: *a3\n"
        "a5: *a4\n"
        "a6:\n"
        "  <<: *a4\n"
        "";
    test_emit_yaml_(TreeAndInts(yaml), yaml);
    test_resolve_with_options_(yaml, ResolveOptions{}.clear_anchors(true),
        "a0:\n"
        "  b0:\n"
        "    c0: v0\n"
        "a1:\n"
        "  ref:\n"
        "    b0:\n"
        "      c0: v0\n"
        "a2:\n"
        "  ref:\n"
        "    ref:\n"
        "      b0:\n"
        "        c0: v0\n"
        "a3:\n"
        "  ref:\n"
        "    ref:\n"
        "      ref:\n"
        "        b0:\n"
        "          c0: v0\n"
        "a4:\n"
        "  ref:\n"
        "    ref:\n"
        "      ref:\n"
        "        ref:\n"
        "          b0:\n"
        "            c0: v0\n"
        "a5:\n"
        "  ref:\n"
        "    ref:\n"
        "      ref:\n"
        "        ref:\n"
        "          b0:\n"
        "            c0: v0\n"
        "a6:\n"
        "  ref:\n"
        "    ref:\n"
        "      ref:\n"
        "        ref:\n"
        "          b0:\n"
        "            c0: v0\n"
        "");
    test_resolve_with_options_(yaml, ResolveOptions{}.clear_anchors(false),
        "a0: &a0\n"
        "  b0: &b0\n"
        "    c0: &c0 v0\n"
        "a1: &a1\n"
        "  ref:\n"
        "    b0:\n"
        "      c0: v0\n"
        "a2: &a2\n"
        "  ref:\n"
        "    ref:\n"
        "      b0:\n"
        "        c0: v0\n"
        "a3: &a3\n"
        "  ref:\n"
        "    ref:\n"
        "      ref:\n"
        "        b0:\n"
        "          c0: v0\n"
        "a4: &a4\n"
        "  ref:\n"
        "    ref:\n"
        "      ref:\n"
        "        ref:\n"
        "          b0:\n"
        "            c0: v0\n"
        "a5:\n"
        "  ref:\n"
        "    ref:\n"
        "      ref:\n"
        "        ref:\n"
        "          b0:\n"
        "            c0: v0\n"
        "a6:\n"
        "  ref:\n"
        "    ref:\n"
        "      ref:\n"
        "        ref:\n"
        "          b0:\n"
        "            c0: v0\n"
        "");
}

} // namespace yml
} // namespace c4
