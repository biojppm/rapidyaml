#ifndef RYML_SINGLE_HEADER
#include "c4/yml/std/std.hpp"
#include "c4/yml/parse.hpp"
#include "c4/yml/parse_engine.def.hpp"
#include "c4/yml/emit.hpp"
#include <c4/format.hpp>
#include <c4/yml/detail/checks.hpp>
#include <c4/yml/detail/print.hpp>
#endif

#include "./test_lib/tree_and_ints.hpp"

#include <gtest/gtest.h>

C4_SUPPRESS_WARNING_GCC_CLANG_PUSH
#if defined(__GNUC__) && __GNUC__ >= 6
C4_SUPPRESS_WARNING_GCC("-Wnull-dereference")
#endif

RYML_DEFINE_TEST_MAIN()

namespace foo {

template<class T>
struct vec2
{
    T x, y;
};
template<class T>
struct vec3
{
    T x, y, z;
};
template<class T>
struct vec4
{
    T x, y, z, w;
};

template<class T> size_t to_chars(c4::substr buf, vec2<T> v) { return c4::format(buf, "({},{})", v.x, v.y); }
template<class T> size_t to_chars(c4::substr buf, vec3<T> v) { return c4::format(buf, "({},{},{})", v.x, v.y, v.z); }
template<class T> size_t to_chars(c4::substr buf, vec4<T> v) { return c4::format(buf, "({},{},{},{})", v.x, v.y, v.z, v.w); }

template<class T> bool from_chars(c4::csubstr buf, vec2<T> *v) { size_t ret = c4::unformat(buf, "({},{})", v->x, v->y); return ret != c4::yml::npos; }
template<class T> bool from_chars(c4::csubstr buf, vec3<T> *v) { size_t ret = c4::unformat(buf, "({},{},{})", v->x, v->y, v->z); return ret != c4::yml::npos; }
template<class T> bool from_chars(c4::csubstr buf, vec4<T> *v) { size_t ret = c4::unformat(buf, "({},{},{},{})", v->x, v->y, v->z, v->w); return ret != c4::yml::npos; }

TEST(serialize, type_as_str)
{
    c4::yml::Tree t;

    c4::yml::NodeRef r = t;
    r.set_map();

    vec2<int> v2in{10, 11};
    vec2<int> v2out;
    r["v2"].save(v2in);
    r["v2"].load(&v2out);
    EXPECT_EQ(v2in.x, v2out.x);
    EXPECT_EQ(v2in.y, v2out.y);

    vec3<int> v3in{100, 101, 102};
    vec3<int> v3out;
    r["v3"].save(v3in);
    r["v3"].load(&v3out);
    EXPECT_EQ(v3in.x, v3out.x);
    EXPECT_EQ(v3in.y, v3out.y);
    EXPECT_EQ(v3in.z, v3out.z);

    vec4<int> v4in{1000, 1001, 1002, 1003};
    vec4<int> v4out;
    r["v4"].save(v4in);
    r["v4"].load(&v4out);
    EXPECT_EQ(v4in.x, v4out.x);
    EXPECT_EQ(v4in.y, v4out.y);
    EXPECT_EQ(v4in.z, v4out.z);
    EXPECT_EQ(v4in.w, v4out.w);

    char buf[256];
    c4::csubstr interm = c4::yml::emit_json(t, buf);
    EXPECT_EQ(interm, R"_({"v2": "(10,11)","v3": "(100,101,102)","v4": "(1000,1001,1002,1003)"})_");
}
} // namespace foo


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

namespace c4 {
namespace yml {

TEST(general, emitting)
{
    std::string cmpbuf;
    std::string cmpbuf2;

    Tree tree;
    NodeRef r = tree;

    r.set_map();  // this is needed to make the root a map

    r["foo"].set_val("1"); // ryml works only with strings.
    // Note that the tree will be __pointing__ at the
    // strings "foo" and "1" used here. You need
    // to make sure they have at least the same
    // lifetime as the tree.

    NodeRef s = r["seq"]; // does not change the tree until s is written to.
    s.set_seq();
    r["seq"].append_child().set_val("bar0"); // value of this child is now __pointing__ at "bar0"
    r["seq"].append_child().set_val("bar1");
    r["seq"].append_child().set_val("bar2");

    //print_tree(tree);

    // emit to stdout (can also emit to FILE* or ryml::span)
    emitrs_json(tree, &cmpbuf);
    EXPECT_EQ(cmpbuf, R"({"foo": 1,"seq": ["bar0","bar1","bar2"]})");

    // serializing: using operator<< instead of operator=
    // will make the tree serialize the value into a char
    // arena inside the tree. This arena can be reserved at will.
    int ch3 = 33, ch4 = 44;
    s.append_child().save(ch3);
    s.append_child().save(ch4);

    {
        std::string tmp = "child5";
        s.append_child().save(tmp);
        // now tmp can go safely out of scope, as it was
        // serialized to the tree's internal string arena
    }

    emitrs_json(tree, &cmpbuf);
    EXPECT_EQ(cmpbuf, R"({"foo": 1,"seq": ["bar0","bar1","bar2",33,44,"child5"]})");

    // to serialize keys:
    int k = 66;
    NodeRef ch = r.append_child();
    ch.save_key(k);
    ch.save(7);
    emitrs_json(tree, &cmpbuf);
    EXPECT_EQ(cmpbuf, R"({"foo": 1,"seq": ["bar0","bar1","bar2",33,44,"child5"],"66": 7})");
}

TEST(general, map_to_root)
{
    std::string cmpbuf; const char *exp;
    std::map<std::string, int> m({{"bar", 2}, {"foo", 1}});
    Tree t;
    t.rootref().save(m);

    emitrs_json(t, &cmpbuf);
    exp = "{\"bar\": 2,\"foo\": 1}";//NOLINT
    EXPECT_EQ(cmpbuf, exp);

    t["foo"].save(10);
    t["bar"].save(20);

    m.clear();
    t.rootref().load(&m);

    EXPECT_EQ(m["foo"], 10);
    EXPECT_EQ(m["bar"], 20);
}

TEST(general, json_stream_operator)
{
    std::map<std::string, int> out, m({{"bar", 2}, {"foo", 1}, {"foobar_barfoo:barfoo_foobar", 1001}, {"asdfjkl;", 42}, {"00000000000000000000000000000000000000000000000000000000000000", 1}});
    Tree t;
    t.rootref().save(m);
    std::string str;
    {
        std::stringstream ss;
        ss << as_json(t);
        str = ss.str();
    }
    Tree res = c4::yml::parse_json_in_place(to_substr(str));
    EXPECT_EQ(res["foo"].val(), "1");
    EXPECT_EQ(res["bar"].val(), "2");
    EXPECT_EQ(res["foobar_barfoo:barfoo_foobar"].val(), "1001");
    EXPECT_EQ(res["asdfjkl;"].val(), "42");
    EXPECT_EQ(res["00000000000000000000000000000000000000000000000000000000000000"].val(), "1");
    res.rootref().load(&out);
    EXPECT_EQ(out["foo"], 1);
    EXPECT_EQ(out["bar"], 2);
    EXPECT_EQ(out["foobar_barfoo:barfoo_foobar"], 1001);
    EXPECT_EQ(out["asdfjkl;"], 42);
    EXPECT_EQ(out["00000000000000000000000000000000000000000000000000000000000000"], 1);
}

TEST(emit_json, issue72)
{
    Tree t;
    NodeRef r = t.rootref();

    r.set_map();
    r["1"].set_val("null");
    r["2"].set_val("true");
    r["3"].set_val("false");
    r["null"].set_val("1");
    r["true"].set_val("2");
    r["false"].set_val("3");

    test_emit_json_same_ints_(r, R"({"1": null,"2": true,"3": false,"null": 1,"true": 2,"false": 3})");
}


TEST(emit_json, issue121)
{
    const std::string json = R"({"string_value": "string","number_value": "9001","broken_value": "0.30.2"})";
    const Tree t = parse_json_in_arena(to_csubstr(json));
    EXPECT_TRUE(t["string_value"].get()->m_type.m_bits & VAL_DQUO);
    EXPECT_TRUE(t["number_value"].get()->m_type.m_bits & VAL_DQUO);
    EXPECT_TRUE(t["broken_value"].get()->m_type.m_bits & VAL_DQUO);
    test_emit_json_same_ints_(t, json);
    test_emit_yaml_same_ints_(t, json);
}

TEST(emit_json, issue291)
{
    Tree t = parse_json_in_arena("{}");
    t["james"].set_val("045");
    test_emit_json_same_ints_(t, "{\"james\": \"045\"}");
    t["james"].set_val("00.5");
    test_emit_json_same_ints_(t, "{\"james\": \"00.5\"}");
    t["james"].set_val("-00.5");
    test_emit_json_same_ints_(t, "{\"james\": \"-00.5\"}");
    t["james"].set_val("+00.5");
    test_emit_json_same_ints_(t, "{\"james\": \"+00.5\"}");
    t["james"].set_val("+0.5");
    test_emit_json_same_ints_(t, "{\"james\": \"+0.5\"}");
    t["james"].set_val("+1");
    test_emit_json_same_ints_(t, "{\"james\": \"+1\"}");
}

TEST(json, ZeroWithExponent)
{
    const std::string json = R"([0e0,0E+3,0e-2,0.0e1,-0,-0E2,"0e0"])";
    const Tree t = parse_json_in_arena(to_csubstr(json));
    test_emit_json_same_ints_(t, json);
}

TEST(emit_json, issue292)
{
    EXPECT_FALSE(csubstr("0.0.0").is_number());
    EXPECT_FALSE(csubstr("0.0.0").is_integer());
    EXPECT_FALSE(csubstr("0.0.0").is_real());
    EXPECT_FALSE(csubstr("0.1.0").is_number());
    EXPECT_FALSE(csubstr("0.1.0").is_integer());
    EXPECT_FALSE(csubstr("0.1.0").is_real());
    EXPECT_FALSE(csubstr("0.6.1").is_number());
    EXPECT_FALSE(csubstr("0.6.1").is_integer());
    EXPECT_FALSE(csubstr("0.6.1").is_real());
    EXPECT_FALSE(csubstr("1.1.9").is_number());
    EXPECT_FALSE(csubstr("1.1.9").is_integer());
    EXPECT_FALSE(csubstr("1.1.9").is_real());
    EXPECT_FALSE(csubstr("1.2.3").is_number());
    EXPECT_FALSE(csubstr("1.2.3").is_integer());
    EXPECT_FALSE(csubstr("1.2.3").is_real());
    Tree t = parse_json_in_arena("{}");
    t["james"].set_val("0.0.0");
    test_emit_json_same_ints_(t, "{\"james\": \"0.0.0\"}");
    t["james"].set_val("0.1.0");
    test_emit_json_same_ints_(t, "{\"james\": \"0.1.0\"}");
    t["james"].set_val("0.6.1");
    test_emit_json_same_ints_(t, "{\"james\": \"0.6.1\"}");
    t["james"].set_val("1.1.9");
    test_emit_json_same_ints_(t, "{\"james\": \"1.1.9\"}");
    t["james"].set_val("1.2.3");
    test_emit_json_same_ints_(t, "{\"james\": \"1.2.3\"}");
}

TEST(emit_json, issue297)
{
    char yml_buf[] = R"(
comment: |
   abc
   def
)";
    Tree t = parse_in_place(yml_buf);
    test_emit_json_same_ints_(t, "{\n  \"comment\": \"abc\\ndef\\n\"\n}\n");
}

TEST(emit_json, number_syntax)
{
    // YAML numbers which are not valid JSON as they are
    auto check = [](const char *yaml, const char *json) {
        SCOPED_TRACE(yaml);
        test_emit_json_same_ints_(parse_in_arena(to_csubstr(yaml)), json);
    };
    check("[+1, -1, +0, +12.5, +1e3]", "[\"+1\",-1,\"+0\",\"+12.5\",\"+1e3\"]");
    check("[.5, +.5, -.5, .5e3]", "[0.5,\"+.5\",-0.5,0.5e3]");
    check("[1., +1., -1., 0.]", "[1.0,\"+1.\",-1.0,0.0]");
    check("[1.e5, +1.E5, -1.e-5]", "[1.0e5,\"+1.E5\",-1.0e-5]");
    // these are quoted without a sign, and also with it
    check("[0x1F, +0x1F, -0x1F]", "[\"0x1F\",\"+0x1F\",\"-0x1F\"]");
    check("[01, +01, -01]", "[\"01\",\"+01\",\"-01\"]");
    // these need no change
    check("[0, -0, 0.5, -0.5, 1e-5, 1.5E+3, 100]", "[0,-0,0.5,-0.5,1e-5,1.5E+3,100]");
}

TEST(emit_json, issue297_escaped_chars)
{
    Tree t = parse_json_in_arena("{}");
    t["quote"].set_val("abc\"def");
    t["newline"].set_val("abc\ndef");
    t["tab"].set_val("abc\tdef");
    t["carriage"].set_val("abc\rdef");
    t["backslash"].set_val("abc\\def");
    t["backspace"].set_val("abc\bdef");
    t["formfeed"].set_val("abc\fdef");
    test_emit_json_same_ints_(t, R"({"quote": "abc\"def","newline": "abc\ndef","tab": "abc\tdef","carriage": "abc\rdef","backslash": "abc\\def","backspace": "abc\bdef","formfeed": "abc\fdef"})");
}

TEST(emit_json, control_chars)
{
    // read back what the Tree emitter writes; test_emit_json_same_ints_()
    // has already checked that this is the expected string, for both
    // emitters
    auto emit_and_parse = [](Tree const& t) -> Tree {
        const std::string json = emitrs_json<std::string>(t);
        return parse_json_in_arena(to_csubstr(json));
    };
    const char *expected_esc[32] = {
        "\\u0000", "\\u0001", "\\u0002", "\\u0003",
        "\\u0004", "\\u0005", "\\u0006", "\\u0007",
        "\\b",     "\\t",     "\\n",     "\\u000b",
        "\\f",     "\\r",     "\\u000e", "\\u000f",
        "\\u0010", "\\u0011", "\\u0012", "\\u0013",
        "\\u0014", "\\u0015", "\\u0016", "\\u0017",
        "\\u0018", "\\u0019", "\\u001a", "\\u001b",
        "\\u001c", "\\u001d", "\\u001e", "\\u001f",
    };

    // Every C0 control char U+0000..U+001F in both key and value (flow & block maps)
    for(unsigned cp = 0; cp < 32u; ++cp)
    {
        RYML_TRACE_FMT("cp={} ({})", cp, expected_esc[cp]);
        const char ch = static_cast<char>(cp);
        std::string key_str = std::string("k") + ch + "z";
        std::string val_str = std::string("a") + ch + "b";
        std::string exp_key = std::string("\"k") + expected_esc[cp] + "z\"";
        std::string exp_val = std::string("\"a") + expected_esc[cp] + "b\"";

        // Single-line flow map
        {
            Tree t;
            t.rootref().set_map(FLOW_SL);
            NodeRef c = t.rootref().append_child();
            c.set_key(to_csubstr(key_str));
            c.set_val(to_csubstr(val_str));
            const std::string expected = "{" + exp_key + ": " + exp_val + "}";
            test_emit_json_same_ints_(t, expected);

            Tree rt = emit_and_parse(t);
            ASSERT_EQ(rt.rootref().num_children(), 1u);
            EXPECT_EQ(rt.rootref().first_child().key(), to_csubstr(key_str));
            EXPECT_EQ(rt.rootref().first_child().val(), to_csubstr(val_str));
        }
        // Multi-line block map (YAML scalar style flags do not bypass JSON escaping)
        {
            Tree t;
            t.rootref().set_map(BLOCK);
            NodeRef c = t.rootref().append_child();
            c.set_key(to_csubstr(key_str));
            c.set_val(to_csubstr(val_str));
            c.set_key_style(KEY_PLAIN);
            c.set_val_style(VAL_SQUO);
            const std::string expected = "{\n  " + exp_key + ": " + exp_val + "\n}\n";
            test_emit_json_same_ints_(t, expected);

            Tree rt = emit_and_parse(t);
            ASSERT_EQ(rt.rootref().num_children(), 1u);
            EXPECT_EQ(rt.rootref().first_child().key(), to_csubstr(key_str));
            EXPECT_EQ(rt.rootref().first_child().val(), to_csubstr(val_str));
        }
    }

    // Sequence of control-char scalars (including consecutive control chars, start/end positions)
    {
        const std::string s_all = std::string("\x00\x01\x07\x0b\x1b\x1f", 6);
        Tree t;
        t.rootref().set_seq(FLOW_SL);
        t.rootref().append_child().set_val(to_csubstr(s_all));
        t.rootref().append_child().set_val(csubstr("\x00", 1));
        const std::string expected = R"(["\u0000\u0001\u0007\u000b\u001b\u001f","\u0000"])";
        test_emit_json_same_ints_(t, expected);

        Tree rt = emit_and_parse(t);
        ASSERT_EQ(rt.rootref().num_children(), 2u);
        EXPECT_EQ(rt[0].val(), to_csubstr(s_all));
        EXPECT_EQ(rt[1].val(), csubstr("\x00", 1));
    }

    // RFC 8259 allows U+007F and valid UTF-8 characters >= U+0080 unescaped.
    // Note: rapidyaml's dquoted parser passes raw NEL/LS/PS/BOM through unchanged,
    // so test_emit_json_same_ints_ roundtrips them byte-identically as well.
    {
        const std::string passthrough = " \x7f\xc2\x80\xc2\x85\xc2\x9f\xc2\xa0\xe2\x80\xa8\xe2\x80\xa9\xef\xbb\xbf\xf0\x9f\x98\x80";
        Tree t;
        t.rootref().set_map(FLOW_SL);
        t.rootref()["k"].set_val(to_csubstr(passthrough));
        const std::string expected = "{\"k\": \"" + passthrough + "\"}";
        test_emit_json_same_ints_(t, expected);

        Tree rt = emit_and_parse(t);
        EXPECT_EQ(rt["k"].val(), to_csubstr(passthrough));
    }
}

namespace {
std::string k(ConstNodeRef node) { return std::string(node.key().str, node.key().len); }
std::string v(ConstNodeRef node) { return std::string(node.val().str, node.val().len); }
}
TEST(emit_json, issue313_quoted_numbers__1)
{
    EXPECT_TRUE(csubstr("0.99356698989868164").is_number()); // [WEIRD0][0]
    EXPECT_TRUE(csubstr("0.99356698989868164").is_real()); // [WEIRD0][0]
    EXPECT_FALSE(csubstr("0.99356698989868164").is_integer()); // [WEIRD0][0]
    EXPECT_TRUE(csubstr("0.0064908224157989025").is_number()); // [WEIRD2][0]
    EXPECT_TRUE(csubstr("0.0064908224157989025").is_real()); // [WEIRD2][0]
    EXPECT_FALSE(csubstr("0.0064908224157989025").is_integer()); // [WEIRD2][0]
    EXPECT_TRUE(csubstr("0.0064917667768895626").is_number()); // [WEIRD2][1]
    EXPECT_TRUE(csubstr("0.0064917667768895626").is_real()); // [WEIRD2][1]
    EXPECT_FALSE(csubstr("0.0064917667768895626").is_integer()); // [WEIRD2][1]
    EXPECT_TRUE(csubstr("0.0064947893843054771").is_number()); // [WEIRD2][2]
    EXPECT_TRUE(csubstr("0.0064947893843054771").is_real()); // [WEIRD2][2]
    EXPECT_FALSE(csubstr("0.0064947893843054771").is_integer()); // [WEIRD2][2]
    EXPECT_TRUE(csubstr("0.91054189205169678").is_number()); // [WEIRD4][0]
    EXPECT_TRUE(csubstr("0.91054189205169678").is_real()); // [WEIRD4][0]
    EXPECT_FALSE(csubstr("0.91054189205169678").is_integer()); // [WEIRD4][0]
    EXPECT_TRUE(csubstr("0.13215841352939606").is_number()); // [REALLY_WEIRD5][9][0]
    EXPECT_TRUE(csubstr("0.13215841352939606").is_real()); // [REALLY_WEIRD5][9][0]
    EXPECT_FALSE(csubstr("0.13215841352939606").is_integer()); // [REALLY_WEIRD5][9][0]
    const Tree t0 = parse_json_in_arena(R"([
    0.99356698989868164,
    0.0064908224157989025,
    0.0064917667768895626,
    0.0064947893843054771,
    0.91054189205169678,
    0.13215841352939606,
])");
    std::string json = emitrs_json<std::string>(t0);
    test_emit_json_same_ints_(t0, json);
    test_check_emit_check(to_csubstr(json), [&](Tree const &t){
        for(ConstNodeRef number : t.rootref().children())
        {
            ASSERT_TRUE(number.is_val());
            EXPECT_FALSE(number.is_val_quoted()) << "tree[" << t.rootref().child_pos(number) << "]=" << v(number);
        }
    });
}


TEST(emit_json, issue313_quoted_numbers__2)
{
    Tree ti = parse_json_in_arena(R"({
"WEIRD0": [0.99356698989868164, 1.0605627298355103],
"OK1":    [0, 0, 0],
"WEIRD2": [0.0064908224157989025, 0.0064917667768895626, 0.0064947893843054771],
"OK3":    [6.6227097511291504, 6.8674740791320801, 7.0403199195861816, 7.5792555809020996, 7.9916787147521973, 8.136042594909668, 8.5505847930908203, 8.701807975769043, 8.926518440246582, 8.9484291076660156, 9.0740194320678711, 9.3788108825683594, 9.406926155090332],
"WEIRD4": [0.91054189205169678, 0.98725020885467529, 1.070807933807373],
"REALLY_WEIRD5": [
  [1.5158847570419312, 1.6361792087554932],  # 0
  [1.0741721391677856, 1.1791903972625732],  # 1
  [1.4423576593399048, 1.7063977718353271],  # 2
  [1.1791903972625732],                      # 3
  [1.1493504047393799, 1.1791903972625732],  # 4
  [1.1791903972625732, 1.3334760665893555],  # 5
  [1.0655292272567749, 1.4933452606201172],  # 6
  [1.0712906122207642, 1.1791903972625732],  # 7
  [1.1791903972625732, 1.830910325050354],   # 8
  [0.13215841352939606, 1.4161584377288818], # 9
  [1.1791903972625732, 1.5179581642150879],  # 10
  [1.1791903972625732, 1.2864601612091064],  # 11
  [1.1791903972625732, 1.6865267753601074],  # 12
  [1.1791903972625732, 1.2192368507385254],  # 13
  [1.1130030155181885, 1.5196701288223267],  # 14
  [1.0621790885925293, 1.1791903972625732]   # 15
]})");
    std::string json = emitrs_json<std::string>(ti);
    test_emit_json_same_ints_(ti, json);
    test_check_emit_check(to_csubstr(json), [](Tree const &t){
        for(ConstNodeRef node : t.rootref().children())
        {
            ASSERT_TRUE(node.is_seq());
            ASSERT_TRUE(node.has_key());
            EXPECT_TRUE(node.is_key_quoted()) << "tree[" << k(node) << "]";
            if(node.key() != "REALLY_WEIRD5")
            {
                for(ConstNodeRef number : node.children())
                {
                    ASSERT_TRUE(number.is_val());
                    EXPECT_FALSE(number.is_val_quoted()) << "tree[" << k(node) << "][" << node.child_pos(number) << "]=" << v(number);
                }
            }
            else
            {
                for(ConstNodeRef seq : node.children())
                {
                    ASSERT_TRUE(seq.is_seq());
                    for(ConstNodeRef number : seq.children())
                    {
                        ASSERT_TRUE(number.is_val());
                        EXPECT_FALSE(number.is_val_quoted()) << "tree[" << k(node) << "][" << node.child_pos(seq) << "][" << seq.child_pos(number) << "]=" << v(number);
                    }
                }
            }
        }
    });
}


#define _test(actual_src, expected_src)                                 \
    {                                                                   \
        csubstr file = __FILE__ ":" C4_XQUOTE(__LINE__);                \
        const Tree actual = parse_json_in_arena(file, actual_src);      \
        const Tree expected = parse_json_in_arena(file, expected_src);  \
        {                                                               \
            SCOPED_TRACE(__LINE__);                                     \
            test_compare(actual, expected);                             \
        }                                                               \
        std::string emitted = emitrs_json<std::string>(expected);       \
        {                                                               \
            SCOPED_TRACE("actual");                                     \
            test_emit_json_same_ints(actual, emitted);                  \
        }                                                               \
        {                                                               \
            SCOPED_TRACE("expected");                                   \
            test_emit_json_same_ints(expected, emitted);                \
        }                                                               \
    }


TEST(json, empty)
{
    _test("", "");
    _test("{}", "{}");
    _test("[]", "[]");
    _test("{\n}", "{\n}"); // test ML
    _test("[\n]", "[\n]"); // test ML
    _test("{\n\n\n}", "{\n\n\n}"); // test ML
    _test("[\n\n\n]", "[\n\n\n]"); // test ML
}

TEST(json, compact_map)
{
    _test(R"({"a":{"a":"b"}})", R"({"a": {"a": "b"}})");
}

TEST(json, compact_seq)
{
    _test(R"(["a",["a","b"]])", R"(["a", ["a","b"]])");
}

TEST(json, github142)
{
    _test(R"({"A":"B}"})",
          R"({"A": "B}"})");
    _test(R"({"A":"{B"})",
          R"({"A": "{B"})");
    _test(R"({"A":"{B}"})",
          R"({"A": "{B}"})");
    _test(R"({  "A":"B}"  })",
          R"({  "A": "B}"  })");
    _test(R"({"A":["B]","[C","[D]"]})",
          R"({"A": ["B]","[C","[D]"]})");
    //_test(R"({"A":["B\"]","[\"C","\"[D]\""]})", // VS2019 chokes on this.
    //      R"({"A": ["B\"]","[\"C","\"[D]\""]})");
}

TEST(json, github52)
{
    _test(R"({"a": "b","c": 42,"d": "e"})",
          R"({"a": "b","c": 42,"d": "e"})");
    _test(R"({"aaaa": "bbbb","cccc": 424242,"dddddd": "eeeeeee"})",
          R"({"aaaa": "bbbb","cccc": 424242,"dddddd": "eeeeeee"})");

    _test(R"({"a":"b","c":42,"d":"e"})",
          R"({"a": "b","c": 42,"d": "e"})");
    _test(R"({"aaaaa":"bbbbb","ccccc":424242,"ddddd":"eeeee"})",
          R"({"aaaaa": "bbbbb","ccccc": 424242,"ddddd": "eeeee"})");
    _test(R"({"a":"b","c":{},"d":"e"})",
          R"({"a": "b","c": {},"d": "e"})");
    _test(R"({"aaaaa":"bbbbb","ccccc":{    },"ddddd":"eeeee"})",
          R"({"aaaaa": "bbbbb","ccccc": {    },"ddddd": "eeeee"})");
    _test(R"({"a":"b","c":true,"d":"e"})",
          R"({"a": "b","c": true,"d": "e"})");
    _test(R"({"a":"b","c":false,"d":"e"})",
          R"({"a": "b","c": false,"d": "e"})");
    _test(R"({"a":"b","c":true,"d":"e"})",
          R"({"a": "b","c": true,"d": "e"})");
    _test(R"({"a":"b","c":null,"d":"e"})",
          R"({"a": "b","c": null,"d": "e"})");
    _test(R"({"aaaaa":"bbbbb","ccccc":false,"ddddd":"eeeee"})",
          R"({"aaaaa": "bbbbb","ccccc": false,"ddddd": "eeeee"})");
    _test(R"({"a":"b","c":false,"d":"e"})",
          R"({"a": "b","c": false,"d": "e"})");
    _test(R"({"aaaaa":"bbbbb","ccccc":true,"ddddd":"eeeee"})",
          R"({"aaaaa": "bbbbb","ccccc": true,"ddddd": "eeeee"})");
}

TEST(json, nested)
{
    _test(R"({"a":"b","c":{"a":"b","c":{},"d":"e"},"d":"e"})",
          R"({"a": "b","c": {"a": "b","c": {},"d": "e"},"d": "e"})");
    _test(R"({"a":"b","c":{"a":"b","c":{"a":"b","c":{},"d":"e"},"d":"e"},"d":"e"})",
          R"({"a": "b","c": {"a": "b","c": {"a": "b","c": {},"d": "e"},"d": "e"},"d": "e"})");
    _test(R"({"a":"b","c":{"a":"b","c":{"a":"b","c":{"a":"b","c":{},"d":"e"},"d":"e"},"d":"e"},"d":"e"})",
          R"({"a": "b","c": {"a": "b","c": {"a": "b","c": {"a": "b","c": {},"d": "e"},"d": "e"},"d": "e"},"d": "e"})");
    _test(R"({"a":"b","c":{"a":"b","c":{"a":"b","c":{"a":"b","c":{"a":"b","c":{},"d":"e"},"d":"e"},"d":"e"},"d":"e"},"d":"e"})",
          R"({"a": "b","c": {"a": "b","c": {"a": "b","c": {"a": "b","c": {"a": "b","c": {},"d": "e"},"d": "e"},"d": "e"},"d": "e"},"d": "e"})");

    _test(R"({"a":"b","c":["a","c","d","e"],"d":"e"})",
          R"({"a": "b","c": ["a","c","d","e"],"d": "e"})");
}

TEST(json, nested_end)
{
    _test(R"({"a":"b","d":"e","c":{"a":"b","d":"e","c":{}}})",
          R"({"a": "b","d": "e","c": {"a": "b","d": "e","c": {}}})");
    _test(R"({"a":"b","d":"e","c":{"a":"b","d":"e","c":{"a":"b","d":"e","c":{}}}})",
          R"({"a": "b","d": "e","c": {"a": "b","d": "e","c": {"a": "b","d": "e","c": {}}}})");
    _test(R"({"a":"b","d":"e","c":{"a":"b","d":"e","c":{"a":"b","d":"e","c":{"a":"b","d":"e","c":{}}}}})",
          R"({"a": "b","d": "e","c": {"a": "b","d": "e","c": {"a": "b","d": "e","c": {"a": "b","d": "e","c": {}}}}})");
    _test(R"({"a":"b","d":"e","c":{"a":"b","d":"e","c":{"a":"b","d":"e","c":{"a":"b","d":"e","c":{"a":"b","d":"e","c":{}}}}}})",
          R"({"a": "b","d": "e","c": {"a": "b","d": "e","c": {"a": "b","d": "e","c": {"a": "b","d": "e","c": {"a": "b","d": "e","c": {}}}}}})");
}

#undef _test

TEST(json, issue390)
{
    const Tree tree = parse_in_arena(R"(quntity: 9.5e7
quntity2: 95000000)");
    EXPECT_TRUE(csubstr("9.5e7").is_number());
    test_emit_json_same_ints_(tree, "{\n  \"quntity\": 9.5e7,\n  \"quntity2\": 95000000\n}\n");
}

TEST(parse_json, error_on_missing_seq_val)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("[foo, , ]");
    });
}

TEST(parse_json, error_on_double_seq_val)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("[0 1, ]");
    });
}

TEST(parse_json, error_on_double_seq_val_quoted)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("[\"0\" 1, ]");
    });
}

TEST(parse_json, error_on_double_seq_val_quoted_2)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("[\"0\" \"1\", ]");
    });
}

TEST(parse_json, error_on_double_seq_val_quoted_3)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("[0 \"1\", ]");
    });
}

TEST(parse_json, error_on_double_map_val)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("{\"key\": 0 1}");
    });
}

TEST(parse_json, error_on_double_map_val_quoted)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("{\"key\": 0 \"1\"}");
    });
}

TEST(parse_json, error_on_double_map_val_quoted_2)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("{\"key\": \"0\" 1}");
    });
}

TEST(parse_json, error_on_double_map_val_quoted_3)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("{\"key\": \"0\" \"1\"}");
    });
}

TEST(parse_json, error_on_missing_seq_term)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("[foo, ");
    });
}

TEST(parse_json, error_on_missing_map_val)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("{\"foo\": }");
    });
}

TEST(parse_json, error_on_missing_map_term)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("{\"foo\": 0");
    });
}

TEST(parse_json, error_on_missing_map_colon)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("{\"foo\" }");
    });
}

TEST(parse_json, error_on_bad_map_val)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("{\"foo\": , }");
    });
}

TEST(parse_json, error_on_wrong_key_character)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("{'foo': 1}");
    });
}

TEST(parse_json, error_on_unquoted_key_character)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("{foo: 1}");
    });
}

TEST(parse_json, error_on_bare_keyval)
{
    ExpectError::check_error_parse([]{
        Tree tree = parse_json_in_arena("\"fails\": true");
    });
}

TEST(parse_json, scalar_src_dquoted)
{
    Tree expected;
    expected.rootref().set_val("dquoted");
    Tree actual = parse_json_in_arena("\"dquoted\"");
    test_compare(expected, actual);
}

TEST(parse_json, scalar_src_plain)
{
    Tree expected;
    expected.rootref().set_val("true");
    Tree actual = parse_json_in_arena("true");
    test_compare(expected, actual);
}

TEST(parse_json, leading_whitespace_scalar_dquoted)
{
    csubstr json = "    \n   \"dquoted\"";
    Tree expected;
    expected.rootref().set_val("dquoted");
    Tree actual = parse_json_in_arena(json);
    test_compare(expected, actual);
}

TEST(parse_json, leading_whitespace_scalar_src_plain)
{
    csubstr json = "    \n   true";
    Tree expected;
    expected.rootref().set_val("true");
    Tree actual = parse_json_in_arena(json);
    test_compare(expected, actual);
}

TEST(parse_json, empty_lines_on_seq)
{
    csubstr json = R"([

   0,

1
,

2


   ,3

])";
    Tree expected;
    NodeRef root = expected.rootref();
    root.set_seq(FLOW_SL);
    root.append_child().set_val("0");
    root.append_child().set_val("1");
    root.append_child().set_val("2");
    root.append_child().set_val("3");
    Tree actual = parse_json_in_arena(json);
    test_compare(expected, actual);
}

TEST(parse_json, empty_lines_on_map)
{
    csubstr json = R"({"0"

   :0,

    "1"
  :
   1
,

  "2":
   2


   ,"3":3

})";
    Tree expected;
    NodeRef root = expected.rootref();
    root.set_map(FLOW_SL);
    { NodeRef ch = root.append_child(); ch.set_key("0"); ch.set_val("0"); }
    { NodeRef ch = root.append_child(); ch.set_key("1"); ch.set_val("1"); }
    { NodeRef ch = root.append_child(); ch.set_key("2"); ch.set_val("2"); }
    { NodeRef ch = root.append_child(); ch.set_key("3"); ch.set_val("3"); }
    Tree actual = parse_json_in_arena(json);
    test_compare(expected, actual);
}

TEST(parse_json, seq_nested_on_map)
{
    csubstr json = R"({"seq":[0,1],"key":val})";
    Tree expected;
    NodeRef root = expected.rootref();
    root.set_map(FLOW_SL);
    NodeRef seq = root.append_child();
    seq.set_key("seq");
    seq.set_seq();
    seq.append_child().set_val("0");
    seq.append_child().set_val("1");
    root["key"].set_val("val");
    Tree actual = parse_json_in_arena(json);
    test_compare(expected, actual);
}

TEST(parse_json, seq_nested_on_seq_with_trailing_comma)
{
    csubstr json = R"([[0,1,],2,3,])";
    Tree expected;
    NodeRef root = expected.rootref();
    root.set_seq(FLOW_SL);
    NodeRef seq = root.append_child();
    seq.set_seq();
    seq.append_child().set_val("0");
    seq.append_child().set_val("1");
    root.append_child().set_val("2");
    root.append_child().set_val("3");
    Tree actual = parse_json_in_arena(json);
    test_compare(expected, actual);
}

TEST(emit_json, empty_val)
{
    Tree t = parse_in_arena("a: \nb: \"\"\nc: !!tag\nd: !!tag e");
    test_emit_json_same_ints_(t, "{\n  \"a\": null,\n  \"b\": \"\",\n  \"c\": \"\",\n  \"d\": \"e\"\n}\n");
}


//-----------------------------------------------------------------------------

struct SpecialScalarError
{
    int line;
    csubstr json;
    Location errloc;
    SpecialScalarError(int l, csubstr j, Location e) noexcept
    {
        clear_padding(this);
        line = l; // NOLINT
        json = j; // NOLINT
        errloc = e; // NOLINT
    }
};
struct TestSpecialScalarErrorF : public ::testing::TestWithParam<SpecialScalarError>
{
};

TEST_P(TestSpecialScalarErrorF, parse_json)
{
    SpecialScalarError const& p = GetParam();
    RYML_TRACE_FMT("here:\n{}:{}: (case)", __FILE__, p.line);
    auto fn = [&]{
        Tree t = parse_json_in_arena(p.json);
    };
    if(p.errloc)
        RYML_EXPECT_ERROR(check_error_parse(fn, p.errloc));
    else
        RYML_EXPECT_ERROR(check_success(fn));
}

const SpecialScalarError test_cases_special_scalar[] = {
    #define err(json, errloc) SpecialScalarError(__LINE__, csubstr(json), errloc)
    #define suc(json) SpecialScalarError(__LINE__, csubstr(json), Location{})
    suc("{\n\"a\": null,\n\"b\": null}"),
    suc("{\n\"a\": null,\n\"b\": null }"),
    suc("{\n\"a\": null,\n\"b\": null\t}"),
    suc("{\n\"a\": null,\n\"b\": null\n}"),
    suc("{\n\"a\": null,\n\"b\": null\r\n}"),
    err("{\n\"a\": null,\n\"b\": nulll}", Location(3, 6)),
    err("{\n\"a\": null,\n\"b\": null_}", Location(3, 6)),
    err("{\n\"a\": null,\n\"b\": null#err}", Location(3, 6)),
    err("{\n\"a\": null,\n\"b\":  nulll}", Location(3, 7)),
    err("{\n\"a\": null,\n\"b\":  null_}", Location(3, 7)),
    err("{\n\"a\": null,\n\"b\":  null#err}", Location(3, 7)),
    suc("{\n\"a\": true,\n\"b\": true}"),
    suc("{\n\"a\": true,\n\"b\": true }"),
    suc("{\n\"a\": true,\n\"b\": true\t}"),
    suc("{\n\"a\": true,\n\"b\": true\n}"),
    suc("{\n\"a\": true,\n\"b\": true\r\n}"),
    err("{\n\"a\": true,\n\"b\": truee}", Location(3, 6)),
    err("{\n\"a\": true,\n\"b\": true_}", Location(3, 6)),
    err("{\n\"a\": true,\n\"b\": true#err}", Location(3, 6)),
    err("{\n\"a\": true,\n\"b\":  truee}", Location(3, 7)),
    err("{\n\"a\": true,\n\"b\":  true_}", Location(3, 7)),
    err("{\n\"a\": false,\n\"b\":  true#err}", Location(3, 7)),
    suc("{\n\"a\": false,\n\"b\": false}"),
    suc("{\n\"a\": false,\n\"b\": false }"),
    suc("{\n\"a\": false,\n\"b\": false\t}"),
    suc("{\n\"a\": false,\n\"b\": false\n}"),
    suc("{\n\"a\": false,\n\"b\": false\r\n}"),
    err("{\n\"a\": false,\n\"b\": falsee}", Location(3, 6)),
    err("{\n\"a\": false,\n\"b\": false_}", Location(3, 6)),
    err("{\n\"a\": false,\n\"b\": false#err}", Location(3, 6)),
    err("{\n\"a\": false,\n\"b\":  falsee}", Location(3, 7)),
    err("{\n\"a\": false,\n\"b\":  false_}", Location(3, 7)),
    err("{\n\"a\": false,\n\"b\":  false#err}", Location(3, 7)),
    suc("[\nnull,\nnull]"),
    suc("[\nnull,\nnull ]"),
    suc("[\nnull,\nnull\t]"),
    suc("[\nnull,\nnull\n]"),
    suc("[\nnull,\nnull\r\n]"),
    err("[\nnull,\nnulll]", Location(3, 1)),
    err("[\nnull,\nnull_]", Location(3, 1)),
    err("[\nnull,\nnull#err]", Location(3, 1)),
    err("[\nnull,\n nulll]", Location(3, 2)),
    err("[\nnull,\n null_]", Location(3, 2)),
    err("[\nnull,\n null#err]", Location(3, 2)),
    suc("[\ntrue,\ntrue]"),
    suc("[\ntrue,\ntrue ]"),
    suc("[\ntrue,\ntrue\t]"),
    suc("[\ntrue,\ntrue\n]"),
    suc("[\ntrue,\ntrue\r\n]"),
    err("[\ntrue,\ntruee]", Location(3, 1)),
    err("[\ntrue,\ntrue_]", Location(3, 1)),
    err("[\ntrue,\ntrue#err]", Location(3, 1)),
    err("[\ntrue,\n truee]", Location(3, 2)),
    err("[\ntrue,\n true_]", Location(3, 2)),
    err("[\ntrue,\n true#err]", Location(3, 2)),
    suc("[\nfalse,\nfalse]"),
    suc("[\nfalse,\nfalse ]"),
    suc("[\nfalse,\nfalse\t]"),
    suc("[\nfalse,\nfalse\n]"),
    suc("[\nfalse,\nfalse\r\n]"),
    err("[\nfalse,\nfalsee]", Location(3, 1)),
    err("[\nfalse,\nfalse_]", Location(3, 1)),
    err("[\nfalse,\nfalse#err]", Location(3, 1)),
    err("[\nfalse,\n falsee]", Location(3, 2)),
    err("[\nfalse,\n false#err]", Location(3, 2)),
    #undef err
    #undef suc
};
std::string namefor(testing::TestParamInfo<SpecialScalarError> const& pinfo)
{
    return c4::formatrs<std::string>("elm{}_line{}",
                                     c4::fmt::zpad(pinfo.index, 3),
                                     c4::fmt::zpad(pinfo.param.line, 3));
}
INSTANTIATE_TEST_SUITE_P(special_scalars,
                         TestSpecialScalarErrorF,
                         testing::ValuesIn(test_cases_special_scalar));

} // namespace yml
} // namespace c4

C4_SUPPRESS_WARNING_GCC_CLANG_POP
