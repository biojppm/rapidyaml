#include "test_lib/test_helpers_ints.hpp"
#include <c4/yml/extra/event_handler_ints.hpp>

RYML_DEFINE_TEST_MAIN()

// NOLINTBEGIN(*-signed-bitwise)

namespace c4 {
namespace yml {
namespace extra {


namespace {


#define test_ints_emit_with_zeros(...) SCOPED_CALL(test_ints_resolve_with_zeros_, (__VA_ARGS__))
C4_NO_INLINE
void test_ints_emit_with_zeros_(ievt::TestBuffers const& buf,
                                std::string const& expected_yaml,
                                std::string const& expected_json)
{
    std::vector<ievt::evt_bits> evts;
    ievt::evt_size maxzeros = 25;
    evts.reserve((size_t)(buf.evts.len * maxzeros));// NOLINT
    std::string actual_yaml;
    std::string actual_json;
    ievt::TestBuffers with_zeros;
    for(ievt::evt_size nz = 1; nz < maxzeros; nz += 5)
    {
        RYML_TRACE_FMT("nz={}", nz);
        with_zeros.interpolate_zeros(buf, nz, &evts);
        // test the emitted yaml/json
        with_zeros.emitrs_yaml(&actual_yaml);
        EXPECT_EQ(expected_yaml, actual_yaml);
        if(!expected_json.empty())
        {
            with_zeros.emitrs_json(&actual_json);
            EXPECT_EQ(expected_json, actual_json);
        }
        if(testing::Test::HasFailure())
        {
            with_zeros.print();
            return;
        }
    }
}


#define test_ints_resolve(...) SCOPED_CALL(test_ints_resolve_, (__VA_ARGS__))
C4_NO_INLINE
void test_ints_resolve_(std::string & src,
                        std::string const& emitted_yaml,
                        std::string const& emitted_json,
                        std::string const& resolved_yaml,
                        std::string const& resolved_json,
                        cspan<ievt::evt_bits> evts_expected={},
                        cspan<ievt::evt_bits> evts_resolved={},
                        cspan<ievt::evt_size> pos_seq={},
                        cspan<ievt::evt_size> pos_seq_resolved={},
                        bool expect_resolve_error=false)
{
    SCOPED_TRACE("test_ints_resolve_");
    using namespace ievt;
    TestBuffers actual;
    parse_ints(to_substr(src), &actual);
    {
        SCOPED_TRACE("unresolved");
        bool exp = !evts_expected.empty();
        if(pos_seq.empty())
        {
            if(exp)
                SCOPED_CALL(verify_visit_seq, (evts_expected));
            SCOPED_CALL(verify_visit_seq, (actual.evts));
        }
        else
        {
            if(exp)
                SCOPED_CALL(verify_visit_seq, (evts_expected, pos_seq));
            SCOPED_CALL(verify_visit_seq, (actual.evts, pos_seq));
        }
        TestBuffers expected;
        if(exp)
        {
            expected = mkevts(actual, evts_expected);
            SCOPED_CALL(expected.test_invariants, ());
        }
        SCOPED_CALL(actual.test_invariants, ());
        if(exp)
            SCOPED_CALL(actual.test_compare, (expected));
        if(testing::Test::HasFailure())
        {
            printf("--------------\nexpected:\n");
            expected.print();
            printf("--------------\nactual:\n");
            actual.print();
            return;
        }
        {
            SCOPED_TRACE("yaml");
            std::string expect_emitted = exp ? expected.emitrs_yaml<std::string>() : "";
            std::string actual_emitted = actual.emitrs_yaml<std::string>();
            EXPECT_EQ(emitted_yaml, actual_emitted);
            if(exp)
            {
                EXPECT_EQ(expect_emitted, actual_emitted);
            }
            if(testing::Test::HasFailure())
            {
                printf("--------------\nactual:");
                actual.print();
                printf("--------------\nactual emitted:");
                printf("%.*s\n", (int)actual_emitted.size(), actual_emitted.data());
                printf("--------------\nemitted:");
                printf("%.*s\n", (int)emitted_yaml.size(), emitted_yaml.data());
                return;
            }
        }
        if(!emitted_json.empty())
        {
            SCOPED_TRACE("json");
            std::string expect_emitted = exp ? expected.emitrs_json<std::string>() : "";
            std::string actual_emitted = actual.emitrs_json<std::string>();
            EXPECT_EQ(emitted_json, actual_emitted);
            if(exp)
            {
                EXPECT_EQ(expect_emitted, actual_emitted);
            }
            if(testing::Test::HasFailure())
            {
                printf("--------------\nactual:");
                actual.print();
                printf("--------------\nactual emitted:");
                printf("%.*s\n", (int)actual_emitted.size(), actual_emitted.data());
                printf("--------------\nemitted:");
                printf("%.*s\n", (int)emitted_yaml.size(), emitted_yaml.data());
                return;
            }
        }
        test_ints_emit_with_zeros_(actual, emitted_yaml, emitted_json);
    }
    if(expect_resolve_error)
    {
        RYML_EXPECT_ERROR(check_error_basic([&]{
            actual.resolve_resize();
        }));
    }
    else
    {
        SCOPED_TRACE("resolved");
        bool exp = !evts_resolved.empty();
        if(exp)
        {
            if(pos_seq_resolved.empty())
                SCOPED_CALL(verify_visit_seq, (evts_resolved));
            else
                SCOPED_CALL(verify_visit_seq, (evts_resolved, pos_seq_resolved));
        }
        TestBuffers expected;
        if(exp)
            expected = mkevts(actual, evts_resolved);
        RYML_EXPECT_ERROR(check_success([&]{
            actual.resolve_resize();
        }));
        if(exp)
            SCOPED_CALL(expected.test_invariants, ());
        SCOPED_CALL(actual.test_invariants, ());
        if(exp)
            actual.test_compare(expected);
        if(testing::Test::HasFailure())
        {
            if(exp)
            {
                printf("--------------\nexpected:\n");
                expected.print();
            }
            printf("--------------\nactual:\n");
            actual.print();
            return;
        }
        {
            SCOPED_TRACE("yaml");
            std::string expect_resolved_emitted = exp ? expected.emitrs_yaml<std::string>() : "";
            std::string actual_resolved_emitted = actual.emitrs_yaml<std::string>();
            EXPECT_EQ(resolved_yaml, actual_resolved_emitted);
            if(exp)
            {
                EXPECT_EQ(expect_resolved_emitted, actual_resolved_emitted);
            }
        }
        if(!resolved_json.empty())
        {
            SCOPED_TRACE("json");
            std::string expect_resolved_emitted = exp ? expected.emitrs_json<std::string>() : "";
            std::string actual_resolved_emitted = actual.emitrs_json<std::string>();
            EXPECT_EQ(resolved_json, actual_resolved_emitted);
            if(exp)
            {
                EXPECT_EQ(expect_resolved_emitted, actual_resolved_emitted);
            }
        }
        test_ints_emit_with_zeros_(actual, resolved_yaml, resolved_json);
        if(testing::Test::HasFailure())
        {
            actual.print();
        }
    }
}

C4_NO_INLINE
void test_ints_resolve_(std::string & src,
                        std::string const& emitted_yaml,
                        std::string const& emitted_json,
                        cspan<ievt::evt_bits> evts_expected,
                        cspan<ievt::evt_size> pos_seq={})
{
    test_ints_resolve(src,
                      emitted_yaml,
                      emitted_json,
                      {},
                      {},
                      evts_expected,
                      {},
                      pos_seq,
                      {},
                      /*expect_resolve_error*/true);
}

#if 0
C4_NO_INLINE
void test_ints_resolve_(std::string & src,
                        std::string const& emitted_yaml,
                        std::string const& resolved_yaml)
{
    test_ints_resolve(src,
                      emitted_yaml,
                      "",
                      resolved_yaml,
                      "",
                      {},
                      {},
                      {},
                      {},
                      /*expect_resolve_error*/false);
}
#endif

} // namespace


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

TEST(ints_resolve, empty)
{
    ievt::TestBuffers ints;
    ASSERT_EQ(ints.evts.ptr, nullptr);
    ASSERT_EQ(ints.evts.len, 0);
    ints.resolve_resize();
    ASSERT_EQ(ints.evts.ptr, nullptr);
    ASSERT_EQ(ints.evts.len, 0);
}


//-----------------------------------------------------------------------------

TEST(ints_resolve, err_overlap)
{
    using namespace ievt;
    txtbuf src = ""
        "foo: bar\n"
        "";
    ievt::TestBuffers ints;
    parse_ints(src, &ints);
    RYML_EXPECT_ERROR(check_error_basic([&]{
        ReferenceResolver res(get_callbacks());
        res.resolve_noresize(ints, ints.evts); // input output overlap should cause err
    }));
}

TEST(ints_resolve, err_invalid_len)
{
    using namespace ievt;
    txtbuf src = ""
        "foo: bar\n"
        "";
    ievt::TestBuffers ints;
    parse_ints(src, &ints);
    RYML_EXPECT_ERROR(check_error_basic([&]{
        ReferenceResolver res(get_callbacks());
        ints.evts.len = 2 * ints.evts.cap;
        ASSERT_GT(ints.evts.len, ints.evts.cap);
        ievt::evtbuf out = {};
        res.resolve_resize(ints, &out); // bad len should cause err
    }));
}

TEST(ints_resolve, 0_err_missing_anchor)
{
    using namespace ievt;
    std::string src = ""
        "*anchor\n"
        "";
    std::string json = ""
        "\"anchor\""
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|ALIA, 1,6, /*anchor*/
        /*[3][5]*/   EDOC|PEX2,
        /*[4][6]*/ ESTR,
    };
    test_ints_resolve(src, src, json, evts_expected);
}

TEST(ints_resolve, resize_keymaps)
{
    // nest merges enough to cause a keymap resize
    using namespace ievt;
    std::string src = ""
        "map: &m\n"
        "  a: 0\n"
        "  b: 1\n"
        "  c: d\n"
        "0:\n"
        "  a: a0\n"
        "  <<: *m\n"
        "  1:\n"
        "    a: a1\n"
        "    <<: *m\n"
        "    2:\n"
        "      a: a2\n"
        "      <<: *m\n"
        "      3:\n"
        "        a: a3\n"
        "        <<: *m\n"
        "        4:\n"
        "          a: a4\n"
        "          <<: *m\n"
        "          5:\n"
        "            a: a5\n"
        "            <<: *m\n"
        "            5:\n"
        "              a: a6\n"
        "              <<: *m\n"
        "";
    std::string resolved = ""
        "map:\n"
        "  a: 0\n"
        "  b: 1\n"
        "  c: d\n"
        "0:\n"
        "  a: a0\n"
        "  b: 1\n"
        "  c: d\n"
        "  1:\n"
        "    a: a1\n"
        "    b: 1\n"
        "    c: d\n"
        "    2:\n"
        "      a: a2\n"
        "      b: 1\n"
        "      c: d\n"
        "      3:\n"
        "        a: a3\n"
        "        b: 1\n"
        "        c: d\n"
        "        4:\n"
        "          a: a4\n"
        "          b: 1\n"
        "          c: d\n"
        "          5:\n"
        "            a: a5\n"
        "            b: 1\n"
        "            c: d\n"
        "            5:\n"
        "              a: a6\n"
        "              b: 1\n"
        "              c: d\n"
        "";
    test_ints_resolve_(src, src, "", resolved, "");
}

TEST(ints_resolve, 0_billion_laughs)
{
    using namespace ievt;
    std::string src = ""
        "l0: &l0 [x,x]\n"
        "l1: &l1 [*l0,*l0]\n"
        "l2: &l2 [*l1,*l1]\n"
        "";
    std::string resolved = ""
        "l0: [x,x]\n"
        "l1: [[x,x],[x,x]]\n"
        "l2: [[[x,x],[x,x]],[[x,x],[x,x]]]\n"
        "";
    std::string json = ""
        "{\n"
        "  \"l0\": [\"x\",\"x\"],\n"
        "  \"l1\": [\"*l0\",\"*l0\"],\n"
        "  \"l2\": [\"*l1\",\"*l1\"]\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"l0\": [\"x\",\"x\"],\n"
        "  \"l1\": [[\"x\",\"x\"],[\"x\",\"x\"]],\n"
        "  \"l2\": [[[\"x\",\"x\"],[\"x\",\"x\"]],[[\"x\",\"x\"],[\"x\",\"x\"]]]\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,2, /*l0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 5,2, /*l0*/
        /*[5][9]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[6][10]*/         VAL_|SCLR|PLAI, 9,1, /*x*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 11,1, /*x*/
        /*[8][16]*/       ESEQ|PEX2,
        /*[9][17]*/       KEY_|SCLR|PLAI, 14,2, /*l1*/
        /*[10][20]*/       VAL_|ANCH|PEX2, 19,2, /*l1*/
        /*[11][23]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[12][24]*/         VAL_|ALIA, 24,2, /*l0*/
        /*[13][27]*/         VAL_|ALIA|PEX2, 28,2, /*l0*/
        /*[14][30]*/       ESEQ|PEX2,
        /*[15][31]*/       KEY_|SCLR|PLAI, 32,2, /*l2*/
        /*[16][34]*/       VAL_|ANCH|PEX2, 37,2, /*l2*/
        /*[17][37]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[18][38]*/         VAL_|ALIA, 42,2, /*l1*/
        /*[19][41]*/         VAL_|ALIA|PEX2, 46,2, /*l1*/
        /*[20][44]*/       ESEQ|PEX2,
        /*[21][45]*/     EMAP,
        /*[22][46]*/   EDOC,
        /*[23][47]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,2,/*l0*/
        /*[4][6]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[5][7]*/         VAL_|SCLR|PLAI, 9,1,/*x*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/
        /*[7][13]*/       ESEQ|PEX2,
        /*[8][14]*/       KEY_|SCLR|PLAI, 14,2,/*l1*/
        /*[9][17]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[10][18]*/         VAL_|BSEQ|FLOW|FSL_,
        /*[11][19]*/           RREF,7,13,
        /*[12][22]*/         ESEQ|PEX2,
        /*[13][23]*/         VAL_|BSEQ|FLOW|FSL_,
        /*[14][24]*/           RREF,7,13,
        /*[15][27]*/         ESEQ|PEX2,
        /*[16][28]*/       ESEQ,
        /*[17][29]*/       KEY_|SCLR|PLAI, 32,2,/*l2*/
        /*[18][32]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[19][33]*/         VAL_|BSEQ|FLOW|FSL_,
        /*[20][34]*/           RREF,18,28,
        /*[21][37]*/         ESEQ|PEX2,
        /*[22][38]*/         VAL_|BSEQ|FLOW|FSL_,
        /*[23][39]*/           RREF,18,28,
        /*[24][42]*/         ESEQ|PEX2,
        /*[25][43]*/       ESEQ,
        /*[26][44]*/     EMAP,
        /*[27][45]*/   EDOC,
        /*[28][46]*/ ESTR,
    };
    const evt_size pos[] = {
        0,1,2,3,6,9,10,13,16,17,20,23,24,27,30,31,34,37,38,41,44,45,46,47,
    };
    const evt_size pos_resolved[] = {
        0, 1, 2, 3, 6, 7, 10, 13, 14, 17, 18,
          //rref@19: RREF,7,13,
          7,10,
        22,23,
          //rref@24: RREF,7,13,
          7,10,
        27,28,29,32,33,
          //rref@34 RREF,18,28,
          18,
            7,10,//rref@19: RREF,7,13,
          22,23,
            7,10,//rref@24: RREF,7,13,
          27,
        37,38,
          //rref@39 RREF,18,28,
          18,
            7,10,//rref@19: RREF,7,13,
          22,23,
            7,10,//rref@24: RREF,7,13,
          27,
        42,43,44,45,46,
    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved, pos, pos_resolved);
}

TEST(ints_resolve, 1_to_scalar_seq_block)
{
    using namespace ievt;
    std::string src = "- &anc foo\n- *anc\n";
    std::string resolved = "- foo\n- foo\n";
    std::string json = "[\n  \"foo\",\n  \"*anc\"\n]\n";
    std::string resolved_json = "[\n  \"foo\",\n  \"foo\"\n]\n";
    const evt_bits evts_expected[] = {
        BSTR,
        BDOC,
        VAL_|BSEQ,
        VAL_|ANCH,            3, 3,
        VAL_|SCLR|PLAI|PEX2,  7, 3,
        VAL_|ALIA|PEX2,      14, 3,
        ESEQ|PEX2,
        EDOC,
        ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BSEQ,
        /*[3][3]*/       VAL_|SCLR|PLAI, 7,3,/*foo*/
        /*[4][6]*/       VAL_|SCLR|PLAI|PEX2, 7,3,/*foo*/
        /*[5][9]*/     ESEQ|PEX2,
        /*[6][10]*/   EDOC,
        /*[7][11]*/ ESTR,
    };
    const evt_size pos[] = {0,1,2,3,6,9,12,13,14};
    const evt_size pos_resolved[] = {0,1,2,3,6,9,10,11};
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved, pos, pos_resolved);
}

TEST(ints_resolve, 1_to_scalar_seq_flow_ml)
{
    using namespace ievt;
    std::string src = "[\n  &anc foo,\n  *anc\n]\n";
    std::string resolved = "[\n  foo,\n  foo\n]\n";
    std::string json = "[\n  \"foo\",\n  \"*anc\"\n]\n";
    std::string resolved_json = "[\n  \"foo\",\n  \"foo\"\n]\n";
    const evt_bits evts_expected[] = {
        /*0*/BSTR,
        /*1*/BDOC,
        /*2*/VAL_|BSEQ|FLOW|FML1,
        /*3*/VAL_|ANCH,            5, 3,
        /*6*/VAL_|SCLR|PLAI|PEX2,  9, 3,
        /*9*/VAL_|ALIA|PEX2,      17, 3,
        /*12*/ESEQ|PEX2,
        /*13*/EDOC,
        /*14*/ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BSEQ|FLOW|FML1,
        /*[3][3]*/       VAL_|SCLR|PLAI, 9,3,/*foo*/
        /*[4][6]*/       VAL_|SCLR|PLAI|PEX2, 9,3,/*foo*/
        /*[5][9]*/     ESEQ|PEX2,
        /*[6][10]*/   EDOC,
        /*[7][11]*/ ESTR,
    };
    const evt_size pos[] = {0,1,2,3,6,9,12,13,14};
    const evt_size pos_resolved[] = {0,1,2,3,6,9,10,11};
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved, pos, pos_resolved);
}

TEST(ints_resolve, 1_to_scalar_seq_flow_sl)
{
    using namespace ievt;
    std::string src = "[&anc foo,*anc]";
    std::string resolved = "[foo,foo]";
    std::string json = "[\"foo\",\"*anc\"]";
    std::string resolved_json = "[\"foo\",\"foo\"]";
    const evt_bits evts_expected[] = {
        BSTR,
        BDOC,
        VAL_|BSEQ|FLOW|FSL_,
        VAL_|ANCH,            2, 3,
        VAL_|SCLR|PLAI|PEX2,  6, 3,
        VAL_|ALIA|PEX2,      11, 3,
        ESEQ|PEX2,
        EDOC,
        ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BSEQ|FLOW|FSL_,
        /*[3][3]*/       VAL_|SCLR|PLAI, 6,3,/*foo*/
        /*[4][6]*/       VAL_|SCLR|PLAI|PEX2, 6,3,/*foo*/
        /*[5][9]*/     ESEQ|PEX2,
        /*[6][10]*/   EDOC,
        /*[7][11]*/ ESTR,
    };
    const evt_size pos[] = {0,1,2,3,6,9,12,13,14};
    const evt_size pos_resolved[] = {0,1,2,3,6,9,10,11};
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved, pos, pos_resolved);
}

TEST(ints_resolve, 2_to_container_seq_blck)
{
    using namespace ievt;
    std::string src = "- &foo [0,1,2,3]\n- *foo\n";
    std::string resolved = "- [0,1,2,3]\n- [0,1,2,3]\n";
    std::string json = "[\n  [0,1,2,3],\n  \"*foo\"\n]\n";
    std::string resolved_json = "[\n  [0,1,2,3],\n  [0,1,2,3]\n]\n";
    const evt_bits evts_expected[] = {
        /* 0*/BSTR,
        /* 1*/BDOC,
        /* 2*/VAL_|BSEQ,
        /* 3*/VAL_|ANCH,            3, 3,
        /* 6*/VAL_|BSEQ|FLOW|FSL_|PEX2,
        /* 7*/VAL_|SCLR|PLAI,       8, 1,
        /*10*/VAL_|SCLR|PLAI|PEX2, 10, 1,
        /*13*/VAL_|SCLR|PLAI|PEX2, 12, 1,
        /*16*/VAL_|SCLR|PLAI|PEX2, 14, 1,
        /*19*/ESEQ|PEX2,
        /*20*/VAL_|ALIA,           20, 3,
        /*23*/ESEQ|PEX2,
        /*24*/EDOC,
        /*25*/ESTR,
    };
    const evt_size pos[] = {0,1,2,3,6,7,10,13,16,19,20,23,24,25};
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BSEQ,
        /*[3][3]*/       VAL_|BSEQ|FLOW|FSL_,
        /*[4][4]*/         VAL_|SCLR|PLAI, 8,1,/*0*/
        /*[5][7]*/         VAL_|SCLR|PLAI|PEX2, 10,1,/*1*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 12,1,/*2*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 14,1,/*3*/
        /*[8][16]*/       ESEQ|PEX2,
        /*[9][17]*/       VAL_|BSEQ|FLOW|FSL_,
        /*[10][18]*/         RREF,4,16,
        /*[11][21]*/       ESEQ|PEX2,
        /*[12][22]*/     ESEQ,
        /*[13][23]*/   EDOC,
        /*[14][24]*/ ESTR,
    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved, pos);
}

TEST(ints_resolve, 2_to_container_seq_flow_ml)
{
    using namespace ievt;
    std::string src = "[\n&foo [0,1,2,3],\n *foo\n]\n";
    std::string emitted = "[\n  &foo [0,1,2,3],\n  *foo\n]\n";
    std::string resolved = "[\n  [0,1,2,3],\n  [0,1,2,3]\n]\n";
    std::string json = "[\n  [0,1,2,3],\n  \"*foo\"\n]\n";
    const evt_bits evts_expected[] = {
        /* 0*/BSTR,
        /* 1*/BDOC,
        /* 2*/VAL_|BSEQ|FLOW|FML1,
        /* 3*/VAL_|ANCH,            3, 3,
        /* 6*/VAL_|BSEQ|FLOW|FSL_|PEX2,
        /* 7*/VAL_|SCLR|PLAI,       8, 1,
        /*10*/VAL_|SCLR|PLAI|PEX2, 10, 1,
        /*13*/VAL_|SCLR|PLAI|PEX2, 12, 1,
        /*16*/VAL_|SCLR|PLAI|PEX2, 14, 1,
        /*19*/ESEQ|PEX2,
        /*20*/VAL_|ALIA,           20, 3,
        /*23*/ESEQ|PEX2,
        /*24*/EDOC,
        /*25*/ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BSEQ|FLOW|FML1,
        /*[3][3]*/       VAL_|BSEQ|FLOW|FSL_,
        /*[4][4]*/         VAL_|SCLR|PLAI, 8,1,/*0*/
        /*[5][7]*/         VAL_|SCLR|PLAI|PEX2, 10,1,/*1*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 12,1,/*2*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 14,1,/*3*/
        /*[8][16]*/       ESEQ|PEX2,
        /*[9][17]*/       VAL_|BSEQ|FLOW|FSL_,
        /*[10][18]*/         RREF,4,16,
        /*[11][21]*/       ESEQ|PEX2,
        /*[12][22]*/     ESEQ,
        /*[13][23]*/   EDOC,
        /*[14][24]*/ ESTR,
    };
    const evt_size pos[] = {0,1,2,3,6,7,10,13,16,19,20,23,24,25};
    test_ints_resolve(src, emitted, json, resolved, resolved, evts_expected, evts_resolved, pos);
}

TEST(ints_resolve, 2_to_container_seq_flow_sl)
{
    using namespace ievt;
    std::string src = "[ &foo [0,1,2,3],  *foo ]";
    std::string emitted = "[&foo [0,1,2,3],*foo]";
    std::string resolved = "[[0,1,2,3],[0,1,2,3]]";
    std::string json = "[[0,1,2,3],\"*foo\"]";
    const evt_bits evts_expected[] = {
        /* 0*/BSTR,
        /* 1*/BDOC,
        /* 2*/VAL_|BSEQ|FLOW|FSL_,
        /* 3*/VAL_|ANCH,            3, 3,
        /* 6*/VAL_|BSEQ|FLOW|FSL_|PEX2,
        /* 7*/VAL_|SCLR|PLAI,       8, 1,
        /*10*/VAL_|SCLR|PLAI|PEX2, 10, 1,
        /*13*/VAL_|SCLR|PLAI|PEX2, 12, 1,
        /*16*/VAL_|SCLR|PLAI|PEX2, 14, 1,
        /*19*/ESEQ|PEX2,
        /*20*/VAL_|ALIA,           20, 3,
        /*23*/ESEQ|PEX2,
        /*24*/EDOC,
        /*25*/ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BSEQ|FLOW|FSL_,
        /*[3][3]*/       VAL_|BSEQ|FLOW|FSL_,
        /*[4][4]*/         VAL_|SCLR|PLAI, 8,1,/*0*/
        /*[5][7]*/         VAL_|SCLR|PLAI|PEX2, 10,1,/*1*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 12,1,/*2*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 14,1,/*3*/
        /*[8][16]*/       ESEQ|PEX2,
        /*[9][17]*/       VAL_|BSEQ|FLOW|FSL_,
        /*[10][18]*/         RREF,4,16,
        /*[11][21]*/       ESEQ|PEX2,
        /*[12][22]*/     ESEQ,
        /*[13][23]*/   EDOC,
        /*[14][24]*/ ESTR,
    };
    const evt_size pos[] = {0,1,2,3,6,7,10,13,16,19,20,23,24,25};
    test_ints_resolve(src, emitted, json, resolved, resolved, evts_expected, evts_resolved, pos);
}


TEST(ints_resolve, 3_key_vs_seq)
{
    using namespace ievt;
    std::string src = ""
        "&keyscalar key: &valscalar val\n"
        "&keyseq [a, b]: &valseq [c, d]\n"
        "&keymap {e: f}: &valmap {g: h}\n"
        "*valscalar : *keyscalar\n"
        "*valseq : *keyseq\n"
        "*valmap : *keymap\n"
        "";
    std::string emitted = ""
        "&keyscalar key: &valscalar val\n"
        "? &keyseq [a,b]\n"
        ": &valseq [c,d]\n"
        "? &keymap {e: f}\n"
        ": &valmap {g: h}\n"
        "*valscalar : *keyscalar\n"
        "*valseq : *keyseq\n"
        "*valmap : *keymap\n"
        "";
    std::string resolved = ""
        "key: val\n"
        "? [a,b]\n"
        ": [c,d]\n"
        "? {e: f}\n"
        ": {g: h}\n"
        "val: key\n"
        "? [c,d]\n"
        ": [a,b]\n"
        "? {g: h}\n"
        ": {e: f}\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|ANCH, 1,9,  /*keyscalar*/
        /*[4][6]*/       KEY_|SCLR|PLAI|PEX2, 11,3,  /*key*/
        /*[5][9]*/       VAL_|ANCH|PEX2, 17,9,  /*valscalar*/
        /*[6][12]*/       VAL_|SCLR|PLAI|PEX2, 27,3,  /*val*/
        /*[7][15]*/       KEY_|ANCH|PEX2, 32,6,  /*keyseq*/
        /*[8][18]*/       KEY_|BSEQ|FLOW|FSL_|PEX2,
        /*[9][19]*/         VAL_|SCLR|PLAI, 40,1,  /*a*/
        /*[10][22]*/         VAL_|SCLR|PLAI|PEX2, 43,1,  /*b*/
        /*[11][25]*/       ESEQ|PEX2,
        /*[12][26]*/       VAL_|ANCH, 48,6,  /*valseq*/
        /*[13][29]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[14][30]*/         VAL_|SCLR|PLAI, 56,1,  /*c*/
        /*[15][33]*/         VAL_|SCLR|PLAI|PEX2, 59,1,  /*d*/
        /*[16][36]*/       ESEQ|PEX2,
        /*[17][37]*/       KEY_|ANCH, 63,6,  /*keymap*/
        /*[18][40]*/       KEY_|BMAP|FLOW|FSL_|PEX2,
        /*[19][41]*/         KEY_|SCLR|PLAI, 71,1,  /*e*/
        /*[20][44]*/         VAL_|SCLR|PLAI|PEX2, 74,1,  /*f*/
        /*[21][47]*/       EMAP|PEX2,
        /*[22][48]*/       VAL_|ANCH, 79,6,  /*valmap*/
        /*[23][51]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[24][52]*/         KEY_|SCLR|PLAI, 87,1,  /*g*/
        /*[25][55]*/         VAL_|SCLR|PLAI|PEX2, 90,1,  /*h*/
        /*[26][58]*/       EMAP|PEX2,
        /*[27][59]*/       KEY_|ALIA, 94,9,  /*valscalar*/
        /*[28][62]*/       VAL_|ALIA|PEX2, 107,9,  /*keyscalar*/
        /*[29][65]*/       KEY_|ALIA|PEX2, 118,6,  /*valseq*/
        /*[30][68]*/       VAL_|ALIA|PEX2, 128,6,  /*keyseq*/
        /*[31][71]*/       KEY_|ALIA|PEX2, 136,6,  /*valmap*/
        /*[32][74]*/       VAL_|ALIA|PEX2, 146,6,  /*keymap*/
        /*[33][77]*/     EMAP|PEX2,
        /*[34][78]*/   EDOC,
        /*[35][79]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 11,3,/*key*/
        /*[4][6]*/       VAL_|SCLR|PLAI|PEX2, 27,3,/*val*/
        /*[5][9]*/       KEY_|BSEQ|FLOW|FSL_|PEX2,
        /*[6][10]*/         VAL_|SCLR|PLAI, 40,1,/*a*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 43,1,/*b*/
        /*[8][16]*/       ESEQ|PEX2,
        /*[9][17]*/       VAL_|BSEQ|FLOW|FSL_,
        /*[10][18]*/         VAL_|SCLR|PLAI, 56,1,/*c*/
        /*[11][21]*/         VAL_|SCLR|PLAI|PEX2, 59,1,/*d*/
        /*[12][24]*/       ESEQ|PEX2,
        /*[13][25]*/       KEY_|BMAP|FLOW|FSL_,
        /*[14][26]*/         KEY_|SCLR|PLAI, 71,1,/*e*/
        /*[15][29]*/         VAL_|SCLR|PLAI|PEX2, 74,1,/*f*/
        /*[16][32]*/       EMAP|PEX2,
        /*[17][33]*/       VAL_|BMAP|FLOW|FSL_,
        /*[18][34]*/         KEY_|SCLR|PLAI, 87,1,/*g*/
        /*[19][37]*/         VAL_|SCLR|PLAI|PEX2, 90,1,/*h*/
        /*[20][40]*/       EMAP|PEX2,
        /*[21][41]*/       KEY_|SCLR|PLAI, 27,3,/*val*/
        /*[22][44]*/       VAL_|SCLR|PLAI|PEX2, 11,3,/*key*/
        /*[23][47]*/       KEY_|BSEQ|FLOW|FSL_|PEX2,
        /*[24][48]*/         RREF,18,24,
        /*[25][51]*/       ESEQ|PEX2,
        /*[26][52]*/       VAL_|BSEQ|FLOW|FSL_,
        /*[27][53]*/         RREF,10,16,
        /*[28][56]*/       ESEQ|PEX2,
        /*[29][57]*/       KEY_|BMAP|FLOW|FSL_,
        /*[30][58]*/         RREF,34,40,
        /*[31][61]*/       EMAP|PEX2,
        /*[32][62]*/       VAL_|BMAP|FLOW|FSL_,
        /*[33][63]*/         RREF,26,32,
        /*[34][66]*/       EMAP|PEX2,
        /*[35][67]*/     EMAP,
        /*[36][68]*/   EDOC,
        /*[37][69]*/ ESTR,
    };
    test_ints_resolve(src, emitted, {}, resolved, {}, evts_expected, evts_resolved);
}

TEST(ints_resolve, 3_key_vs_seq_flow_ml)
{
    using namespace ievt;
    std::string src = ""
        "{\n"
        "  &keyscalar key: &valscalar val,\n"
        "  &keyseq [a, b]: &valseq [c, d],\n"
        "  &keymap {e: f}: &valmap {g: h},\n"
        "  *valscalar : *keyscalar,\n"
        "  *valseq : *keyseq,\n"
        "  *valmap : *keymap,\n"
        "}\n"
        "";
    std::string emitted = ""
        "{\n"
        "  &keyscalar key: &valscalar val,\n"
        "  ? &keyseq [a,b]: &valseq [c,d],\n"
        "  ? &keymap {e: f}: &valmap {g: h},\n"
        "  *valscalar : *keyscalar,\n"
        "  *valseq : *keyseq,\n"
        "  *valmap : *keymap\n"
        "}\n"
        "";
    std::string resolved = ""
        "{\n"
        "  key: val,\n"
        "  ? [a,b]: [c,d],\n"
        "  ? {e: f}: {g: h},\n"
        "  val: key,\n"
        "  ? [c,d]: [a,b],\n"
        "  ? {g: h}: {e: f}\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP|FLOW|FML1,
        /*[3][3]*/       KEY_|ANCH, 5,9, /*keyscalar*/
        /*[4][6]*/       KEY_|SCLR|PLAI|PEX2, 15,3, /*key*/
        /*[5][9]*/       VAL_|ANCH|PEX2, 21,9, /*valscalar*/
        /*[6][12]*/       VAL_|SCLR|PLAI|PEX2, 31,3, /*val*/
        /*[7][15]*/       KEY_|ANCH|PEX2, 39,6, /*keyseq*/
        /*[8][18]*/       KEY_|BSEQ|FLOW|FSL_|PEX2,
        /*[9][19]*/         VAL_|SCLR|PLAI, 47,1, /*a*/
        /*[10][22]*/         VAL_|SCLR|PLAI|PEX2, 50,1, /*b*/
        /*[11][25]*/       ESEQ|PEX2,
        /*[12][26]*/       VAL_|ANCH, 55,6, /*valseq*/
        /*[13][29]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[14][30]*/         VAL_|SCLR|PLAI, 63,1, /*c*/
        /*[15][33]*/         VAL_|SCLR|PLAI|PEX2, 66,1, /*d*/
        /*[16][36]*/       ESEQ|PEX2,
        /*[17][37]*/       KEY_|ANCH, 73,6, /*keymap*/
        /*[18][40]*/       KEY_|BMAP|FLOW|FSL_|PEX2,
        /*[19][41]*/         KEY_|SCLR|PLAI, 81,1, /*e*/
        /*[20][44]*/         VAL_|SCLR|PLAI|PEX2, 84,1, /*f*/
        /*[21][47]*/       EMAP|PEX2,
        /*[22][48]*/       VAL_|ANCH, 89,6, /*valmap*/
        /*[23][51]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[24][52]*/         KEY_|SCLR|PLAI, 97,1, /*g*/
        /*[25][55]*/         VAL_|SCLR|PLAI|PEX2, 100,1, /*h*/
        /*[26][58]*/       EMAP|PEX2,
        /*[27][59]*/       KEY_|ALIA, 107,9, /*valscalar*/
        /*[28][62]*/       VAL_|ALIA|PEX2, 120,9, /*keyscalar*/
        /*[29][65]*/       KEY_|ALIA|PEX2, 134,6, /*valseq*/
        /*[30][68]*/       VAL_|ALIA|PEX2, 144,6, /*keyseq*/
        /*[31][71]*/       KEY_|ALIA|PEX2, 155,6, /*valmap*/
        /*[32][74]*/       VAL_|ALIA|PEX2, 165,6, /*keymap*/
        /*[33][77]*/     EMAP|PEX2,
        /*[34][78]*/   EDOC,
        /*[35][79]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP|FLOW|FML1,
        /*[3][3]*/       KEY_|SCLR|PLAI, 15,3,/*key*/
        /*[4][6]*/       VAL_|SCLR|PLAI|PEX2, 31,3,/*val*/
        /*[5][9]*/       KEY_|BSEQ|FLOW|FSL_|PEX2,
        /*[6][10]*/         VAL_|SCLR|PLAI, 47,1,/*a*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 50,1,/*b*/
        /*[8][16]*/       ESEQ|PEX2,
        /*[9][17]*/       VAL_|BSEQ|FLOW|FSL_,
        /*[10][18]*/         VAL_|SCLR|PLAI, 63,1,/*c*/
        /*[11][21]*/         VAL_|SCLR|PLAI|PEX2, 66,1,/*d*/
        /*[12][24]*/       ESEQ|PEX2,
        /*[13][25]*/       KEY_|BMAP|FLOW|FSL_,
        /*[14][26]*/         KEY_|SCLR|PLAI, 81,1,/*e*/
        /*[15][29]*/         VAL_|SCLR|PLAI|PEX2, 84,1,/*f*/
        /*[16][32]*/       EMAP|PEX2,
        /*[17][33]*/       VAL_|BMAP|FLOW|FSL_,
        /*[18][34]*/         KEY_|SCLR|PLAI, 97,1,/*g*/
        /*[19][37]*/         VAL_|SCLR|PLAI|PEX2, 100,1,/*h*/
        /*[20][40]*/       EMAP|PEX2,
        /*[21][41]*/       KEY_|SCLR|PLAI, 31,3,/*val*/
        /*[22][44]*/       VAL_|SCLR|PLAI|PEX2, 15,3,/*key*/
        /*[23][47]*/       KEY_|BSEQ|FLOW|FSL_|PEX2,
        /*[24][48]*/         RREF,18,24,
        /*[25][51]*/       ESEQ|PEX2,
        /*[26][52]*/       VAL_|BSEQ|FLOW|FSL_,
        /*[27][53]*/         RREF,10,16,
        /*[28][56]*/       ESEQ|PEX2,
        /*[29][57]*/       KEY_|BMAP|FLOW|FSL_,
        /*[30][58]*/         RREF,34,40,
        /*[31][61]*/       EMAP|PEX2,
        /*[32][62]*/       VAL_|BMAP|FLOW|FSL_,
        /*[33][63]*/         RREF,26,32,
        /*[34][66]*/       EMAP|PEX2,
        /*[35][67]*/     EMAP,
        /*[36][68]*/   EDOC,
        /*[37][69]*/ ESTR,
    };
    test_ints_resolve(src, emitted, {}, resolved, {}, evts_expected, evts_resolved);
}

TEST(ints_resolve, 3_key_vs_seq_flow_sl)
{
    using namespace ievt;
    std::string src = ""
        "{ "
        "  &keyscalar key: &valscalar val, "
        "  &keyseq [a, b]: &valseq [c, d], "
        "  &keymap {e: f}: &valmap {g: h}, "
        "  *valscalar : *keyscalar, "
        "  *valseq : *keyseq, "
        "  *valmap : *keymap, "
        "}\n"
        "";
    std::string emitted = ""
        "{"
        "&keyscalar key: &valscalar val,"
        "? &keyseq [a,b]: &valseq [c,d],"
        "? &keymap {e: f}: &valmap {g: h},"
        "*valscalar : *keyscalar,"
        "*valseq : *keyseq,"
        "*valmap : *keymap"
        "}"
        "";
    std::string resolved = ""
        "{"
        "key: val,"
        "? [a,b]: [c,d],"
        "? {e: f}: {g: h},"
        "val: key,"
        "? [c,d]: [a,b],"
        "? {g: h}: {e: f}"
        "}"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP|FLOW|FSL_,
        /*[3][3]*/       KEY_|ANCH, 5,9, /*keyscalar*/
        /*[4][6]*/       KEY_|SCLR|PLAI|PEX2, 15,3, /*key*/
        /*[5][9]*/       VAL_|ANCH|PEX2, 21,9, /*valscalar*/
        /*[6][12]*/       VAL_|SCLR|PLAI|PEX2, 31,3, /*val*/
        /*[7][15]*/       KEY_|ANCH|PEX2, 39,6, /*keyseq*/
        /*[8][18]*/       KEY_|BSEQ|FLOW|FSL_|PEX2,
        /*[9][19]*/         VAL_|SCLR|PLAI, 47,1, /*a*/
        /*[10][22]*/         VAL_|SCLR|PLAI|PEX2, 50,1, /*b*/
        /*[11][25]*/       ESEQ|PEX2,
        /*[12][26]*/       VAL_|ANCH, 55,6, /*valseq*/
        /*[13][29]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[14][30]*/         VAL_|SCLR|PLAI, 63,1, /*c*/
        /*[15][33]*/         VAL_|SCLR|PLAI|PEX2, 66,1, /*d*/
        /*[16][36]*/       ESEQ|PEX2,
        /*[17][37]*/       KEY_|ANCH, 73,6, /*keymap*/
        /*[18][40]*/       KEY_|BMAP|FLOW|FSL_|PEX2,
        /*[19][41]*/         KEY_|SCLR|PLAI, 81,1, /*e*/
        /*[20][44]*/         VAL_|SCLR|PLAI|PEX2, 84,1, /*f*/
        /*[21][47]*/       EMAP|PEX2,
        /*[22][48]*/       VAL_|ANCH, 89,6, /*valmap*/
        /*[23][51]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[24][52]*/         KEY_|SCLR|PLAI, 97,1, /*g*/
        /*[25][55]*/         VAL_|SCLR|PLAI|PEX2, 100,1, /*h*/
        /*[26][58]*/       EMAP|PEX2,
        /*[27][59]*/       KEY_|ALIA, 107,9, /*valscalar*/
        /*[28][62]*/       VAL_|ALIA|PEX2, 120,9, /*keyscalar*/
        /*[29][65]*/       KEY_|ALIA|PEX2, 134,6, /*valseq*/
        /*[30][68]*/       VAL_|ALIA|PEX2, 144,6, /*keyseq*/
        /*[31][71]*/       KEY_|ALIA|PEX2, 155,6, /*valmap*/
        /*[32][74]*/       VAL_|ALIA|PEX2, 165,6, /*keymap*/
        /*[33][77]*/     EMAP|PEX2,
        /*[34][78]*/   EDOC,
        /*[35][79]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP|FLOW|FSL_,
        /*[3][3]*/       KEY_|SCLR|PLAI, 15,3,/*key*/
        /*[4][6]*/       VAL_|SCLR|PLAI|PEX2, 31,3,/*val*/
        /*[5][9]*/       KEY_|BSEQ|FLOW|FSL_|PEX2,
        /*[6][10]*/         VAL_|SCLR|PLAI, 47,1,/*a*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 50,1,/*b*/
        /*[8][16]*/       ESEQ|PEX2,
        /*[9][17]*/       VAL_|BSEQ|FLOW|FSL_,
        /*[10][18]*/         VAL_|SCLR|PLAI, 63,1,/*c*/
        /*[11][21]*/         VAL_|SCLR|PLAI|PEX2, 66,1,/*d*/
        /*[12][24]*/       ESEQ|PEX2,
        /*[13][25]*/       KEY_|BMAP|FLOW|FSL_,
        /*[14][26]*/         KEY_|SCLR|PLAI, 81,1,/*e*/
        /*[15][29]*/         VAL_|SCLR|PLAI|PEX2, 84,1,/*f*/
        /*[16][32]*/       EMAP|PEX2,
        /*[17][33]*/       VAL_|BMAP|FLOW|FSL_,
        /*[18][34]*/         KEY_|SCLR|PLAI, 97,1,/*g*/
        /*[19][37]*/         VAL_|SCLR|PLAI|PEX2, 100,1,/*h*/
        /*[20][40]*/       EMAP|PEX2,
        /*[21][41]*/       KEY_|SCLR|PLAI, 31,3,/*val*/
        /*[22][44]*/       VAL_|SCLR|PLAI|PEX2, 15,3,/*key*/
        /*[23][47]*/       KEY_|BSEQ|FLOW|FSL_|PEX2,
        /*[24][48]*/         RREF,18,24,
        /*[25][51]*/       ESEQ|PEX2,
        /*[26][52]*/       VAL_|BSEQ|FLOW|FSL_,
        /*[27][53]*/         RREF,10,16,
        /*[28][56]*/       ESEQ|PEX2,
        /*[29][57]*/       KEY_|BMAP|FLOW|FSL_,
        /*[30][58]*/         RREF,34,40,
        /*[31][61]*/       EMAP|PEX2,
        /*[32][62]*/       VAL_|BMAP|FLOW|FSL_,
        /*[33][63]*/         RREF,26,32,
        /*[34][66]*/       EMAP|PEX2,
        /*[35][67]*/     EMAP,
        /*[36][68]*/   EDOC,
        /*[37][69]*/ ESTR,
    };
    test_ints_resolve(src, emitted, {}, resolved, {}, evts_expected, evts_resolved);
}


//-----------------------------------------------------------------------------


TEST(ints_resolve, 4_inherit_block)
{
    using namespace ievt;
    std::string src = ""
        "map0: &map0\n"
        "  key0: val0\n"
        "  key1: val1\n"
        "inherit:\n"
        "  <<: *map0\n"
        "";
    std::string resolved = ""
        "map0:\n"
        "  key0: val0\n"
        "  key1: val1\n"
        "inherit:\n"
        "  key0: val0\n"
        "  key1: val1\n"
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": \"val0\",\n"
        "    \"key1\": \"val1\"\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"<<\": \"*map0\"\n"
        "  }\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": \"val0\",\n"
        "    \"key1\": \"val1\"\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"key0\": \"val0\",\n"
        "    \"key1\": \"val1\"\n"
        "  }\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4, /*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 7,4, /*map0*/
        /*[5][9]*/       VAL_|BMAP|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 14,4, /*key0*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 20,4, /*val0*/
        /*[8][16]*/         KEY_|SCLR|PLAI|PEX2, 27,4, /*key1*/
        /*[9][19]*/         VAL_|SCLR|PLAI|PEX2, 33,4, /*val1*/
        /*[10][22]*/       EMAP|PEX2,
        /*[11][23]*/       KEY_|SCLR|PLAI, 38,7, /*inherit*/
        /*[12][26]*/       VAL_|BMAP|PEX2,
        /*[13][27]*/         KEY_|SCLR|PLAI, 49,2, /*<<*/
        /*[14][30]*/         VAL_|ALIA|PEX2, 54,4, /*map0*/
        /*[15][33]*/       EMAP|PEX2,
        /*[16][34]*/     EMAP,
        /*[17][35]*/   EDOC,
        /*[18][36]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 20,4,/*val0*/
        /*[7][13]*/         KEY_|SCLR|PLAI|PEX2, 27,4,/*key1*/
        /*[8][16]*/         VAL_|SCLR|PLAI|PEX2, 33,4,/*val1*/
        /*[9][19]*/       EMAP|PEX2,
        /*[10][20]*/       KEY_|SCLR|PLAI, 38,7,/*inherit*/
        /*[11][23]*/       VAL_|BMAP|PEX2,
        /*[12][24]*/         RREF,7,19,
        /*[13][27]*/       EMAP|PEX2,
        /*[14][28]*/     EMAP,
        /*[15][29]*/   EDOC,
        /*[16][30]*/ ESTR,
    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}

TEST(ints_resolve, 4_inherit_flow_ml)
{
    using namespace ievt;
    std::string src = ""
        "{\n"
        "  map0: &map0 {\n"
        "    key0: val0,\n"
        "    key1: val1\n"
        "  },\n"
        "  inherit: {\n"
        "    <<: *map0\n"
        "  }\n"
        "}\n"
        "";
    std::string resolved = ""
        "{\n"
        "  map0: {\n"
        "    key0: val0,\n"
        "    key1: val1\n"
        "  },\n"
        "  inherit: {\n"
        "    key0: val0,\n"
        "    key1: val1\n"
        "  }\n"
        "}\n"
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": \"val0\",\n"
        "    \"key1\": \"val1\"\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"<<\": \"*map0\"\n"
        "  }\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": \"val0\",\n"
        "    \"key1\": \"val1\"\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"key0\": \"val0\",\n"
        "    \"key1\": \"val1\"\n"
        "  }\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP|FLOW|FML1,
        /*[3][3]*/       KEY_|SCLR|PLAI, 4,4, /*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 11,4, /*map0*/
        /*[5][9]*/       VAL_|BMAP|FLOW|FML1|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 22,4, /*key0*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 28,4, /*val0*/
        /*[8][16]*/         KEY_|SCLR|PLAI|PEX2, 38,4, /*key1*/
        /*[9][19]*/         VAL_|SCLR|PLAI|PEX2, 44,4, /*val1*/
        /*[10][22]*/       EMAP|PEX2,
        /*[11][23]*/       KEY_|SCLR|PLAI, 56,7, /*inherit*/
        /*[12][26]*/       VAL_|BMAP|FLOW|FML1|PEX2,
        /*[13][27]*/         KEY_|SCLR|PLAI, 71,2, /*<<*/
        /*[14][30]*/         VAL_|ALIA|PEX2, 76,4, /*map0*/
        /*[15][33]*/       EMAP|PEX2,
        /*[16][34]*/     EMAP,
        /*[17][35]*/   EDOC,
        /*[18][36]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP|FLOW|FML1,
        /*[3][3]*/       KEY_|SCLR|PLAI, 4,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|FLOW|FML1|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 22,4,/*key0*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 28,4,/*val0*/
        /*[7][13]*/         KEY_|SCLR|PLAI|PEX2, 38,4,/*key1*/
        /*[8][16]*/         VAL_|SCLR|PLAI|PEX2, 44,4,/*val1*/
        /*[9][19]*/       EMAP|PEX2,
        /*[10][20]*/       KEY_|SCLR|PLAI, 56,7,/*inherit*/
        /*[11][23]*/       VAL_|BMAP|FLOW|FML1|PEX2,
        /*[12][24]*/         RREF,7,19,
        /*[13][27]*/       EMAP|PEX2,
        /*[14][28]*/     EMAP,
        /*[15][29]*/   EDOC,
        /*[16][30]*/ ESTR,
    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}

TEST(ints_resolve, 4_inherit_flow_sl)
{
    using namespace ievt;
    std::string src = ""
        "{ "
        "  map0: &map0 { "
        "    key0: val0, "
        "    key1: val1 "
        "  }, "
        "  inherit: { "
        "    <<: *map0 "
        "  } "
        "} "
        "";
    std::string emitted = ""
        "{map0: &map0 {key0: val0,key1: val1},inherit: {<<: *map0}}";
    std::string resolved = ""
        "{map0: {key0: val0,key1: val1},inherit: {key0: val0,key1: val1}}";
    std::string json = ""
        "{"
        "\"map0\": {"
        "\"key0\": \"val0\","
        "\"key1\": \"val1\""
        "},"
        "\"inherit\": {"
        "\"<<\": \"*map0\""
        "}"
        "}"
        "";
    std::string resolved_json = ""
        "{"
        "\"map0\": {"
        "\"key0\": \"val0\","
        "\"key1\": \"val1\""
        "},"
        "\"inherit\": {"
        "\"key0\": \"val0\","
        "\"key1\": \"val1\""
        "}"
        "}"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP|FLOW|FSL_,
        /*[3][3]*/       KEY_|SCLR|PLAI, 4,4, /*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 11,4, /*map0*/
        /*[5][9]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 22,4, /*key0*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 28,4, /*val0*/
        /*[8][16]*/         KEY_|SCLR|PLAI|PEX2, 38,4, /*key1*/
        /*[9][19]*/         VAL_|SCLR|PLAI|PEX2, 44,4, /*val1*/
        /*[10][22]*/       EMAP|PEX2,
        /*[11][23]*/       KEY_|SCLR|PLAI, 56,7, /*inherit*/
        /*[12][26]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[13][27]*/         KEY_|SCLR|PLAI, 71,2, /*<<*/
        /*[14][30]*/         VAL_|ALIA|PEX2, 76,4, /*map0*/
        /*[15][33]*/       EMAP|PEX2,
        /*[16][34]*/     EMAP,
        /*[17][35]*/   EDOC,
        /*[18][36]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP|FLOW|FSL_,
        /*[3][3]*/       KEY_|SCLR|PLAI, 4,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 22,4,/*key0*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 28,4,/*val0*/
        /*[7][13]*/         KEY_|SCLR|PLAI|PEX2, 38,4,/*key1*/
        /*[8][16]*/         VAL_|SCLR|PLAI|PEX2, 44,4,/*val1*/
        /*[9][19]*/       EMAP|PEX2,
        /*[10][20]*/       KEY_|SCLR|PLAI, 56,7,/*inherit*/
        /*[11][23]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[12][24]*/         RREF,7,19,
        /*[13][27]*/       EMAP|PEX2,
        /*[14][28]*/     EMAP,
        /*[15][29]*/   EDOC,
        /*[16][30]*/ ESTR,
    };
    test_ints_resolve(src, emitted, json, resolved, resolved_json, evts_expected, evts_resolved);
}



TEST(ints_resolve, 5_inherit_seq_block)
{
    using namespace ievt;
    std::string src = ""
        "map0: &map0\n"
        "  key0: val0\n"
        "map1: &map1\n"
        "  key1: val1\n"
        "map2: &map2\n"
        "  key2: val2\n"
        "inherit:\n"
        "  <<: [*map0,*map1,*map2]\n"
        "";
    std::string resolved = ""
        "map0:\n"
        "  key0: val0\n"
        "map1:\n"
        "  key1: val1\n"
        "map2:\n"
        "  key2: val2\n"
        "inherit:\n"
        "  key0: val0\n"
        "  key1: val1\n"
        "  key2: val2\n"
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": \"val0\"\n"
        "  },\n"
        "  \"map1\": {\n"
        "    \"key1\": \"val1\"\n"
        "  },\n"
        "  \"map2\": {\n"
        "    \"key2\": \"val2\"\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"<<\": [\"*map0\",\"*map1\",\"*map2\"]\n"
        "  }\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": \"val0\"\n"
        "  },\n"
        "  \"map1\": {\n"
        "    \"key1\": \"val1\"\n"
        "  },\n"
        "  \"map2\": {\n"
        "    \"key2\": \"val2\"\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"key0\": \"val0\",\n"
        "    \"key1\": \"val1\",\n"
        "    \"key2\": \"val2\"\n"
        "  }\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4, /*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 7,4, /*map0*/
        /*[5][9]*/       VAL_|BMAP|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 14,4, /*key0*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 20,4, /*val0*/
        /*[8][16]*/       EMAP|PEX2,
        /*[9][17]*/       KEY_|SCLR|PLAI, 25,4, /*map1*/
        /*[10][20]*/       VAL_|ANCH|PEX2, 32,4, /*map1*/
        /*[11][23]*/       VAL_|BMAP|PEX2,
        /*[12][24]*/         KEY_|SCLR|PLAI, 39,4, /*key1*/
        /*[13][27]*/         VAL_|SCLR|PLAI|PEX2, 45,4, /*val1*/
        /*[14][30]*/       EMAP|PEX2,
        /*[15][31]*/       KEY_|SCLR|PLAI, 50,4, /*map2*/
        /*[16][34]*/       VAL_|ANCH|PEX2, 57,4, /*map2*/
        /*[17][37]*/       VAL_|BMAP|PEX2,
        /*[18][38]*/         KEY_|SCLR|PLAI, 64,4, /*key2*/
        /*[19][41]*/         VAL_|SCLR|PLAI|PEX2, 70,4, /*val2*/
        /*[20][44]*/       EMAP|PEX2,
        /*[21][45]*/       KEY_|SCLR|PLAI, 75,7, /*inherit*/
        /*[22][48]*/       VAL_|BMAP|PEX2,
        /*[23][49]*/         KEY_|SCLR|PLAI, 86,2, /*<<*/
        /*[24][52]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[25][53]*/           VAL_|ALIA, 92,4, /*map0*/
        /*[26][56]*/           VAL_|ALIA|PEX2, 98,4, /*map1*/
        /*[27][59]*/           VAL_|ALIA|PEX2, 104,4, /*map2*/
        /*[28][62]*/         ESEQ|PEX2,
        /*[29][63]*/       EMAP,
        /*[30][64]*/     EMAP,
        /*[31][65]*/   EDOC,
        /*[32][66]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 20,4,/*val0*/
        /*[7][13]*/       EMAP|PEX2,
        /*[8][14]*/       KEY_|SCLR|PLAI, 25,4,/*map1*/
        /*[9][17]*/       VAL_|BMAP|PEX2,
        /*[10][18]*/         KEY_|SCLR|PLAI, 39,4,/*key1*/
        /*[11][21]*/         VAL_|SCLR|PLAI|PEX2, 45,4,/*val1*/
        /*[12][24]*/       EMAP|PEX2,
        /*[13][25]*/       KEY_|SCLR|PLAI, 50,4,/*map2*/
        /*[14][28]*/       VAL_|BMAP|PEX2,
        /*[15][29]*/         KEY_|SCLR|PLAI, 64,4,/*key2*/
        /*[16][32]*/         VAL_|SCLR|PLAI|PEX2, 70,4,/*val2*/
        /*[17][35]*/       EMAP|PEX2,
        /*[18][36]*/       KEY_|SCLR|PLAI, 75,7,/*inherit*/
        /*[19][39]*/       VAL_|BMAP|PEX2,
        /*[20][40]*/         RREF,7,13,
        /*[21][43]*/         RREF|PEX2,18,24,
        /*[22][46]*/         RREF|PEX2,29,35,
        /*[23][49]*/       EMAP|PEX2,
        /*[24][50]*/     EMAP,
        /*[25][51]*/   EDOC,
        /*[26][52]*/ ESTR,
    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}

TEST(ints_resolve, 5_inherit_seq_flowml)
{
    using namespace ievt;
    std::string src = ""
        "{\n"
        "  map0: &map0 {\n"
        "    key0: val0\n"
        "  },\n"
        "  map1: &map1 {\n"
        "    key1: val1\n"
        "  },\n"
        "  map2: &map2 {\n"
        "    key2: val2\n"
        "  },\n"
        "  inherit: {\n"
        "    <<: [*map0,*map1,*map2]\n"
        "  }\n"
        "}\n"
        "";
    std::string resolved = ""
        "{\n"
        "  map0: {\n"
        "    key0: val0\n"
        "  },\n"
        "  map1: {\n"
        "    key1: val1\n"
        "  },\n"
        "  map2: {\n"
        "    key2: val2\n"
        "  },\n"
        "  inherit: {\n"
        "    key0: val0,\n"
        "    key1: val1,\n"
        "    key2: val2\n"
        "  }\n"
        "}\n"
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": \"val0\"\n"
        "  },\n"
        "  \"map1\": {\n"
        "    \"key1\": \"val1\"\n"
        "  },\n"
        "  \"map2\": {\n"
        "    \"key2\": \"val2\"\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"<<\": [\"*map0\",\"*map1\",\"*map2\"]\n"
        "  }\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": \"val0\"\n"
        "  },\n"
        "  \"map1\": {\n"
        "    \"key1\": \"val1\"\n"
        "  },\n"
        "  \"map2\": {\n"
        "    \"key2\": \"val2\"\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"key0\": \"val0\",\n"
        "    \"key1\": \"val1\",\n"
        "    \"key2\": \"val2\"\n"
        "  }\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP|FLOW|FML1,
        /*[3][3]*/       KEY_|SCLR|PLAI, 4,4, /*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 11,4, /*map0*/
        /*[5][9]*/       VAL_|BMAP|FLOW|FML1|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 22,4, /*key0*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 28,4, /*val0*/
        /*[8][16]*/       EMAP|PEX2,
        /*[9][17]*/       KEY_|SCLR|PLAI, 40,4, /*map1*/
        /*[10][20]*/       VAL_|ANCH|PEX2, 47,4, /*map1*/
        /*[11][23]*/       VAL_|BMAP|FLOW|FML1|PEX2,
        /*[12][24]*/         KEY_|SCLR|PLAI, 58,4, /*key1*/
        /*[13][27]*/         VAL_|SCLR|PLAI|PEX2, 64,4, /*val1*/
        /*[14][30]*/       EMAP|PEX2,
        /*[15][31]*/       KEY_|SCLR|PLAI, 76,4, /*map2*/
        /*[16][34]*/       VAL_|ANCH|PEX2, 83,4, /*map2*/
        /*[17][37]*/       VAL_|BMAP|FLOW|FML1|PEX2,
        /*[18][38]*/         KEY_|SCLR|PLAI, 94,4, /*key2*/
        /*[19][41]*/         VAL_|SCLR|PLAI|PEX2, 100,4, /*val2*/
        /*[20][44]*/       EMAP|PEX2,
        /*[21][45]*/       KEY_|SCLR|PLAI, 112,7, /*inherit*/
        /*[22][48]*/       VAL_|BMAP|FLOW|FML1|PEX2,
        /*[23][49]*/         KEY_|SCLR|PLAI, 127,2, /*<<*/
        /*[24][52]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[25][53]*/           VAL_|ALIA, 133,4, /*map0*/
        /*[26][56]*/           VAL_|ALIA|PEX2, 139,4, /*map1*/
        /*[27][59]*/           VAL_|ALIA|PEX2, 145,4, /*map2*/
        /*[28][62]*/         ESEQ|PEX2,
        /*[29][63]*/       EMAP,
        /*[30][64]*/     EMAP,
        /*[31][65]*/   EDOC,
        /*[32][66]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP|FLOW|FML1,
        /*[3][3]*/       KEY_|SCLR|PLAI, 4,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|FLOW|FML1|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 22,4,/*key0*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 28,4,/*val0*/
        /*[7][13]*/       EMAP|PEX2,
        /*[8][14]*/       KEY_|SCLR|PLAI, 40,4,/*map1*/
        /*[9][17]*/       VAL_|BMAP|FLOW|FML1|PEX2,
        /*[10][18]*/         KEY_|SCLR|PLAI, 58,4,/*key1*/
        /*[11][21]*/         VAL_|SCLR|PLAI|PEX2, 64,4,/*val1*/
        /*[12][24]*/       EMAP|PEX2,
        /*[13][25]*/       KEY_|SCLR|PLAI, 76,4,/*map2*/
        /*[14][28]*/       VAL_|BMAP|FLOW|FML1|PEX2,
        /*[15][29]*/         KEY_|SCLR|PLAI, 94,4,/*key2*/
        /*[16][32]*/         VAL_|SCLR|PLAI|PEX2, 100,4,/*val2*/
        /*[17][35]*/       EMAP|PEX2,
        /*[18][36]*/       KEY_|SCLR|PLAI, 112,7,/*inherit*/
        /*[19][39]*/       VAL_|BMAP|FLOW|FML1|PEX2,
        /*[20][40]*/         RREF,7,13,
        /*[21][43]*/         RREF|PEX2,18,24,
        /*[22][46]*/         RREF|PEX2,29,35,
        /*[23][49]*/       EMAP|PEX2,
        /*[24][50]*/     EMAP,
        /*[25][51]*/   EDOC,
        /*[26][52]*/ ESTR,
    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}

TEST(ints_resolve, 5_inherit_seq_flowsl)
{
    using namespace ievt;
    std::string src = ""
        "{ "
        "  map0: &map0 { "
        "    key0: val0 "
        "  }, "
        "  map1: &map1 { "
        "    key1: val1 "
        "  }, "
        "  map2: &map2 { "
        "    key2: val2 "
        "  }, "
        "  inherit: { "
        "    <<: [*map0,*map1,*map2] "
        "  } "
        "} "
        "";
    std::string emitted = ""
        "{"
        "map0: &map0 {key0: val0},"
        "map1: &map1 {key1: val1},"
        "map2: &map2 {key2: val2},"
        "inherit: {<<: [*map0,*map1,*map2]}"
        "}"
        "";
    std::string resolved = ""
        "{"
        "map0: {key0: val0},"
        "map1: {key1: val1},"
        "map2: {key2: val2},"
        "inherit: {key0: val0,key1: val1,key2: val2}"
        "}"
        "";
    std::string json = ""
        "{"
        "\"map0\": {\"key0\": \"val0\"},"
        "\"map1\": {\"key1\": \"val1\"},"
        "\"map2\": {\"key2\": \"val2\"},"
        "\"inherit\": {\"<<\": [\"*map0\",\"*map1\",\"*map2\"]}"
        "}"
        "";
    std::string resolved_json = ""
        "{"
        "\"map0\": {\"key0\": \"val0\"},"
        "\"map1\": {\"key1\": \"val1\"},"
        "\"map2\": {\"key2\": \"val2\"},"
        "\"inherit\": {\"key0\": \"val0\",\"key1\": \"val1\",\"key2\": \"val2\"}"
        "}"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP|FLOW|FSL_,
        /*[3][3]*/       KEY_|SCLR|PLAI, 4,4, /*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 11,4, /*map0*/
        /*[5][9]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 22,4, /*key0*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 28,4, /*val0*/
        /*[8][16]*/       EMAP|PEX2,
        /*[9][17]*/       KEY_|SCLR|PLAI, 40,4, /*map1*/
        /*[10][20]*/       VAL_|ANCH|PEX2, 47,4, /*map1*/
        /*[11][23]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[12][24]*/         KEY_|SCLR|PLAI, 58,4, /*key1*/
        /*[13][27]*/         VAL_|SCLR|PLAI|PEX2, 64,4, /*val1*/
        /*[14][30]*/       EMAP|PEX2,
        /*[15][31]*/       KEY_|SCLR|PLAI, 76,4, /*map2*/
        /*[16][34]*/       VAL_|ANCH|PEX2, 83,4, /*map2*/
        /*[17][37]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[18][38]*/         KEY_|SCLR|PLAI, 94,4, /*key2*/
        /*[19][41]*/         VAL_|SCLR|PLAI|PEX2, 100,4, /*val2*/
        /*[20][44]*/       EMAP|PEX2,
        /*[21][45]*/       KEY_|SCLR|PLAI, 112,7, /*inherit*/
        /*[22][48]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[23][49]*/         KEY_|SCLR|PLAI, 127,2, /*<<*/
        /*[24][52]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[25][53]*/           VAL_|ALIA, 133,4, /*map0*/
        /*[26][56]*/           VAL_|ALIA|PEX2, 139,4, /*map1*/
        /*[27][59]*/           VAL_|ALIA|PEX2, 145,4, /*map2*/
        /*[28][62]*/         ESEQ|PEX2,
        /*[29][63]*/       EMAP,
        /*[30][64]*/     EMAP,
        /*[31][65]*/   EDOC,
        /*[32][66]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP|FLOW|FSL_,
        /*[3][3]*/       KEY_|SCLR|PLAI, 4,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 22,4,/*key0*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 28,4,/*val0*/
        /*[7][13]*/       EMAP|PEX2,
        /*[8][14]*/       KEY_|SCLR|PLAI, 40,4,/*map1*/
        /*[9][17]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[10][18]*/         KEY_|SCLR|PLAI, 58,4,/*key1*/
        /*[11][21]*/         VAL_|SCLR|PLAI|PEX2, 64,4,/*val1*/
        /*[12][24]*/       EMAP|PEX2,
        /*[13][25]*/       KEY_|SCLR|PLAI, 76,4,/*map2*/
        /*[14][28]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[15][29]*/         KEY_|SCLR|PLAI, 94,4,/*key2*/
        /*[16][32]*/         VAL_|SCLR|PLAI|PEX2, 100,4,/*val2*/
        /*[17][35]*/       EMAP|PEX2,
        /*[18][36]*/       KEY_|SCLR|PLAI, 112,7,/*inherit*/
        /*[19][39]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[20][40]*/         RREF,7,13,
        /*[21][43]*/         RREF|PEX2,18,24,
        /*[22][46]*/         RREF|PEX2,29,35,
        /*[23][49]*/       EMAP|PEX2,
        /*[24][50]*/     EMAP,
        /*[25][51]*/   EDOC,
        /*[26][52]*/ ESTR,
    };
    test_ints_resolve(src, emitted, json, resolved, resolved_json, evts_expected, evts_resolved);
}

TEST(ints_resolve, 6_inherit_seq_with_more_members)
{
    using namespace ievt;
    std::string src = ""
        "map0: &map0\n"
        "  key0: val0\n"
        "map1: &map1\n"
        "  key1: val1\n"
        "map2: &map2\n"
        "  key2: val2\n"
        "inherit:\n"
        "  <<: [*map0,*map1,*map2]\n"
        "another: member\n"
        "";
    std::string resolved = ""
        "map0:\n"
        "  key0: val0\n"
        "map1:\n"
        "  key1: val1\n"
        "map2:\n"
        "  key2: val2\n"
        "inherit:\n"
        "  key0: val0\n"
        "  key1: val1\n"
        "  key2: val2\n"
        "another: member\n"
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": \"val0\"\n"
        "  },\n"
        "  \"map1\": {\n"
        "    \"key1\": \"val1\"\n"
        "  },\n"
        "  \"map2\": {\n"
        "    \"key2\": \"val2\"\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"<<\": [\"*map0\",\"*map1\",\"*map2\"]\n"
        "  },\n"
        "  \"another\": \"member\"\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": \"val0\"\n"
        "  },\n"
        "  \"map1\": {\n"
        "    \"key1\": \"val1\"\n"
        "  },\n"
        "  \"map2\": {\n"
        "    \"key2\": \"val2\"\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"key0\": \"val0\",\n"
        "    \"key1\": \"val1\",\n"
        "    \"key2\": \"val2\"\n"
        "  },\n"
        "  \"another\": \"member\"\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4, /*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 7,4, /*map0*/
        /*[5][9]*/       VAL_|BMAP|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 14,4, /*key0*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 20,4, /*val0*/
        /*[8][16]*/       EMAP|PEX2,
        /*[9][17]*/       KEY_|SCLR|PLAI, 25,4, /*map1*/
        /*[10][20]*/       VAL_|ANCH|PEX2, 32,4, /*map1*/
        /*[11][23]*/       VAL_|BMAP|PEX2,
        /*[12][24]*/         KEY_|SCLR|PLAI, 39,4, /*key1*/
        /*[13][27]*/         VAL_|SCLR|PLAI|PEX2, 45,4, /*val1*/
        /*[14][30]*/       EMAP|PEX2,
        /*[15][31]*/       KEY_|SCLR|PLAI, 50,4, /*map2*/
        /*[16][34]*/       VAL_|ANCH|PEX2, 57,4, /*map2*/
        /*[17][37]*/       VAL_|BMAP|PEX2,
        /*[18][38]*/         KEY_|SCLR|PLAI, 64,4, /*key2*/
        /*[19][41]*/         VAL_|SCLR|PLAI|PEX2, 70,4, /*val2*/
        /*[20][44]*/       EMAP|PEX2,
        /*[21][45]*/       KEY_|SCLR|PLAI, 75,7, /*inherit*/
        /*[22][48]*/       VAL_|BMAP|PEX2,
        /*[23][49]*/         KEY_|SCLR|PLAI, 86,2, /*<<*/
        /*[24][52]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[25][53]*/           VAL_|ALIA, 92,4, /*map0*/
        /*[26][56]*/           VAL_|ALIA|PEX2, 98,4, /*map1*/
        /*[27][59]*/           VAL_|ALIA|PEX2, 104,4, /*map2*/
        /*[28][62]*/         ESEQ|PEX2,
        /*[29][63]*/       EMAP,
        /*[30][64]*/       KEY_|SCLR|PLAI, 110,7, /*another*/
        /*[31][67]*/       VAL_|SCLR|PLAI|PEX2, 119,6, /*member*/
        /*[32][70]*/     EMAP|PEX2,
        /*[33][71]*/   EDOC,
        /*[34][72]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 20,4,/*val0*/
        /*[7][13]*/       EMAP|PEX2,
        /*[8][14]*/       KEY_|SCLR|PLAI, 25,4,/*map1*/
        /*[9][17]*/       VAL_|BMAP|PEX2,
        /*[10][18]*/         KEY_|SCLR|PLAI, 39,4,/*key1*/
        /*[11][21]*/         VAL_|SCLR|PLAI|PEX2, 45,4,/*val1*/
        /*[12][24]*/       EMAP|PEX2,
        /*[13][25]*/       KEY_|SCLR|PLAI, 50,4,/*map2*/
        /*[14][28]*/       VAL_|BMAP|PEX2,
        /*[15][29]*/         KEY_|SCLR|PLAI, 64,4,/*key2*/
        /*[16][32]*/         VAL_|SCLR|PLAI|PEX2, 70,4,/*val2*/
        /*[17][35]*/       EMAP|PEX2,
        /*[18][36]*/       KEY_|SCLR|PLAI, 75,7,/*inherit*/
        /*[19][39]*/       VAL_|BMAP|PEX2,
        /*[20][40]*/         RREF,7,13,
        /*[21][43]*/         RREF|PEX2,18,24,
        /*[22][46]*/         RREF|PEX2,29,35,
        /*[23][49]*/       EMAP|PEX2,
        /*[24][50]*/       KEY_|SCLR|PLAI, 110,7,/*another*/
        /*[25][53]*/       VAL_|SCLR|PLAI|PEX2, 119,6,/*member*/
        /*[26][56]*/     EMAP|PEX2,
        /*[27][57]*/   EDOC,
        /*[28][58]*/ ESTR,
    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}


//-----------------------------------------------------------------------------

TEST(ints_resolve, 7_inherit_seq_merge_0_empty)
{
    using namespace ievt;
    std::string src = ""
        "map0: &map0 {}\n"
        "map1: &map1 {}\n"
        "map2: &map2 {}\n"
        "inherit:\n"
        "  <<: [*map0,*map1,*map2]\n"
        "";
    std::string resolved = ""
        "map0: {}\n"
        "map1: {}\n"
        "map2: {}\n"
        "inherit:\n"
        "  {}" // FIXME
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {},\n"
        "  \"map1\": {},\n"
        "  \"map2\": {},\n"
        "  \"inherit\": {\n"
        "    \"<<\": [\"*map0\",\"*map1\",\"*map2\"]\n"
        "  }\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {},\n"
        "  \"map1\": {},\n"
        "  \"map2\": {},\n"
        "  \"inherit\": {\n"
        "  }\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 7,4,/*map0*/
        /*[5][9]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[6][10]*/       EMAP,
        /*[7][11]*/       KEY_|SCLR|PLAI, 15,4,/*map1*/
        /*[8][14]*/       VAL_|ANCH|PEX2, 22,4,/*map1*/
        /*[9][17]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[10][18]*/       EMAP,
        /*[11][19]*/       KEY_|SCLR|PLAI, 30,4,/*map2*/
        /*[12][22]*/       VAL_|ANCH|PEX2, 37,4,/*map2*/
        /*[13][25]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[14][26]*/       EMAP,
        /*[15][27]*/       KEY_|SCLR|PLAI, 45,7,/*inherit*/
        /*[16][30]*/       VAL_|BMAP|PEX2,
        /*[17][31]*/         KEY_|SCLR|PLAI, 56,2,/*<<*/
        /*[18][34]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[19][35]*/           VAL_|ALIA, 62,4,/*map0*/
        /*[20][38]*/           VAL_|ALIA|PEX2, 68,4,/*map1*/
        /*[21][41]*/           VAL_|ALIA|PEX2, 74,4,/*map2*/
        /*[22][44]*/         ESEQ|PEX2,
        /*[23][45]*/       EMAP,
        /*[24][46]*/     EMAP,
        /*[25][47]*/   EDOC,
        /*[26][48]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[5][7]*/       EMAP,
        /*[6][8]*/       KEY_|SCLR|PLAI, 15,4,/*map1*/
        /*[7][11]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[8][12]*/       EMAP,
        /*[9][13]*/       KEY_|SCLR|PLAI, 30,4,/*map2*/
        /*[10][16]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[11][17]*/       EMAP,
        /*[12][18]*/       KEY_|SCLR|PLAI, 45,7,/*inherit*/
        /*[13][21]*/       VAL_|BMAP|PEX2,
        /*[14][22]*/       EMAP,
        /*[15][23]*/     EMAP,
        /*[16][24]*/   EDOC,
        /*[17][25]*/ ESTR,
    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}

TEST(ints_resolve, 7_inherit_seq_merge)
{
    using namespace ievt;
    std::string src = ""
        "map0: &map0\n"
        "  key0: val0\n"
        "map1: &map1\n"
        "  key0: val01\n"
        "  key1: val1\n"
        "map2: &map2\n"
        "  key0: val02\n"
        "  key1: val12\n"
        "  key2: val2\n"
        "inherit:\n"
        "  <<: [*map0,*map1,*map2]\n"
        "another: member\n"
        "";
    std::string resolved = ""
        "map0:\n"
        "  key0: val0\n"
        "map1:\n"
        "  key0: val01\n"
        "  key1: val1\n"
        "map2:\n"
        "  key0: val02\n"
        "  key1: val12\n"
        "  key2: val2\n"
        "inherit:\n"
        "  key0: val0\n"
        "  key1: val1\n"
        "  key2: val2\n"
        "another: member\n"
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": \"val0\"\n"
        "  },\n"
        "  \"map1\": {\n"
        "    \"key0\": \"val01\",\n"
        "    \"key1\": \"val1\"\n"
        "  },\n"
        "  \"map2\": {\n"
        "    \"key0\": \"val02\",\n"
        "    \"key1\": \"val12\",\n"
        "    \"key2\": \"val2\"\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"<<\": [\"*map0\",\"*map1\",\"*map2\"]\n"
        "  },\n"
        "  \"another\": \"member\"\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": \"val0\"\n"
        "  },\n"
        "  \"map1\": {\n"
        "    \"key0\": \"val01\",\n"
        "    \"key1\": \"val1\"\n"
        "  },\n"
        "  \"map2\": {\n"
        "    \"key0\": \"val02\",\n"
        "    \"key1\": \"val12\",\n"
        "    \"key2\": \"val2\"\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"key0\": \"val0\",\n"
        "    \"key1\": \"val1\",\n"
        "    \"key2\": \"val2\"\n"
        "  },\n"
        "  \"another\": \"member\"\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 7,4,/*map0*/
        /*[5][9]*/       VAL_|BMAP|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 20,4,/*val0*/
        /*[8][16]*/       EMAP|PEX2,
        /*[9][17]*/       KEY_|SCLR|PLAI, 25,4,/*map1*/
        /*[10][20]*/       VAL_|ANCH|PEX2, 32,4,/*map1*/
        /*[11][23]*/       VAL_|BMAP|PEX2,
        /*[12][24]*/         KEY_|SCLR|PLAI, 39,4,/*key0*/
        /*[13][27]*/         VAL_|SCLR|PLAI|PEX2, 45,5,/*val01*/
        /*[14][30]*/         KEY_|SCLR|PLAI|PEX2, 53,4,/*key1*/
        /*[15][33]*/         VAL_|SCLR|PLAI|PEX2, 59,4,/*val1*/
        /*[16][36]*/       EMAP|PEX2,
        /*[17][37]*/       KEY_|SCLR|PLAI, 64,4,/*map2*/
        /*[18][40]*/       VAL_|ANCH|PEX2, 71,4,/*map2*/
        /*[19][43]*/       VAL_|BMAP|PEX2,
        /*[20][44]*/         KEY_|SCLR|PLAI, 78,4,/*key0*/
        /*[21][47]*/         VAL_|SCLR|PLAI|PEX2, 84,5,/*val02*/
        /*[22][50]*/         KEY_|SCLR|PLAI|PEX2, 92,4,/*key1*/
        /*[23][53]*/         VAL_|SCLR|PLAI|PEX2, 98,5,/*val12*/
        /*[24][56]*/         KEY_|SCLR|PLAI|PEX2, 106,4,/*key2*/
        /*[25][59]*/         VAL_|SCLR|PLAI|PEX2, 112,4,/*val2*/
        /*[26][62]*/       EMAP|PEX2,
        /*[27][63]*/       KEY_|SCLR|PLAI, 117,7,/*inherit*/
        /*[28][66]*/       VAL_|BMAP|PEX2,
        /*[29][67]*/         KEY_|SCLR|PLAI, 128,2,/*<<*/
        /*[30][70]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[31][71]*/           VAL_|ALIA, 134,4,/*map0*/
        /*[32][74]*/           VAL_|ALIA|PEX2, 140,4,/*map1*/
        /*[33][77]*/           VAL_|ALIA|PEX2, 146,4,/*map2*/
        /*[34][80]*/         ESEQ|PEX2,
        /*[35][81]*/       EMAP,
        /*[36][82]*/       KEY_|SCLR|PLAI, 152,7,/*another*/
        /*[37][85]*/       VAL_|SCLR|PLAI|PEX2, 161,6,/*member*/
        /*[38][88]*/     EMAP|PEX2,
        /*[39][89]*/   EDOC,
        /*[40][90]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 20,4,/*val0*/
        /*[7][13]*/       EMAP|PEX2,
        /*[8][14]*/       KEY_|SCLR|PLAI, 25,4,/*map1*/
        /*[9][17]*/       VAL_|BMAP|PEX2,
        /*[10][18]*/         KEY_|SCLR|PLAI, 39,4,/*key0*/
        /*[11][21]*/         VAL_|SCLR|PLAI|PEX2, 45,5,/*val01*/
        /*[12][24]*/         KEY_|SCLR|PLAI|PEX2, 53,4,/*key1*/
        /*[13][27]*/         VAL_|SCLR|PLAI|PEX2, 59,4,/*val1*/
        /*[14][30]*/       EMAP|PEX2,
        /*[15][31]*/       KEY_|SCLR|PLAI, 64,4,/*map2*/
        /*[16][34]*/       VAL_|BMAP|PEX2,
        /*[17][35]*/         KEY_|SCLR|PLAI, 78,4,/*key0*/
        /*[18][38]*/         VAL_|SCLR|PLAI|PEX2, 84,5,/*val02*/
        /*[19][41]*/         KEY_|SCLR|PLAI|PEX2, 92,4,/*key1*/
        /*[20][44]*/         VAL_|SCLR|PLAI|PEX2, 98,5,/*val12*/
        /*[21][47]*/         KEY_|SCLR|PLAI|PEX2, 106,4,/*key2*/
        /*[22][50]*/         VAL_|SCLR|PLAI|PEX2, 112,4,/*val2*/
        /*[23][53]*/       EMAP|PEX2,
        /*[24][54]*/       KEY_|SCLR|PLAI, 117,7,/*inherit*/
        /*[25][57]*/       VAL_|BMAP|PEX2,
        /*[26][58]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[27][61]*/         VAL_|SCLR|PLAI|PEX2, 20,4,/*val0*/
        /*[28][64]*/         KEY_|SCLR|PLAI|PEX2, 53,4,/*key1*/
        /*[29][67]*/         VAL_|SCLR|PLAI|PEX2, 59,4,/*val1*/
        /*[30][70]*/         KEY_|SCLR|PLAI|PEX2, 106,4,/*key2*/
        /*[31][73]*/         VAL_|SCLR|PLAI|PEX2, 112,4,/*val2*/
        /*[32][76]*/       EMAP|PEX2,
        /*[33][77]*/       KEY_|SCLR|PLAI, 152,7,/*another*/
        /*[34][80]*/       VAL_|SCLR|PLAI|PEX2, 161,6,/*member*/
        /*[35][83]*/     EMAP|PEX2,
        /*[36][84]*/   EDOC,
        /*[37][85]*/ ESTR,
    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}


//-----------------------------------------------------------------------------

TEST(ints_resolve, 8_inherit_seq_merge)
{
    using namespace ievt;
    std::string src = ""
        "map0: &map0\n  key0: val00\n  key1: val10\n  key2: val20\n"
        "map1: &map1\n  key1: val11\n"
        "map2: &map2\n  key2: val22\n"
        "inherit:\n  <<: [*map0,*map1,*map2]\n"
        "";
    std::string resolved = ""
        "map0:\n  key0: val00\n  key1: val10\n  key2: val20\n"
        "map1:\n  key1: val11\n"
        "map2:\n  key2: val22\n"
        "inherit:\n  key0: val00\n  key1: val10\n  key2: val20\n"
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {\n    \"key0\": \"val00\",\n    \"key1\": \"val10\",\n    \"key2\": \"val20\"\n  },\n"
        "  \"map1\": {\n    \"key1\": \"val11\"\n  },\n"
        "  \"map2\": {\n    \"key2\": \"val22\"\n  },\n"
        "  \"inherit\": {\n    \"<<\": [\"*map0\",\"*map1\",\"*map2\"]\n  }\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {\n    \"key0\": \"val00\",\n    \"key1\": \"val10\",\n    \"key2\": \"val20\"\n  },\n"
        "  \"map1\": {\n    \"key1\": \"val11\"\n  },\n"
        "  \"map2\": {\n    \"key2\": \"val22\"\n  },\n"
        "  \"inherit\": {\n    \"key0\": \"val00\",\n    \"key1\": \"val10\",\n    \"key2\": \"val20\"\n  }\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {

        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 7,4,/*map0*/
        /*[5][9]*/       VAL_|BMAP|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 20,5,/*val00*/
        /*[8][16]*/         KEY_|SCLR|PLAI|PEX2, 28,4,/*key1*/
        /*[9][19]*/         VAL_|SCLR|PLAI|PEX2, 34,5,/*val10*/
        /*[10][22]*/         KEY_|SCLR|PLAI|PEX2, 42,4,/*key2*/
        /*[11][25]*/         VAL_|SCLR|PLAI|PEX2, 48,5,/*val20*/
        /*[12][28]*/       EMAP|PEX2,
        /*[13][29]*/       KEY_|SCLR|PLAI, 54,4,/*map1*/
        /*[14][32]*/       VAL_|ANCH|PEX2, 61,4,/*map1*/
        /*[15][35]*/       VAL_|BMAP|PEX2,
        /*[16][36]*/         KEY_|SCLR|PLAI, 68,4,/*key1*/
        /*[17][39]*/         VAL_|SCLR|PLAI|PEX2, 74,5,/*val11*/
        /*[18][42]*/       EMAP|PEX2,
        /*[19][43]*/       KEY_|SCLR|PLAI, 80,4,/*map2*/
        /*[20][46]*/       VAL_|ANCH|PEX2, 87,4,/*map2*/
        /*[21][49]*/       VAL_|BMAP|PEX2,
        /*[22][50]*/         KEY_|SCLR|PLAI, 94,4,/*key2*/
        /*[23][53]*/         VAL_|SCLR|PLAI|PEX2, 100,5,/*val22*/
        /*[24][56]*/       EMAP|PEX2,
        /*[25][57]*/       KEY_|SCLR|PLAI, 106,7,/*inherit*/
        /*[26][60]*/       VAL_|BMAP|PEX2,
        /*[27][61]*/         KEY_|SCLR|PLAI, 117,2,/*<<*/
        /*[28][64]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[29][65]*/           VAL_|ALIA, 123,4,/*map0*/
        /*[30][68]*/           VAL_|ALIA|PEX2, 129,4,/*map1*/
        /*[31][71]*/           VAL_|ALIA|PEX2, 135,4,/*map2*/
        /*[32][74]*/         ESEQ|PEX2,
        /*[33][75]*/       EMAP,
        /*[34][76]*/     EMAP,
        /*[35][77]*/   EDOC,
        /*[36][78]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {

        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 20,5,/*val00*/
        /*[7][13]*/         KEY_|SCLR|PLAI|PEX2, 28,4,/*key1*/
        /*[8][16]*/         VAL_|SCLR|PLAI|PEX2, 34,5,/*val10*/
        /*[9][19]*/         KEY_|SCLR|PLAI|PEX2, 42,4,/*key2*/
        /*[10][22]*/         VAL_|SCLR|PLAI|PEX2, 48,5,/*val20*/
        /*[11][25]*/       EMAP|PEX2,
        /*[12][26]*/       KEY_|SCLR|PLAI, 54,4,/*map1*/
        /*[13][29]*/       VAL_|BMAP|PEX2,
        /*[14][30]*/         KEY_|SCLR|PLAI, 68,4,/*key1*/
        /*[15][33]*/         VAL_|SCLR|PLAI|PEX2, 74,5,/*val11*/
        /*[16][36]*/       EMAP|PEX2,
        /*[17][37]*/       KEY_|SCLR|PLAI, 80,4,/*map2*/
        /*[18][40]*/       VAL_|BMAP|PEX2,
        /*[19][41]*/         KEY_|SCLR|PLAI, 94,4,/*key2*/
        /*[20][44]*/         VAL_|SCLR|PLAI|PEX2, 100,5,/*val22*/
        /*[21][47]*/       EMAP|PEX2,
        /*[22][48]*/       KEY_|SCLR|PLAI, 106,7,/*inherit*/
        /*[23][51]*/       VAL_|BMAP|PEX2,
        /*[24][52]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[25][55]*/         VAL_|SCLR|PLAI|PEX2, 20,5,/*val00*/
        /*[26][58]*/         KEY_|SCLR|PLAI|PEX2, 28,4,/*key1*/
        /*[27][61]*/         VAL_|SCLR|PLAI|PEX2, 34,5,/*val10*/
        /*[28][64]*/         KEY_|SCLR|PLAI|PEX2, 42,4,/*key2*/
        /*[29][67]*/         VAL_|SCLR|PLAI|PEX2, 48,5,/*val20*/
        /*[30][70]*/       EMAP|PEX2,
        /*[31][71]*/     EMAP,
        /*[32][72]*/   EDOC,
        /*[33][73]*/ ESTR,

    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}


//-----------------------------------------------------------------------------

TEST(ints_resolve, 9_inherit_merge_0_no_need_to_move_elements)
{
    using namespace ievt;
    std::string src = ""
        "map0: &map0\n  key0: val00\n  key1: val10\n  key2: val20\n"
        "map1: &map1\n  key1: val11\n"
        "map2: &map2\n  key1: val12\n"
        "inherit:\n"
        "  <<: *map1\n" // this uses same space
        "  seq0:\n    - sval00\n    - &sval01 sval01\n"
        "  seq1:\n    - sval10\n    - &sval11 sval11\n"
        "  *sval01 : *sval11\n"
        "";
    std::string resolved = ""
        "map0:\n  key0: val00\n  key1: val10\n  key2: val20\n"
        "map1:\n  key1: val11\n"
        "map2:\n  key1: val12\n"
        "inherit:\n"
        "  key1: val11\n"
        "  seq0:\n    - sval00\n    - sval01\n"
        "  seq1:\n    - sval10\n    - sval11\n"
        "  sval01: sval11\n"
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {\n    \"key0\": \"val00\",\n    \"key1\": \"val10\",\n    \"key2\": \"val20\"\n  },\n"
        "  \"map1\": {\n    \"key1\": \"val11\"\n  },\n"
        "  \"map2\": {\n    \"key1\": \"val12\"\n  },\n"
        "  \"inherit\": {\n"
        "    \"<<\": \"*map1\",\n"
        "    \"seq0\": [\n      \"sval00\",\n      \"sval01\"\n    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"*sval01\": \"*sval11\"\n"
        "  }\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {\n    \"key0\": \"val00\",\n    \"key1\": \"val10\",\n    \"key2\": \"val20\"\n  },\n"
        "  \"map1\": {\n    \"key1\": \"val11\"\n  },\n"
        "  \"map2\": {\n    \"key1\": \"val12\"\n  },\n"
        "  \"inherit\": {\n"
        "    \"key1\": \"val11\",\n"
        "    \"seq0\": [\n      \"sval00\",\n      \"sval01\"\n    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"sval01\": \"sval11\"\n"
        "  }\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 7,4,/*map0*/
        /*[5][9]*/       VAL_|BMAP|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 20,5,/*val00*/
        /*[8][16]*/         KEY_|SCLR|PLAI|PEX2, 28,4,/*key1*/
        /*[9][19]*/         VAL_|SCLR|PLAI|PEX2, 34,5,/*val10*/
        /*[10][22]*/         KEY_|SCLR|PLAI|PEX2, 42,4,/*key2*/
        /*[11][25]*/         VAL_|SCLR|PLAI|PEX2, 48,5,/*val20*/
        /*[12][28]*/       EMAP|PEX2,
        /*[13][29]*/       KEY_|SCLR|PLAI, 54,4,/*map1*/
        /*[14][32]*/       VAL_|ANCH|PEX2, 61,4,/*map1*/
        /*[15][35]*/       VAL_|BMAP|PEX2,
        /*[16][36]*/         KEY_|SCLR|PLAI, 68,4,/*key1*/
        /*[17][39]*/         VAL_|SCLR|PLAI|PEX2, 74,5,/*val11*/
        /*[18][42]*/       EMAP|PEX2,
        /*[19][43]*/       KEY_|SCLR|PLAI, 80,4,/*map2*/
        /*[20][46]*/       VAL_|ANCH|PEX2, 87,4,/*map2*/
        /*[21][49]*/       VAL_|BMAP|PEX2,
        /*[22][50]*/         KEY_|SCLR|PLAI, 94,4,/*key1*/
        /*[23][53]*/         VAL_|SCLR|PLAI|PEX2, 100,5,/*val12*/
        /*[24][56]*/       EMAP|PEX2,
        /*[25][57]*/       KEY_|SCLR|PLAI, 106,7,/*inherit*/
        /*[26][60]*/       VAL_|BMAP|PEX2,
        /*[27][61]*/         KEY_|SCLR|PLAI, 117,2,/*<<*/
        /*[28][64]*/         VAL_|ALIA|PEX2, 122,4,/*map1*/
        /*[29][67]*/         KEY_|SCLR|PLAI|PEX2, 129,4,/*seq0*/
        /*[30][70]*/         VAL_|BSEQ|PEX2,
        /*[31][71]*/           VAL_|SCLR|PLAI, 141,6,/*sval00*/
        /*[32][74]*/           VAL_|ANCH|PEX2, 155,6,/*sval01*/
        /*[33][77]*/           VAL_|SCLR|PLAI|PEX2, 162,6,/*sval01*/
        /*[34][80]*/         ESEQ|PEX2,
        /*[35][81]*/         KEY_|SCLR|PLAI, 171,4,/*seq1*/
        /*[36][84]*/         VAL_|BSEQ|PEX2,
        /*[37][85]*/           VAL_|SCLR|PLAI, 183,6,/*sval10*/
        /*[38][88]*/           VAL_|ANCH|PEX2, 197,6,/*sval11*/
        /*[39][91]*/           VAL_|SCLR|PLAI|PEX2, 204,6,/*sval11*/
        /*[40][94]*/         ESEQ|PEX2,
        /*[41][95]*/         KEY_|ALIA, 214,6,/*sval01*/
        /*[42][98]*/         VAL_|ALIA|PEX2, 224,6,/*sval11*/
        /*[43][101]*/       EMAP|PEX2,
        /*[44][102]*/     EMAP,
        /*[45][103]*/   EDOC,
        /*[46][104]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 20,5,/*val00*/
        /*[7][13]*/         KEY_|SCLR|PLAI|PEX2, 28,4,/*key1*/
        /*[8][16]*/         VAL_|SCLR|PLAI|PEX2, 34,5,/*val10*/
        /*[9][19]*/         KEY_|SCLR|PLAI|PEX2, 42,4,/*key2*/
        /*[10][22]*/         VAL_|SCLR|PLAI|PEX2, 48,5,/*val20*/
        /*[11][25]*/       EMAP|PEX2,
        /*[12][26]*/       KEY_|SCLR|PLAI, 54,4,/*map1*/
        /*[13][29]*/       VAL_|BMAP|PEX2,
        /*[14][30]*/         KEY_|SCLR|PLAI, 68,4,/*key1*/
        /*[15][33]*/         VAL_|SCLR|PLAI|PEX2, 74,5,/*val11*/
        /*[16][36]*/       EMAP|PEX2,
        /*[17][37]*/       KEY_|SCLR|PLAI, 80,4,/*map2*/
        /*[18][40]*/       VAL_|BMAP|PEX2,
        /*[19][41]*/         KEY_|SCLR|PLAI, 94,4,/*key1*/
        /*[20][44]*/         VAL_|SCLR|PLAI|PEX2, 100,5,/*val12*/
        /*[21][47]*/       EMAP|PEX2,
        /*[22][48]*/       KEY_|SCLR|PLAI, 106,7,/*inherit*/
        /*[23][51]*/       VAL_|BMAP|PEX2,
        /*[24][52]*/         RREF,30,36,
        /*[25][55]*/         KEY_|SCLR|PLAI|PEX2, 129,4,/*seq0*/
        /*[26][58]*/         VAL_|BSEQ|PEX2,
        /*[27][59]*/           VAL_|SCLR|PLAI, 141,6,/*sval00*/
        /*[28][62]*/           VAL_|SCLR|PLAI|PEX2, 162,6,/*sval01*/
        /*[29][65]*/         ESEQ|PEX2,
        /*[30][66]*/         KEY_|SCLR|PLAI, 171,4,/*seq1*/
        /*[31][69]*/         VAL_|BSEQ|PEX2,
        /*[32][70]*/           VAL_|SCLR|PLAI, 183,6,/*sval10*/
        /*[33][73]*/           VAL_|SCLR|PLAI|PEX2, 204,6,/*sval11*/
        /*[34][76]*/         ESEQ|PEX2,
        /*[35][77]*/         KEY_|SCLR|PLAI, 162,6,/*sval01*/
        /*[36][80]*/         VAL_|SCLR|PLAI|PEX2, 204,6,/*sval11*/
        /*[37][83]*/       EMAP|PEX2,
        /*[38][84]*/     EMAP,
        /*[39][85]*/   EDOC,
        /*[40][86]*/ ESTR,
    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}

TEST(ints_resolve, 9_inherit_merge_0_no_need_to_move_elements_seqs)
{
    using namespace ievt;
    std::string src = ""
        "map0: &map0\n  key0: [val00,val00]\n  key1: [val10,val10]\n  key2: [val20,val20]\n"
        "map1: &map1\n  key1: val11\n"
        "map2: &map2\n  key2: val12\n"
        "inherit:\n"
        "  <<: *map1\n" // this uses same space
        "  seq0:\n    - sval00\n    - &sval01 sval01\n"
        "  seq1:\n    - sval10\n    - &sval11 sval11\n"
        "  *sval01 : *sval11\n"
        "  <<: *map0\n"
        "";
    std::string resolved = ""
        "map0:\n  key0: [val00,val00]\n  key1: [val10,val10]\n  key2: [val20,val20]\n"
        "map1:\n  key1: val11\n"
        "map2:\n  key2: val12\n"
        "inherit:\n"
        "  key1: val11\n"
        "  seq0:\n    - sval00\n    - sval01\n"
        "  seq1:\n    - sval10\n    - sval11\n"
        "  sval01: sval11\n"
        "  key0: [val00,val00]\n"
        "  key2: [val20,val20]\n"
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": [\"val00\",\"val00\"],\n"
        "    \"key1\": [\"val10\",\"val10\"],\n"
        "    \"key2\": [\"val20\",\"val20\"]\n"
        "  },\n"
        "  \"map1\": {\n    \"key1\": \"val11\"\n  },\n"
        "  \"map2\": {\n    \"key2\": \"val12\"\n  },\n"
        "  \"inherit\": {\n"
        "    \"<<\": \"*map1\",\n"
        "    \"seq0\": [\n      \"sval00\",\n      \"sval01\"\n    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"*sval01\": \"*sval11\",\n"
        "    \"<<\": \"*map0\"\n"
        "  }\n}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": [\"val00\",\"val00\"],\n"
        "    \"key1\": [\"val10\",\"val10\"],\n"
        "    \"key2\": [\"val20\",\"val20\"]\n"
        "  },\n"
        "  \"map1\": {\n    \"key1\": \"val11\"\n  },\n"
        "  \"map2\": {\n    \"key2\": \"val12\"\n  },\n"
        "  \"inherit\": {\n"
        "    \"key1\": \"val11\",\n"
        "    \"seq0\": [\n      \"sval00\",\n      \"sval01\"\n    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"sval01\": \"sval11\",\n"
        "    \"key0\": [\"val00\",\"val00\"],\n"
        "    \"key2\": [\"val20\",\"val20\"]\n"
        "  }\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 7,4,/*map0*/
        /*[5][9]*/       VAL_|BMAP|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[7][13]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[8][14]*/           VAL_|SCLR|PLAI, 21,5,/*val00*/
        /*[9][17]*/           VAL_|SCLR|PLAI|PEX2, 27,5,/*val00*/
        /*[10][20]*/         ESEQ|PEX2,
        /*[11][21]*/         KEY_|SCLR|PLAI, 36,4,/*key1*/
        /*[12][24]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[13][25]*/           VAL_|SCLR|PLAI, 43,5,/*val10*/
        /*[14][28]*/           VAL_|SCLR|PLAI|PEX2, 49,5,/*val10*/
        /*[15][31]*/         ESEQ|PEX2,
        /*[16][32]*/         KEY_|SCLR|PLAI, 58,4,/*key2*/
        /*[17][35]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[18][36]*/           VAL_|SCLR|PLAI, 65,5,/*val20*/
        /*[19][39]*/           VAL_|SCLR|PLAI|PEX2, 71,5,/*val20*/
        /*[20][42]*/         ESEQ|PEX2,
        /*[21][43]*/       EMAP,
        /*[22][44]*/       KEY_|SCLR|PLAI, 78,4,/*map1*/
        /*[23][47]*/       VAL_|ANCH|PEX2, 85,4,/*map1*/
        /*[24][50]*/       VAL_|BMAP|PEX2,
        /*[25][51]*/         KEY_|SCLR|PLAI, 92,4,/*key1*/
        /*[26][54]*/         VAL_|SCLR|PLAI|PEX2, 98,5,/*val11*/
        /*[27][57]*/       EMAP|PEX2,
        /*[28][58]*/       KEY_|SCLR|PLAI, 104,4,/*map2*/
        /*[29][61]*/       VAL_|ANCH|PEX2, 111,4,/*map2*/
        /*[30][64]*/       VAL_|BMAP|PEX2,
        /*[31][65]*/         KEY_|SCLR|PLAI, 118,4,/*key2*/
        /*[32][68]*/         VAL_|SCLR|PLAI|PEX2, 124,5,/*val12*/
        /*[33][71]*/       EMAP|PEX2,
        /*[34][72]*/       KEY_|SCLR|PLAI, 130,7,/*inherit*/
        /*[35][75]*/       VAL_|BMAP|PEX2,
        /*[36][76]*/         KEY_|SCLR|PLAI, 141,2,/*<<*/
        /*[37][79]*/         VAL_|ALIA|PEX2, 146,4,/*map1*/
        /*[38][82]*/         KEY_|SCLR|PLAI|PEX2, 153,4,/*seq0*/
        /*[39][85]*/         VAL_|BSEQ|PEX2,
        /*[40][86]*/           VAL_|SCLR|PLAI, 165,6,/*sval00*/
        /*[41][89]*/           VAL_|ANCH|PEX2, 179,6,/*sval01*/
        /*[42][92]*/           VAL_|SCLR|PLAI|PEX2, 186,6,/*sval01*/
        /*[43][95]*/         ESEQ|PEX2,
        /*[44][96]*/         KEY_|SCLR|PLAI, 195,4,/*seq1*/
        /*[45][99]*/         VAL_|BSEQ|PEX2,
        /*[46][100]*/           VAL_|SCLR|PLAI, 207,6,/*sval10*/
        /*[47][103]*/           VAL_|ANCH|PEX2, 221,6,/*sval11*/
        /*[48][106]*/           VAL_|SCLR|PLAI|PEX2, 228,6,/*sval11*/
        /*[49][109]*/         ESEQ|PEX2,
        /*[50][110]*/         KEY_|ALIA, 238,6,/*sval01*/
        /*[51][113]*/         VAL_|ALIA|PEX2, 248,6,/*sval11*/
        /*[52][116]*/         KEY_|SCLR|PLAI|PEX2, 257,2,/*<<*/
        /*[53][119]*/         VAL_|ALIA|PEX2, 262,4,/*map0*/
        /*[54][122]*/       EMAP|PEX2,
        /*[55][123]*/     EMAP,
        /*[56][124]*/   EDOC,
        /*[57][125]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[6][10]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[7][11]*/           VAL_|SCLR|PLAI, 21,5,/*val00*/
        /*[8][14]*/           VAL_|SCLR|PLAI|PEX2, 27,5,/*val00*/
        /*[9][17]*/         ESEQ|PEX2,
        /*[10][18]*/         KEY_|SCLR|PLAI, 36,4,/*key1*/
        /*[11][21]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[12][22]*/           VAL_|SCLR|PLAI, 43,5,/*val10*/
        /*[13][25]*/           VAL_|SCLR|PLAI|PEX2, 49,5,/*val10*/
        /*[14][28]*/         ESEQ|PEX2,
        /*[15][29]*/         KEY_|SCLR|PLAI, 58,4,/*key2*/
        /*[16][32]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[17][33]*/           VAL_|SCLR|PLAI, 65,5,/*val20*/
        /*[18][36]*/           VAL_|SCLR|PLAI|PEX2, 71,5,/*val20*/
        /*[19][39]*/         ESEQ|PEX2,
        /*[20][40]*/       EMAP,
        /*[21][41]*/       KEY_|SCLR|PLAI, 78,4,/*map1*/
        /*[22][44]*/       VAL_|BMAP|PEX2,
        /*[23][45]*/         KEY_|SCLR|PLAI, 92,4,/*key1*/
        /*[24][48]*/         VAL_|SCLR|PLAI|PEX2, 98,5,/*val11*/
        /*[25][51]*/       EMAP|PEX2,
        /*[26][52]*/       KEY_|SCLR|PLAI, 104,4,/*map2*/
        /*[27][55]*/       VAL_|BMAP|PEX2,
        /*[28][56]*/         KEY_|SCLR|PLAI, 118,4,/*key2*/
        /*[29][59]*/         VAL_|SCLR|PLAI|PEX2, 124,5,/*val12*/
        /*[30][62]*/       EMAP|PEX2,
        /*[31][63]*/       KEY_|SCLR|PLAI, 130,7,/*inherit*/
        /*[32][66]*/       VAL_|BMAP|PEX2,
        /*[33][67]*/         KEY_|SCLR|PLAI, 92,4,/*key1*/
        /*[34][70]*/         VAL_|SCLR|PLAI|PEX2, 98,5,/*val11*/
        /*[35][73]*/         KEY_|SCLR|PLAI|PEX2, 153,4,/*seq0*/
        /*[36][76]*/         VAL_|BSEQ|PEX2,
        /*[37][77]*/           VAL_|SCLR|PLAI, 165,6,/*sval00*/
        /*[38][80]*/           VAL_|SCLR|PLAI|PEX2, 186,6,/*sval01*/
        /*[39][83]*/         ESEQ|PEX2,
        /*[40][84]*/         KEY_|SCLR|PLAI, 195,4,/*seq1*/
        /*[41][87]*/         VAL_|BSEQ|PEX2,
        /*[42][88]*/           VAL_|SCLR|PLAI, 207,6,/*sval10*/
        /*[43][91]*/           VAL_|SCLR|PLAI|PEX2, 228,6,/*sval11*/
        /*[44][94]*/         ESEQ|PEX2,
        /*[45][95]*/         KEY_|SCLR|PLAI, 186,6,/*sval01*/
        /*[46][98]*/         VAL_|SCLR|PLAI|PEX2, 228,6,/*sval11*/
        /*[47][101]*/         KEY_|SCLR|PLAI|PEX2, 14,4,/*key0*/
        /*[48][104]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[49][105]*/           VAL_|SCLR|PLAI, 21,5,/*val00*/
        /*[50][108]*/           VAL_|SCLR|PLAI|PEX2, 27,5,/*val00*/
        /*[51][111]*/         ESEQ|PEX2,
        /*[52][112]*/         KEY_|SCLR|PLAI, 58,4,/*key2*/
        /*[53][115]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[54][116]*/           VAL_|SCLR|PLAI, 65,5,/*val20*/
        /*[55][119]*/           VAL_|SCLR|PLAI|PEX2, 71,5,/*val20*/
        /*[56][122]*/         ESEQ|PEX2,
        /*[57][123]*/       EMAP,
        /*[58][124]*/     EMAP,
        /*[59][125]*/   EDOC,
        /*[60][126]*/ ESTR,
    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}

TEST(ints_resolve, 9_inherit_merge_0_no_need_to_move_elements_maps)
{
    using namespace ievt;
    std::string src = ""
        "map0: &map0\n  key0: {key00: val00}\n  key1: {key10: val10}\n  key2: {val20: val20}\n"
        "map1: &map1\n  key1: val11\n"
        "map2: &map2\n  key2: val12\n"
        "inherit:\n"
        "  <<: *map1\n" // this uses same space
        "  seq0:\n    - sval00\n    - &sval01 sval01\n"
        "  seq1:\n    - sval10\n    - &sval11 sval11\n"
        "  *sval01 : *sval11\n"
        "  <<: *map0\n"
        "";
    std::string resolved = ""
        "map0:\n  key0: {key00: val00}\n  key1: {key10: val10}\n  key2: {val20: val20}\n"
        "map1:\n  key1: val11\n"
        "map2:\n  key2: val12\n"
        "inherit:\n"
        "  key1: val11\n"
        "  seq0:\n    - sval00\n    - sval01\n"
        "  seq1:\n    - sval10\n    - sval11\n"
        "  sval01: sval11\n"
        "  key0: {key00: val00}\n"
        "  key2: {val20: val20}\n"
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": {\"key00\": \"val00\"},\n"
        "    \"key1\": {\"key10\": \"val10\"},\n"
        "    \"key2\": {\"val20\": \"val20\"}\n"
        "  },\n"
        "  \"map1\": {\n"
        "    \"key1\": \"val11\"\n"
        "  },\n"
        "  \"map2\": {\n"
        "    \"key2\": \"val12\"\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"<<\": \"*map1\",\n"
        "    \"seq0\": [\n      \"sval00\",\n      \"sval01\"\n    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"*sval01\": \"*sval11\",\n"
        "    \"<<\": \"*map0\"\n"
        "  }\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": {\"key00\": \"val00\"},\n"
        "    \"key1\": {\"key10\": \"val10\"},\n"
        "    \"key2\": {\"val20\": \"val20\"}\n"
        "  },\n"
        "  \"map1\": {\n"
        "    \"key1\": \"val11\"\n"
        "  },\n"
        "  \"map2\": {\n"
        "    \"key2\": \"val12\"\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"key1\": \"val11\",\n"
        "    \"seq0\": [\n      \"sval00\",\n      \"sval01\"\n    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"sval01\": \"sval11\",\n"
        "    \"key0\": {\"key00\": \"val00\"},\n"
        "    \"key2\": {\"val20\": \"val20\"}\n"
        "  }\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 7,4,/*map0*/
        /*[5][9]*/       VAL_|BMAP|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[7][13]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[8][14]*/           KEY_|SCLR|PLAI, 21,5,/*key00*/
        /*[9][17]*/           VAL_|SCLR|PLAI|PEX2, 28,5,/*val00*/
        /*[10][20]*/         EMAP|PEX2,
        /*[11][21]*/         KEY_|SCLR|PLAI, 37,4,/*key1*/
        /*[12][24]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[13][25]*/           KEY_|SCLR|PLAI, 44,5,/*key10*/
        /*[14][28]*/           VAL_|SCLR|PLAI|PEX2, 51,5,/*val10*/
        /*[15][31]*/         EMAP|PEX2,
        /*[16][32]*/         KEY_|SCLR|PLAI, 60,4,/*key2*/
        /*[17][35]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[18][36]*/           KEY_|SCLR|PLAI, 67,5,/*val20*/
        /*[19][39]*/           VAL_|SCLR|PLAI|PEX2, 74,5,/*val20*/
        /*[20][42]*/         EMAP|PEX2,
        /*[21][43]*/       EMAP,
        /*[22][44]*/       KEY_|SCLR|PLAI, 81,4,/*map1*/
        /*[23][47]*/       VAL_|ANCH|PEX2, 88,4,/*map1*/
        /*[24][50]*/       VAL_|BMAP|PEX2,
        /*[25][51]*/         KEY_|SCLR|PLAI, 95,4,/*key1*/
        /*[26][54]*/         VAL_|SCLR|PLAI|PEX2, 101,5,/*val11*/
        /*[27][57]*/       EMAP|PEX2,
        /*[28][58]*/       KEY_|SCLR|PLAI, 107,4,/*map2*/
        /*[29][61]*/       VAL_|ANCH|PEX2, 114,4,/*map2*/
        /*[30][64]*/       VAL_|BMAP|PEX2,
        /*[31][65]*/         KEY_|SCLR|PLAI, 121,4,/*key2*/
        /*[32][68]*/         VAL_|SCLR|PLAI|PEX2, 127,5,/*val12*/
        /*[33][71]*/       EMAP|PEX2,
        /*[34][72]*/       KEY_|SCLR|PLAI, 133,7,/*inherit*/
        /*[35][75]*/       VAL_|BMAP|PEX2,
        /*[36][76]*/         KEY_|SCLR|PLAI, 144,2,/*<<*/
        /*[37][79]*/         VAL_|ALIA|PEX2, 149,4,/*map1*/
        /*[38][82]*/         KEY_|SCLR|PLAI|PEX2, 156,4,/*seq0*/
        /*[39][85]*/         VAL_|BSEQ|PEX2,
        /*[40][86]*/           VAL_|SCLR|PLAI, 168,6,/*sval00*/
        /*[41][89]*/           VAL_|ANCH|PEX2, 182,6,/*sval01*/
        /*[42][92]*/           VAL_|SCLR|PLAI|PEX2, 189,6,/*sval01*/
        /*[43][95]*/         ESEQ|PEX2,
        /*[44][96]*/         KEY_|SCLR|PLAI, 198,4,/*seq1*/
        /*[45][99]*/         VAL_|BSEQ|PEX2,
        /*[46][100]*/           VAL_|SCLR|PLAI, 210,6,/*sval10*/
        /*[47][103]*/           VAL_|ANCH|PEX2, 224,6,/*sval11*/
        /*[48][106]*/           VAL_|SCLR|PLAI|PEX2, 231,6,/*sval11*/
        /*[49][109]*/         ESEQ|PEX2,
        /*[50][110]*/         KEY_|ALIA, 241,6,/*sval01*/
        /*[51][113]*/         VAL_|ALIA|PEX2, 251,6,/*sval11*/
        /*[52][116]*/         KEY_|SCLR|PLAI|PEX2, 260,2,/*<<*/
        /*[53][119]*/         VAL_|ALIA|PEX2, 265,4,/*map0*/
        /*[54][122]*/       EMAP|PEX2,
        /*[55][123]*/     EMAP,
        /*[56][124]*/   EDOC,
        /*[57][125]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[6][10]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[7][11]*/           KEY_|SCLR|PLAI, 21,5,/*key00*/
        /*[8][14]*/           VAL_|SCLR|PLAI|PEX2, 28,5,/*val00*/
        /*[9][17]*/         EMAP|PEX2,
        /*[10][18]*/         KEY_|SCLR|PLAI, 37,4,/*key1*/
        /*[11][21]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[12][22]*/           KEY_|SCLR|PLAI, 44,5,/*key10*/
        /*[13][25]*/           VAL_|SCLR|PLAI|PEX2, 51,5,/*val10*/
        /*[14][28]*/         EMAP|PEX2,
        /*[15][29]*/         KEY_|SCLR|PLAI, 60,4,/*key2*/
        /*[16][32]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[17][33]*/           KEY_|SCLR|PLAI, 67,5,/*val20*/
        /*[18][36]*/           VAL_|SCLR|PLAI|PEX2, 74,5,/*val20*/
        /*[19][39]*/         EMAP|PEX2,
        /*[20][40]*/       EMAP,
        /*[21][41]*/       KEY_|SCLR|PLAI, 81,4,/*map1*/
        /*[22][44]*/       VAL_|BMAP|PEX2,
        /*[23][45]*/         KEY_|SCLR|PLAI, 95,4,/*key1*/
        /*[24][48]*/         VAL_|SCLR|PLAI|PEX2, 101,5,/*val11*/
        /*[25][51]*/       EMAP|PEX2,
        /*[26][52]*/       KEY_|SCLR|PLAI, 107,4,/*map2*/
        /*[27][55]*/       VAL_|BMAP|PEX2,
        /*[28][56]*/         KEY_|SCLR|PLAI, 121,4,/*key2*/
        /*[29][59]*/         VAL_|SCLR|PLAI|PEX2, 127,5,/*val12*/
        /*[30][62]*/       EMAP|PEX2,
        /*[31][63]*/       KEY_|SCLR|PLAI, 133,7,/*inherit*/
        /*[32][66]*/       VAL_|BMAP|PEX2,
        /*[33][67]*/         KEY_|SCLR|PLAI, 95,4,/*key1*/
        /*[34][70]*/         VAL_|SCLR|PLAI|PEX2, 101,5,/*val11*/
        /*[35][73]*/         KEY_|SCLR|PLAI|PEX2, 156,4,/*seq0*/
        /*[36][76]*/         VAL_|BSEQ|PEX2,
        /*[37][77]*/           VAL_|SCLR|PLAI, 168,6,/*sval00*/
        /*[38][80]*/           VAL_|SCLR|PLAI|PEX2, 189,6,/*sval01*/
        /*[39][83]*/         ESEQ|PEX2,
        /*[40][84]*/         KEY_|SCLR|PLAI, 198,4,/*seq1*/
        /*[41][87]*/         VAL_|BSEQ|PEX2,
        /*[42][88]*/           VAL_|SCLR|PLAI, 210,6,/*sval10*/
        /*[43][91]*/           VAL_|SCLR|PLAI|PEX2, 231,6,/*sval11*/
        /*[44][94]*/         ESEQ|PEX2,
        /*[45][95]*/         KEY_|SCLR|PLAI, 189,6,/*sval01*/
        /*[46][98]*/         VAL_|SCLR|PLAI|PEX2, 231,6,/*sval11*/
        /*[47][101]*/         KEY_|SCLR|PLAI|PEX2, 14,4,/*key0*/
        /*[48][104]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[49][105]*/           KEY_|SCLR|PLAI, 21,5,/*key00*/
        /*[50][108]*/           VAL_|SCLR|PLAI|PEX2, 28,5,/*val00*/
        /*[51][111]*/         EMAP|PEX2,
        /*[52][112]*/         KEY_|SCLR|PLAI, 60,4,/*key2*/
        /*[53][115]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[54][116]*/           KEY_|SCLR|PLAI, 67,5,/*val20*/
        /*[55][119]*/           VAL_|SCLR|PLAI|PEX2, 74,5,/*val20*/
        /*[56][122]*/         EMAP|PEX2,
        /*[57][123]*/       EMAP,
        /*[58][124]*/     EMAP,
        /*[59][125]*/   EDOC,
        /*[60][126]*/ ESTR,
    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}



//-----------------------------------------------------------------------------

TEST(ints_resolve, 10_inherit_merge_1_move_elements_back)
{
    using namespace ievt;
    std::string src = ""
        "map0: &map0\n  key0: val00\n  key1: val10\n  key2: val20\n"
        "map1: &map1\n  key1: val11\n"
        "map2: &map2\n  key1: val12\n"
        "inherit:\n"
        "  <<: [*map1,*map2]\n" // this uses less space
        "  seq0:\n    - sval00\n    - &sval01 sval01\n"
        "  seq1:\n    - sval10\n    - &sval11 sval11\n"
        "  *sval01 : *sval11\n"
        "";
    std::string resolved = ""
        "map0:\n  key0: val00\n  key1: val10\n  key2: val20\n"
        "map1:\n  key1: val11\n"
        "map2:\n  key1: val12\n"
        "inherit:\n"
        "  key1: val11\n"
        "  seq0:\n    - sval00\n    - sval01\n"
        "  seq1:\n    - sval10\n    - sval11\n"
        "  sval01: sval11\n"
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {\n    \"key0\": \"val00\",\n    \"key1\": \"val10\",\n    \"key2\": \"val20\"\n  },\n"
        "  \"map1\": {\n    \"key1\": \"val11\"\n  },\n"
        "  \"map2\": {\n    \"key1\": \"val12\"\n  },\n"
        "  \"inherit\": {\n"
        "    \"<<\": [\"*map1\",\"*map2\"],\n"
        "    \"seq0\": [\n      \"sval00\",\n      \"sval01\"\n    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"*sval01\": \"*sval11\"\n"
        "  }\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {\n    \"key0\": \"val00\",\n    \"key1\": \"val10\",\n    \"key2\": \"val20\"\n  },\n"
        "  \"map1\": {\n    \"key1\": \"val11\"\n  },\n"
        "  \"map2\": {\n    \"key1\": \"val12\"\n  },\n"
        "  \"inherit\": {\n"
        "    \"key1\": \"val11\",\n"
        "    \"seq0\": [\n      \"sval00\",\n      \"sval01\"\n    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"sval01\": \"sval11\"\n"
        "  }\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 7,4,/*map0*/
        /*[5][9]*/       VAL_|BMAP|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 20,5,/*val00*/
        /*[8][16]*/         KEY_|SCLR|PLAI|PEX2, 28,4,/*key1*/
        /*[9][19]*/         VAL_|SCLR|PLAI|PEX2, 34,5,/*val10*/
        /*[10][22]*/         KEY_|SCLR|PLAI|PEX2, 42,4,/*key2*/
        /*[11][25]*/         VAL_|SCLR|PLAI|PEX2, 48,5,/*val20*/
        /*[12][28]*/       EMAP|PEX2,
        /*[13][29]*/       KEY_|SCLR|PLAI, 54,4,/*map1*/
        /*[14][32]*/       VAL_|ANCH|PEX2, 61,4,/*map1*/
        /*[15][35]*/       VAL_|BMAP|PEX2,
        /*[16][36]*/         KEY_|SCLR|PLAI, 68,4,/*key1*/
        /*[17][39]*/         VAL_|SCLR|PLAI|PEX2, 74,5,/*val11*/
        /*[18][42]*/       EMAP|PEX2,
        /*[19][43]*/       KEY_|SCLR|PLAI, 80,4,/*map2*/
        /*[20][46]*/       VAL_|ANCH|PEX2, 87,4,/*map2*/
        /*[21][49]*/       VAL_|BMAP|PEX2,
        /*[22][50]*/         KEY_|SCLR|PLAI, 94,4,/*key1*/
        /*[23][53]*/         VAL_|SCLR|PLAI|PEX2, 100,5,/*val12*/
        /*[24][56]*/       EMAP|PEX2,
        /*[25][57]*/       KEY_|SCLR|PLAI, 106,7,/*inherit*/
        /*[26][60]*/       VAL_|BMAP|PEX2,
        /*[27][61]*/         KEY_|SCLR|PLAI, 117,2,/*<<*/
        /*[28][64]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[29][65]*/           VAL_|ALIA, 123,4,/*map1*/
        /*[30][68]*/           VAL_|ALIA|PEX2, 129,4,/*map2*/
        /*[31][71]*/         ESEQ|PEX2,
        /*[32][72]*/         KEY_|SCLR|PLAI, 137,4,/*seq0*/
        /*[33][75]*/         VAL_|BSEQ|PEX2,
        /*[34][76]*/           VAL_|SCLR|PLAI, 149,6,/*sval00*/
        /*[35][79]*/           VAL_|ANCH|PEX2, 163,6,/*sval01*/
        /*[36][82]*/           VAL_|SCLR|PLAI|PEX2, 170,6,/*sval01*/
        /*[37][85]*/         ESEQ|PEX2,
        /*[38][86]*/         KEY_|SCLR|PLAI, 179,4,/*seq1*/
        /*[39][89]*/         VAL_|BSEQ|PEX2,
        /*[40][90]*/           VAL_|SCLR|PLAI, 191,6,/*sval10*/
        /*[41][93]*/           VAL_|ANCH|PEX2, 205,6,/*sval11*/
        /*[42][96]*/           VAL_|SCLR|PLAI|PEX2, 212,6,/*sval11*/
        /*[43][99]*/         ESEQ|PEX2,
        /*[44][100]*/         KEY_|ALIA, 222,6,/*sval01*/
        /*[45][103]*/         VAL_|ALIA|PEX2, 232,6,/*sval11*/
        /*[46][106]*/       EMAP|PEX2,
        /*[47][107]*/     EMAP,
        /*[48][108]*/   EDOC,
        /*[49][109]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 20,5,/*val00*/
        /*[7][13]*/         KEY_|SCLR|PLAI|PEX2, 28,4,/*key1*/
        /*[8][16]*/         VAL_|SCLR|PLAI|PEX2, 34,5,/*val10*/
        /*[9][19]*/         KEY_|SCLR|PLAI|PEX2, 42,4,/*key2*/
        /*[10][22]*/         VAL_|SCLR|PLAI|PEX2, 48,5,/*val20*/
        /*[11][25]*/       EMAP|PEX2,
        /*[12][26]*/       KEY_|SCLR|PLAI, 54,4,/*map1*/
        /*[13][29]*/       VAL_|BMAP|PEX2,
        /*[14][30]*/         KEY_|SCLR|PLAI, 68,4,/*key1*/
        /*[15][33]*/         VAL_|SCLR|PLAI|PEX2, 74,5,/*val11*/
        /*[16][36]*/       EMAP|PEX2,
        /*[17][37]*/       KEY_|SCLR|PLAI, 80,4,/*map2*/
        /*[18][40]*/       VAL_|BMAP|PEX2,
        /*[19][41]*/         KEY_|SCLR|PLAI, 94,4,/*key1*/
        /*[20][44]*/         VAL_|SCLR|PLAI|PEX2, 100,5,/*val12*/
        /*[21][47]*/       EMAP|PEX2,
        /*[22][48]*/       KEY_|SCLR|PLAI, 106,7,/*inherit*/
        /*[23][51]*/       VAL_|BMAP|PEX2,
        /*[24][52]*/         KEY_|SCLR|PLAI, 68,4,/*key1*/
        /*[25][55]*/         VAL_|SCLR|PLAI|PEX2, 74,5,/*val11*/
        /*[26][58]*/         KEY_|SCLR|PLAI|PEX2, 137,4,/*seq0*/
        /*[27][61]*/         VAL_|BSEQ|PEX2,
        /*[28][62]*/           VAL_|SCLR|PLAI, 149,6,/*sval00*/
        /*[29][65]*/           VAL_|SCLR|PLAI|PEX2, 170,6,/*sval01*/
        /*[30][68]*/         ESEQ|PEX2,
        /*[31][69]*/         KEY_|SCLR|PLAI, 179,4,/*seq1*/
        /*[32][72]*/         VAL_|BSEQ|PEX2,
        /*[33][73]*/           VAL_|SCLR|PLAI, 191,6,/*sval10*/
        /*[34][76]*/           VAL_|SCLR|PLAI|PEX2, 212,6,/*sval11*/
        /*[35][79]*/         ESEQ|PEX2,
        /*[36][80]*/         KEY_|SCLR|PLAI, 170,6,/*sval01*/
        /*[37][83]*/         VAL_|SCLR|PLAI|PEX2, 212,6,/*sval11*/
        /*[38][86]*/       EMAP|PEX2,
        /*[39][87]*/     EMAP,
        /*[40][88]*/   EDOC,
        /*[41][89]*/ ESTR,
    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}

TEST(ints_resolve, 10_inherit_merge_1_move_elements_back_seqs)
{
    using namespace ievt;
    std::string src = ""
        "map0: &map0\n  key0: val00\n  key1: val10\n  key2: val20\n"
        "map1: &map1\n  key1: [sub11,val11]\n"
        "map2: &map2\n  key1: [sub12,val12]\n"
        "map3: &map3 {}\n"
        "inherit:\n"
        "  <<: [*map1,*map2,*map3]\n" // less space after resolving
        "  seq0:\n    - sval00\n    - &sval01 sval01\n"
        "  seq1:\n    - sval10\n    - &sval11 sval11\n"
        "  *sval01 : *sval11\n"
        "";
    std::string resolved = ""
        "map0:\n  key0: val00\n  key1: val10\n  key2: val20\n"
        "map1:\n  key1: [sub11,val11]\n"
        "map2:\n  key1: [sub12,val12]\n"
        "map3: {}\n"
        "inherit:\n"
        "  key1: [sub11,val11]\n"
        "  seq0:\n    - sval00\n    - sval01\n"
        "  seq1:\n    - sval10\n    - sval11\n"
        "  sval01: sval11\n"
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {\n    \"key0\": \"val00\",\n    \"key1\": \"val10\",\n    \"key2\": \"val20\"\n  },\n"
        "  \"map1\": {\n    \"key1\": [\"sub11\",\"val11\"]\n  },\n"
        "  \"map2\": {\n    \"key1\": [\"sub12\",\"val12\"]\n  },\n"
        "  \"map3\": {},\n"
        "  \"inherit\": {\n"
        "    \"<<\": [\"*map1\",\"*map2\",\"*map3\"],\n"
        "    \"seq0\": [\n      \"sval00\",\n      \"sval01\"\n    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"*sval01\": \"*sval11\"\n"
        "  }\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {\n    \"key0\": \"val00\",\n    \"key1\": \"val10\",\n    \"key2\": \"val20\"\n  },\n"
        "  \"map1\": {\n    \"key1\": [\"sub11\",\"val11\"]\n  },\n"
        "  \"map2\": {\n    \"key1\": [\"sub12\",\"val12\"]\n  },\n"
        "  \"map3\": {},\n"
        "  \"inherit\": {\n"
        "    \"key1\": [\"sub11\",\"val11\"],\n"
        "    \"seq0\": [\n      \"sval00\",\n      \"sval01\"\n    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"sval01\": \"sval11\"\n"
        "  }\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {

        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 7,4,/*map0*/
        /*[5][9]*/       VAL_|BMAP|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 20,5,/*val00*/
        /*[8][16]*/         KEY_|SCLR|PLAI|PEX2, 28,4,/*key1*/
        /*[9][19]*/         VAL_|SCLR|PLAI|PEX2, 34,5,/*val10*/
        /*[10][22]*/         KEY_|SCLR|PLAI|PEX2, 42,4,/*key2*/
        /*[11][25]*/         VAL_|SCLR|PLAI|PEX2, 48,5,/*val20*/
        /*[12][28]*/       EMAP|PEX2,
        /*[13][29]*/       KEY_|SCLR|PLAI, 54,4,/*map1*/
        /*[14][32]*/       VAL_|ANCH|PEX2, 61,4,/*map1*/
        /*[15][35]*/       VAL_|BMAP|PEX2,
        /*[16][36]*/         KEY_|SCLR|PLAI, 68,4,/*key1*/
        /*[17][39]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[18][40]*/           VAL_|SCLR|PLAI, 75,5,/*sub11*/
        /*[19][43]*/           VAL_|SCLR|PLAI|PEX2, 81,5,/*val11*/
        /*[20][46]*/         ESEQ|PEX2,
        /*[21][47]*/       EMAP,
        /*[22][48]*/       KEY_|SCLR|PLAI, 88,4,/*map2*/
        /*[23][51]*/       VAL_|ANCH|PEX2, 95,4,/*map2*/
        /*[24][54]*/       VAL_|BMAP|PEX2,
        /*[25][55]*/         KEY_|SCLR|PLAI, 102,4,/*key1*/
        /*[26][58]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[27][59]*/           VAL_|SCLR|PLAI, 109,5,/*sub12*/
        /*[28][62]*/           VAL_|SCLR|PLAI|PEX2, 115,5,/*val12*/
        /*[29][65]*/         ESEQ|PEX2,
        /*[30][66]*/       EMAP,
        /*[31][67]*/       KEY_|SCLR|PLAI, 122,4,/*map3*/
        /*[32][70]*/       VAL_|ANCH|PEX2, 129,4,/*map3*/
        /*[33][73]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[34][74]*/       EMAP,
        /*[35][75]*/       KEY_|SCLR|PLAI, 137,7,/*inherit*/
        /*[36][78]*/       VAL_|BMAP|PEX2,
        /*[37][79]*/         KEY_|SCLR|PLAI, 148,2,/*<<*/
        /*[38][82]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[39][83]*/           VAL_|ALIA, 154,4,/*map1*/
        /*[40][86]*/           VAL_|ALIA|PEX2, 160,4,/*map2*/
        /*[41][89]*/           VAL_|ALIA|PEX2, 166,4,/*map3*/
        /*[42][92]*/         ESEQ|PEX2,
        /*[43][93]*/         KEY_|SCLR|PLAI, 174,4,/*seq0*/
        /*[44][96]*/         VAL_|BSEQ|PEX2,
        /*[45][97]*/           VAL_|SCLR|PLAI, 186,6,/*sval00*/
        /*[46][100]*/           VAL_|ANCH|PEX2, 200,6,/*sval01*/
        /*[47][103]*/           VAL_|SCLR|PLAI|PEX2, 207,6,/*sval01*/
        /*[48][106]*/         ESEQ|PEX2,
        /*[49][107]*/         KEY_|SCLR|PLAI, 216,4,/*seq1*/
        /*[50][110]*/         VAL_|BSEQ|PEX2,
        /*[51][111]*/           VAL_|SCLR|PLAI, 228,6,/*sval10*/
        /*[52][114]*/           VAL_|ANCH|PEX2, 242,6,/*sval11*/
        /*[53][117]*/           VAL_|SCLR|PLAI|PEX2, 249,6,/*sval11*/
        /*[54][120]*/         ESEQ|PEX2,
        /*[55][121]*/         KEY_|ALIA, 259,6,/*sval01*/
        /*[56][124]*/         VAL_|ALIA|PEX2, 269,6,/*sval11*/
        /*[57][127]*/       EMAP|PEX2,
        /*[58][128]*/     EMAP,
        /*[59][129]*/   EDOC,
        /*[60][130]*/ ESTR,

    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 20,5,/*val00*/
        /*[7][13]*/         KEY_|SCLR|PLAI|PEX2, 28,4,/*key1*/
        /*[8][16]*/         VAL_|SCLR|PLAI|PEX2, 34,5,/*val10*/
        /*[9][19]*/         KEY_|SCLR|PLAI|PEX2, 42,4,/*key2*/
        /*[10][22]*/         VAL_|SCLR|PLAI|PEX2, 48,5,/*val20*/
        /*[11][25]*/       EMAP|PEX2,
        /*[12][26]*/       KEY_|SCLR|PLAI, 54,4,/*map1*/
        /*[13][29]*/       VAL_|BMAP|PEX2,
        /*[14][30]*/         KEY_|SCLR|PLAI, 68,4,/*key1*/
        /*[15][33]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[16][34]*/           VAL_|SCLR|PLAI, 75,5,/*sub11*/
        /*[17][37]*/           VAL_|SCLR|PLAI|PEX2, 81,5,/*val11*/
        /*[18][40]*/         ESEQ|PEX2,
        /*[19][41]*/       EMAP,
        /*[20][42]*/       KEY_|SCLR|PLAI, 88,4,/*map2*/
        /*[21][45]*/       VAL_|BMAP|PEX2,
        /*[22][46]*/         KEY_|SCLR|PLAI, 102,4,/*key1*/
        /*[23][49]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[24][50]*/           VAL_|SCLR|PLAI, 109,5,/*sub12*/
        /*[25][53]*/           VAL_|SCLR|PLAI|PEX2, 115,5,/*val12*/
        /*[26][56]*/         ESEQ|PEX2,
        /*[27][57]*/       EMAP,
        /*[28][58]*/       KEY_|SCLR|PLAI, 122,4,/*map3*/
        /*[29][61]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[30][62]*/       EMAP,
        /*[31][63]*/       KEY_|SCLR|PLAI, 137,7,/*inherit*/
        /*[32][66]*/       VAL_|BMAP|PEX2,
        /*[33][67]*/         KEY_|SCLR|PLAI, 68,4,/*key1*/
        /*[34][70]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[35][71]*/           VAL_|SCLR|PLAI, 75,5,/*sub11*/
        /*[36][74]*/           VAL_|SCLR|PLAI|PEX2, 81,5,/*val11*/
        /*[37][77]*/         ESEQ|PEX2,
        /*[38][78]*/         KEY_|SCLR|PLAI, 174,4,/*seq0*/
        /*[39][81]*/         VAL_|BSEQ|PEX2,
        /*[40][82]*/           VAL_|SCLR|PLAI, 186,6,/*sval00*/
        /*[41][85]*/           VAL_|SCLR|PLAI|PEX2, 207,6,/*sval01*/
        /*[42][88]*/         ESEQ|PEX2,
        /*[43][89]*/         KEY_|SCLR|PLAI, 216,4,/*seq1*/
        /*[44][92]*/         VAL_|BSEQ|PEX2,
        /*[45][93]*/           VAL_|SCLR|PLAI, 228,6,/*sval10*/
        /*[46][96]*/           VAL_|SCLR|PLAI|PEX2, 249,6,/*sval11*/
        /*[47][99]*/         ESEQ|PEX2,
        /*[48][100]*/         KEY_|SCLR|PLAI, 207,6,/*sval01*/
        /*[49][103]*/         VAL_|SCLR|PLAI|PEX2, 249,6,/*sval11*/
        /*[50][106]*/       EMAP|PEX2,
        /*[51][107]*/     EMAP,
        /*[52][108]*/   EDOC,
        /*[53][109]*/ ESTR,
    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}

TEST(ints_resolve, 10_inherit_merge_1_move_elements_back_maps)
{
    using namespace ievt;
    std::string src = ""
        "map0: &map0\n  key0: val00\n  key1: val10\n  key2: val20\n"
        "map1: &map1\n  key1: {sub11: val11}\n"
        "map2: &map2\n  key1: {sub11: val12}\n"
        "map3: &map3 {}\n"
        "inherit:\n"
        "  <<: [*map1,*map2,*map3]\n" // less space after resolving
        "  seq0:\n    - sval00\n    - &sval01 sval01\n"
        "  seq1:\n    - sval10\n    - &sval11 sval11\n"
        "  *sval01 : *sval11\n"
        "";
    std::string resolved = ""
        "map0:\n  key0: val00\n  key1: val10\n  key2: val20\n"
        "map1:\n  key1: {sub11: val11}\n"
        "map2:\n  key1: {sub11: val12}\n"
        "map3: {}\n"
        "inherit:\n"
        "  key1: {sub11: val11}\n"
        "  seq0:\n    - sval00\n    - sval01\n"
        "  seq1:\n    - sval10\n    - sval11\n"
        "  sval01: sval11\n"
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {\n    \"key0\": \"val00\",\n    \"key1\": \"val10\",\n    \"key2\": \"val20\"\n  },\n"
        "  \"map1\": {\n    \"key1\": {\"sub11\": \"val11\"}\n  },\n"
        "  \"map2\": {\n    \"key1\": {\"sub11\": \"val12\"}\n  },\n"
        "  \"map3\": {},\n"
        "  \"inherit\": {\n"
        "    \"<<\": [\"*map1\",\"*map2\",\"*map3\"],\n"
        "    \"seq0\": [\n      \"sval00\",\n      \"sval01\"\n    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"*sval01\": \"*sval11\"\n"
        "  }\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {\n    \"key0\": \"val00\",\n    \"key1\": \"val10\",\n    \"key2\": \"val20\"\n  },\n"
        "  \"map1\": {\n    \"key1\": {\"sub11\": \"val11\"}\n  },\n"
        "  \"map2\": {\n    \"key1\": {\"sub11\": \"val12\"}\n  },\n"
        "  \"map3\": {},\n"
        "  \"inherit\": {\n"
        "    \"key1\": {\"sub11\": \"val11\"},\n"
        "    \"seq0\": [\n      \"sval00\",\n      \"sval01\"\n    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"sval01\": \"sval11\"\n"
        "  }\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 7,4,/*map0*/
        /*[5][9]*/       VAL_|BMAP|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 20,5,/*val00*/
        /*[8][16]*/         KEY_|SCLR|PLAI|PEX2, 28,4,/*key1*/
        /*[9][19]*/         VAL_|SCLR|PLAI|PEX2, 34,5,/*val10*/
        /*[10][22]*/         KEY_|SCLR|PLAI|PEX2, 42,4,/*key2*/
        /*[11][25]*/         VAL_|SCLR|PLAI|PEX2, 48,5,/*val20*/
        /*[12][28]*/       EMAP|PEX2,
        /*[13][29]*/       KEY_|SCLR|PLAI, 54,4,/*map1*/
        /*[14][32]*/       VAL_|ANCH|PEX2, 61,4,/*map1*/
        /*[15][35]*/       VAL_|BMAP|PEX2,
        /*[16][36]*/         KEY_|SCLR|PLAI, 68,4,/*key1*/
        /*[17][39]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[18][40]*/           KEY_|SCLR|PLAI, 75,5,/*sub11*/
        /*[19][43]*/           VAL_|SCLR|PLAI|PEX2, 82,5,/*val11*/
        /*[20][46]*/         EMAP|PEX2,
        /*[21][47]*/       EMAP,
        /*[22][48]*/       KEY_|SCLR|PLAI, 89,4,/*map2*/
        /*[23][51]*/       VAL_|ANCH|PEX2, 96,4,/*map2*/
        /*[24][54]*/       VAL_|BMAP|PEX2,
        /*[25][55]*/         KEY_|SCLR|PLAI, 103,4,/*key1*/
        /*[26][58]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[27][59]*/           KEY_|SCLR|PLAI, 110,5,/*sub11*/
        /*[28][62]*/           VAL_|SCLR|PLAI|PEX2, 117,5,/*val12*/
        /*[29][65]*/         EMAP|PEX2,
        /*[30][66]*/       EMAP,
        /*[31][67]*/       KEY_|SCLR|PLAI, 124,4,/*map3*/
        /*[32][70]*/       VAL_|ANCH|PEX2, 131,4,/*map3*/
        /*[33][73]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[34][74]*/       EMAP,
        /*[35][75]*/       KEY_|SCLR|PLAI, 139,7,/*inherit*/
        /*[36][78]*/       VAL_|BMAP|PEX2,
        /*[37][79]*/         KEY_|SCLR|PLAI, 150,2,/*<<*/
        /*[38][82]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[39][83]*/           VAL_|ALIA, 156,4,/*map1*/
        /*[40][86]*/           VAL_|ALIA|PEX2, 162,4,/*map2*/
        /*[41][89]*/           VAL_|ALIA|PEX2, 168,4,/*map3*/
        /*[42][92]*/         ESEQ|PEX2,
        /*[43][93]*/         KEY_|SCLR|PLAI, 176,4,/*seq0*/
        /*[44][96]*/         VAL_|BSEQ|PEX2,
        /*[45][97]*/           VAL_|SCLR|PLAI, 188,6,/*sval00*/
        /*[46][100]*/           VAL_|ANCH|PEX2, 202,6,/*sval01*/
        /*[47][103]*/           VAL_|SCLR|PLAI|PEX2, 209,6,/*sval01*/
        /*[48][106]*/         ESEQ|PEX2,
        /*[49][107]*/         KEY_|SCLR|PLAI, 218,4,/*seq1*/
        /*[50][110]*/         VAL_|BSEQ|PEX2,
        /*[51][111]*/           VAL_|SCLR|PLAI, 230,6,/*sval10*/
        /*[52][114]*/           VAL_|ANCH|PEX2, 244,6,/*sval11*/
        /*[53][117]*/           VAL_|SCLR|PLAI|PEX2, 251,6,/*sval11*/
        /*[54][120]*/         ESEQ|PEX2,
        /*[55][121]*/         KEY_|ALIA, 261,6,/*sval01*/
        /*[56][124]*/         VAL_|ALIA|PEX2, 271,6,/*sval11*/
        /*[57][127]*/       EMAP|PEX2,
        /*[58][128]*/     EMAP,
        /*[59][129]*/   EDOC,
        /*[60][130]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 20,5,/*val00*/
        /*[7][13]*/         KEY_|SCLR|PLAI|PEX2, 28,4,/*key1*/
        /*[8][16]*/         VAL_|SCLR|PLAI|PEX2, 34,5,/*val10*/
        /*[9][19]*/         KEY_|SCLR|PLAI|PEX2, 42,4,/*key2*/
        /*[10][22]*/         VAL_|SCLR|PLAI|PEX2, 48,5,/*val20*/
        /*[11][25]*/       EMAP|PEX2,
        /*[12][26]*/       KEY_|SCLR|PLAI, 54,4,/*map1*/
        /*[13][29]*/       VAL_|BMAP|PEX2,
        /*[14][30]*/         KEY_|SCLR|PLAI, 68,4,/*key1*/
        /*[15][33]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[16][34]*/           KEY_|SCLR|PLAI, 75,5,/*sub11*/
        /*[17][37]*/           VAL_|SCLR|PLAI|PEX2, 82,5,/*val11*/
        /*[18][40]*/         EMAP|PEX2,
        /*[19][41]*/       EMAP,
        /*[20][42]*/       KEY_|SCLR|PLAI, 89,4,/*map2*/
        /*[21][45]*/       VAL_|BMAP|PEX2,
        /*[22][46]*/         KEY_|SCLR|PLAI, 103,4,/*key1*/
        /*[23][49]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[24][50]*/           KEY_|SCLR|PLAI, 110,5,/*sub11*/
        /*[25][53]*/           VAL_|SCLR|PLAI|PEX2, 117,5,/*val12*/
        /*[26][56]*/         EMAP|PEX2,
        /*[27][57]*/       EMAP,
        /*[28][58]*/       KEY_|SCLR|PLAI, 124,4,/*map3*/
        /*[29][61]*/       VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[30][62]*/       EMAP,
        /*[31][63]*/       KEY_|SCLR|PLAI, 139,7,/*inherit*/
        /*[32][66]*/       VAL_|BMAP|PEX2,
        /*[33][67]*/         KEY_|SCLR|PLAI, 68,4,/*key1*/
        /*[34][70]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[35][71]*/           KEY_|SCLR|PLAI, 75,5,/*sub11*/
        /*[36][74]*/           VAL_|SCLR|PLAI|PEX2, 82,5,/*val11*/
        /*[37][77]*/         EMAP|PEX2,
        /*[38][78]*/         KEY_|SCLR|PLAI, 176,4,/*seq0*/
        /*[39][81]*/         VAL_|BSEQ|PEX2,
        /*[40][82]*/           VAL_|SCLR|PLAI, 188,6,/*sval00*/
        /*[41][85]*/           VAL_|SCLR|PLAI|PEX2, 209,6,/*sval01*/
        /*[42][88]*/         ESEQ|PEX2,
        /*[43][89]*/         KEY_|SCLR|PLAI, 218,4,/*seq1*/
        /*[44][92]*/         VAL_|BSEQ|PEX2,
        /*[45][93]*/           VAL_|SCLR|PLAI, 230,6,/*sval10*/
        /*[46][96]*/           VAL_|SCLR|PLAI|PEX2, 251,6,/*sval11*/
        /*[47][99]*/         ESEQ|PEX2,
        /*[48][100]*/         KEY_|SCLR|PLAI, 209,6,/*sval01*/
        /*[49][103]*/         VAL_|SCLR|PLAI|PEX2, 251,6,/*sval11*/
        /*[50][106]*/       EMAP|PEX2,
        /*[51][107]*/     EMAP,
        /*[52][108]*/   EDOC,
        /*[53][109]*/ ESTR,

    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}


//-----------------------------------------------------------------------------

TEST(ints_resolve, 11_inherit_merge_2_have_to_move_forward)
{
    using namespace ievt;
    std::string src = ""
        "map0: &map0\n  key0: val00\n  key1: val10\n  key2: val20\n"
        "map1: &map1\n  key11: val11\n  key1: val11\n  key12: val12\n"
        "map2: &map2\n  key2: val22\n  key1: val21\n  key22: val22\n"
        "inherit:\n"
        "  <<: [*map0,*map1,*map2]\n" // causes move fwd
        "  seq0:\n    - sval00\n    - &sval01 sval01\n"
        "  seq1:\n    - sval10\n    - &sval11 sval11\n"
        "  *sval01 : *sval11\n"
        "";
    std::string resolved = ""
        "map0:\n  key0: val00\n  key1: val10\n  key2: val20\n"
        "map1:\n  key11: val11\n  key1: val11\n  key12: val12\n"
        "map2:\n  key2: val22\n  key1: val21\n  key22: val22\n"
        "inherit:\n"
        "  key0: val00\n"
        "  key1: val10\n"
        "  key2: val20\n"
        "  key11: val11\n"
        "  key12: val12\n"
        "  key22: val22\n"
        "  seq0:\n    - sval00\n    - sval01\n"
        "  seq1:\n    - sval10\n    - sval11\n"
        "  sval01: sval11\n"
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {\n    \"key0\": \"val00\",\n    \"key1\": \"val10\",\n    \"key2\": \"val20\"\n  },\n"
        "  \"map1\": {\n    \"key11\": \"val11\",\n    \"key1\": \"val11\",\n    \"key12\": \"val12\"\n  },\n"
        "  \"map2\": {\n    \"key2\": \"val22\",\n    \"key1\": \"val21\",\n    \"key22\": \"val22\"\n  },\n"
        "  \"inherit\": {\n"
        "    \"<<\": [\"*map0\",\"*map1\",\"*map2\"],\n"
        "    \"seq0\": [\n      \"sval00\",\n      \"sval01\"\n    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"*sval01\": \"*sval11\"\n"
        "  }\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {\n    \"key0\": \"val00\",\n    \"key1\": \"val10\",\n    \"key2\": \"val20\"\n  },\n"
        "  \"map1\": {\n    \"key11\": \"val11\",\n    \"key1\": \"val11\",\n    \"key12\": \"val12\"\n  },\n"
        "  \"map2\": {\n    \"key2\": \"val22\",\n    \"key1\": \"val21\",\n    \"key22\": \"val22\"\n  },\n"
        "  \"inherit\": {\n"
        "    \"key0\": \"val00\",\n"
        "    \"key1\": \"val10\",\n"
        "    \"key2\": \"val20\",\n"
        "    \"key11\": \"val11\",\n"
        "    \"key12\": \"val12\",\n"
        "    \"key22\": \"val22\",\n"
        "    \"seq0\": [\n      \"sval00\",\n      \"sval01\"\n    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"sval01\": \"sval11\"\n"
        "  }\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 7,4,/*map0*/
        /*[5][9]*/       VAL_|BMAP|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 20,5,/*val00*/
        /*[8][16]*/         KEY_|SCLR|PLAI|PEX2, 28,4,/*key1*/
        /*[9][19]*/         VAL_|SCLR|PLAI|PEX2, 34,5,/*val10*/
        /*[10][22]*/         KEY_|SCLR|PLAI|PEX2, 42,4,/*key2*/
        /*[11][25]*/         VAL_|SCLR|PLAI|PEX2, 48,5,/*val20*/
        /*[12][28]*/       EMAP|PEX2,
        /*[13][29]*/       KEY_|SCLR|PLAI, 54,4,/*map1*/
        /*[14][32]*/       VAL_|ANCH|PEX2, 61,4,/*map1*/
        /*[15][35]*/       VAL_|BMAP|PEX2,
        /*[16][36]*/         KEY_|SCLR|PLAI, 68,5,/*key11*/
        /*[17][39]*/         VAL_|SCLR|PLAI|PEX2, 75,5,/*val11*/
        /*[18][42]*/         KEY_|SCLR|PLAI|PEX2, 83,4,/*key1*/
        /*[19][45]*/         VAL_|SCLR|PLAI|PEX2, 89,5,/*val11*/
        /*[20][48]*/         KEY_|SCLR|PLAI|PEX2, 97,5,/*key12*/
        /*[21][51]*/         VAL_|SCLR|PLAI|PEX2, 104,5,/*val12*/
        /*[22][54]*/       EMAP|PEX2,
        /*[23][55]*/       KEY_|SCLR|PLAI, 110,4,/*map2*/
        /*[24][58]*/       VAL_|ANCH|PEX2, 117,4,/*map2*/
        /*[25][61]*/       VAL_|BMAP|PEX2,
        /*[26][62]*/         KEY_|SCLR|PLAI, 124,4,/*key2*/
        /*[27][65]*/         VAL_|SCLR|PLAI|PEX2, 130,5,/*val22*/
        /*[28][68]*/         KEY_|SCLR|PLAI|PEX2, 138,4,/*key1*/
        /*[29][71]*/         VAL_|SCLR|PLAI|PEX2, 144,5,/*val21*/
        /*[30][74]*/         KEY_|SCLR|PLAI|PEX2, 152,5,/*key22*/
        /*[31][77]*/         VAL_|SCLR|PLAI|PEX2, 159,5,/*val22*/
        /*[32][80]*/       EMAP|PEX2,
        /*[33][81]*/       KEY_|SCLR|PLAI, 165,7,/*inherit*/
        /*[34][84]*/       VAL_|BMAP|PEX2,
        /*[35][85]*/         KEY_|SCLR|PLAI, 176,2,/*<<*/
        /*[36][88]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[37][89]*/           VAL_|ALIA, 182,4,/*map0*/
        /*[38][92]*/           VAL_|ALIA|PEX2, 188,4,/*map1*/
        /*[39][95]*/           VAL_|ALIA|PEX2, 194,4,/*map2*/
        /*[40][98]*/         ESEQ|PEX2,
        /*[41][99]*/         KEY_|SCLR|PLAI, 202,4,/*seq0*/
        /*[42][102]*/         VAL_|BSEQ|PEX2,
        /*[43][103]*/           VAL_|SCLR|PLAI, 214,6,/*sval00*/
        /*[44][106]*/           VAL_|ANCH|PEX2, 228,6,/*sval01*/
        /*[45][109]*/           VAL_|SCLR|PLAI|PEX2, 235,6,/*sval01*/
        /*[46][112]*/         ESEQ|PEX2,
        /*[47][113]*/         KEY_|SCLR|PLAI, 244,4,/*seq1*/
        /*[48][116]*/         VAL_|BSEQ|PEX2,
        /*[49][117]*/           VAL_|SCLR|PLAI, 256,6,/*sval10*/
        /*[50][120]*/           VAL_|ANCH|PEX2, 270,6,/*sval11*/
        /*[51][123]*/           VAL_|SCLR|PLAI|PEX2, 277,6,/*sval11*/
        /*[52][126]*/         ESEQ|PEX2,
        /*[53][127]*/         KEY_|ALIA, 287,6,/*sval01*/
        /*[54][130]*/         VAL_|ALIA|PEX2, 297,6,/*sval11*/
        /*[55][133]*/       EMAP|PEX2,
        /*[56][134]*/     EMAP,
        /*[57][135]*/   EDOC,
        /*[58][136]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 20,5,/*val00*/
        /*[7][13]*/         KEY_|SCLR|PLAI|PEX2, 28,4,/*key1*/
        /*[8][16]*/         VAL_|SCLR|PLAI|PEX2, 34,5,/*val10*/
        /*[9][19]*/         KEY_|SCLR|PLAI|PEX2, 42,4,/*key2*/
        /*[10][22]*/         VAL_|SCLR|PLAI|PEX2, 48,5,/*val20*/
        /*[11][25]*/       EMAP|PEX2,
        /*[12][26]*/       KEY_|SCLR|PLAI, 54,4,/*map1*/
        /*[13][29]*/       VAL_|BMAP|PEX2,
        /*[14][30]*/         KEY_|SCLR|PLAI, 68,5,/*key11*/
        /*[15][33]*/         VAL_|SCLR|PLAI|PEX2, 75,5,/*val11*/
        /*[16][36]*/         KEY_|SCLR|PLAI|PEX2, 83,4,/*key1*/
        /*[17][39]*/         VAL_|SCLR|PLAI|PEX2, 89,5,/*val11*/
        /*[18][42]*/         KEY_|SCLR|PLAI|PEX2, 97,5,/*key12*/
        /*[19][45]*/         VAL_|SCLR|PLAI|PEX2, 104,5,/*val12*/
        /*[20][48]*/       EMAP|PEX2,
        /*[21][49]*/       KEY_|SCLR|PLAI, 110,4,/*map2*/
        /*[22][52]*/       VAL_|BMAP|PEX2,
        /*[23][53]*/         KEY_|SCLR|PLAI, 124,4,/*key2*/
        /*[24][56]*/         VAL_|SCLR|PLAI|PEX2, 130,5,/*val22*/
        /*[25][59]*/         KEY_|SCLR|PLAI|PEX2, 138,4,/*key1*/
        /*[26][62]*/         VAL_|SCLR|PLAI|PEX2, 144,5,/*val21*/
        /*[27][65]*/         KEY_|SCLR|PLAI|PEX2, 152,5,/*key22*/
        /*[28][68]*/         VAL_|SCLR|PLAI|PEX2, 159,5,/*val22*/
        /*[29][71]*/       EMAP|PEX2,
        /*[30][72]*/       KEY_|SCLR|PLAI, 165,7,/*inherit*/
        /*[31][75]*/       VAL_|BMAP|PEX2,
        /*[32][76]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[33][79]*/         VAL_|SCLR|PLAI|PEX2, 20,5,/*val00*/
        /*[34][82]*/         KEY_|SCLR|PLAI|PEX2, 28,4,/*key1*/
        /*[35][85]*/         VAL_|SCLR|PLAI|PEX2, 34,5,/*val10*/
        /*[36][88]*/         KEY_|SCLR|PLAI|PEX2, 42,4,/*key2*/
        /*[37][91]*/         VAL_|SCLR|PLAI|PEX2, 48,5,/*val20*/
        /*[38][94]*/         KEY_|SCLR|PLAI|PEX2, 68,5,/*key11*/
        /*[39][97]*/         VAL_|SCLR|PLAI|PEX2, 75,5,/*val11*/
        /*[40][100]*/         KEY_|SCLR|PLAI|PEX2, 97,5,/*key12*/
        /*[41][103]*/         VAL_|SCLR|PLAI|PEX2, 104,5,/*val12*/
        /*[42][106]*/         KEY_|SCLR|PLAI|PEX2, 152,5,/*key22*/
        /*[43][109]*/         VAL_|SCLR|PLAI|PEX2, 159,5,/*val22*/
        /*[44][112]*/         KEY_|SCLR|PLAI|PEX2, 202,4,/*seq0*/
        /*[45][115]*/         VAL_|BSEQ|PEX2,
        /*[46][116]*/           VAL_|SCLR|PLAI, 214,6,/*sval00*/
        /*[47][119]*/           VAL_|SCLR|PLAI|PEX2, 235,6,/*sval01*/
        /*[48][122]*/         ESEQ|PEX2,
        /*[49][123]*/         KEY_|SCLR|PLAI, 244,4,/*seq1*/
        /*[50][126]*/         VAL_|BSEQ|PEX2,
        /*[51][127]*/           VAL_|SCLR|PLAI, 256,6,/*sval10*/
        /*[52][130]*/           VAL_|SCLR|PLAI|PEX2, 277,6,/*sval11*/
        /*[53][133]*/         ESEQ|PEX2,
        /*[54][134]*/         KEY_|SCLR|PLAI, 235,6,/*sval01*/
        /*[55][137]*/         VAL_|SCLR|PLAI|PEX2, 277,6,/*sval11*/
        /*[56][140]*/       EMAP|PEX2,
        /*[57][141]*/     EMAP,
        /*[58][142]*/   EDOC,
        /*[59][143]*/ ESTR,
    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}

TEST(ints_resolve, 11_inherit_merge_2_have_to_move_forward_seqs)
{
    using namespace ievt;
    std::string src = ""
        "map0: &map0\n  key0: [val00,val00,val00,val00]\n  key1: [val10,val10,val10]\n  key2: [val20,val20,val20]\n"
        "map1: &map1\n  key11: [val11,val11,val11,val11]\n  key1: [val11,val11,val11]\n  key12: [val12,val12,val12]\n"
        "map2: &map2\n  key2: [val22,val22,val22,val22]\n  key1: [val21,val21,val21]\n  key22: [val22,val22,val22]\n"
        "inherit:\n"
        "  <<: [*map0,*map1,*map2]\n" // causes move fwd
        "  seq0:\n    - sval00\n    - &sval01 sval01\n"
        "  seq1:\n    - sval10\n    - &sval11 sval11\n"
        "  *sval01 : *sval11\n"
        "";
    std::string resolved = ""
        "map0:\n  key0: [val00,val00,val00,val00]\n  key1: [val10,val10,val10]\n  key2: [val20,val20,val20]\n"
        "map1:\n  key11: [val11,val11,val11,val11]\n  key1: [val11,val11,val11]\n  key12: [val12,val12,val12]\n"
        "map2:\n  key2: [val22,val22,val22,val22]\n  key1: [val21,val21,val21]\n  key22: [val22,val22,val22]\n"
        "inherit:\n"
        "  key0: [val00,val00,val00,val00]\n"
        "  key1: [val10,val10,val10]\n"
        "  key2: [val20,val20,val20]\n"
        "  key11: [val11,val11,val11,val11]\n"
        "  key12: [val12,val12,val12]\n"
        "  key22: [val22,val22,val22]\n"
        "  seq0:\n    - sval00\n    - sval01\n"
        "  seq1:\n    - sval10\n    - sval11\n"
        "  sval01: sval11\n"
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": [\"val00\",\"val00\",\"val00\",\"val00\"],\n"
        "    \"key1\": [\"val10\",\"val10\",\"val10\"],\n"
        "    \"key2\": [\"val20\",\"val20\",\"val20\"]\n"
        "  },\n"
        "  \"map1\": {\n"
        "    \"key11\": [\"val11\",\"val11\",\"val11\",\"val11\"],\n"
        "    \"key1\": [\"val11\",\"val11\",\"val11\"],\n"
        "    \"key12\": [\"val12\",\"val12\",\"val12\"]\n"
        "  },\n"
        "  \"map2\": {\n"
        "    \"key2\": [\"val22\",\"val22\",\"val22\",\"val22\"],\n"
        "    \"key1\": [\"val21\",\"val21\",\"val21\"],\n"
        "    \"key22\": [\"val22\",\"val22\",\"val22\"]\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"<<\": [\"*map0\",\"*map1\",\"*map2\"],\n"
        "    \"seq0\": [\n"
        "      \"sval00\",\n"
        "      \"sval01\"\n"
        "    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"*sval01\": \"*sval11\"\n"
        "  }\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": [\"val00\",\"val00\",\"val00\",\"val00\"],\n"
        "    \"key1\": [\"val10\",\"val10\",\"val10\"],\n"
        "    \"key2\": [\"val20\",\"val20\",\"val20\"]\n"
        "  },\n"
        "  \"map1\": {\n"
        "    \"key11\": [\"val11\",\"val11\",\"val11\",\"val11\"],\n"
        "    \"key1\": [\"val11\",\"val11\",\"val11\"],\n"
        "    \"key12\": [\"val12\",\"val12\",\"val12\"]\n"
        "  },\n"
        "  \"map2\": {\n"
        "    \"key2\": [\"val22\",\"val22\",\"val22\",\"val22\"],\n"
        "    \"key1\": [\"val21\",\"val21\",\"val21\"],\n"
        "    \"key22\": [\"val22\",\"val22\",\"val22\"]\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"key0\": [\"val00\",\"val00\",\"val00\",\"val00\"],\n"
        "    \"key1\": [\"val10\",\"val10\",\"val10\"],\n"
        "    \"key2\": [\"val20\",\"val20\",\"val20\"],\n"
        "    \"key11\": [\"val11\",\"val11\",\"val11\",\"val11\"],\n"
        "    \"key12\": [\"val12\",\"val12\",\"val12\"],\n"
        "    \"key22\": [\"val22\",\"val22\",\"val22\"],\n"
        "    \"seq0\": [\n      \"sval00\",\n      \"sval01\"\n    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"sval01\": \"sval11\"\n"
        "  }\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {

        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 7,4,/*map0*/
        /*[5][9]*/       VAL_|BMAP|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[7][13]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[8][14]*/           VAL_|SCLR|PLAI, 21,5,/*val00*/
        /*[9][17]*/           VAL_|SCLR|PLAI|PEX2, 27,5,/*val00*/
        /*[10][20]*/           VAL_|SCLR|PLAI|PEX2, 33,5,/*val00*/
        /*[11][23]*/           VAL_|SCLR|PLAI|PEX2, 39,5,/*val00*/
        /*[12][26]*/         ESEQ|PEX2,
        /*[13][27]*/         KEY_|SCLR|PLAI, 48,4,/*key1*/
        /*[14][30]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[15][31]*/           VAL_|SCLR|PLAI, 55,5,/*val10*/
        /*[16][34]*/           VAL_|SCLR|PLAI|PEX2, 61,5,/*val10*/
        /*[17][37]*/           VAL_|SCLR|PLAI|PEX2, 67,5,/*val10*/
        /*[18][40]*/         ESEQ|PEX2,
        /*[19][41]*/         KEY_|SCLR|PLAI, 76,4,/*key2*/
        /*[20][44]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[21][45]*/           VAL_|SCLR|PLAI, 83,5,/*val20*/
        /*[22][48]*/           VAL_|SCLR|PLAI|PEX2, 89,5,/*val20*/
        /*[23][51]*/           VAL_|SCLR|PLAI|PEX2, 95,5,/*val20*/
        /*[24][54]*/         ESEQ|PEX2,
        /*[25][55]*/       EMAP,
        /*[26][56]*/       KEY_|SCLR|PLAI, 102,4,/*map1*/
        /*[27][59]*/       VAL_|ANCH|PEX2, 109,4,/*map1*/
        /*[28][62]*/       VAL_|BMAP|PEX2,
        /*[29][63]*/         KEY_|SCLR|PLAI, 116,5,/*key11*/
        /*[30][66]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[31][67]*/           VAL_|SCLR|PLAI, 124,5,/*val11*/
        /*[32][70]*/           VAL_|SCLR|PLAI|PEX2, 130,5,/*val11*/
        /*[33][73]*/           VAL_|SCLR|PLAI|PEX2, 136,5,/*val11*/
        /*[34][76]*/           VAL_|SCLR|PLAI|PEX2, 142,5,/*val11*/
        /*[35][79]*/         ESEQ|PEX2,
        /*[36][80]*/         KEY_|SCLR|PLAI, 151,4,/*key1*/
        /*[37][83]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[38][84]*/           VAL_|SCLR|PLAI, 158,5,/*val11*/
        /*[39][87]*/           VAL_|SCLR|PLAI|PEX2, 164,5,/*val11*/
        /*[40][90]*/           VAL_|SCLR|PLAI|PEX2, 170,5,/*val11*/
        /*[41][93]*/         ESEQ|PEX2,
        /*[42][94]*/         KEY_|SCLR|PLAI, 179,5,/*key12*/
        /*[43][97]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[44][98]*/           VAL_|SCLR|PLAI, 187,5,/*val12*/
        /*[45][101]*/           VAL_|SCLR|PLAI|PEX2, 193,5,/*val12*/
        /*[46][104]*/           VAL_|SCLR|PLAI|PEX2, 199,5,/*val12*/
        /*[47][107]*/         ESEQ|PEX2,
        /*[48][108]*/       EMAP,
        /*[49][109]*/       KEY_|SCLR|PLAI, 206,4,/*map2*/
        /*[50][112]*/       VAL_|ANCH|PEX2, 213,4,/*map2*/
        /*[51][115]*/       VAL_|BMAP|PEX2,
        /*[52][116]*/         KEY_|SCLR|PLAI, 220,4,/*key2*/
        /*[53][119]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[54][120]*/           VAL_|SCLR|PLAI, 227,5,/*val22*/
        /*[55][123]*/           VAL_|SCLR|PLAI|PEX2, 233,5,/*val22*/
        /*[56][126]*/           VAL_|SCLR|PLAI|PEX2, 239,5,/*val22*/
        /*[57][129]*/           VAL_|SCLR|PLAI|PEX2, 245,5,/*val22*/
        /*[58][132]*/         ESEQ|PEX2,
        /*[59][133]*/         KEY_|SCLR|PLAI, 254,4,/*key1*/
        /*[60][136]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[61][137]*/           VAL_|SCLR|PLAI, 261,5,/*val21*/
        /*[62][140]*/           VAL_|SCLR|PLAI|PEX2, 267,5,/*val21*/
        /*[63][143]*/           VAL_|SCLR|PLAI|PEX2, 273,5,/*val21*/
        /*[64][146]*/         ESEQ|PEX2,
        /*[65][147]*/         KEY_|SCLR|PLAI, 282,5,/*key22*/
        /*[66][150]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[67][151]*/           VAL_|SCLR|PLAI, 290,5,/*val22*/
        /*[68][154]*/           VAL_|SCLR|PLAI|PEX2, 296,5,/*val22*/
        /*[69][157]*/           VAL_|SCLR|PLAI|PEX2, 302,5,/*val22*/
        /*[70][160]*/         ESEQ|PEX2,
        /*[71][161]*/       EMAP,
        /*[72][162]*/       KEY_|SCLR|PLAI, 309,7,/*inherit*/
        /*[73][165]*/       VAL_|BMAP|PEX2,
        /*[74][166]*/         KEY_|SCLR|PLAI, 320,2,/*<<*/
        /*[75][169]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[76][170]*/           VAL_|ALIA, 326,4,/*map0*/
        /*[77][173]*/           VAL_|ALIA|PEX2, 332,4,/*map1*/
        /*[78][176]*/           VAL_|ALIA|PEX2, 338,4,/*map2*/
        /*[79][179]*/         ESEQ|PEX2,
        /*[80][180]*/         KEY_|SCLR|PLAI, 346,4,/*seq0*/
        /*[81][183]*/         VAL_|BSEQ|PEX2,
        /*[82][184]*/           VAL_|SCLR|PLAI, 358,6,/*sval00*/
        /*[83][187]*/           VAL_|ANCH|PEX2, 372,6,/*sval01*/
        /*[84][190]*/           VAL_|SCLR|PLAI|PEX2, 379,6,/*sval01*/
        /*[85][193]*/         ESEQ|PEX2,
        /*[86][194]*/         KEY_|SCLR|PLAI, 388,4,/*seq1*/
        /*[87][197]*/         VAL_|BSEQ|PEX2,
        /*[88][198]*/           VAL_|SCLR|PLAI, 400,6,/*sval10*/
        /*[89][201]*/           VAL_|ANCH|PEX2, 414,6,/*sval11*/
        /*[90][204]*/           VAL_|SCLR|PLAI|PEX2, 421,6,/*sval11*/
        /*[91][207]*/         ESEQ|PEX2,
        /*[92][208]*/         KEY_|ALIA, 431,6,/*sval01*/
        /*[93][211]*/         VAL_|ALIA|PEX2, 441,6,/*sval11*/
        /*[94][214]*/       EMAP|PEX2,
        /*[95][215]*/     EMAP,
        /*[96][216]*/   EDOC,
        /*[97][217]*/ ESTR,

    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[6][10]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[7][11]*/           VAL_|SCLR|PLAI, 21,5,/*val00*/
        /*[8][14]*/           VAL_|SCLR|PLAI|PEX2, 27,5,/*val00*/
        /*[9][17]*/           VAL_|SCLR|PLAI|PEX2, 33,5,/*val00*/
        /*[10][20]*/           VAL_|SCLR|PLAI|PEX2, 39,5,/*val00*/
        /*[11][23]*/         ESEQ|PEX2,
        /*[12][24]*/         KEY_|SCLR|PLAI, 48,4,/*key1*/
        /*[13][27]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[14][28]*/           VAL_|SCLR|PLAI, 55,5,/*val10*/
        /*[15][31]*/           VAL_|SCLR|PLAI|PEX2, 61,5,/*val10*/
        /*[16][34]*/           VAL_|SCLR|PLAI|PEX2, 67,5,/*val10*/
        /*[17][37]*/         ESEQ|PEX2,
        /*[18][38]*/         KEY_|SCLR|PLAI, 76,4,/*key2*/
        /*[19][41]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[20][42]*/           VAL_|SCLR|PLAI, 83,5,/*val20*/
        /*[21][45]*/           VAL_|SCLR|PLAI|PEX2, 89,5,/*val20*/
        /*[22][48]*/           VAL_|SCLR|PLAI|PEX2, 95,5,/*val20*/
        /*[23][51]*/         ESEQ|PEX2,
        /*[24][52]*/       EMAP,
        /*[25][53]*/       KEY_|SCLR|PLAI, 102,4,/*map1*/
        /*[26][56]*/       VAL_|BMAP|PEX2,
        /*[27][57]*/         KEY_|SCLR|PLAI, 116,5,/*key11*/
        /*[28][60]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[29][61]*/           VAL_|SCLR|PLAI, 124,5,/*val11*/
        /*[30][64]*/           VAL_|SCLR|PLAI|PEX2, 130,5,/*val11*/
        /*[31][67]*/           VAL_|SCLR|PLAI|PEX2, 136,5,/*val11*/
        /*[32][70]*/           VAL_|SCLR|PLAI|PEX2, 142,5,/*val11*/
        /*[33][73]*/         ESEQ|PEX2,
        /*[34][74]*/         KEY_|SCLR|PLAI, 151,4,/*key1*/
        /*[35][77]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[36][78]*/           VAL_|SCLR|PLAI, 158,5,/*val11*/
        /*[37][81]*/           VAL_|SCLR|PLAI|PEX2, 164,5,/*val11*/
        /*[38][84]*/           VAL_|SCLR|PLAI|PEX2, 170,5,/*val11*/
        /*[39][87]*/         ESEQ|PEX2,
        /*[40][88]*/         KEY_|SCLR|PLAI, 179,5,/*key12*/
        /*[41][91]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[42][92]*/           VAL_|SCLR|PLAI, 187,5,/*val12*/
        /*[43][95]*/           VAL_|SCLR|PLAI|PEX2, 193,5,/*val12*/
        /*[44][98]*/           VAL_|SCLR|PLAI|PEX2, 199,5,/*val12*/
        /*[45][101]*/         ESEQ|PEX2,
        /*[46][102]*/       EMAP,
        /*[47][103]*/       KEY_|SCLR|PLAI, 206,4,/*map2*/
        /*[48][106]*/       VAL_|BMAP|PEX2,
        /*[49][107]*/         KEY_|SCLR|PLAI, 220,4,/*key2*/
        /*[50][110]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[51][111]*/           VAL_|SCLR|PLAI, 227,5,/*val22*/
        /*[52][114]*/           VAL_|SCLR|PLAI|PEX2, 233,5,/*val22*/
        /*[53][117]*/           VAL_|SCLR|PLAI|PEX2, 239,5,/*val22*/
        /*[54][120]*/           VAL_|SCLR|PLAI|PEX2, 245,5,/*val22*/
        /*[55][123]*/         ESEQ|PEX2,
        /*[56][124]*/         KEY_|SCLR|PLAI, 254,4,/*key1*/
        /*[57][127]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[58][128]*/           VAL_|SCLR|PLAI, 261,5,/*val21*/
        /*[59][131]*/           VAL_|SCLR|PLAI|PEX2, 267,5,/*val21*/
        /*[60][134]*/           VAL_|SCLR|PLAI|PEX2, 273,5,/*val21*/
        /*[61][137]*/         ESEQ|PEX2,
        /*[62][138]*/         KEY_|SCLR|PLAI, 282,5,/*key22*/
        /*[63][141]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[64][142]*/           VAL_|SCLR|PLAI, 290,5,/*val22*/
        /*[65][145]*/           VAL_|SCLR|PLAI|PEX2, 296,5,/*val22*/
        /*[66][148]*/           VAL_|SCLR|PLAI|PEX2, 302,5,/*val22*/
        /*[67][151]*/         ESEQ|PEX2,
        /*[68][152]*/       EMAP,
        /*[69][153]*/       KEY_|SCLR|PLAI, 309,7,/*inherit*/
        /*[70][156]*/       VAL_|BMAP|PEX2,
        /*[71][157]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[72][160]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[73][161]*/           VAL_|SCLR|PLAI, 21,5,/*val00*/
        /*[74][164]*/           VAL_|SCLR|PLAI|PEX2, 27,5,/*val00*/
        /*[75][167]*/           VAL_|SCLR|PLAI|PEX2, 33,5,/*val00*/
        /*[76][170]*/           VAL_|SCLR|PLAI|PEX2, 39,5,/*val00*/
        /*[77][173]*/         ESEQ|PEX2,
        /*[78][174]*/         KEY_|SCLR|PLAI, 48,4,/*key1*/
        /*[79][177]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[80][178]*/           VAL_|SCLR|PLAI, 55,5,/*val10*/
        /*[81][181]*/           VAL_|SCLR|PLAI|PEX2, 61,5,/*val10*/
        /*[82][184]*/           VAL_|SCLR|PLAI|PEX2, 67,5,/*val10*/
        /*[83][187]*/         ESEQ|PEX2,
        /*[84][188]*/         KEY_|SCLR|PLAI, 76,4,/*key2*/
        /*[85][191]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[86][192]*/           VAL_|SCLR|PLAI, 83,5,/*val20*/
        /*[87][195]*/           VAL_|SCLR|PLAI|PEX2, 89,5,/*val20*/
        /*[88][198]*/           VAL_|SCLR|PLAI|PEX2, 95,5,/*val20*/
        /*[89][201]*/         ESEQ|PEX2,
        /*[90][202]*/         KEY_|SCLR|PLAI, 116,5,/*key11*/
        /*[91][205]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[92][206]*/           VAL_|SCLR|PLAI, 124,5,/*val11*/
        /*[93][209]*/           VAL_|SCLR|PLAI|PEX2, 130,5,/*val11*/
        /*[94][212]*/           VAL_|SCLR|PLAI|PEX2, 136,5,/*val11*/
        /*[95][215]*/           VAL_|SCLR|PLAI|PEX2, 142,5,/*val11*/
        /*[96][218]*/         ESEQ|PEX2,
        /*[97][219]*/         KEY_|SCLR|PLAI, 179,5,/*key12*/
        /*[98][222]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[99][223]*/           VAL_|SCLR|PLAI, 187,5,/*val12*/
        /*[100][226]*/           VAL_|SCLR|PLAI|PEX2, 193,5,/*val12*/
        /*[101][229]*/           VAL_|SCLR|PLAI|PEX2, 199,5,/*val12*/
        /*[102][232]*/         ESEQ|PEX2,
        /*[103][233]*/         KEY_|SCLR|PLAI, 282,5,/*key22*/
        /*[104][236]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[105][237]*/           VAL_|SCLR|PLAI, 290,5,/*val22*/
        /*[106][240]*/           VAL_|SCLR|PLAI|PEX2, 296,5,/*val22*/
        /*[107][243]*/           VAL_|SCLR|PLAI|PEX2, 302,5,/*val22*/
        /*[108][246]*/         ESEQ|PEX2,
        /*[109][247]*/         KEY_|SCLR|PLAI, 346,4,/*seq0*/
        /*[110][250]*/         VAL_|BSEQ|PEX2,
        /*[111][251]*/           VAL_|SCLR|PLAI, 358,6,/*sval00*/
        /*[112][254]*/           VAL_|SCLR|PLAI|PEX2, 379,6,/*sval01*/
        /*[113][257]*/         ESEQ|PEX2,
        /*[114][258]*/         KEY_|SCLR|PLAI, 388,4,/*seq1*/
        /*[115][261]*/         VAL_|BSEQ|PEX2,
        /*[116][262]*/           VAL_|SCLR|PLAI, 400,6,/*sval10*/
        /*[117][265]*/           VAL_|SCLR|PLAI|PEX2, 421,6,/*sval11*/
        /*[118][268]*/         ESEQ|PEX2,
        /*[119][269]*/         KEY_|SCLR|PLAI, 379,6,/*sval01*/
        /*[120][272]*/         VAL_|SCLR|PLAI|PEX2, 421,6,/*sval11*/
        /*[121][275]*/       EMAP|PEX2,
        /*[122][276]*/     EMAP,
        /*[123][277]*/   EDOC,
        /*[124][278]*/ ESTR,

    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}

TEST(ints_resolve, 11_inherit_merge_2_have_to_move_forward_maps)
{
    using namespace ievt;
    std::string src = ""
        "map0: &map0\n  key0: {val00: val00,val00: val00}\n  key1: {val10: val10}\n  key2: {val20: val20}\n"
        "map1: &map1\n  key11: {val11: val11,val11: val11}\n  key1: {val11: val11}\n  key12: {val12: val12}\n"
        "map2: &map2\n  key2: {val22: val22,val22: val22}\n  key1: {val21: val21}\n  key22: {val22: val22}\n"
        "inherit:\n"
        "  <<: [*map0,*map1,*map2]\n" // causes move fwd
        "  seq0:\n    - sval00\n    - &sval01 sval01\n"
        "  seq1:\n    - sval10\n    - &sval11 sval11\n"
        "  *sval01 : *sval11\n"
        "";
    std::string resolved = ""
        "map0:\n  key0: {val00: val00,val00: val00}\n  key1: {val10: val10}\n  key2: {val20: val20}\n"
        "map1:\n  key11: {val11: val11,val11: val11}\n  key1: {val11: val11}\n  key12: {val12: val12}\n"
        "map2:\n  key2: {val22: val22,val22: val22}\n  key1: {val21: val21}\n  key22: {val22: val22}\n"
        "inherit:\n"
        "  key0: {val00: val00,val00: val00}\n"
        "  key1: {val10: val10}\n"
        "  key2: {val20: val20}\n"
        "  key11: {val11: val11,val11: val11}\n"
        "  key12: {val12: val12}\n"
        "  key22: {val22: val22}\n"
        "  seq0:\n    - sval00\n    - sval01\n"
        "  seq1:\n    - sval10\n    - sval11\n"
        "  sval01: sval11\n"
        "";
    std::string json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": {\"val00\": \"val00\",\"val00\": \"val00\"},\n"
        "    \"key1\": {\"val10\": \"val10\"},\n"
        "    \"key2\": {\"val20\": \"val20\"}\n"
        "  },\n"
        "  \"map1\": {\n"
        "    \"key11\": {\"val11\": \"val11\",\"val11\": \"val11\"},\n"
        "    \"key1\": {\"val11\": \"val11\"},\n"
        "    \"key12\": {\"val12\": \"val12\"}\n"
        "  },\n"
        "  \"map2\": {\n"
        "    \"key2\": {\"val22\": \"val22\",\"val22\": \"val22\"},\n"
        "    \"key1\": {\"val21\": \"val21\"},\n"
        "    \"key22\": {\"val22\": \"val22\"}\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"<<\": [\"*map0\",\"*map1\",\"*map2\"],\n"
        "    \"seq0\": [\n"
        "      \"sval00\",\n"
        "      \"sval01\"\n"
        "    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"*sval01\": \"*sval11\"\n"
        "  }\n"
        "}\n"
        "";
    std::string resolved_json = ""
        "{\n"
        "  \"map0\": {\n"
        "    \"key0\": {\"val00\": \"val00\",\"val00\": \"val00\"},\n"
        "    \"key1\": {\"val10\": \"val10\"},\n"
        "    \"key2\": {\"val20\": \"val20\"}\n"
        "  },\n"
        "  \"map1\": {\n"
        "    \"key11\": {\"val11\": \"val11\",\"val11\": \"val11\"},\n"
        "    \"key1\": {\"val11\": \"val11\"},\n"
        "    \"key12\": {\"val12\": \"val12\"}\n"
        "  },\n"
        "  \"map2\": {\n"
        "    \"key2\": {\"val22\": \"val22\",\"val22\": \"val22\"},\n"
        "    \"key1\": {\"val21\": \"val21\"},\n"
        "    \"key22\": {\"val22\": \"val22\"}\n"
        "  },\n"
        "  \"inherit\": {\n"
        "    \"key0\": {\"val00\": \"val00\",\"val00\": \"val00\"},\n"
        "    \"key1\": {\"val10\": \"val10\"},\n"
        "    \"key2\": {\"val20\": \"val20\"},\n"
        "    \"key11\": {\"val11\": \"val11\",\"val11\": \"val11\"},\n"
        "    \"key12\": {\"val12\": \"val12\"},\n"
        "    \"key22\": {\"val22\": \"val22\"},\n"
        "    \"seq0\": [\n      \"sval00\",\n      \"sval01\"\n    ],\n"
        "    \"seq1\": [\n      \"sval10\",\n      \"sval11\"\n    ],\n"
        "    \"sval01\": \"sval11\"\n"
        "  }\n"
        "}\n"
        "";
    const evt_bits evts_expected[] = {

        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|ANCH|PEX2, 7,4,/*map0*/
        /*[5][9]*/       VAL_|BMAP|PEX2,
        /*[6][10]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[7][13]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[8][14]*/           KEY_|SCLR|PLAI, 21,5,/*val00*/
        /*[9][17]*/           VAL_|SCLR|PLAI|PEX2, 28,5,/*val00*/
        /*[10][20]*/           KEY_|SCLR|PLAI|PEX2, 34,5,/*val00*/
        /*[11][23]*/           VAL_|SCLR|PLAI|PEX2, 41,5,/*val00*/
        /*[12][26]*/         EMAP|PEX2,
        /*[13][27]*/         KEY_|SCLR|PLAI, 50,4,/*key1*/
        /*[14][30]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[15][31]*/           KEY_|SCLR|PLAI, 57,5,/*val10*/
        /*[16][34]*/           VAL_|SCLR|PLAI|PEX2, 64,5,/*val10*/
        /*[17][37]*/         EMAP|PEX2,
        /*[18][38]*/         KEY_|SCLR|PLAI, 73,4,/*key2*/
        /*[19][41]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[20][42]*/           KEY_|SCLR|PLAI, 80,5,/*val20*/
        /*[21][45]*/           VAL_|SCLR|PLAI|PEX2, 87,5,/*val20*/
        /*[22][48]*/         EMAP|PEX2,
        /*[23][49]*/       EMAP,
        /*[24][50]*/       KEY_|SCLR|PLAI, 94,4,/*map1*/
        /*[25][53]*/       VAL_|ANCH|PEX2, 101,4,/*map1*/
        /*[26][56]*/       VAL_|BMAP|PEX2,
        /*[27][57]*/         KEY_|SCLR|PLAI, 108,5,/*key11*/
        /*[28][60]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[29][61]*/           KEY_|SCLR|PLAI, 116,5,/*val11*/
        /*[30][64]*/           VAL_|SCLR|PLAI|PEX2, 123,5,/*val11*/
        /*[31][67]*/           KEY_|SCLR|PLAI|PEX2, 129,5,/*val11*/
        /*[32][70]*/           VAL_|SCLR|PLAI|PEX2, 136,5,/*val11*/
        /*[33][73]*/         EMAP|PEX2,
        /*[34][74]*/         KEY_|SCLR|PLAI, 145,4,/*key1*/
        /*[35][77]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[36][78]*/           KEY_|SCLR|PLAI, 152,5,/*val11*/
        /*[37][81]*/           VAL_|SCLR|PLAI|PEX2, 159,5,/*val11*/
        /*[38][84]*/         EMAP|PEX2,
        /*[39][85]*/         KEY_|SCLR|PLAI, 168,5,/*key12*/
        /*[40][88]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[41][89]*/           KEY_|SCLR|PLAI, 176,5,/*val12*/
        /*[42][92]*/           VAL_|SCLR|PLAI|PEX2, 183,5,/*val12*/
        /*[43][95]*/         EMAP|PEX2,
        /*[44][96]*/       EMAP,
        /*[45][97]*/       KEY_|SCLR|PLAI, 190,4,/*map2*/
        /*[46][100]*/       VAL_|ANCH|PEX2, 197,4,/*map2*/
        /*[47][103]*/       VAL_|BMAP|PEX2,
        /*[48][104]*/         KEY_|SCLR|PLAI, 204,4,/*key2*/
        /*[49][107]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[50][108]*/           KEY_|SCLR|PLAI, 211,5,/*val22*/
        /*[51][111]*/           VAL_|SCLR|PLAI|PEX2, 218,5,/*val22*/
        /*[52][114]*/           KEY_|SCLR|PLAI|PEX2, 224,5,/*val22*/
        /*[53][117]*/           VAL_|SCLR|PLAI|PEX2, 231,5,/*val22*/
        /*[54][120]*/         EMAP|PEX2,
        /*[55][121]*/         KEY_|SCLR|PLAI, 240,4,/*key1*/
        /*[56][124]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[57][125]*/           KEY_|SCLR|PLAI, 247,5,/*val21*/
        /*[58][128]*/           VAL_|SCLR|PLAI|PEX2, 254,5,/*val21*/
        /*[59][131]*/         EMAP|PEX2,
        /*[60][132]*/         KEY_|SCLR|PLAI, 263,5,/*key22*/
        /*[61][135]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[62][136]*/           KEY_|SCLR|PLAI, 271,5,/*val22*/
        /*[63][139]*/           VAL_|SCLR|PLAI|PEX2, 278,5,/*val22*/
        /*[64][142]*/         EMAP|PEX2,
        /*[65][143]*/       EMAP,
        /*[66][144]*/       KEY_|SCLR|PLAI, 285,7,/*inherit*/
        /*[67][147]*/       VAL_|BMAP|PEX2,
        /*[68][148]*/         KEY_|SCLR|PLAI, 296,2,/*<<*/
        /*[69][151]*/         VAL_|BSEQ|FLOW|FSL_|PEX2,
        /*[70][152]*/           VAL_|ALIA, 302,4,/*map0*/
        /*[71][155]*/           VAL_|ALIA|PEX2, 308,4,/*map1*/
        /*[72][158]*/           VAL_|ALIA|PEX2, 314,4,/*map2*/
        /*[73][161]*/         ESEQ|PEX2,
        /*[74][162]*/         KEY_|SCLR|PLAI, 322,4,/*seq0*/
        /*[75][165]*/         VAL_|BSEQ|PEX2,
        /*[76][166]*/           VAL_|SCLR|PLAI, 334,6,/*sval00*/
        /*[77][169]*/           VAL_|ANCH|PEX2, 348,6,/*sval01*/
        /*[78][172]*/           VAL_|SCLR|PLAI|PEX2, 355,6,/*sval01*/
        /*[79][175]*/         ESEQ|PEX2,
        /*[80][176]*/         KEY_|SCLR|PLAI, 364,4,/*seq1*/
        /*[81][179]*/         VAL_|BSEQ|PEX2,
        /*[82][180]*/           VAL_|SCLR|PLAI, 376,6,/*sval10*/
        /*[83][183]*/           VAL_|ANCH|PEX2, 390,6,/*sval11*/
        /*[84][186]*/           VAL_|SCLR|PLAI|PEX2, 397,6,/*sval11*/
        /*[85][189]*/         ESEQ|PEX2,
        /*[86][190]*/         KEY_|ALIA, 407,6,/*sval01*/
        /*[87][193]*/         VAL_|ALIA|PEX2, 417,6,/*sval11*/
        /*[88][196]*/       EMAP|PEX2,
        /*[89][197]*/     EMAP,
        /*[90][198]*/   EDOC,
        /*[91][199]*/ ESTR,

    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BMAP,
        /*[3][3]*/       KEY_|SCLR|PLAI, 0,4,/*map0*/
        /*[4][6]*/       VAL_|BMAP|PEX2,
        /*[5][7]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[6][10]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[7][11]*/           KEY_|SCLR|PLAI, 21,5,/*val00*/
        /*[8][14]*/           VAL_|SCLR|PLAI|PEX2, 28,5,/*val00*/
        /*[9][17]*/           KEY_|SCLR|PLAI|PEX2, 34,5,/*val00*/
        /*[10][20]*/           VAL_|SCLR|PLAI|PEX2, 41,5,/*val00*/
        /*[11][23]*/         EMAP|PEX2,
        /*[12][24]*/         KEY_|SCLR|PLAI, 50,4,/*key1*/
        /*[13][27]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[14][28]*/           KEY_|SCLR|PLAI, 57,5,/*val10*/
        /*[15][31]*/           VAL_|SCLR|PLAI|PEX2, 64,5,/*val10*/
        /*[16][34]*/         EMAP|PEX2,
        /*[17][35]*/         KEY_|SCLR|PLAI, 73,4,/*key2*/
        /*[18][38]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[19][39]*/           KEY_|SCLR|PLAI, 80,5,/*val20*/
        /*[20][42]*/           VAL_|SCLR|PLAI|PEX2, 87,5,/*val20*/
        /*[21][45]*/         EMAP|PEX2,
        /*[22][46]*/       EMAP,
        /*[23][47]*/       KEY_|SCLR|PLAI, 94,4,/*map1*/
        /*[24][50]*/       VAL_|BMAP|PEX2,
        /*[25][51]*/         KEY_|SCLR|PLAI, 108,5,/*key11*/
        /*[26][54]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[27][55]*/           KEY_|SCLR|PLAI, 116,5,/*val11*/
        /*[28][58]*/           VAL_|SCLR|PLAI|PEX2, 123,5,/*val11*/
        /*[29][61]*/           KEY_|SCLR|PLAI|PEX2, 129,5,/*val11*/
        /*[30][64]*/           VAL_|SCLR|PLAI|PEX2, 136,5,/*val11*/
        /*[31][67]*/         EMAP|PEX2,
        /*[32][68]*/         KEY_|SCLR|PLAI, 145,4,/*key1*/
        /*[33][71]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[34][72]*/           KEY_|SCLR|PLAI, 152,5,/*val11*/
        /*[35][75]*/           VAL_|SCLR|PLAI|PEX2, 159,5,/*val11*/
        /*[36][78]*/         EMAP|PEX2,
        /*[37][79]*/         KEY_|SCLR|PLAI, 168,5,/*key12*/
        /*[38][82]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[39][83]*/           KEY_|SCLR|PLAI, 176,5,/*val12*/
        /*[40][86]*/           VAL_|SCLR|PLAI|PEX2, 183,5,/*val12*/
        /*[41][89]*/         EMAP|PEX2,
        /*[42][90]*/       EMAP,
        /*[43][91]*/       KEY_|SCLR|PLAI, 190,4,/*map2*/
        /*[44][94]*/       VAL_|BMAP|PEX2,
        /*[45][95]*/         KEY_|SCLR|PLAI, 204,4,/*key2*/
        /*[46][98]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[47][99]*/           KEY_|SCLR|PLAI, 211,5,/*val22*/
        /*[48][102]*/           VAL_|SCLR|PLAI|PEX2, 218,5,/*val22*/
        /*[49][105]*/           KEY_|SCLR|PLAI|PEX2, 224,5,/*val22*/
        /*[50][108]*/           VAL_|SCLR|PLAI|PEX2, 231,5,/*val22*/
        /*[51][111]*/         EMAP|PEX2,
        /*[52][112]*/         KEY_|SCLR|PLAI, 240,4,/*key1*/
        /*[53][115]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[54][116]*/           KEY_|SCLR|PLAI, 247,5,/*val21*/
        /*[55][119]*/           VAL_|SCLR|PLAI|PEX2, 254,5,/*val21*/
        /*[56][122]*/         EMAP|PEX2,
        /*[57][123]*/         KEY_|SCLR|PLAI, 263,5,/*key22*/
        /*[58][126]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[59][127]*/           KEY_|SCLR|PLAI, 271,5,/*val22*/
        /*[60][130]*/           VAL_|SCLR|PLAI|PEX2, 278,5,/*val22*/
        /*[61][133]*/         EMAP|PEX2,
        /*[62][134]*/       EMAP,
        /*[63][135]*/       KEY_|SCLR|PLAI, 285,7,/*inherit*/
        /*[64][138]*/       VAL_|BMAP|PEX2,
        /*[65][139]*/         KEY_|SCLR|PLAI, 14,4,/*key0*/
        /*[66][142]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[67][143]*/           KEY_|SCLR|PLAI, 21,5,/*val00*/
        /*[68][146]*/           VAL_|SCLR|PLAI|PEX2, 28,5,/*val00*/
        /*[69][149]*/           KEY_|SCLR|PLAI|PEX2, 34,5,/*val00*/
        /*[70][152]*/           VAL_|SCLR|PLAI|PEX2, 41,5,/*val00*/
        /*[71][155]*/         EMAP|PEX2,
        /*[72][156]*/         KEY_|SCLR|PLAI, 50,4,/*key1*/
        /*[73][159]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[74][160]*/           KEY_|SCLR|PLAI, 57,5,/*val10*/
        /*[75][163]*/           VAL_|SCLR|PLAI|PEX2, 64,5,/*val10*/
        /*[76][166]*/         EMAP|PEX2,
        /*[77][167]*/         KEY_|SCLR|PLAI, 73,4,/*key2*/
        /*[78][170]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[79][171]*/           KEY_|SCLR|PLAI, 80,5,/*val20*/
        /*[80][174]*/           VAL_|SCLR|PLAI|PEX2, 87,5,/*val20*/
        /*[81][177]*/         EMAP|PEX2,
        /*[82][178]*/         KEY_|SCLR|PLAI, 108,5,/*key11*/
        /*[83][181]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[84][182]*/           KEY_|SCLR|PLAI, 116,5,/*val11*/
        /*[85][185]*/           VAL_|SCLR|PLAI|PEX2, 123,5,/*val11*/
        /*[86][188]*/           KEY_|SCLR|PLAI|PEX2, 129,5,/*val11*/
        /*[87][191]*/           VAL_|SCLR|PLAI|PEX2, 136,5,/*val11*/
        /*[88][194]*/         EMAP|PEX2,
        /*[89][195]*/         KEY_|SCLR|PLAI, 168,5,/*key12*/
        /*[90][198]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[91][199]*/           KEY_|SCLR|PLAI, 176,5,/*val12*/
        /*[92][202]*/           VAL_|SCLR|PLAI|PEX2, 183,5,/*val12*/
        /*[93][205]*/         EMAP|PEX2,
        /*[94][206]*/         KEY_|SCLR|PLAI, 263,5,/*key22*/
        /*[95][209]*/         VAL_|BMAP|FLOW|FSL_|PEX2,
        /*[96][210]*/           KEY_|SCLR|PLAI, 271,5,/*val22*/
        /*[97][213]*/           VAL_|SCLR|PLAI|PEX2, 278,5,/*val22*/
        /*[98][216]*/         EMAP|PEX2,
        /*[99][217]*/         KEY_|SCLR|PLAI, 322,4,/*seq0*/
        /*[100][220]*/         VAL_|BSEQ|PEX2,
        /*[101][221]*/           VAL_|SCLR|PLAI, 334,6,/*sval00*/
        /*[102][224]*/           VAL_|SCLR|PLAI|PEX2, 355,6,/*sval01*/
        /*[103][227]*/         ESEQ|PEX2,
        /*[104][228]*/         KEY_|SCLR|PLAI, 364,4,/*seq1*/
        /*[105][231]*/         VAL_|BSEQ|PEX2,
        /*[106][232]*/           VAL_|SCLR|PLAI, 376,6,/*sval10*/
        /*[107][235]*/           VAL_|SCLR|PLAI|PEX2, 397,6,/*sval11*/
        /*[108][238]*/         ESEQ|PEX2,
        /*[109][239]*/         KEY_|SCLR|PLAI, 355,6,/*sval01*/
        /*[110][242]*/         VAL_|SCLR|PLAI|PEX2, 397,6,/*sval11*/
        /*[111][245]*/       EMAP|PEX2,
        /*[112][246]*/     EMAP,
        /*[113][247]*/   EDOC,
        /*[114][248]*/ ESTR,
    };
    test_ints_resolve(src, src, json, resolved, resolved_json, evts_expected, evts_resolved);
}


//-----------------------------------------------------------------------------


TEST(anchors, fuzzfail0)
{
    using namespace ievt;
    std::string yaml =
        "- &CENTER {}: 1\n"
        "  y: 2ig\n"
        "- <<: *CENTER\n"
        "- &BIG\n"
        "  y: 2\n"
        "  r: 10\n"
        "  label: center/big\n"
        "- <<: *CENTER\n"
        "  r: 10\n"
        "  label: ceng\n";
    std::string emitted =
        "- ? &CENTER {}\n"
        "  : 1\n"
        "  y: 2ig\n"
        "- <<: *CENTER\n"
        "- &BIG\n"
        "  y: 2\n"
        "  r: 10\n"
        "  label: center/big\n"
        "- <<: *CENTER\n"
        "  r: 10\n"
        "  label: ceng\n"
        "";
    std::string resolved = ""
        "- ? {}\n"
        "  : 1\n"
        "  y: 2ig\n"
        "- {}\n"
        "- y: 2\n"
        "  r: 10\n"
        "  label: center/big\n"
        "- r: 10\n"
        "  label: ceng\n"
        "";
    const evt_bits evts_expected[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BSEQ,
        /*[3][3]*/       VAL_|BMAP,
        /*[4][4]*/         KEY_|ANCH, 3,6,/*CENTER*/
        /*[5][7]*/         KEY_|BMAP|FLOW|FSL_|PEX2,
        /*[6][8]*/         EMAP,
        /*[7][9]*/         VAL_|SCLR|PLAI, 14,1,/*1*/
        /*[8][12]*/         KEY_|SCLR|PLAI|PEX2, 18,1,/*y*/
        /*[9][15]*/         VAL_|SCLR|PLAI|PEX2, 21,3,/*2ig*/
        /*[10][18]*/       EMAP|PEX2,
        /*[11][19]*/       VAL_|BMAP,
        /*[12][20]*/         KEY_|SCLR|PLAI, 27,2,/*<<*/
        /*[13][23]*/         VAL_|ALIA|PEX2, 32,6,/*CENTER*/
        /*[14][26]*/       EMAP|PEX2,
        /*[15][27]*/       VAL_|ANCH, 42,3,/*BIG*/
        /*[16][30]*/       VAL_|BMAP|PEX2,
        /*[17][31]*/         KEY_|SCLR|PLAI, 48,1,/*y*/
        /*[18][34]*/         VAL_|SCLR|PLAI|PEX2, 51,1,/*2*/
        /*[19][37]*/         KEY_|SCLR|PLAI|PEX2, 55,1,/*r*/
        /*[20][40]*/         VAL_|SCLR|PLAI|PEX2, 58,2,/*10*/
        /*[21][43]*/         KEY_|SCLR|PLAI|PEX2, 63,5,/*label*/
        /*[22][46]*/         VAL_|SCLR|PLAI|PEX2, 70,10,/*center/big*/
        /*[23][49]*/       EMAP|PEX2,
        /*[24][50]*/       VAL_|BMAP,
        /*[25][51]*/         KEY_|SCLR|PLAI, 83,2,/*<<*/
        /*[26][54]*/         VAL_|ALIA|PEX2, 88,6,/*CENTER*/
        /*[27][57]*/         KEY_|SCLR|PLAI|PEX2, 97,1,/*r*/
        /*[28][60]*/         VAL_|SCLR|PLAI|PEX2, 100,2,/*10*/
        /*[29][63]*/         KEY_|SCLR|PLAI|PEX2, 105,5,/*label*/
        /*[30][66]*/         VAL_|SCLR|PLAI|PEX2, 112,4,/*ceng*/
        /*[31][69]*/       EMAP|PEX2,
        /*[32][70]*/     ESEQ,
        /*[33][71]*/   EDOC,
        /*[34][72]*/ ESTR,
    };
    const evt_bits evts_resolved[] = {
        /*[0][0]*/ BSTR,
        /*[1][1]*/   BDOC,
        /*[2][2]*/     VAL_|BSEQ,
        /*[3][3]*/       VAL_|BMAP,
        /*[4][4]*/         KEY_|BMAP|FLOW|FSL_,
        /*[5][5]*/         EMAP,
        /*[6][6]*/         VAL_|SCLR|PLAI, 14,1,/*1*/
        /*[7][9]*/         KEY_|SCLR|PLAI|PEX2, 18,1,/*y*/
        /*[8][12]*/         VAL_|SCLR|PLAI|PEX2, 21,3,/*2ig*/
        /*[9][15]*/       EMAP|PEX2,
        /*[10][16]*/       VAL_|BMAP,
        /*[11][17]*/       EMAP,
        /*[12][18]*/       VAL_|BMAP,
        /*[13][19]*/         KEY_|SCLR|PLAI, 48,1,/*y*/
        /*[14][22]*/         VAL_|SCLR|PLAI|PEX2, 51,1,/*2*/
        /*[15][25]*/         KEY_|SCLR|PLAI|PEX2, 55,1,/*r*/
        /*[16][28]*/         VAL_|SCLR|PLAI|PEX2, 58,2,/*10*/
        /*[17][31]*/         KEY_|SCLR|PLAI|PEX2, 63,5,/*label*/
        /*[18][34]*/         VAL_|SCLR|PLAI|PEX2, 70,10,/*center/big*/
        /*[19][37]*/       EMAP|PEX2,
        /*[20][38]*/       VAL_|BMAP,
        /*[21][39]*/         KEY_|SCLR|PLAI, 97,1,/*r*/
        /*[22][42]*/         VAL_|SCLR|PLAI|PEX2, 100,2,/*10*/
        /*[23][45]*/         KEY_|SCLR|PLAI|PEX2, 105,5,/*label*/
        /*[24][48]*/         VAL_|SCLR|PLAI|PEX2, 112,4,/*ceng*/
        /*[25][51]*/       EMAP|PEX2,
        /*[26][52]*/     ESEQ,
        /*[27][53]*/   EDOC,
        /*[28][54]*/ ESTR,
    };
    test_ints_resolve(yaml,
                      emitted, "",
                      resolved, "",
                      evts_expected, evts_resolved);
}

} // namespace extra
} // namespace yml
} // namespace c4

// NOLINTEND(*-signed-bitwise)
