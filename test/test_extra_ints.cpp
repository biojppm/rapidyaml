#include "test_lib/test_helpers_ints.hpp"

#ifndef C4_YML_EXTRA_IEVT_IEVT_EVENT_HPP_
#include <c4/yml/extra/ievt/ievt_event.hpp>
#endif
#ifndef C4_YML_EXTRA_IEVT_IEVT_FORMAT_HPP_
#include <c4/yml/extra/ievt/ievt_format.hpp>
#endif

RYML_DEFINE_TEST_MAIN()

// NOLINTBEGIN(*-signed-bitwise)

namespace c4 {
namespace yml {
namespace extra {


// ensure the ievt flags work despite being signed
static_assert((ievt::MASK & ievt::BSTR) == ievt::BSTR, "overflow?");
static_assert((ievt::MASK & ievt::ESTR) == ievt::ESTR, "overflow?");
static_assert((ievt::MASK & ievt::BDOC) == ievt::BDOC, "overflow?");
static_assert((ievt::MASK & ievt::EDOC) == ievt::EDOC, "overflow?");
static_assert((ievt::MASK & ievt::BMAP) == ievt::BMAP, "overflow?");
static_assert((ievt::MASK & ievt::EMAP) == ievt::EMAP, "overflow?");
static_assert((ievt::MASK & ievt::BSEQ) == ievt::BSEQ, "overflow?");
static_assert((ievt::MASK & ievt::ESEQ) == ievt::ESEQ, "overflow?");
static_assert((ievt::MASK & ievt::ANCH) == ievt::ANCH, "overflow?");
static_assert((ievt::MASK & ievt::ALIA) == ievt::ALIA, "overflow?");
static_assert((ievt::MASK & ievt::TAG_) == ievt::TAG_, "overflow?");
static_assert((ievt::MASK & ievt::PLAI) == ievt::PLAI, "overflow?");
static_assert((ievt::MASK & ievt::SQUO) == ievt::SQUO, "overflow?");
static_assert((ievt::MASK & ievt::DQUO) == ievt::DQUO, "overflow?");
static_assert((ievt::MASK & ievt::LITL) == ievt::LITL, "overflow?");
static_assert((ievt::MASK & ievt::FOLD) == ievt::FOLD, "overflow?");
static_assert((ievt::MASK & ievt::FLOW) == ievt::FLOW, "overflow?");
static_assert((ievt::MASK & ievt::EXPL) == ievt::EXPL, "overflow?");
static_assert((ievt::MASK & ievt::UNFL) == ievt::UNFL, "overflow?");
static_assert((ievt::MASK & ievt::KEY_) == ievt::KEY_, "overflow?");
static_assert((ievt::MASK & ievt::VAL_) == ievt::VAL_, "overflow?");
static_assert((ievt::MASK & ievt::YAML) == ievt::YAML, "overflow?");
static_assert((ievt::MASK & ievt::TAGH) == ievt::TAGH, "overflow?");
static_assert((ievt::MASK & ievt::TAGP) == ievt::TAGP, "overflow?");
static_assert((ievt::MASK & ievt::AREN) == ievt::AREN, "overflow?");
static_assert((ievt::MASK & ievt::WSTR) == ievt::WSTR, "overflow?");
static_assert((ievt::MASK & ievt::RREF) == ievt::RREF, "overflow?");
static_assert((ievt::MASK & ievt::JUMP) == ievt::JUMP, "overflow?");
static_assert((ievt::MASK & ievt::PEX2) == ievt::PEX2, "overflow?");
static_assert((ievt::MASK & ievt::FSL_) == ievt::FSL_, "overflow?");
static_assert((ievt::MASK & ievt::FML1) == ievt::FML1, "overflow?");
static_assert((ievt::MASK & ievt::FMLN) == ievt::FMLN, "overflow?");
static_assert((ievt::MASK & ievt::FMLX) == ievt::FMLX, "overflow?");
static_assert((ievt::MASK & ievt::LAST) == ievt::LAST, "overflow?");

TEST(flags, to_chars)
{
    using namespace ievt;
    char buf1_[1]; substr buf1 = buf1_;
    char buf_[200]; substr buf = buf_;
    #define _(flags, str)                                   \
    {                                                       \
        ievt::evt_bits flags_{flags};                       \
        csubstr actual(str);                                \
        EXPECT_EQ(ievt::to_str(buf1, flags_), actual.len);  \
        size_t ret = ievt::to_str(buf, flags_);             \
        ASSERT_LE(ret, buf.len);                            \
        EXPECT_EQ(buf.first(ret), actual);                  \
        buf.fill(0);                                        \
        csubstr r = ievt::to_str_sub(buf, flags_);          \
        ASSERT_LE(r.len, buf.len);                          \
        EXPECT_EQ(r, actual);                               \
    }
    _(0, "0");
    _(KEY_, "KEY_");
    _(VAL_, "VAL_");
    _(KEY_|VAL_, "KEY_|VAL_");
    #undef _
}


static std::string to_str(ievt::TestBuffers const& ints_, bool indent, bool as_c_data, ievt::evt_size numzeros)
{
    ievt::TestBuffers with_zeros;
    std::vector<ievt::evt_size> zmem;
    if(numzeros)
        with_zeros.interpolate_zeros(ints_, numzeros, &zmem);
    ievt::TestBuffers const& ints = numzeros ? with_zeros : ints_;
    std::string result;
    auto doit = [&](WriterBuf &writer){
        if(as_c_data)
            ievt::format_ints_as_c_data(writer, ints, indent);
        else
            ievt::format_ints(writer, ints, indent);
    };
    {
        WriterBuf writer(to_substr(result));
        doit(writer);
        RYML_ASSERT_BASIC_(writer.m_pos >= result.size());
        result.resize(writer.m_pos);
    }
    {
        WriterBuf writer(to_substr(result));
        doit(writer);
        RYML_ASSERT_BASIC_(writer.m_pos <= result.size());
    }
    return result;
}

static void test_format(ievt::TestBuffers const& ints,
                        ievt::evt_size numzeros,
                        std::string const& expected_indented,
                        std::string const& expected_unindented,
                        std::string const& expected_cdata_indented,
                        std::string const& expected_cdata_unindented)
{
    #define cmpstr(exp, actual)                                     \
        if((exp) != (actual))                                       \
                     {                                              \
            EXPECT_EQ(exp, actual);                                 \
            printf("------------------------\n%s:%d: %s:\n%s\n",    \
                   __FILE__, __LINE__, #exp, (exp).c_str());        \
            printf("------------------------\n%s:%d: %s:\n%s\n",    \
                   __FILE__, __LINE__, #actual, (actual).c_str());  \
        }
    {
        std::string actual_indented = to_str(ints, true, false, numzeros);
        std::string actual_unindented = to_str(ints, false, false, numzeros);
        cmpstr(expected_indented, actual_indented);
        cmpstr(expected_unindented, actual_unindented);
    }
    {
        std::string actual_cdata_indented = to_str(ints, true, true, numzeros);
        std::string actual_cdata_unindented = to_str(ints, false, true, numzeros);
        cmpstr(expected_cdata_indented, actual_cdata_indented);
        cmpstr(expected_cdata_unindented, actual_cdata_unindented);
    }
    #undef cmpstr
}



TEST(ints_resolve, emit_empty)
{
    ievt::TestBuffers ints;
    ASSERT_EQ(ints.evts.ptr, nullptr);
    ASSERT_EQ(ints.evts.len, 0);
    EXPECT_EQ("", ints.emitrs_yaml<std::string>());
}

TEST(ints, format_empty)
{
    ievt::TestBuffers ints;
    ASSERT_EQ(ints.evts.ptr, nullptr);
    ASSERT_EQ(ints.evts.len, 0);
    SCOPED_CALL(test_format, (ints, 0, "", "", "", ""));
}
TEST(ints, format_with_rref)
{
    const txtbuf yaml = ""
        "l0: &l0 [x,x]\n"
        "l1: &l1 [*l0,*l0]\n"
        "l2: &l2 [*l1,*l1]\n"
        "";
    txtbuf src = yaml;
    ievt::TestBuffers ints;
    parse_ints(src, &ints);
    SCOPED_CALL(test_format,
                (ints, 0,
                 ""
                 "[0][0] BSTR(0x84)\n"
                 "[1][1]   BDOC(0x44)\n"
                 "[2][2]     VAL_|BMAP|BLCK(0x26)\n"
                 "[3][3]       KEY_|SCLR|PLAI(0x8101): 0 [2]~~~l0~~~\n"
                 "[4][6]       VAL_|ANCH|PEX2(0x4000402): 5 [2]~~~l0~~~\n"
                 "[5][9]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[6][10]         VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[7][13]         VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[8][16]       ESEQ|PEX2(0x4000018)\n"
                 "[9][17]       KEY_|SCLR|PLAI(0x8101): 14 [2]~~~l1~~~\n"
                 "[10][20]       VAL_|ANCH|PEX2(0x4000402): 19 [2]~~~l1~~~\n"
                 "[11][23]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[12][24]         VAL_|ALIA(0x202): 24 [2]~~~l0~~~\n"
                 "[13][27]         VAL_|ALIA|PEX2(0x4000202): 28 [2]~~~l0~~~\n"
                 "[14][30]       ESEQ|PEX2(0x4000018)\n"
                 "[15][31]       KEY_|SCLR|PLAI(0x8101): 32 [2]~~~l2~~~\n"
                 "[16][34]       VAL_|ANCH|PEX2(0x4000402): 37 [2]~~~l2~~~\n"
                 "[17][37]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[18][38]         VAL_|ALIA(0x202): 42 [2]~~~l1~~~\n"
                 "[19][41]         VAL_|ALIA|PEX2(0x4000202): 46 [2]~~~l1~~~\n"
                 "[20][44]       ESEQ|PEX2(0x4000018)\n"
                 "[21][45]     EMAP(0x28)\n"
                 "[22][46]   EDOC(0x48)\n"
                 "[23][47] ESTR(0x88)\n"
                 "src.len=50 arena.len(unused)=0\n"
                 "",
                 ""
                 "[0][0] BSTR(0x84)\n"
                 "[1][1] BDOC(0x44)\n"
                 "[2][2] VAL_|BMAP|BLCK(0x26)\n"
                 "[3][3] KEY_|SCLR|PLAI(0x8101): 0 [2]~~~l0~~~\n"
                 "[4][6] VAL_|ANCH|PEX2(0x4000402): 5 [2]~~~l0~~~\n"
                 "[5][9] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[6][10] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[7][13] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[8][16] ESEQ|PEX2(0x4000018)\n"
                 "[9][17] KEY_|SCLR|PLAI(0x8101): 14 [2]~~~l1~~~\n"
                 "[10][20] VAL_|ANCH|PEX2(0x4000402): 19 [2]~~~l1~~~\n"
                 "[11][23] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[12][24] VAL_|ALIA(0x202): 24 [2]~~~l0~~~\n"
                 "[13][27] VAL_|ALIA|PEX2(0x4000202): 28 [2]~~~l0~~~\n"
                 "[14][30] ESEQ|PEX2(0x4000018)\n"
                 "[15][31] KEY_|SCLR|PLAI(0x8101): 32 [2]~~~l2~~~\n"
                 "[16][34] VAL_|ANCH|PEX2(0x4000402): 37 [2]~~~l2~~~\n"
                 "[17][37] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[18][38] VAL_|ALIA(0x202): 42 [2]~~~l1~~~\n"
                 "[19][41] VAL_|ALIA|PEX2(0x4000202): 46 [2]~~~l1~~~\n"
                 "[20][44] ESEQ|PEX2(0x4000018)\n"
                 "[21][45] EMAP(0x28)\n"
                 "[22][46] EDOC(0x48)\n"
                 "[23][47] ESTR(0x88)\n"
                 "src.len=50 arena.len(unused)=0\n"
                 "",
                 ""
                 "/*[0][0]*/ BSTR,\n"
                 "/*[1][1]*/   BDOC,\n"
                 "/*[2][2]*/     VAL_|BMAP|BLCK,\n"
                 "/*[3][3]*/       KEY_|SCLR|PLAI, 0,2,/*l0*/\n"
                 "/*[4][6]*/       VAL_|ANCH|PEX2, 5,2,/*l0*/\n"
                 "/*[5][9]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[6][10]*/         VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[7][13]*/         VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[8][16]*/       ESEQ|PEX2,\n"
                 "/*[9][17]*/       KEY_|SCLR|PLAI, 14,2,/*l1*/\n"
                 "/*[10][20]*/       VAL_|ANCH|PEX2, 19,2,/*l1*/\n"
                 "/*[11][23]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[12][24]*/         VAL_|ALIA, 24,2,/*l0*/\n"
                 "/*[13][27]*/         VAL_|ALIA|PEX2, 28,2,/*l0*/\n"
                 "/*[14][30]*/       ESEQ|PEX2,\n"
                 "/*[15][31]*/       KEY_|SCLR|PLAI, 32,2,/*l2*/\n"
                 "/*[16][34]*/       VAL_|ANCH|PEX2, 37,2,/*l2*/\n"
                 "/*[17][37]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[18][38]*/         VAL_|ALIA, 42,2,/*l1*/\n"
                 "/*[19][41]*/         VAL_|ALIA|PEX2, 46,2,/*l1*/\n"
                 "/*[20][44]*/       ESEQ|PEX2,\n"
                 "/*[21][45]*/     EMAP,\n"
                 "/*[22][46]*/   EDOC,\n"
                 "/*[23][47]*/ ESTR,\n"
                 "",
                 ""
                 "/*[0][0]*/ BSTR,\n"
                 "/*[1][1]*/ BDOC,\n"
                 "/*[2][2]*/ VAL_|BMAP|BLCK,\n"
                 "/*[3][3]*/ KEY_|SCLR|PLAI, 0,2,/*l0*/\n"
                 "/*[4][6]*/ VAL_|ANCH|PEX2, 5,2,/*l0*/\n"
                 "/*[5][9]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[6][10]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[7][13]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[8][16]*/ ESEQ|PEX2,\n"
                 "/*[9][17]*/ KEY_|SCLR|PLAI, 14,2,/*l1*/\n"
                 "/*[10][20]*/ VAL_|ANCH|PEX2, 19,2,/*l1*/\n"
                 "/*[11][23]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[12][24]*/ VAL_|ALIA, 24,2,/*l0*/\n"
                 "/*[13][27]*/ VAL_|ALIA|PEX2, 28,2,/*l0*/\n"
                 "/*[14][30]*/ ESEQ|PEX2,\n"
                 "/*[15][31]*/ KEY_|SCLR|PLAI, 32,2,/*l2*/\n"
                 "/*[16][34]*/ VAL_|ANCH|PEX2, 37,2,/*l2*/\n"
                 "/*[17][37]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[18][38]*/ VAL_|ALIA, 42,2,/*l1*/\n"
                 "/*[19][41]*/ VAL_|ALIA|PEX2, 46,2,/*l1*/\n"
                 "/*[20][44]*/ ESEQ|PEX2,\n"
                 "/*[21][45]*/ EMAP,\n"
                 "/*[22][46]*/ EDOC,\n"
                 "/*[23][47]*/ ESTR,\n"
                 ""));
    SCOPED_CALL(test_format,
                (ints, 25,
                 ""
                 "[0][0] BSTR(0x84)\n"
                 "[1][1]   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[21][21]   0,0,0,0,0,\n"
                 "[26][26]   BDOC(0x44)\n"
                 "[27][27]     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[47][47]     0,0,0,0,0,\n"
                 "[52][52]     VAL_|BMAP|BLCK(0x26)\n"
                 "[53][53]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[73][73]       0,0,0,0,0,\n"
                 "[78][78]       KEY_|SCLR|PLAI(0x8101): 0 [2]~~~l0~~~\n"
                 "[79][81]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[99][101]       0,0,0,0,0,\n"
                 "[104][106]       VAL_|ANCH|PEX2(0x4000402): 5 [2]~~~l0~~~\n"
                 "[105][109]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[125][129]       0,0,0,0,0,\n"
                 "[130][134]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[131][135]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[151][155]         0,0,0,0,0,\n"
                 "[156][160]         VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[157][163]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[177][183]         0,0,0,0,0,\n"
                 "[182][188]         VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[183][191]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[203][211]         0,0,0,0,0,\n"
                 "[208][216]       ESEQ|PEX2(0x4000018)\n"
                 "[209][217]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[229][237]       0,0,0,0,0,\n"
                 "[234][242]       KEY_|SCLR|PLAI(0x8101): 14 [2]~~~l1~~~\n"
                 "[235][245]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[255][265]       0,0,0,0,0,\n"
                 "[260][270]       VAL_|ANCH|PEX2(0x4000402): 19 [2]~~~l1~~~\n"
                 "[261][273]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[281][293]       0,0,0,0,0,\n"
                 "[286][298]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[287][299]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[307][319]         0,0,0,0,0,\n"
                 "[312][324]         VAL_|ALIA(0x202): 24 [2]~~~l0~~~\n"
                 "[313][327]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[333][347]         0,0,0,0,0,\n"
                 "[338][352]         VAL_|ALIA|PEX2(0x4000202): 28 [2]~~~l0~~~\n"
                 "[339][355]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[359][375]         0,0,0,0,0,\n"
                 "[364][380]       ESEQ|PEX2(0x4000018)\n"
                 "[365][381]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[385][401]       0,0,0,0,0,\n"
                 "[390][406]       KEY_|SCLR|PLAI(0x8101): 32 [2]~~~l2~~~\n"
                 "[391][409]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[411][429]       0,0,0,0,0,\n"
                 "[416][434]       VAL_|ANCH|PEX2(0x4000402): 37 [2]~~~l2~~~\n"
                 "[417][437]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[437][457]       0,0,0,0,0,\n"
                 "[442][462]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[443][463]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[463][483]         0,0,0,0,0,\n"
                 "[468][488]         VAL_|ALIA(0x202): 42 [2]~~~l1~~~\n"
                 "[469][491]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[489][511]         0,0,0,0,0,\n"
                 "[494][516]         VAL_|ALIA|PEX2(0x4000202): 46 [2]~~~l1~~~\n"
                 "[495][519]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[515][539]         0,0,0,0,0,\n"
                 "[520][544]       ESEQ|PEX2(0x4000018)\n"
                 "[521][545]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[541][565]       0,0,0,0,0,\n"
                 "[546][570]     EMAP(0x28)\n"
                 "[547][571]     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[567][591]     0,0,0,0,0,\n"
                 "[572][596]   EDOC(0x48)\n"
                 "[573][597]   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[593][617]   0,0,0,0,0,\n"
                 "[598][622] ESTR(0x88)\n"
                 "src.len=50 arena.len(unused)=0\n"
                 "",
                 ""
                 "[0][0] BSTR(0x84)\n"
                 "[1][1] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[21][21] 0,0,0,0,0,\n"
                 "[26][26] BDOC(0x44)\n"
                 "[27][27] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[47][47] 0,0,0,0,0,\n"
                 "[52][52] VAL_|BMAP|BLCK(0x26)\n"
                 "[53][53] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[73][73] 0,0,0,0,0,\n"
                 "[78][78] KEY_|SCLR|PLAI(0x8101): 0 [2]~~~l0~~~\n"
                 "[79][81] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[99][101] 0,0,0,0,0,\n"
                 "[104][106] VAL_|ANCH|PEX2(0x4000402): 5 [2]~~~l0~~~\n"
                 "[105][109] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[125][129] 0,0,0,0,0,\n"
                 "[130][134] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[131][135] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[151][155] 0,0,0,0,0,\n"
                 "[156][160] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[157][163] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[177][183] 0,0,0,0,0,\n"
                 "[182][188] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[183][191] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[203][211] 0,0,0,0,0,\n"
                 "[208][216] ESEQ|PEX2(0x4000018)\n"
                 "[209][217] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[229][237] 0,0,0,0,0,\n"
                 "[234][242] KEY_|SCLR|PLAI(0x8101): 14 [2]~~~l1~~~\n"
                 "[235][245] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[255][265] 0,0,0,0,0,\n"
                 "[260][270] VAL_|ANCH|PEX2(0x4000402): 19 [2]~~~l1~~~\n"
                 "[261][273] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[281][293] 0,0,0,0,0,\n"
                 "[286][298] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[287][299] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[307][319] 0,0,0,0,0,\n"
                 "[312][324] VAL_|ALIA(0x202): 24 [2]~~~l0~~~\n"
                 "[313][327] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[333][347] 0,0,0,0,0,\n"
                 "[338][352] VAL_|ALIA|PEX2(0x4000202): 28 [2]~~~l0~~~\n"
                 "[339][355] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[359][375] 0,0,0,0,0,\n"
                 "[364][380] ESEQ|PEX2(0x4000018)\n"
                 "[365][381] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[385][401] 0,0,0,0,0,\n"
                 "[390][406] KEY_|SCLR|PLAI(0x8101): 32 [2]~~~l2~~~\n"
                 "[391][409] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[411][429] 0,0,0,0,0,\n"
                 "[416][434] VAL_|ANCH|PEX2(0x4000402): 37 [2]~~~l2~~~\n"
                 "[417][437] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[437][457] 0,0,0,0,0,\n"
                 "[442][462] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[443][463] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[463][483] 0,0,0,0,0,\n"
                 "[468][488] VAL_|ALIA(0x202): 42 [2]~~~l1~~~\n"
                 "[469][491] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[489][511] 0,0,0,0,0,\n"
                 "[494][516] VAL_|ALIA|PEX2(0x4000202): 46 [2]~~~l1~~~\n"
                 "[495][519] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[515][539] 0,0,0,0,0,\n"
                 "[520][544] ESEQ|PEX2(0x4000018)\n"
                 "[521][545] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[541][565] 0,0,0,0,0,\n"
                 "[546][570] EMAP(0x28)\n"
                 "[547][571] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[567][591] 0,0,0,0,0,\n"
                 "[572][596] EDOC(0x48)\n"
                 "[573][597] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[593][617] 0,0,0,0,0,\n"
                 "[598][622] ESTR(0x88)\n"
                 "src.len=50 arena.len(unused)=0\n"
                 "",
                 ""
                 "/*[0][0]*/ BSTR,\n"
                 "/*[1][1]*/   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[21][21]*/   0,0,0,0,0,\n"
                 "/*[26][26]*/   BDOC,\n"
                 "/*[27][27]*/     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[47][47]*/     0,0,0,0,0,\n"
                 "/*[52][52]*/     VAL_|BMAP|BLCK,\n"
                 "/*[53][53]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[73][73]*/       0,0,0,0,0,\n"
                 "/*[78][78]*/       KEY_|SCLR|PLAI, 0,2,/*l0*/\n"
                 "/*[79][81]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[99][101]*/       0,0,0,0,0,\n"
                 "/*[104][106]*/       VAL_|ANCH|PEX2, 5,2,/*l0*/\n"
                 "/*[105][109]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[125][129]*/       0,0,0,0,0,\n"
                 "/*[130][134]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[131][135]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[151][155]*/         0,0,0,0,0,\n"
                 "/*[156][160]*/         VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[157][163]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[177][183]*/         0,0,0,0,0,\n"
                 "/*[182][188]*/         VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[183][191]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[203][211]*/         0,0,0,0,0,\n"
                 "/*[208][216]*/       ESEQ|PEX2,\n"
                 "/*[209][217]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[229][237]*/       0,0,0,0,0,\n"
                 "/*[234][242]*/       KEY_|SCLR|PLAI, 14,2,/*l1*/\n"
                 "/*[235][245]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[255][265]*/       0,0,0,0,0,\n"
                 "/*[260][270]*/       VAL_|ANCH|PEX2, 19,2,/*l1*/\n"
                 "/*[261][273]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[281][293]*/       0,0,0,0,0,\n"
                 "/*[286][298]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[287][299]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[307][319]*/         0,0,0,0,0,\n"
                 "/*[312][324]*/         VAL_|ALIA, 24,2,/*l0*/\n"
                 "/*[313][327]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[333][347]*/         0,0,0,0,0,\n"
                 "/*[338][352]*/         VAL_|ALIA|PEX2, 28,2,/*l0*/\n"
                 "/*[339][355]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[359][375]*/         0,0,0,0,0,\n"
                 "/*[364][380]*/       ESEQ|PEX2,\n"
                 "/*[365][381]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[385][401]*/       0,0,0,0,0,\n"
                 "/*[390][406]*/       KEY_|SCLR|PLAI, 32,2,/*l2*/\n"
                 "/*[391][409]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[411][429]*/       0,0,0,0,0,\n"
                 "/*[416][434]*/       VAL_|ANCH|PEX2, 37,2,/*l2*/\n"
                 "/*[417][437]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[437][457]*/       0,0,0,0,0,\n"
                 "/*[442][462]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[443][463]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[463][483]*/         0,0,0,0,0,\n"
                 "/*[468][488]*/         VAL_|ALIA, 42,2,/*l1*/\n"
                 "/*[469][491]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[489][511]*/         0,0,0,0,0,\n"
                 "/*[494][516]*/         VAL_|ALIA|PEX2, 46,2,/*l1*/\n"
                 "/*[495][519]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[515][539]*/         0,0,0,0,0,\n"
                 "/*[520][544]*/       ESEQ|PEX2,\n"
                 "/*[521][545]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[541][565]*/       0,0,0,0,0,\n"
                 "/*[546][570]*/     EMAP,\n"
                 "/*[547][571]*/     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[567][591]*/     0,0,0,0,0,\n"
                 "/*[572][596]*/   EDOC,\n"
                 "/*[573][597]*/   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[593][617]*/   0,0,0,0,0,\n"
                 "/*[598][622]*/ ESTR,\n"
                 ""
                 "",
                 "/*[0][0]*/ BSTR,\n"
                 "/*[1][1]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[21][21]*/ 0,0,0,0,0,\n"
                 "/*[26][26]*/ BDOC,\n"
                 "/*[27][27]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[47][47]*/ 0,0,0,0,0,\n"
                 "/*[52][52]*/ VAL_|BMAP|BLCK,\n"
                 "/*[53][53]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[73][73]*/ 0,0,0,0,0,\n"
                 "/*[78][78]*/ KEY_|SCLR|PLAI, 0,2,/*l0*/\n"
                 "/*[79][81]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[99][101]*/ 0,0,0,0,0,\n"
                 "/*[104][106]*/ VAL_|ANCH|PEX2, 5,2,/*l0*/\n"
                 "/*[105][109]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[125][129]*/ 0,0,0,0,0,\n"
                 "/*[130][134]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[131][135]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[151][155]*/ 0,0,0,0,0,\n"
                 "/*[156][160]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[157][163]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[177][183]*/ 0,0,0,0,0,\n"
                 "/*[182][188]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[183][191]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[203][211]*/ 0,0,0,0,0,\n"
                 "/*[208][216]*/ ESEQ|PEX2,\n"
                 "/*[209][217]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[229][237]*/ 0,0,0,0,0,\n"
                 "/*[234][242]*/ KEY_|SCLR|PLAI, 14,2,/*l1*/\n"
                 "/*[235][245]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[255][265]*/ 0,0,0,0,0,\n"
                 "/*[260][270]*/ VAL_|ANCH|PEX2, 19,2,/*l1*/\n"
                 "/*[261][273]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[281][293]*/ 0,0,0,0,0,\n"
                 "/*[286][298]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[287][299]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[307][319]*/ 0,0,0,0,0,\n"
                 "/*[312][324]*/ VAL_|ALIA, 24,2,/*l0*/\n"
                 "/*[313][327]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[333][347]*/ 0,0,0,0,0,\n"
                 "/*[338][352]*/ VAL_|ALIA|PEX2, 28,2,/*l0*/\n"
                 "/*[339][355]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[359][375]*/ 0,0,0,0,0,\n"
                 "/*[364][380]*/ ESEQ|PEX2,\n"
                 "/*[365][381]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[385][401]*/ 0,0,0,0,0,\n"
                 "/*[390][406]*/ KEY_|SCLR|PLAI, 32,2,/*l2*/\n"
                 "/*[391][409]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[411][429]*/ 0,0,0,0,0,\n"
                 "/*[416][434]*/ VAL_|ANCH|PEX2, 37,2,/*l2*/\n"
                 "/*[417][437]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[437][457]*/ 0,0,0,0,0,\n"
                 "/*[442][462]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[443][463]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[463][483]*/ 0,0,0,0,0,\n"
                 "/*[468][488]*/ VAL_|ALIA, 42,2,/*l1*/\n"
                 "/*[469][491]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[489][511]*/ 0,0,0,0,0,\n"
                 "/*[494][516]*/ VAL_|ALIA|PEX2, 46,2,/*l1*/\n"
                 "/*[495][519]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[515][539]*/ 0,0,0,0,0,\n"
                 "/*[520][544]*/ ESEQ|PEX2,\n"
                 "/*[521][545]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[541][565]*/ 0,0,0,0,0,\n"
                 "/*[546][570]*/ EMAP,\n"
                 "/*[547][571]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[567][591]*/ 0,0,0,0,0,\n"
                 "/*[572][596]*/ EDOC,\n"
                 "/*[573][597]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[593][617]*/ 0,0,0,0,0,\n"
                 "/*[598][622]*/ ESTR,\n"
                 ""

                 ""));
    ints.resolve_resize();
    SCOPED_CALL(test_format,
                (ints, 0,
                 ""
                 "[0][0] BSTR(0x84)\n"
                 "[1][1]   BDOC(0x44)\n"
                 "[2][2]     VAL_|BMAP|BLCK(0x26)\n"
                 "[3][3]       KEY_|SCLR|PLAI(0x8101): 0 [2]~~~l0~~~\n"
                 "[4][6]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[5][7]         VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[6][10]         VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[7][13]       ESEQ|PEX2(0x4000018)\n"
                 "[8][14]       KEY_|SCLR|PLAI(0x8101): 14 [2]~~~l1~~~\n"
                 "[9][17]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[10][18]         VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[11][19]           RREF(0x800000): 7:13\n"
                 "[12][22]         ESEQ|PEX2(0x4000018)\n"
                 "[13][23]         VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[14][24]           RREF(0x800000): 7:13\n"
                 "[15][27]         ESEQ|PEX2(0x4000018)\n"
                 "[16][28]       ESEQ(0x18)\n"
                 "[17][29]       KEY_|SCLR|PLAI(0x8101): 32 [2]~~~l2~~~\n"
                 "[18][32]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[19][33]         VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[20][34]           RREF(0x800000): 18:28\n"
                 "[21][37]         ESEQ|PEX2(0x4000018)\n"
                 "[22][38]         VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[23][39]           RREF(0x800000): 18:28\n"
                 "[24][42]         ESEQ|PEX2(0x4000018)\n"
                 "[25][43]       ESEQ(0x18)\n"
                 "[26][44]     EMAP(0x28)\n"
                 "[27][45]   EDOC(0x48)\n"
                 "[28][46] ESTR(0x88)\n"
                 "src.len=50 arena.len(unused)=0\n"
                 "",
                 ""
                 "[0][0] BSTR(0x84)\n"
                 "[1][1] BDOC(0x44)\n"
                 "[2][2] VAL_|BMAP|BLCK(0x26)\n"
                 "[3][3] KEY_|SCLR|PLAI(0x8101): 0 [2]~~~l0~~~\n"
                 "[4][6] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[5][7] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[6][10] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[7][13] ESEQ|PEX2(0x4000018)\n"
                 "[8][14] KEY_|SCLR|PLAI(0x8101): 14 [2]~~~l1~~~\n"
                 "[9][17] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[10][18] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[11][19] RREF(0x800000): 7:13\n"
                 "[12][22] ESEQ|PEX2(0x4000018)\n"
                 "[13][23] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[14][24] RREF(0x800000): 7:13\n"
                 "[15][27] ESEQ|PEX2(0x4000018)\n"
                 "[16][28] ESEQ(0x18)\n"
                 "[17][29] KEY_|SCLR|PLAI(0x8101): 32 [2]~~~l2~~~\n"
                 "[18][32] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[19][33] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[20][34] RREF(0x800000): 18:28\n"
                 "[21][37] ESEQ|PEX2(0x4000018)\n"
                 "[22][38] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[23][39] RREF(0x800000): 18:28\n"
                 "[24][42] ESEQ|PEX2(0x4000018)\n"
                 "[25][43] ESEQ(0x18)\n"
                 "[26][44] EMAP(0x28)\n"
                 "[27][45] EDOC(0x48)\n"
                 "[28][46] ESTR(0x88)\n"
                 "src.len=50 arena.len(unused)=0\n"
                 "",
                 ""
                 "/*[0][0]*/ BSTR,\n"
                 "/*[1][1]*/   BDOC,\n"
                 "/*[2][2]*/     VAL_|BMAP|BLCK,\n"
                 "/*[3][3]*/       KEY_|SCLR|PLAI, 0,2,/*l0*/\n"
                 "/*[4][6]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[5][7]*/         VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[7][13]*/       ESEQ|PEX2,\n"
                 "/*[8][14]*/       KEY_|SCLR|PLAI, 14,2,/*l1*/\n"
                 "/*[9][17]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[10][18]*/         VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[11][19]*/           RREF,7,13,\n"
                 "/*[12][22]*/         ESEQ|PEX2,\n"
                 "/*[13][23]*/         VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[14][24]*/           RREF,7,13,\n"
                 "/*[15][27]*/         ESEQ|PEX2,\n"
                 "/*[16][28]*/       ESEQ,\n"
                 "/*[17][29]*/       KEY_|SCLR|PLAI, 32,2,/*l2*/\n"
                 "/*[18][32]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[19][33]*/         VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[20][34]*/           RREF,18,28,\n"
                 "/*[21][37]*/         ESEQ|PEX2,\n"
                 "/*[22][38]*/         VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[23][39]*/           RREF,18,28,\n"
                 "/*[24][42]*/         ESEQ|PEX2,\n"
                 "/*[25][43]*/       ESEQ,\n"
                 "/*[26][44]*/     EMAP,\n"
                 "/*[27][45]*/   EDOC,\n"
                 "/*[28][46]*/ ESTR,\n"
                 "",
                 "/*[0][0]*/ BSTR,\n"
                 "/*[1][1]*/ BDOC,\n"
                 "/*[2][2]*/ VAL_|BMAP|BLCK,\n"
                 "/*[3][3]*/ KEY_|SCLR|PLAI, 0,2,/*l0*/\n"
                 "/*[4][6]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[5][7]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[6][10]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[7][13]*/ ESEQ|PEX2,\n"
                 "/*[8][14]*/ KEY_|SCLR|PLAI, 14,2,/*l1*/\n"
                 "/*[9][17]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[10][18]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[11][19]*/ RREF,7,13,\n"
                 "/*[12][22]*/ ESEQ|PEX2,\n"
                 "/*[13][23]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[14][24]*/ RREF,7,13,\n"
                 "/*[15][27]*/ ESEQ|PEX2,\n"
                 "/*[16][28]*/ ESEQ,\n"
                 "/*[17][29]*/ KEY_|SCLR|PLAI, 32,2,/*l2*/\n"
                 "/*[18][32]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[19][33]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[20][34]*/ RREF,18,28,\n"
                 "/*[21][37]*/ ESEQ|PEX2,\n"
                 "/*[22][38]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[23][39]*/ RREF,18,28,\n"
                 "/*[24][42]*/ ESEQ|PEX2,\n"
                 "/*[25][43]*/ ESEQ,\n"
                 "/*[26][44]*/ EMAP,\n"
                 "/*[27][45]*/ EDOC,\n"
                 "/*[28][46]*/ ESTR,\n"
                 ""));
    SCOPED_CALL(test_format,
                (ints, 25,
                 ""

                 "[0][0] BSTR(0x84)\n"
                 "[1][1]   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[21][21]   0,0,0,0,0,\n"
                 "[26][26]   BDOC(0x44)\n"
                 "[27][27]     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[47][47]     0,0,0,0,0,\n"
                 "[52][52]     VAL_|BMAP|BLCK(0x26)\n"
                 "[53][53]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[73][73]       0,0,0,0,0,\n"
                 "[78][78]       KEY_|SCLR|PLAI(0x8101): 0 [2]~~~l0~~~\n"
                 "[79][81]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[99][101]       0,0,0,0,0,\n"
                 "[104][106]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[105][107]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[125][127]         0,0,0,0,0,\n"
                 "[130][132]         VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[131][135]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[151][155]         0,0,0,0,0,\n"
                 "[156][160]         VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[157][163]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[177][183]         0,0,0,0,0,\n"
                 "[182][188]       ESEQ|PEX2(0x4000018)\n"
                 "[183][189]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[203][209]       0,0,0,0,0,\n"
                 "[208][214]       KEY_|SCLR|PLAI(0x8101): 14 [2]~~~l1~~~\n"
                 "[209][217]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[229][237]       0,0,0,0,0,\n"
                 "[234][242]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[235][243]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[255][263]         0,0,0,0,0,\n"
                 "[260][268]         VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[261][269]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[281][289]           0,0,0,0,0,\n"
                 "[286][294]           RREF(0x800000): 132:188\n"
                 "[287][297]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[307][317]           0,0,0,0,0,\n"
                 "[312][322]         ESEQ|PEX2(0x4000018)\n"
                 "[313][323]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[333][343]         0,0,0,0,0,\n"
                 "[338][348]         VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[339][349]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[359][369]           0,0,0,0,0,\n"
                 "[364][374]           RREF(0x800000): 132:188\n"
                 "[365][377]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[385][397]           0,0,0,0,0,\n"
                 "[390][402]         ESEQ|PEX2(0x4000018)\n"
                 "[391][403]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[411][423]         0,0,0,0,0,\n"
                 "[416][428]       ESEQ(0x18)\n"
                 "[417][429]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[437][449]       0,0,0,0,0,\n"
                 "[442][454]       KEY_|SCLR|PLAI(0x8101): 32 [2]~~~l2~~~\n"
                 "[443][457]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[463][477]       0,0,0,0,0,\n"
                 "[468][482]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[469][483]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[489][503]         0,0,0,0,0,\n"
                 "[494][508]         VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[495][509]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[515][529]           0,0,0,0,0,\n"
                 "[520][534]           RREF(0x800000): 268:428\n"
                 "[521][537]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[541][557]           0,0,0,0,0,\n"
                 "[546][562]         ESEQ|PEX2(0x4000018)\n"
                 "[547][563]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[567][583]         0,0,0,0,0,\n"
                 "[572][588]         VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[573][589]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[593][609]           0,0,0,0,0,\n"
                 "[598][614]           RREF(0x800000): 268:428\n"
                 "[599][617]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[619][637]           0,0,0,0,0,\n"
                 "[624][642]         ESEQ|PEX2(0x4000018)\n"
                 "[625][643]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[645][663]         0,0,0,0,0,\n"
                 "[650][668]       ESEQ(0x18)\n"
                 "[651][669]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[671][689]       0,0,0,0,0,\n"
                 "[676][694]     EMAP(0x28)\n"
                 "[677][695]     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[697][715]     0,0,0,0,0,\n"
                 "[702][720]   EDOC(0x48)\n"
                 "[703][721]   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[723][741]   0,0,0,0,0,\n"
                 "[728][746] ESTR(0x88)\n"
                 "src.len=50 arena.len(unused)=0\n"

                 "",
                 ""

                 "[0][0] BSTR(0x84)\n"
                 "[1][1] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[21][21] 0,0,0,0,0,\n"
                 "[26][26] BDOC(0x44)\n"
                 "[27][27] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[47][47] 0,0,0,0,0,\n"
                 "[52][52] VAL_|BMAP|BLCK(0x26)\n"
                 "[53][53] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[73][73] 0,0,0,0,0,\n"
                 "[78][78] KEY_|SCLR|PLAI(0x8101): 0 [2]~~~l0~~~\n"
                 "[79][81] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[99][101] 0,0,0,0,0,\n"
                 "[104][106] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[105][107] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[125][127] 0,0,0,0,0,\n"
                 "[130][132] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[131][135] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[151][155] 0,0,0,0,0,\n"
                 "[156][160] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[157][163] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[177][183] 0,0,0,0,0,\n"
                 "[182][188] ESEQ|PEX2(0x4000018)\n"
                 "[183][189] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[203][209] 0,0,0,0,0,\n"
                 "[208][214] KEY_|SCLR|PLAI(0x8101): 14 [2]~~~l1~~~\n"
                 "[209][217] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[229][237] 0,0,0,0,0,\n"
                 "[234][242] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[235][243] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[255][263] 0,0,0,0,0,\n"
                 "[260][268] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[261][269] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[281][289] 0,0,0,0,0,\n"
                 "[286][294] RREF(0x800000): 132:188\n"
                 "[287][297] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[307][317] 0,0,0,0,0,\n"
                 "[312][322] ESEQ|PEX2(0x4000018)\n"
                 "[313][323] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[333][343] 0,0,0,0,0,\n"
                 "[338][348] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[339][349] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[359][369] 0,0,0,0,0,\n"
                 "[364][374] RREF(0x800000): 132:188\n"
                 "[365][377] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[385][397] 0,0,0,0,0,\n"
                 "[390][402] ESEQ|PEX2(0x4000018)\n"
                 "[391][403] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[411][423] 0,0,0,0,0,\n"
                 "[416][428] ESEQ(0x18)\n"
                 "[417][429] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[437][449] 0,0,0,0,0,\n"
                 "[442][454] KEY_|SCLR|PLAI(0x8101): 32 [2]~~~l2~~~\n"
                 "[443][457] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[463][477] 0,0,0,0,0,\n"
                 "[468][482] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[469][483] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[489][503] 0,0,0,0,0,\n"
                 "[494][508] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[495][509] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[515][529] 0,0,0,0,0,\n"
                 "[520][534] RREF(0x800000): 268:428\n"
                 "[521][537] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[541][557] 0,0,0,0,0,\n"
                 "[546][562] ESEQ|PEX2(0x4000018)\n"
                 "[547][563] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[567][583] 0,0,0,0,0,\n"
                 "[572][588] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[573][589] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[593][609] 0,0,0,0,0,\n"
                 "[598][614] RREF(0x800000): 268:428\n"
                 "[599][617] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[619][637] 0,0,0,0,0,\n"
                 "[624][642] ESEQ|PEX2(0x4000018)\n"
                 "[625][643] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[645][663] 0,0,0,0,0,\n"
                 "[650][668] ESEQ(0x18)\n"
                 "[651][669] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[671][689] 0,0,0,0,0,\n"
                 "[676][694] EMAP(0x28)\n"
                 "[677][695] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[697][715] 0,0,0,0,0,\n"
                 "[702][720] EDOC(0x48)\n"
                 "[703][721] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[723][741] 0,0,0,0,0,\n"
                 "[728][746] ESTR(0x88)\n"
                 "src.len=50 arena.len(unused)=0\n"

                 "",
                 ""

                 "/*[0][0]*/ BSTR,\n"
                 "/*[1][1]*/   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[21][21]*/   0,0,0,0,0,\n"
                 "/*[26][26]*/   BDOC,\n"
                 "/*[27][27]*/     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[47][47]*/     0,0,0,0,0,\n"
                 "/*[52][52]*/     VAL_|BMAP|BLCK,\n"
                 "/*[53][53]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[73][73]*/       0,0,0,0,0,\n"
                 "/*[78][78]*/       KEY_|SCLR|PLAI, 0,2,/*l0*/\n"
                 "/*[79][81]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[99][101]*/       0,0,0,0,0,\n"
                 "/*[104][106]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[105][107]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[125][127]*/         0,0,0,0,0,\n"
                 "/*[130][132]*/         VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[131][135]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[151][155]*/         0,0,0,0,0,\n"
                 "/*[156][160]*/         VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[157][163]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[177][183]*/         0,0,0,0,0,\n"
                 "/*[182][188]*/       ESEQ|PEX2,\n"
                 "/*[183][189]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[203][209]*/       0,0,0,0,0,\n"
                 "/*[208][214]*/       KEY_|SCLR|PLAI, 14,2,/*l1*/\n"
                 "/*[209][217]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[229][237]*/       0,0,0,0,0,\n"
                 "/*[234][242]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[235][243]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[255][263]*/         0,0,0,0,0,\n"
                 "/*[260][268]*/         VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[261][269]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[281][289]*/           0,0,0,0,0,\n"
                 "/*[286][294]*/           RREF,132,188,\n"
                 "/*[287][297]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[307][317]*/           0,0,0,0,0,\n"
                 "/*[312][322]*/         ESEQ|PEX2,\n"
                 "/*[313][323]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[333][343]*/         0,0,0,0,0,\n"
                 "/*[338][348]*/         VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[339][349]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[359][369]*/           0,0,0,0,0,\n"
                 "/*[364][374]*/           RREF,132,188,\n"
                 "/*[365][377]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[385][397]*/           0,0,0,0,0,\n"
                 "/*[390][402]*/         ESEQ|PEX2,\n"
                 "/*[391][403]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[411][423]*/         0,0,0,0,0,\n"
                 "/*[416][428]*/       ESEQ,\n"
                 "/*[417][429]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[437][449]*/       0,0,0,0,0,\n"
                 "/*[442][454]*/       KEY_|SCLR|PLAI, 32,2,/*l2*/\n"
                 "/*[443][457]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[463][477]*/       0,0,0,0,0,\n"
                 "/*[468][482]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[469][483]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[489][503]*/         0,0,0,0,0,\n"
                 "/*[494][508]*/         VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[495][509]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[515][529]*/           0,0,0,0,0,\n"
                 "/*[520][534]*/           RREF,268,428,\n"
                 "/*[521][537]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[541][557]*/           0,0,0,0,0,\n"
                 "/*[546][562]*/         ESEQ|PEX2,\n"
                 "/*[547][563]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[567][583]*/         0,0,0,0,0,\n"
                 "/*[572][588]*/         VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[573][589]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[593][609]*/           0,0,0,0,0,\n"
                 "/*[598][614]*/           RREF,268,428,\n"
                 "/*[599][617]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[619][637]*/           0,0,0,0,0,\n"
                 "/*[624][642]*/         ESEQ|PEX2,\n"
                 "/*[625][643]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[645][663]*/         0,0,0,0,0,\n"
                 "/*[650][668]*/       ESEQ,\n"
                 "/*[651][669]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[671][689]*/       0,0,0,0,0,\n"
                 "/*[676][694]*/     EMAP,\n"
                 "/*[677][695]*/     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[697][715]*/     0,0,0,0,0,\n"
                 "/*[702][720]*/   EDOC,\n"
                 "/*[703][721]*/   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[723][741]*/   0,0,0,0,0,\n"
                 "/*[728][746]*/ ESTR,\n"

                 "",
                 ""

                 "/*[0][0]*/ BSTR,\n"
                 "/*[1][1]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[21][21]*/ 0,0,0,0,0,\n"
                 "/*[26][26]*/ BDOC,\n"
                 "/*[27][27]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[47][47]*/ 0,0,0,0,0,\n"
                 "/*[52][52]*/ VAL_|BMAP|BLCK,\n"
                 "/*[53][53]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[73][73]*/ 0,0,0,0,0,\n"
                 "/*[78][78]*/ KEY_|SCLR|PLAI, 0,2,/*l0*/\n"
                 "/*[79][81]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[99][101]*/ 0,0,0,0,0,\n"
                 "/*[104][106]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[105][107]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[125][127]*/ 0,0,0,0,0,\n"
                 "/*[130][132]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[131][135]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[151][155]*/ 0,0,0,0,0,\n"
                 "/*[156][160]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[157][163]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[177][183]*/ 0,0,0,0,0,\n"
                 "/*[182][188]*/ ESEQ|PEX2,\n"
                 "/*[183][189]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[203][209]*/ 0,0,0,0,0,\n"
                 "/*[208][214]*/ KEY_|SCLR|PLAI, 14,2,/*l1*/\n"
                 "/*[209][217]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[229][237]*/ 0,0,0,0,0,\n"
                 "/*[234][242]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[235][243]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[255][263]*/ 0,0,0,0,0,\n"
                 "/*[260][268]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[261][269]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[281][289]*/ 0,0,0,0,0,\n"
                 "/*[286][294]*/ RREF,132,188,\n"
                 "/*[287][297]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[307][317]*/ 0,0,0,0,0,\n"
                 "/*[312][322]*/ ESEQ|PEX2,\n"
                 "/*[313][323]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[333][343]*/ 0,0,0,0,0,\n"
                 "/*[338][348]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[339][349]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[359][369]*/ 0,0,0,0,0,\n"
                 "/*[364][374]*/ RREF,132,188,\n"
                 "/*[365][377]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[385][397]*/ 0,0,0,0,0,\n"
                 "/*[390][402]*/ ESEQ|PEX2,\n"
                 "/*[391][403]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[411][423]*/ 0,0,0,0,0,\n"
                 "/*[416][428]*/ ESEQ,\n"
                 "/*[417][429]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[437][449]*/ 0,0,0,0,0,\n"
                 "/*[442][454]*/ KEY_|SCLR|PLAI, 32,2,/*l2*/\n"
                 "/*[443][457]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[463][477]*/ 0,0,0,0,0,\n"
                 "/*[468][482]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[469][483]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[489][503]*/ 0,0,0,0,0,\n"
                 "/*[494][508]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[495][509]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[515][529]*/ 0,0,0,0,0,\n"
                 "/*[520][534]*/ RREF,268,428,\n"
                 "/*[521][537]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[541][557]*/ 0,0,0,0,0,\n"
                 "/*[546][562]*/ ESEQ|PEX2,\n"
                 "/*[547][563]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[567][583]*/ 0,0,0,0,0,\n"
                 "/*[572][588]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[573][589]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[593][609]*/ 0,0,0,0,0,\n"
                 "/*[598][614]*/ RREF,268,428,\n"
                 "/*[599][617]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[619][637]*/ 0,0,0,0,0,\n"
                 "/*[624][642]*/ ESEQ|PEX2,\n"
                 "/*[625][643]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[645][663]*/ 0,0,0,0,0,\n"
                 "/*[650][668]*/ ESEQ,\n"
                 "/*[651][669]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[671][689]*/ 0,0,0,0,0,\n"
                 "/*[676][694]*/ EMAP,\n"
                 "/*[677][695]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[697][715]*/ 0,0,0,0,0,\n"
                 "/*[702][720]*/ EDOC,\n"
                 "/*[703][721]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[723][741]*/ 0,0,0,0,0,\n"
                 "/*[728][746]*/ ESTR,\n"

                 ""));
    src = yaml;
    ievt::TestBuffers ints_dup;
    parse_ints(src, &ints_dup);
    ints_dup.resolve_resize(ResolveOptions{}.ievt_use_rref(false));
    SCOPED_CALL(test_format,
                (ints_dup, 0,
                 ""
                 "[0][0] BSTR(0x84)\n"
                 "[1][1]   BDOC(0x44)\n"
                 "[2][2]     VAL_|BMAP|BLCK(0x26)\n"
                 "[3][3]       KEY_|SCLR|PLAI(0x8101): 0 [2]~~~l0~~~\n"
                 "[4][6]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[5][7]         VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[6][10]         VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[7][13]       ESEQ|PEX2(0x4000018)\n"
                 "[8][14]       KEY_|SCLR|PLAI(0x8101): 14 [2]~~~l1~~~\n"
                 "[9][17]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[10][18]         VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[11][19]           VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[12][22]           VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[13][25]         ESEQ|PEX2(0x4000018)\n"
                 "[14][26]         VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[15][27]           VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[16][30]           VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[17][33]         ESEQ|PEX2(0x4000018)\n"
                 "[18][34]       ESEQ(0x18)\n"
                 "[19][35]       KEY_|SCLR|PLAI(0x8101): 32 [2]~~~l2~~~\n"
                 "[20][38]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[21][39]         VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[22][40]           VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[23][41]             VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[24][44]             VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[25][47]           ESEQ|PEX2(0x4000018)\n"
                 "[26][48]           VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[27][49]             VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[28][52]             VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[29][55]           ESEQ|PEX2(0x4000018)\n"
                 "[30][56]         ESEQ(0x18)\n"
                 "[31][57]         VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[32][58]           VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[33][59]             VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[34][62]             VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[35][65]           ESEQ|PEX2(0x4000018)\n"
                 "[36][66]           VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[37][67]             VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[38][70]             VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[39][73]           ESEQ|PEX2(0x4000018)\n"
                 "[40][74]         ESEQ(0x18)\n"
                 "[41][75]       ESEQ(0x18)\n"
                 "[42][76]     EMAP(0x28)\n"
                 "[43][77]   EDOC(0x48)\n"
                 "[44][78] ESTR(0x88)\n"
                 "src.len=50 arena.len(unused)=0\n"
                 "",
                 ""
                 "[0][0] BSTR(0x84)\n"
                 "[1][1] BDOC(0x44)\n"
                 "[2][2] VAL_|BMAP|BLCK(0x26)\n"
                 "[3][3] KEY_|SCLR|PLAI(0x8101): 0 [2]~~~l0~~~\n"
                 "[4][6] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[5][7] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[6][10] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[7][13] ESEQ|PEX2(0x4000018)\n"
                 "[8][14] KEY_|SCLR|PLAI(0x8101): 14 [2]~~~l1~~~\n"
                 "[9][17] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[10][18] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[11][19] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[12][22] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[13][25] ESEQ|PEX2(0x4000018)\n"
                 "[14][26] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[15][27] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[16][30] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[17][33] ESEQ|PEX2(0x4000018)\n"
                 "[18][34] ESEQ(0x18)\n"
                 "[19][35] KEY_|SCLR|PLAI(0x8101): 32 [2]~~~l2~~~\n"
                 "[20][38] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[21][39] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[22][40] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[23][41] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[24][44] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[25][47] ESEQ|PEX2(0x4000018)\n"
                 "[26][48] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[27][49] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[28][52] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[29][55] ESEQ|PEX2(0x4000018)\n"
                 "[30][56] ESEQ(0x18)\n"
                 "[31][57] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[32][58] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[33][59] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[34][62] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[35][65] ESEQ|PEX2(0x4000018)\n"
                 "[36][66] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[37][67] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[38][70] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[39][73] ESEQ|PEX2(0x4000018)\n"
                 "[40][74] ESEQ(0x18)\n"
                 "[41][75] ESEQ(0x18)\n"
                 "[42][76] EMAP(0x28)\n"
                 "[43][77] EDOC(0x48)\n"
                 "[44][78] ESTR(0x88)\n"
                 "src.len=50 arena.len(unused)=0\n"
                 "",
                 ""
                 "/*[0][0]*/ BSTR,\n"
                 "/*[1][1]*/   BDOC,\n"
                 "/*[2][2]*/     VAL_|BMAP|BLCK,\n"
                 "/*[3][3]*/       KEY_|SCLR|PLAI, 0,2,/*l0*/\n"
                 "/*[4][6]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[5][7]*/         VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[6][10]*/         VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[7][13]*/       ESEQ|PEX2,\n"
                 "/*[8][14]*/       KEY_|SCLR|PLAI, 14,2,/*l1*/\n"
                 "/*[9][17]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[10][18]*/         VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[11][19]*/           VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[12][22]*/           VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[13][25]*/         ESEQ|PEX2,\n"
                 "/*[14][26]*/         VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[15][27]*/           VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[16][30]*/           VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[17][33]*/         ESEQ|PEX2,\n"
                 "/*[18][34]*/       ESEQ,\n"
                 "/*[19][35]*/       KEY_|SCLR|PLAI, 32,2,/*l2*/\n"
                 "/*[20][38]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[21][39]*/         VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[22][40]*/           VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[23][41]*/             VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[24][44]*/             VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[25][47]*/           ESEQ|PEX2,\n"
                 "/*[26][48]*/           VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[27][49]*/             VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[28][52]*/             VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[29][55]*/           ESEQ|PEX2,\n"
                 "/*[30][56]*/         ESEQ,\n"
                 "/*[31][57]*/         VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[32][58]*/           VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[33][59]*/             VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[34][62]*/             VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[35][65]*/           ESEQ|PEX2,\n"
                 "/*[36][66]*/           VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[37][67]*/             VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[38][70]*/             VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[39][73]*/           ESEQ|PEX2,\n"
                 "/*[40][74]*/         ESEQ,\n"
                 "/*[41][75]*/       ESEQ,\n"
                 "/*[42][76]*/     EMAP,\n"
                 "/*[43][77]*/   EDOC,\n"
                 "/*[44][78]*/ ESTR,\n"
                 "",
                 "/*[0][0]*/ BSTR,\n"
                 "/*[1][1]*/ BDOC,\n"
                 "/*[2][2]*/ VAL_|BMAP|BLCK,\n"
                 "/*[3][3]*/ KEY_|SCLR|PLAI, 0,2,/*l0*/\n"
                 "/*[4][6]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[5][7]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[6][10]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[7][13]*/ ESEQ|PEX2,\n"
                 "/*[8][14]*/ KEY_|SCLR|PLAI, 14,2,/*l1*/\n"
                 "/*[9][17]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[10][18]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[11][19]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[12][22]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[13][25]*/ ESEQ|PEX2,\n"
                 "/*[14][26]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[15][27]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[16][30]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[17][33]*/ ESEQ|PEX2,\n"
                 "/*[18][34]*/ ESEQ,\n"
                 "/*[19][35]*/ KEY_|SCLR|PLAI, 32,2,/*l2*/\n"
                 "/*[20][38]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[21][39]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[22][40]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[23][41]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[24][44]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[25][47]*/ ESEQ|PEX2,\n"
                 "/*[26][48]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[27][49]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[28][52]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[29][55]*/ ESEQ|PEX2,\n"
                 "/*[30][56]*/ ESEQ,\n"
                 "/*[31][57]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[32][58]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[33][59]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[34][62]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[35][65]*/ ESEQ|PEX2,\n"
                 "/*[36][66]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[37][67]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[38][70]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[39][73]*/ ESEQ|PEX2,\n"
                 "/*[40][74]*/ ESEQ,\n"
                 "/*[41][75]*/ ESEQ,\n"
                 "/*[42][76]*/ EMAP,\n"
                 "/*[43][77]*/ EDOC,\n"
                 "/*[44][78]*/ ESTR,\n"
                 ""));
    SCOPED_CALL(test_format,
                (ints_dup, 25,
                 ""

                 "[0][0] BSTR(0x84)\n"
                 "[1][1]   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[21][21]   0,0,0,0,0,\n"
                 "[26][26]   BDOC(0x44)\n"
                 "[27][27]     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[47][47]     0,0,0,0,0,\n"
                 "[52][52]     VAL_|BMAP|BLCK(0x26)\n"
                 "[53][53]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[73][73]       0,0,0,0,0,\n"
                 "[78][78]       KEY_|SCLR|PLAI(0x8101): 0 [2]~~~l0~~~\n"
                 "[79][81]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[99][101]       0,0,0,0,0,\n"
                 "[104][106]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[105][107]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[125][127]         0,0,0,0,0,\n"
                 "[130][132]         VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[131][135]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[151][155]         0,0,0,0,0,\n"
                 "[156][160]         VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[157][163]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[177][183]         0,0,0,0,0,\n"
                 "[182][188]       ESEQ|PEX2(0x4000018)\n"
                 "[183][189]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[203][209]       0,0,0,0,0,\n"
                 "[208][214]       KEY_|SCLR|PLAI(0x8101): 14 [2]~~~l1~~~\n"
                 "[209][217]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[229][237]       0,0,0,0,0,\n"
                 "[234][242]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[235][243]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[255][263]         0,0,0,0,0,\n"
                 "[260][268]         VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[261][269]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[281][289]           0,0,0,0,0,\n"
                 "[286][294]           VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[287][297]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[307][317]           0,0,0,0,0,\n"
                 "[312][322]           VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[313][325]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[333][345]           0,0,0,0,0,\n"
                 "[338][350]         ESEQ|PEX2(0x4000018)\n"
                 "[339][351]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[359][371]         0,0,0,0,0,\n"
                 "[364][376]         VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[365][377]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[385][397]           0,0,0,0,0,\n"
                 "[390][402]           VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[391][405]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[411][425]           0,0,0,0,0,\n"
                 "[416][430]           VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[417][433]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[437][453]           0,0,0,0,0,\n"
                 "[442][458]         ESEQ|PEX2(0x4000018)\n"
                 "[443][459]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[463][479]         0,0,0,0,0,\n"
                 "[468][484]       ESEQ(0x18)\n"
                 "[469][485]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[489][505]       0,0,0,0,0,\n"
                 "[494][510]       KEY_|SCLR|PLAI(0x8101): 32 [2]~~~l2~~~\n"
                 "[495][513]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[515][533]       0,0,0,0,0,\n"
                 "[520][538]       VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[521][539]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[541][559]         0,0,0,0,0,\n"
                 "[546][564]         VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[547][565]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[567][585]           0,0,0,0,0,\n"
                 "[572][590]           VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[573][591]             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[593][611]             0,0,0,0,0,\n"
                 "[598][616]             VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[599][619]             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[619][639]             0,0,0,0,0,\n"
                 "[624][644]             VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[625][647]             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[645][667]             0,0,0,0,0,\n"
                 "[650][672]           ESEQ|PEX2(0x4000018)\n"
                 "[651][673]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[671][693]           0,0,0,0,0,\n"
                 "[676][698]           VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[677][699]             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[697][719]             0,0,0,0,0,\n"
                 "[702][724]             VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[703][727]             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[723][747]             0,0,0,0,0,\n"
                 "[728][752]             VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[729][755]             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[749][775]             0,0,0,0,0,\n"
                 "[754][780]           ESEQ|PEX2(0x4000018)\n"
                 "[755][781]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[775][801]           0,0,0,0,0,\n"
                 "[780][806]         ESEQ(0x18)\n"
                 "[781][807]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[801][827]         0,0,0,0,0,\n"
                 "[806][832]         VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[807][833]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[827][853]           0,0,0,0,0,\n"
                 "[832][858]           VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[833][859]             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[853][879]             0,0,0,0,0,\n"
                 "[858][884]             VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[859][887]             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[879][907]             0,0,0,0,0,\n"
                 "[884][912]             VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[885][915]             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[905][935]             0,0,0,0,0,\n"
                 "[910][940]           ESEQ|PEX2(0x4000018)\n"
                 "[911][941]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[931][961]           0,0,0,0,0,\n"
                 "[936][966]           VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[937][967]             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[957][987]             0,0,0,0,0,\n"
                 "[962][992]             VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[963][995]             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[983][1015]             0,0,0,0,0,\n"
                 "[988][1020]             VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[989][1023]             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[1009][1043]             0,0,0,0,0,\n"
                 "[1014][1048]           ESEQ|PEX2(0x4000018)\n"
                 "[1015][1049]           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[1035][1069]           0,0,0,0,0,\n"
                 "[1040][1074]         ESEQ(0x18)\n"
                 "[1041][1075]         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[1061][1095]         0,0,0,0,0,\n"
                 "[1066][1100]       ESEQ(0x18)\n"
                 "[1067][1101]       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[1087][1121]       0,0,0,0,0,\n"
                 "[1092][1126]     EMAP(0x28)\n"
                 "[1093][1127]     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[1113][1147]     0,0,0,0,0,\n"
                 "[1118][1152]   EDOC(0x48)\n"
                 "[1119][1153]   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[1139][1173]   0,0,0,0,0,\n"
                 "[1144][1178] ESTR(0x88)\n"
                 "src.len=50 arena.len(unused)=0\n"


                 "",
                 ""
                 "[0][0] BSTR(0x84)\n"
                 "[1][1] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[21][21] 0,0,0,0,0,\n"
                 "[26][26] BDOC(0x44)\n"
                 "[27][27] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[47][47] 0,0,0,0,0,\n"
                 "[52][52] VAL_|BMAP|BLCK(0x26)\n"
                 "[53][53] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[73][73] 0,0,0,0,0,\n"
                 "[78][78] KEY_|SCLR|PLAI(0x8101): 0 [2]~~~l0~~~\n"
                 "[79][81] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[99][101] 0,0,0,0,0,\n"
                 "[104][106] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[105][107] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[125][127] 0,0,0,0,0,\n"
                 "[130][132] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[131][135] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[151][155] 0,0,0,0,0,\n"
                 "[156][160] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[157][163] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[177][183] 0,0,0,0,0,\n"
                 "[182][188] ESEQ|PEX2(0x4000018)\n"
                 "[183][189] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[203][209] 0,0,0,0,0,\n"
                 "[208][214] KEY_|SCLR|PLAI(0x8101): 14 [2]~~~l1~~~\n"
                 "[209][217] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[229][237] 0,0,0,0,0,\n"
                 "[234][242] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[235][243] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[255][263] 0,0,0,0,0,\n"
                 "[260][268] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[261][269] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[281][289] 0,0,0,0,0,\n"
                 "[286][294] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[287][297] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[307][317] 0,0,0,0,0,\n"
                 "[312][322] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[313][325] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[333][345] 0,0,0,0,0,\n"
                 "[338][350] ESEQ|PEX2(0x4000018)\n"
                 "[339][351] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[359][371] 0,0,0,0,0,\n"
                 "[364][376] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[365][377] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[385][397] 0,0,0,0,0,\n"
                 "[390][402] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[391][405] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[411][425] 0,0,0,0,0,\n"
                 "[416][430] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[417][433] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[437][453] 0,0,0,0,0,\n"
                 "[442][458] ESEQ|PEX2(0x4000018)\n"
                 "[443][459] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[463][479] 0,0,0,0,0,\n"
                 "[468][484] ESEQ(0x18)\n"
                 "[469][485] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[489][505] 0,0,0,0,0,\n"
                 "[494][510] KEY_|SCLR|PLAI(0x8101): 32 [2]~~~l2~~~\n"
                 "[495][513] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[515][533] 0,0,0,0,0,\n"
                 "[520][538] VAL_|BSEQ|FLOW|FSL_|PEX2(0xc200016)\n"
                 "[521][539] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[541][559] 0,0,0,0,0,\n"
                 "[546][564] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[547][565] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[567][585] 0,0,0,0,0,\n"
                 "[572][590] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[573][591] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[593][611] 0,0,0,0,0,\n"
                 "[598][616] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[599][619] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[619][639] 0,0,0,0,0,\n"
                 "[624][644] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[625][647] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[645][667] 0,0,0,0,0,\n"
                 "[650][672] ESEQ|PEX2(0x4000018)\n"
                 "[651][673] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[671][693] 0,0,0,0,0,\n"
                 "[676][698] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[677][699] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[697][719] 0,0,0,0,0,\n"
                 "[702][724] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[703][727] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[723][747] 0,0,0,0,0,\n"
                 "[728][752] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[729][755] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[749][775] 0,0,0,0,0,\n"
                 "[754][780] ESEQ|PEX2(0x4000018)\n"
                 "[755][781] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[775][801] 0,0,0,0,0,\n"
                 "[780][806] ESEQ(0x18)\n"
                 "[781][807] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[801][827] 0,0,0,0,0,\n"
                 "[806][832] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[807][833] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[827][853] 0,0,0,0,0,\n"
                 "[832][858] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[833][859] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[853][879] 0,0,0,0,0,\n"
                 "[858][884] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[859][887] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[879][907] 0,0,0,0,0,\n"
                 "[884][912] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[885][915] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[905][935] 0,0,0,0,0,\n"
                 "[910][940] ESEQ|PEX2(0x4000018)\n"
                 "[911][941] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[931][961] 0,0,0,0,0,\n"
                 "[936][966] VAL_|BSEQ|FLOW|FSL_(0x8200016)\n"
                 "[937][967] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[957][987] 0,0,0,0,0,\n"
                 "[962][992] VAL_|SCLR|PLAI(0x8102): 9 [1]~~~x~~~\n"
                 "[963][995] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[983][1015] 0,0,0,0,0,\n"
                 "[988][1020] VAL_|SCLR|PLAI|PEX2(0x4008102): 11 [1]~~~x~~~\n"
                 "[989][1023] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[1009][1043] 0,0,0,0,0,\n"
                 "[1014][1048] ESEQ|PEX2(0x4000018)\n"
                 "[1015][1049] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[1035][1069] 0,0,0,0,0,\n"
                 "[1040][1074] ESEQ(0x18)\n"
                 "[1041][1075] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[1061][1095] 0,0,0,0,0,\n"
                 "[1066][1100] ESEQ(0x18)\n"
                 "[1067][1101] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[1087][1121] 0,0,0,0,0,\n"
                 "[1092][1126] EMAP(0x28)\n"
                 "[1093][1127] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[1113][1147] 0,0,0,0,0,\n"
                 "[1118][1152] EDOC(0x48)\n"
                 "[1119][1153] 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "[1139][1173] 0,0,0,0,0,\n"
                 "[1144][1178] ESTR(0x88)\n"
                 "src.len=50 arena.len(unused)=0\n"

                 "",
                 ""

                 "/*[0][0]*/ BSTR,\n"
                 "/*[1][1]*/   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[21][21]*/   0,0,0,0,0,\n"
                 "/*[26][26]*/   BDOC,\n"
                 "/*[27][27]*/     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[47][47]*/     0,0,0,0,0,\n"
                 "/*[52][52]*/     VAL_|BMAP|BLCK,\n"
                 "/*[53][53]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[73][73]*/       0,0,0,0,0,\n"
                 "/*[78][78]*/       KEY_|SCLR|PLAI, 0,2,/*l0*/\n"
                 "/*[79][81]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[99][101]*/       0,0,0,0,0,\n"
                 "/*[104][106]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[105][107]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[125][127]*/         0,0,0,0,0,\n"
                 "/*[130][132]*/         VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[131][135]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[151][155]*/         0,0,0,0,0,\n"
                 "/*[156][160]*/         VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[157][163]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[177][183]*/         0,0,0,0,0,\n"
                 "/*[182][188]*/       ESEQ|PEX2,\n"
                 "/*[183][189]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[203][209]*/       0,0,0,0,0,\n"
                 "/*[208][214]*/       KEY_|SCLR|PLAI, 14,2,/*l1*/\n"
                 "/*[209][217]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[229][237]*/       0,0,0,0,0,\n"
                 "/*[234][242]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[235][243]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[255][263]*/         0,0,0,0,0,\n"
                 "/*[260][268]*/         VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[261][269]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[281][289]*/           0,0,0,0,0,\n"
                 "/*[286][294]*/           VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[287][297]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[307][317]*/           0,0,0,0,0,\n"
                 "/*[312][322]*/           VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[313][325]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[333][345]*/           0,0,0,0,0,\n"
                 "/*[338][350]*/         ESEQ|PEX2,\n"
                 "/*[339][351]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[359][371]*/         0,0,0,0,0,\n"
                 "/*[364][376]*/         VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[365][377]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[385][397]*/           0,0,0,0,0,\n"
                 "/*[390][402]*/           VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[391][405]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[411][425]*/           0,0,0,0,0,\n"
                 "/*[416][430]*/           VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[417][433]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[437][453]*/           0,0,0,0,0,\n"
                 "/*[442][458]*/         ESEQ|PEX2,\n"
                 "/*[443][459]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[463][479]*/         0,0,0,0,0,\n"
                 "/*[468][484]*/       ESEQ,\n"
                 "/*[469][485]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[489][505]*/       0,0,0,0,0,\n"
                 "/*[494][510]*/       KEY_|SCLR|PLAI, 32,2,/*l2*/\n"
                 "/*[495][513]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[515][533]*/       0,0,0,0,0,\n"
                 "/*[520][538]*/       VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[521][539]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[541][559]*/         0,0,0,0,0,\n"
                 "/*[546][564]*/         VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[547][565]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[567][585]*/           0,0,0,0,0,\n"
                 "/*[572][590]*/           VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[573][591]*/             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[593][611]*/             0,0,0,0,0,\n"
                 "/*[598][616]*/             VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[599][619]*/             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[619][639]*/             0,0,0,0,0,\n"
                 "/*[624][644]*/             VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[625][647]*/             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[645][667]*/             0,0,0,0,0,\n"
                 "/*[650][672]*/           ESEQ|PEX2,\n"
                 "/*[651][673]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[671][693]*/           0,0,0,0,0,\n"
                 "/*[676][698]*/           VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[677][699]*/             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[697][719]*/             0,0,0,0,0,\n"
                 "/*[702][724]*/             VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[703][727]*/             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[723][747]*/             0,0,0,0,0,\n"
                 "/*[728][752]*/             VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[729][755]*/             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[749][775]*/             0,0,0,0,0,\n"
                 "/*[754][780]*/           ESEQ|PEX2,\n"
                 "/*[755][781]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[775][801]*/           0,0,0,0,0,\n"
                 "/*[780][806]*/         ESEQ,\n"
                 "/*[781][807]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[801][827]*/         0,0,0,0,0,\n"
                 "/*[806][832]*/         VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[807][833]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[827][853]*/           0,0,0,0,0,\n"
                 "/*[832][858]*/           VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[833][859]*/             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[853][879]*/             0,0,0,0,0,\n"
                 "/*[858][884]*/             VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[859][887]*/             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[879][907]*/             0,0,0,0,0,\n"
                 "/*[884][912]*/             VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[885][915]*/             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[905][935]*/             0,0,0,0,0,\n"
                 "/*[910][940]*/           ESEQ|PEX2,\n"
                 "/*[911][941]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[931][961]*/           0,0,0,0,0,\n"
                 "/*[936][966]*/           VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[937][967]*/             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[957][987]*/             0,0,0,0,0,\n"
                 "/*[962][992]*/             VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[963][995]*/             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[983][1015]*/             0,0,0,0,0,\n"
                 "/*[988][1020]*/             VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[989][1023]*/             0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[1009][1043]*/             0,0,0,0,0,\n"
                 "/*[1014][1048]*/           ESEQ|PEX2,\n"
                 "/*[1015][1049]*/           0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[1035][1069]*/           0,0,0,0,0,\n"
                 "/*[1040][1074]*/         ESEQ,\n"
                 "/*[1041][1075]*/         0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[1061][1095]*/         0,0,0,0,0,\n"
                 "/*[1066][1100]*/       ESEQ,\n"
                 "/*[1067][1101]*/       0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[1087][1121]*/       0,0,0,0,0,\n"
                 "/*[1092][1126]*/     EMAP,\n"
                 "/*[1093][1127]*/     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[1113][1147]*/     0,0,0,0,0,\n"
                 "/*[1118][1152]*/   EDOC,\n"
                 "/*[1119][1153]*/   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[1139][1173]*/   0,0,0,0,0,\n"
                 "/*[1144][1178]*/ ESTR,\n"

                 "",

                 "/*[0][0]*/ BSTR,\n"
                 "/*[1][1]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[21][21]*/ 0,0,0,0,0,\n"
                 "/*[26][26]*/ BDOC,\n"
                 "/*[27][27]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[47][47]*/ 0,0,0,0,0,\n"
                 "/*[52][52]*/ VAL_|BMAP|BLCK,\n"
                 "/*[53][53]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[73][73]*/ 0,0,0,0,0,\n"
                 "/*[78][78]*/ KEY_|SCLR|PLAI, 0,2,/*l0*/\n"
                 "/*[79][81]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[99][101]*/ 0,0,0,0,0,\n"
                 "/*[104][106]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[105][107]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[125][127]*/ 0,0,0,0,0,\n"
                 "/*[130][132]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[131][135]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[151][155]*/ 0,0,0,0,0,\n"
                 "/*[156][160]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[157][163]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[177][183]*/ 0,0,0,0,0,\n"
                 "/*[182][188]*/ ESEQ|PEX2,\n"
                 "/*[183][189]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[203][209]*/ 0,0,0,0,0,\n"
                 "/*[208][214]*/ KEY_|SCLR|PLAI, 14,2,/*l1*/\n"
                 "/*[209][217]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[229][237]*/ 0,0,0,0,0,\n"
                 "/*[234][242]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[235][243]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[255][263]*/ 0,0,0,0,0,\n"
                 "/*[260][268]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[261][269]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[281][289]*/ 0,0,0,0,0,\n"
                 "/*[286][294]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[287][297]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[307][317]*/ 0,0,0,0,0,\n"
                 "/*[312][322]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[313][325]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[333][345]*/ 0,0,0,0,0,\n"
                 "/*[338][350]*/ ESEQ|PEX2,\n"
                 "/*[339][351]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[359][371]*/ 0,0,0,0,0,\n"
                 "/*[364][376]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[365][377]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[385][397]*/ 0,0,0,0,0,\n"
                 "/*[390][402]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[391][405]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[411][425]*/ 0,0,0,0,0,\n"
                 "/*[416][430]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[417][433]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[437][453]*/ 0,0,0,0,0,\n"
                 "/*[442][458]*/ ESEQ|PEX2,\n"
                 "/*[443][459]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[463][479]*/ 0,0,0,0,0,\n"
                 "/*[468][484]*/ ESEQ,\n"
                 "/*[469][485]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[489][505]*/ 0,0,0,0,0,\n"
                 "/*[494][510]*/ KEY_|SCLR|PLAI, 32,2,/*l2*/\n"
                 "/*[495][513]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[515][533]*/ 0,0,0,0,0,\n"
                 "/*[520][538]*/ VAL_|BSEQ|FLOW|FSL_|PEX2,\n"
                 "/*[521][539]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[541][559]*/ 0,0,0,0,0,\n"
                 "/*[546][564]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[547][565]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[567][585]*/ 0,0,0,0,0,\n"
                 "/*[572][590]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[573][591]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[593][611]*/ 0,0,0,0,0,\n"
                 "/*[598][616]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[599][619]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[619][639]*/ 0,0,0,0,0,\n"
                 "/*[624][644]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[625][647]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[645][667]*/ 0,0,0,0,0,\n"
                 "/*[650][672]*/ ESEQ|PEX2,\n"
                 "/*[651][673]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[671][693]*/ 0,0,0,0,0,\n"
                 "/*[676][698]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[677][699]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[697][719]*/ 0,0,0,0,0,\n"
                 "/*[702][724]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[703][727]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[723][747]*/ 0,0,0,0,0,\n"
                 "/*[728][752]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[729][755]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[749][775]*/ 0,0,0,0,0,\n"
                 "/*[754][780]*/ ESEQ|PEX2,\n"
                 "/*[755][781]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[775][801]*/ 0,0,0,0,0,\n"
                 "/*[780][806]*/ ESEQ,\n"
                 "/*[781][807]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[801][827]*/ 0,0,0,0,0,\n"
                 "/*[806][832]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[807][833]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[827][853]*/ 0,0,0,0,0,\n"
                 "/*[832][858]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[833][859]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[853][879]*/ 0,0,0,0,0,\n"
                 "/*[858][884]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[859][887]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[879][907]*/ 0,0,0,0,0,\n"
                 "/*[884][912]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[885][915]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[905][935]*/ 0,0,0,0,0,\n"
                 "/*[910][940]*/ ESEQ|PEX2,\n"
                 "/*[911][941]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[931][961]*/ 0,0,0,0,0,\n"
                 "/*[936][966]*/ VAL_|BSEQ|FLOW|FSL_,\n"
                 "/*[937][967]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[957][987]*/ 0,0,0,0,0,\n"
                 "/*[962][992]*/ VAL_|SCLR|PLAI, 9,1,/*x*/\n"
                 "/*[963][995]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[983][1015]*/ 0,0,0,0,0,\n"
                 "/*[988][1020]*/ VAL_|SCLR|PLAI|PEX2, 11,1,/*x*/\n"
                 "/*[989][1023]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[1009][1043]*/ 0,0,0,0,0,\n"
                 "/*[1014][1048]*/ ESEQ|PEX2,\n"
                 "/*[1015][1049]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[1035][1069]*/ 0,0,0,0,0,\n"
                 "/*[1040][1074]*/ ESEQ,\n"
                 "/*[1041][1075]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[1061][1095]*/ 0,0,0,0,0,\n"
                 "/*[1066][1100]*/ ESEQ,\n"
                 "/*[1067][1101]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[1087][1121]*/ 0,0,0,0,0,\n"
                 "/*[1092][1126]*/ EMAP,\n"
                 "/*[1093][1127]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[1113][1147]*/ 0,0,0,0,0,\n"
                 "/*[1118][1152]*/ EDOC,\n"
                 "/*[1119][1153]*/ 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,\n"
                 "/*[1139][1173]*/ 0,0,0,0,0,\n"
                 "/*[1144][1178]*/ ESTR,\n"

                 ""));
}

TEST(ints, format_with_arena_usage)
{
    std::string src = ""
        "%TAG !m! !my-\n"
        "--- # Bulb here\n"
        "!m!light fluorescent\n"
        "...\n"
        "%TAG !m! !meta-\n"
        "--- # Color here\n"
        "!m!light green\n"
        "";
    ievt::TestBuffers ints;
    parse_ints(to_substr(src), &ints, ParseOptions{}.resolve_tags_all(true));
    SCOPED_CALL(test_format,
                (ints, 0,
                 ""
                 "[0][0] BSTR(0x84)\n"
                 "[1][1]   TAGH(0x2000): 5 [3]~~~!m!~~~\n"
                 "[2][4]   TAGP|PEX2(0x4004000): 9 [4]~~~!my-~~~\n"
                 "[3][7]   BDOC|EXPL|PEX2(0x4200044)\n"
                 "[4][8]     VAL_|TAG_|AREN(0x400802): 0 [11]~~~<!my-light>~~~\n"
                 "[5][11]     VAL_|SCLR|PLAI|PEX2(0x4008102): 39 [11]~~~fluorescent~~~\n"
                 "[6][14]   EDOC|EXPL|PEX2(0x4200048)\n"
                 "[7][15]   TAGH(0x2000): 60 [3]~~~!m!~~~\n"
                 "[8][18]   TAGP|PEX2(0x4004000): 64 [6]~~~!meta-~~~\n"
                 "[9][21]   BDOC|EXPL|PEX2(0x4200044)\n"
                 "[10][22]     VAL_|TAG_|AREN(0x400802): 11 [13]~~~<!meta-light>~~~\n"
                 "[11][25]     VAL_|SCLR|PLAI|PEX2(0x4008102): 97 [5]~~~green~~~\n"
                 "[12][28]   EDOC|PEX2(0x4000048)\n"
                 "[13][29] ESTR(0x88)\n"
                 "src.len=103 arena.len=256\n"
                 "",
                 ""
                 "[0][0] BSTR(0x84)\n"
                 "[1][1] TAGH(0x2000): 5 [3]~~~!m!~~~\n"
                 "[2][4] TAGP|PEX2(0x4004000): 9 [4]~~~!my-~~~\n"
                 "[3][7] BDOC|EXPL|PEX2(0x4200044)\n"
                 "[4][8] VAL_|TAG_|AREN(0x400802): 0 [11]~~~<!my-light>~~~\n"
                 "[5][11] VAL_|SCLR|PLAI|PEX2(0x4008102): 39 [11]~~~fluorescent~~~\n"
                 "[6][14] EDOC|EXPL|PEX2(0x4200048)\n"
                 "[7][15] TAGH(0x2000): 60 [3]~~~!m!~~~\n"
                 "[8][18] TAGP|PEX2(0x4004000): 64 [6]~~~!meta-~~~\n"
                 "[9][21] BDOC|EXPL|PEX2(0x4200044)\n"
                 "[10][22] VAL_|TAG_|AREN(0x400802): 11 [13]~~~<!meta-light>~~~\n"
                 "[11][25] VAL_|SCLR|PLAI|PEX2(0x4008102): 97 [5]~~~green~~~\n"
                 "[12][28] EDOC|PEX2(0x4000048)\n"
                 "[13][29] ESTR(0x88)\n"
                 "src.len=103 arena.len=256\n"
                 "",
                 ""
                 "/*[0][0]*/ BSTR,\n"
                 "/*[1][1]*/   TAGH, 5,3,/*!m!*/\n"
                 "/*[2][4]*/   TAGP|PEX2, 9,4,/*!my-*/\n"
                 "/*[3][7]*/   BDOC|EXPL|PEX2,\n"
                 "/*[4][8]*/     VAL_|TAG_|AREN, 0,11,/*<!my-light>*/\n"
                 "/*[5][11]*/     VAL_|SCLR|PLAI|PEX2, 39,11,/*fluorescent*/\n"
                 "/*[6][14]*/   EDOC|EXPL|PEX2,\n"
                 "/*[7][15]*/   TAGH, 60,3,/*!m!*/\n"
                 "/*[8][18]*/   TAGP|PEX2, 64,6,/*!meta-*/\n"
                 "/*[9][21]*/   BDOC|EXPL|PEX2,\n"
                 "/*[10][22]*/     VAL_|TAG_|AREN, 11,13,/*<!meta-light>*/\n"
                 "/*[11][25]*/     VAL_|SCLR|PLAI|PEX2, 97,5,/*green*/\n"
                 "/*[12][28]*/   EDOC|PEX2,\n"
                 "/*[13][29]*/ ESTR,\n"
                 "",
                 ""
                 "/*[0][0]*/ BSTR,\n"
                 "/*[1][1]*/ TAGH, 5,3,/*!m!*/\n"
                 "/*[2][4]*/ TAGP|PEX2, 9,4,/*!my-*/\n"
                 "/*[3][7]*/ BDOC|EXPL|PEX2,\n"
                 "/*[4][8]*/ VAL_|TAG_|AREN, 0,11,/*<!my-light>*/\n"
                 "/*[5][11]*/ VAL_|SCLR|PLAI|PEX2, 39,11,/*fluorescent*/\n"
                 "/*[6][14]*/ EDOC|EXPL|PEX2,\n"
                 "/*[7][15]*/ TAGH, 60,3,/*!m!*/\n"
                 "/*[8][18]*/ TAGP|PEX2, 64,6,/*!meta-*/\n"
                 "/*[9][21]*/ BDOC|EXPL|PEX2,\n"
                 "/*[10][22]*/ VAL_|TAG_|AREN, 11,13,/*<!meta-light>*/\n"
                 "/*[11][25]*/ VAL_|SCLR|PLAI|PEX2, 97,5,/*green*/\n"
                 "/*[12][28]*/ EDOC|PEX2,\n"
                 "/*[13][29]*/ ESTR,\n"
                 ""));
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

TEST(ints, find_matching_open_close_next_entry)
{
    #define CHECK_MATCHING_OPEN_CLOSE(open, close) \
        do {                                                            \
            ASSERT_GE(open, 0);                                         \
            ASSERT_LT(open, ints.evts.len);                             \
            EXPECT_EQ(open, ievt::detail::find_matching_open_(ints.evts.ptr, close)); \
            ASSERT_GE(close, 0);                                        \
            ASSERT_LT(close, ints.evts.len);                            \
            EXPECT_EQ(close, ievt::detail::find_matching_close_(ints.evts.ptr, ints.evts.len, open)); \
        } while(0)
    ievt::TestBuffers ints;
    std::string src = "[{a: b}: [c, d]]: {{e: f}: [g: h]}";
    parse_ints(to_substr(src), &ints);
    CHECK_MATCHING_OPEN_CLOSE(0, 45);
    CHECK_MATCHING_OPEN_CLOSE(1, 44);
    CHECK_MATCHING_OPEN_CLOSE(2, 43);
    CHECK_MATCHING_OPEN_CLOSE(3, 22);
    CHECK_MATCHING_OPEN_CLOSE(4, 21);
    CHECK_MATCHING_OPEN_CLOSE(5, 12);
    CHECK_MATCHING_OPEN_CLOSE(13, 20);
    CHECK_MATCHING_OPEN_CLOSE(23, 42);
    CHECK_MATCHING_OPEN_CLOSE(24, 31);
    CHECK_MATCHING_OPEN_CLOSE(32, 41);
    CHECK_MATCHING_OPEN_CLOSE(33, 40);
    if(testing::Test::HasFailure())
        ints.print();
    #undef CHECK_MATCHING_OPEN_CLOSE
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

TEST(ints, grow_evts)
{
    using Handler = ievt::ParseHandlerIevt<true>;
    auto test_grow_evts = [&](ievt::evt_size cap, csubstr yaml, csubstr expected){
        RYML_TRACE_FMT("cap={}", cap);
        if(!expected.len && yaml.len)
            expected = yaml;
        std::string src(yaml.str, yaml.len);
        Handler handler;
        ParseEngine<Handler> parser(&handler);
        handler.reset(to_substr(src));
        ASSERT_EQ(handler.m_evt.cap, 0);
        handler._grow_evts_exact(cap);
        ASSERT_EQ(handler.m_evt.cap, cap);
        parser.parse_in_place_ev("(testyaml)", to_substr(src));
        ievt::evt_size finalcap = handler.m_evt.cap;
        ASSERT_LE(handler.m_evt.len, handler.m_evt.cap);
        bool ok = true;
        if(handler.m_evt.len <= cap)
        {
            ok = false;
            EXPECT_GT(handler.m_evt.cap, cap);
        }
        ievt::TestBuffers ints;
        ints.get_buffers(handler, true);
        ASSERT_EQ(ints.evts.cap, finalcap);
        std::string actual = ints.emitrs_yaml<std::string>();
        if(expected != actual)
        {
            RYML_TRACE_FMT("yaml=~~~{}~~~", yaml);
            EXPECT_EQ(expected, actual);
            ok = false;
        }
        if(!ok)
            ints.print();
    };
    #define test_grow_evts_(...) { SCOPED_TRACE("call"); test_grow_evts(__VA_ARGS__); }
    test_grow_evts_(1, "a\n", {});
    test_grow_evts_(1, "[a]", {});
    test_grow_evts_(2, "[a]", {});
    test_grow_evts_(3, "[a,b]", {});
    test_grow_evts_(3, "[a: b]", "[{a: b}]");
    test_grow_evts_(6, "[a: b]", "[{a: b}]");
    test_grow_evts_(7, "[a: b]", "[{a: b}]");
    test_grow_evts_(3, "[[a,b]: {c: d}]", "[{? [a,b]: {c: d}}]");
    test_grow_evts_(6, "[[a,b]: {c: d}]", "[{? [a,b]: {c: d}}]");
    test_grow_evts_(11, "[[a,b]: {c: d}]", "[{? [a,b]: {c: d}}]");
}


TEST(ints, grow_arena)
{
    using Handler = ievt::ParseHandlerIevt<true>;
    {
        Handler handler;
        ASSERT_EQ(handler.m_arena.len, 0);
        ASSERT_EQ(handler.m_arena.str, nullptr);
        ASSERT_EQ(handler.arena(), handler.m_arena);
    }
    {
        Handler handler = {};
        ASSERT_EQ(handler.m_arena.len, 0);
        ASSERT_EQ(handler.m_arena.str, nullptr);
        ASSERT_EQ(handler.arena(), handler.m_arena);
    }
    Handler handler;
    ASSERT_EQ(handler.arena().len, 0);
    std::string sofar;
    #define grow_arena(s_)                              \
        do                                              \
        {                                               \
            SCOPED_TRACE("grow_arena");                 \
            csubstr s = to_csubstr(s_);                 \
            size_t lenprev = handler.arena().len;       \
            ASSERT_EQ(sofar, handler.arena());          \
            substr ret = handler.alloc_arena(s.len);    \
            ASSERT_EQ(ret.len, s.len);                  \
            ASSERT_EQ(handler.arena().len, lenprev + s.len); \
            sofar.append(s.str, s.len);                 \
            if(s.len)                                   \
                memcpy(ret.str, s.str, s.len);          \
            ASSERT_EQ(sofar, handler.arena());          \
       } while(0)
    ASSERT_EQ(handler.m_arena.len, 0);
    grow_arena("0123");
    ASSERT_EQ(handler.m_arena.len, 256);
    grow_arena("456789");
    ASSERT_EQ(handler.m_arena.len, 256);
    std::string growit;
    growit.assign(256, '-');
    ASSERT_EQ(growit.size(), 256);
    grow_arena(growit);
    ASSERT_GT(handler.m_arena.len, 256);
    #undef grow_arena
}

std::string emit_evts(std::string & src, span<ievt::evt_bits> evts, EmitType_e type=EMIT_YAML)
{
    ievt::TestBuffers buf = {};
    buf.evts.ptr = evts.data();
    buf.evts.len = static_cast<ievt::evt_size>(evts.size());
    buf.src = to_substr(src);
    buf.arena = {};
    return type == EMIT_YAML ? buf.emitrs_yaml<std::string>() : buf.emitrs_json<std::string>();
}

TEST(ints, rref_seq_0)
{
    using namespace ievt;
    std::string src = ""
        "- a\n- b\n- c\n"
        "- a\n- b\n- c\n"
        "";
    evt_bits evts[] = {
        BSTR,
        BDOC,
        VAL_|BSEQ,
        VAL_|SCLR|PLAI, 2, 1,
        VAL_|SCLR|PLAI, 6, 1,
        VAL_|SCLR|PLAI, 10, 1,
        RREF, 3, 12, // doubles the contents
        ESEQ,
        EDOC,
        ESTR,
    };
    EXPECT_EQ(src, emit_evts(src, evts));
}

TEST(ints, rref_seq_1)
{
    using namespace ievt;
    std::string yaml = ""
        "- a\n- b\n- c\n"
        "- a\n- b\n- c\n"
        "- a\n- b\n- c\n- a\n- b\n- c\n"
        "";
    const std::string json = ""
        "[\n"
        "  \"a\",\n  \"b\",\n  \"c\",\n"
        "  \"a\",\n  \"b\",\n  \"c\",\n"
        "  \"a\",\n  \"b\",\n  \"c\",\n  \"a\",\n  \"b\",\n  \"c\"\n"
        "]\n"
        "";
    evt_bits evts[] = {
        BSTR,
        BDOC,
        VAL_|BSEQ,
        VAL_|SCLR|PLAI, 2, 1,
        VAL_|SCLR|PLAI, 6, 1,
        VAL_|SCLR|PLAI, 10, 1,
        RREF, 3, 12, // doubles the contents
        RREF, 3, 15, // recursive, doubles the contents again
        ESEQ,
        EDOC,
        ESTR,
    };
    EXPECT_EQ(yaml, emit_evts(yaml, evts, EMIT_YAML));
    EXPECT_EQ(json, emit_evts(yaml, evts, EMIT_JSON));
}

TEST(ints, rref_seq_cyclic)
{
    using namespace ievt;
    std::string src = "- a\n- b\n- c\n";
    evt_bits evts[] = {
        BSTR,
        BDOC,
        VAL_|BSEQ,
        VAL_|SCLR|PLAI, 2, 1,
        VAL_|SCLR|PLAI, 6, 1,
        VAL_|SCLR|PLAI, 10, 1,
        RREF, 3, 21,
        VAL_|SCLR|PLAI, 10, 1,
        RREF, 3, 12,
        ESEQ,
        EDOC,
        ESTR,
    };
    RYML_EXPECT_ERROR(check_error_basic([&]{
        (void)emit_evts(src, evts);
    }));
}

TEST(ints, rref_seq_cyclic_indirect)
{
    using namespace ievt;
    std::string src = "- a\n- b\n- c\n";
    evt_bits evts[] = {
        BSTR,
        BDOC,
        VAL_|BSEQ,
        VAL_|SCLR|PLAI, 2, 1,
        RREF, 9, 15, // leads to the next one
        VAL_|SCLR|PLAI, 6, 1,
        RREF, 3, 9, // leads to the previous one
        ESEQ,
        EDOC,
        ESTR,
    };
    RYML_EXPECT_ERROR(check_error_basic([&]{
        (void)emit_evts(src, evts);
    }));
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

struct IntEventsCase
{
    const char *file;
    const int line;
    ParseOptions opts;
    csubstr yaml;
    const std::vector<extra::ievt::IntEventWithScalar> evt;

    void testeq(csubstr parsed_source, csubstr arena, ievt::evt_bits const* actual, size_t actual_size) const
    {
        RYML_TRACE_FMT("defined in:\n{}:{}: (here)\n", file, line);
        extra::ievt::test_events_ints_invariants(parsed_source, arena, actual, (ievt::evt_bits)actual_size);
        test_events_ints(evt.data(), evt.size(), actual, actual_size, yaml, parsed_source, arena);
    }
};
// this is required to work around a valgrind problem in gtest's
// printing of the test byte contents. We use the opportunity to print
// a line showing the location where the test case was defined.
std::ostream& operator<<(std::ostream& os, const IntEventsCase& e)
{
    return os << "line[" << e.line << "]:\n" << e.file << ":" << e.line << ": (here)";
}


//-----------------------------------------------------------------------------
#define DECLARE_CSUBSTR_FROM_CHAR_ARR(name, ...) \
    const char name##_[] = { __VA_ARGS__ }; \
    csubstr name = {name##_, C4_COUNTOF(name##_)}

DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_L6,
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x58, 0xa8),
    );
DECLARE_CSUBSTR_FROM_CHAR_ARR(dqesc_P6,
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
         RYML_CHCONST_(-0x1e, 0xe2), RYML_CHCONST_(-0x80, 0x80), RYML_CHCONST_(-0x57, 0xa9),
    );

using namespace ievt;
const bool needs_filter = true;
const IntEventsCase test_cases[] = {
    // make the declarations shorter
    #define e(...) IntEventWithScalar{__VA_ARGS__}
    #define tc_(opts, ys, ...) IntEventsCase{__FILE__, __LINE__, opts.resolve_tags(true), ys, std::initializer_list<IntEventWithScalar>(__VA_ARGS__)}
    #define tc(ys, ...) tc_(ParseOptions{}.resolve_tags(true), ys, __VA_ARGS__)
    // case -------------------------------------------------
    tc("!yamlscript/v0/bare\n--- !code\n42\n",
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|TAG_, 0, 19, "!yamlscript/v0/bare"),
           e(VAL_|SCLR|PLAI|PEX2, 0, 0, ""),
           e(EDOC|PEX2),
           e(BDOC|EXPL),
           e(VAL_|TAG_, 24, 5, "!code"),
           e(VAL_|SCLR|PLAI|PEX2, 30, 2, "42"),
           e(EDOC|PEX2),
           e(ESTR),
       }),
    // case -------------------------------------------------
    tc("a: 1",
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BMAP),
           e(KEY_|SCLR|PLAI, 0, 1, "a"),
           e(VAL_|SCLR|PLAI|PEX2, 3, 1, "1"),
           e(EMAP|PEX2),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    tc("say: 2 + 2",
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BMAP),
           e(KEY_|SCLR|PLAI, 0, 3, "say"),
           e(VAL_|SCLR|PLAI|PEX2, 5, 5, "2 + 2"),
           e(EMAP|PEX2),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    tc("𝄞: ✅",
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BMAP),
           e(KEY_|SCLR|PLAI, 0, 4, "𝄞"),
           e(VAL_|SCLR|PLAI|PEX2, 6, 3, "✅"),
           e(EMAP|PEX2),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    tc("[a, b, c]",
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BSEQ|FLOW|FSL_),
           e(VAL_|SCLR|PLAI, 1, 1, "a"),
           e(VAL_|SCLR|PLAI|PEX2, 4, 1, "b"),
           e(VAL_|SCLR|PLAI|PEX2, 7, 1, "c"),
           e(ESEQ|PEX2),
           e(EDOC),
           e(ESTR),
       }),
    // case ------------------------------
    tc("[a: b]",
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BSEQ|FLOW|FSL_),
           e(VAL_|BMAP|FLOW|FSL_),
           e(KEY_|SCLR|PLAI, 1, 1, "a"),
           e(VAL_|SCLR|PLAI|PEX2, 4, 1, "b"),
           e(EMAP|PEX2),
           e(ESEQ),
           e(EDOC),
           e(ESTR),
       }),
    // case ------------------------------
    tc(""
       "--- !yamlscript/v0\n"
       "foo: !\n"
       "- {x: y}\n"
       "- [x, y]\n"
       "- foo\n"
       "- 'foo'\n"
       "- \"foo\"\n"
       "- |\n"
       "  foo\n"
       "- >\n"
       "  foo\n"
       "- [1, 2, true, false, null]\n"
       "- &anchor-1 !tag-1 foobar\n"
       "---\n"
       "another: doc\n"
       "",
       {
           e(BSTR),
           e(BDOC|EXPL),
           e(VAL_|TAG_, 4, 14, "!yamlscript/v0"),
           e(VAL_|BMAP|PEX2),
           e(KEY_|SCLR|PLAI, 19, 3, "foo"),
           e(VAL_|TAG_|PEX2, 24, 1, "!"),
           e(VAL_|BSEQ|PEX2),
           e(VAL_|BMAP|FLOW|FSL_),
           e(KEY_|SCLR|PLAI, 29, 1, "x"),
           e(VAL_|SCLR|PLAI|PEX2, 32, 1, "y"),
           e(EMAP|PEX2),
           e(VAL_|BSEQ|FLOW|FSL_),
           e(VAL_|SCLR|PLAI, 38, 1, "x"),
           e(VAL_|SCLR|PLAI|PEX2, 41, 1, "y"),
           e(ESEQ|PEX2),
           e(VAL_|SCLR|PLAI, 46, 3, "foo"),
           e(VAL_|SCLR|SQUO|PEX2, 53, 3, "foo"),
           e(VAL_|SCLR|DQUO|PEX2, 61, 3, "foo"),
           e(VAL_|SCLR|LITL|PEX2, 70, 4, "foo\n", needs_filter),
           e(VAL_|SCLR|FOLD|PEX2, 80, 4, "foo\n", needs_filter),
           e(VAL_|BSEQ|FLOW|FSL_|PEX2),
           e(VAL_|SCLR|PLAI, 89, 1, "1"),
           e(VAL_|SCLR|PLAI|PEX2, 92, 1, "2"),
           e(VAL_|SCLR|PLAI|PEX2, 95, 4, "true"),
           e(VAL_|SCLR|PLAI|PEX2, 101, 5, "false"),
           e(VAL_|SCLR|PLAI|PEX2, 108, 4, "null"),
           e(ESEQ|PEX2),
           e(VAL_|ANCH, 117, 8, "anchor-1"),
           e(VAL_|TAG_|PEX2, 126, 6, "!tag-1"),
           e(VAL_|SCLR|PLAI|PEX2, 133, 6, "foobar"),
           e(ESEQ|PEX2),
           e(EMAP),
           e(EDOC),
           e(BDOC|EXPL),
           e(VAL_|BMAP),
           e(KEY_|SCLR|PLAI, 144, 7, "another"),
           e(VAL_|SCLR|PLAI|PEX2, 153, 3, "doc"),
           e(EMAP|PEX2),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    tc("plain: well\n"
       "  a\n"
       "  b\n"
       "  c\n"
       "squo: 'single''quote'\n"
       "dquo: \"x\\t\\ny\"\n"
       "lit: |\n"
       "     X\n"
       "     Y\n"
       "     Z\n"
       "fold: >\n"
       "     U\n"
       "     V\n"
       "     W\n"
       ,
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BMAP),
           e(KEY_|SCLR|PLAI, 0, 5, "plain"),
           e(VAL_|SCLR|PLAI|PEX2, 7, 10, "well a b c"),
           e(KEY_|SCLR|PLAI|PEX2, 24, 4, "squo"),
           e(VAL_|SCLR|SQUO|PEX2, 31, 12, "single'quote", needs_filter),
           e(KEY_|SCLR|PLAI|PEX2, 46, 4, "dquo"),
           e(VAL_|SCLR|DQUO|PEX2, 53, 4, "x\t\ny", needs_filter),
           e(KEY_|SCLR|PLAI|PEX2, 61, 3, "lit"),
           e(VAL_|SCLR|LITL|PEX2, 68, 6, "X\nY\nZ\n", needs_filter),
           e(KEY_|SCLR|PLAI|PEX2, 89, 4, "fold"),
           e(VAL_|SCLR|FOLD|PEX2, 97, 6, "U V W\n", needs_filter),
           e(EMAP|PEX2),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    tc("- !!seq []",
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BSEQ),
           e(VAL_|TAG_, 2, 5, "!!seq"),
           e(VAL_|BSEQ|FLOW|FSL_|PEX2),
           e(ESEQ),
           e(ESEQ),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    tc(""
       "defn run(prompt session=nil):\n"
       "  when session:\n"
       "    write session _ :append true: |+\n"
       "      Q: $(orig-prompt:trim)\n"
       "      A ($api-model):\n"
       "      $(answer:trim)\n"
       ""
       ,
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BMAP),
           e(KEY_|SCLR|PLAI, 0, 28, "defn run(prompt session=nil)"),
           e(VAL_|BMAP|PEX2),
           e(KEY_|SCLR|PLAI, 32, 12, "when session"),
           e(VAL_|BMAP|PEX2),
           e(KEY_|SCLR|PLAI, 50, 28, "write session _ :append true"),
           e(VAL_|SCLR|LITL|PEX2, 83, 54, "Q: $(orig-prompt:trim)\nA ($api-model):\n$(answer:trim)\n", needs_filter),
           e(EMAP|PEX2),
           e(EMAP),
           e(EMAP),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    tc("#!/usr/bin/env ys-0\n"
       "\n"
       "defn run(prompt session=nil):\n"
       "  session-text =:\n"
       "    when session && session:fs-e:\n"
       "\n"
       "  answer =:\n"
       "    cond:\n"
       "      api-model =~ /^dall-e/:\n"
       "        openai-image(prompt).data.0.url\n"
       "      api-model.in?(anthropic-models):\n"
       "        anthropic(prompt):anthropic-message:format\n"
       "      api-model.in?(groq-models):\n"
       "        groq(prompt).choices.0.message.content:format\n"
       "      api-model.in?(openai-models):\n"
       "        openai-chat(prompt).choices.0.message.content:format\n"
       "      else: die()\n"
       "\n"
       "  say: answer\n"
       "\n"
       "  when session:\n"
       "    write session _ :append true: |+\n"
       "      Q: $(orig-prompt:trim)\n"
       "      A ($api-model):\n"
       "      $(answer:trim)\n"
       "\n"
       ,
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BMAP),
           e(KEY_|SCLR|PLAI, 21, 28, "defn run(prompt session=nil)"),
           e(VAL_|BMAP|PEX2),
           e(KEY_|SCLR|PLAI, 53, 14, "session-text ="),
           e(VAL_|BMAP|PEX2),
           e(KEY_|SCLR|PLAI, 73, 28, "when session && session:fs-e"),
           e(VAL_|SCLR|PLAI|PEX2, 0, 0, ""), // note empty scalar pointing at the front
           e(EMAP|PEX2),
           e(KEY_|SCLR|PLAI, 106, 8, "answer ="),
           e(VAL_|BMAP|PEX2),
           e(KEY_|SCLR|PLAI, 120, 4, "cond"),
           e(VAL_|BMAP|PEX2),
           e(KEY_|SCLR|PLAI, 132, 22, "api-model =~ /^dall-e/"),
           e(VAL_|SCLR|PLAI|PEX2, 164, 31, "openai-image(prompt).data.0.url"),
           e(KEY_|SCLR|PLAI|PEX2, 202, 31, "api-model.in?(anthropic-models)"),
           e(VAL_|SCLR|PLAI|PEX2, 243, 42, "anthropic(prompt):anthropic-message:format"),
           e(KEY_|SCLR|PLAI|PEX2, 292, 26, "api-model.in?(groq-models)"),
           e(VAL_|SCLR|PLAI|PEX2, 328, 45, "groq(prompt).choices.0.message.content:format"),
           e(KEY_|SCLR|PLAI|PEX2, 380, 28, "api-model.in?(openai-models)"),
           e(VAL_|SCLR|PLAI|PEX2, 418, 52, "openai-chat(prompt).choices.0.message.content:format"),
           e(KEY_|SCLR|PLAI|PEX2, 477, 4, "else"),
           e(VAL_|SCLR|PLAI|PEX2, 483, 5, "die()"),
           e(EMAP|PEX2),
           e(EMAP),
           e(KEY_|SCLR|PLAI, 492, 3, "say"),
           e(VAL_|SCLR|PLAI|PEX2, 497, 6, "answer"),
           e(KEY_|SCLR|PLAI|PEX2, 507, 12, "when session"),
           e(VAL_|BMAP|PEX2),
           e(KEY_|SCLR|PLAI, 525, 28, "write session _ :append true"),
           e(VAL_|SCLR|LITL|PEX2, 558, 55, "Q: $(orig-prompt:trim)\nA ($api-model):\n$(answer:trim)\n\n", needs_filter),
           e(EMAP|PEX2),
           e(EMAP),
           e(EMAP),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    tc(""
       "---\n"
       "plain: a\n"
       " b\n"
       "\n"
       " c\n"
       ,
       {
           e(BSTR),
           e(BDOC|EXPL),
           e(VAL_|BMAP),
           e(KEY_|SCLR|PLAI, 4, 5, "plain"),
           e(VAL_|SCLR|PLAI|PEX2, 11, 5, "a b\nc"),
           e(EMAP|PEX2),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    tc("{key: map}: [seq, val]"
       ,
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BMAP),
           e(KEY_|BMAP|FLOW|FSL_),
           e(KEY_|SCLR|PLAI, 1, 3, "key"),
           e(VAL_|SCLR|PLAI|PEX2, 6, 3, "map"),
           e(EMAP|PEX2),
           e(VAL_|BSEQ|FLOW|FSL_),
           e(VAL_|SCLR|PLAI, 13, 3, "seq"),
           e(VAL_|SCLR|PLAI|PEX2, 18, 3, "val"),
           e(ESEQ|PEX2),
           e(EMAP),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    tc("[key, seq]: {map: val}"
       ,
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BMAP),
           e(KEY_|BSEQ|FLOW|FSL_),
           e(VAL_|SCLR|PLAI, 1, 3, "key"),
           e(VAL_|SCLR|PLAI|PEX2, 6, 3, "seq"),
           e(ESEQ|PEX2),
           e(VAL_|BMAP|FLOW|FSL_),
           e(KEY_|SCLR|PLAI, 13, 3, "map"),
           e(VAL_|SCLR|PLAI|PEX2, 18, 3, "val"),
           e(EMAP|PEX2),
           e(EMAP),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    tc("[b,c]: d"
       ,
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BMAP),
           e(KEY_|BSEQ|FLOW|FSL_),
           e(VAL_|SCLR|PLAI, 1, 1, "b"),
           e(VAL_|SCLR|PLAI|PEX2, 3, 1, "c"),
           e(ESEQ|PEX2),
           e(VAL_|SCLR|PLAI, 7, 1, "d"),
           e(EMAP|PEX2),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    tc("[[b,c]]: d"
       ,
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BMAP),
           e(KEY_|BSEQ|FLOW|FSL_),
           e(VAL_|BSEQ|FLOW|FSL_),
           e(VAL_|SCLR|PLAI, 2, 1, "b"),
           e(VAL_|SCLR|PLAI|PEX2, 4, 1, "c"),
           e(ESEQ|PEX2),
           e(ESEQ),
           e(VAL_|SCLR|PLAI, 9, 1, "d"),
           e(EMAP|PEX2),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    tc("[ a, [ [[b,c]]: d, e]]: 23"
       ,
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BMAP),
           e(KEY_|BSEQ|FLOW|FSL_),
           e(VAL_|SCLR|PLAI, 2, 1, "a"),
           e(VAL_|BSEQ|FLOW|FSL_|PEX2),
           e(VAL_|BMAP|FLOW|FSL_),
           e(KEY_|BSEQ|FLOW|FSL_),
           e(VAL_|BSEQ|FLOW|FSL_),
           e(VAL_|SCLR|PLAI, 9, 1, "b"),
           e(VAL_|SCLR|PLAI|PEX2, 11, 1, "c"),
           e(ESEQ|PEX2),
           e(ESEQ),
           e(VAL_|SCLR|PLAI, 16, 1, "d"),
           e(EMAP|PEX2),
           e(VAL_|SCLR|PLAI, 19, 1, "e"),
           e(ESEQ|PEX2),
           e(ESEQ),
           e(VAL_|SCLR|PLAI, 24, 2, "23"),
           e(EMAP|PEX2),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    // this requires the arena:
    // every filtered \L or \P expands 2->3 bytes
    tc("[\"\\L\\L\\L\\L\\L\\L\", \"\\P\\P\\P\\P\\P\\P\"]",
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BSEQ|FLOW|FSL_),
           e(VAL_|SCLR|DQUO|AREN, 0, 18, dqesc_L6),
           e(VAL_|SCLR|DQUO|AREN|PEX2, 18, 18, dqesc_P6),
           e(ESEQ|PEX2),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    // this requires the arena: directives cause the tag to expand
    tc("%YAML 1.2\n"
       "---\n"
       "- !light fluorescent\n"
       "- !m something\n"
       "...\n"
       "%TAG !m! !extraordinary-\n"
       "---\n"
       "- !m!light green\n"
       "- !!int 2\n"
       ,
       {
           e(BSTR),
           e(YAML,                  6,  3, "1.2"),
           e(BDOC|EXPL|PEX2),
           e(VAL_|BSEQ),
           e(VAL_|TAG_,            16,  6, "!light"),
           e(VAL_|SCLR|PLAI|PEX2,  23, 11, "fluorescent"),
           e(VAL_|TAG_|PEX2,       37,  2, "!m"),
           e(VAL_|SCLR|PLAI|PEX2,  40,  9, "something"),
           e(ESEQ|PEX2),
           e(EDOC|EXPL),
           e(TAGH,                 59,  3, "!m!"),
           e(TAGP|PEX2,            63, 15, "!extraordinary-"),
           e(BDOC|EXPL|PEX2),
           e(VAL_|BSEQ),
           e(VAL_|TAG_|AREN,        0, 22, "<!extraordinary-light>"),
           e(VAL_|SCLR|PLAI|PEX2,  94,  5, "green"),
           e(VAL_|TAG_|PEX2,      102,  5, "!!int"),
           e(VAL_|SCLR|PLAI|PEX2, 108,  1, "2"),
           e(ESEQ|PEX2),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    tc("\"\\\"foo\\\"\": \"\\\"bar\\\"\"",
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BMAP),
           e(KEY_|SCLR|DQUO,       1, 5, "\"foo\""),
           e(VAL_|SCLR|DQUO|PEX2, 12, 5, "\"bar\""),
           e(EMAP|PEX2),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    tc_(ParseOptions{}.scalar_filtering(false),
       "\"\\\"foo\\\"\": \"\\\"bar\\\"\"",
       {
           e(BSTR),
           e(BDOC),
           e(VAL_|BMAP),
           e(KEY_|SCLR|DQUO|UNFL,       1, 7, "\\\"foo\\\""),
           e(VAL_|SCLR|DQUO|UNFL|PEX2, 12, 7, "\\\"bar\\\""),
           e(EMAP|PEX2),
           e(EDOC),
           e(ESTR),
       }),
    // case -------------------------------------------------
    // tests an extending scalar
    tc("|\n"
       "abc"  // no newline at end
       ,
       {
           e(BSTR),
           e(BDOC),
           // instead of this (in the arena):
           //e(VAL_|SCLR|LITL|AREN, 0, 4, "abc\n"), // result has additional newline
           // we get this (shifted left by 1, in the source code)
           e(VAL_|SCLR|LITL, 1, 4, "abc\n"), // result has additional newline
           e(EDOC|PEX2),
           e(ESTR),
       }),
    // case -------------------------------------------------
    // tests an extending scalar
    tc(">\n"
       "abc"  // no newline at end
       ,
       {
           e(BSTR),
           e(BDOC),
           // instead of this (in the arena):
           //e(VAL_|SCLR|FOLD|AREN, 0, 4, "abc\n"), // result has additional newline
           // we get this (shifted left by 1, in the source code)
           e(VAL_|SCLR|FOLD, 1, 4, "abc\n"), // result has additional newline
           e(EDOC|PEX2),
           e(ESTR),
       }),
};


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

constexpr bool dynamic_size = true;
constexpr bool fixed_size = false;

struct IntEventsTestHelper
{
    IntEventsCase const& ec;
    size_t required_size_expected;
    size_t required_size_actual;
    extra::ievt::ParseHandlerIevt<fixed_size> handler;
    ParseEngine<extra::ievt::ParseHandlerIevt<fixed_size>> parser;
    txtbuf src_copy;
    txtbuf arena;
    std::vector<evt_bits> actual;
    IntEventsTestHelper(IntEventsCase const& ec_)
        : ec(ec_)
        , required_size_expected(num_ints(ec.evt.data(), ec.evt.size()))
        , handler()
        , parser(&handler, ec_.opts)
        , src_copy()
        , arena()
        , actual()
    {
    }
    void run_with_size(size_t sz, size_t arena_sz)
    {
        src_copy.assign(ec.yaml.str, ec.yaml.len);
        actual.resize(sz);
        arena.resize(arena_sz);
        handler.reset(src_copy, arena, actual.data(), (int)actual.size());
        parser.parse_in_place_ev("(testyaml)", to_substr(src_copy));
        required_size_actual = (size_t)handler.required_size_events();
    }
    void maybe_print() const
    {
        if(testing::Test::HasFailure())
        {
            size_t reqsz = (size_t)handler.required_size_arena();
            size_t sz = actual.size() < reqsz ? actual.size() : reqsz;
            cievtbufs bufs{cievtbuf(actual.data(), (int)sz), src_copy, arena};
            extra::ievt::ievt_print(bufs);
        }
    }
};


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

struct IntEventsTest : public testing::TestWithParam<IntEventsCase>
{
    // force an ascii name (some characters in the parameter are UTF8)
    static std::string name2str(const testing::TestParamInfo<ParamType>& info)
    {
        std::string s = c4::catrs<std::string>("line_", info.param.line);
        for (char &c : s)
            if (!std::isalnum(c))
                c = '_';
        return s;
    }
};

TEST_P(IntEventsTest, fixed_size_large_enough)
{
    IntEventsTestHelper h(GetParam());
    h.run_with_size(2u * h.required_size_expected, 2u * h.ec.yaml.len);
    ASSERT_LT(h.required_size_actual, h.actual.size());
    ASSERT_LT(h.handler.required_size_arena(), h.arena.size());
    ASSERT_TRUE(h.handler.fits_buffers());
    h.ec.testeq(to_csubstr(h.src_copy), to_csubstr(h.arena), h.actual.data(), h.required_size_actual);
    h.maybe_print();
}

TEST_P(IntEventsTest, fixed_size_too_small)
{
    IntEventsTestHelper h(GetParam());
    size_t small = h.required_size_expected / 2u;
    h.run_with_size(small, 0u);
    ASSERT_EQ(h.actual.size(), small);
    ASSERT_EQ(h.arena.size(), 0u);
    ASSERT_GT(h.required_size_actual, h.actual.size());
    ASSERT_FALSE(h.handler.fits_buffers());
    _c4dbgpf("retry! reqbuf={} reqarena={}", h.required_size_actual, h.handler.required_size_arena());
    h.run_with_size(h.required_size_actual, h.handler.required_size_arena());
    ASSERT_EQ(h.actual.size(), h.handler.required_size_events());
    ASSERT_EQ(h.arena.size(), h.handler.required_size_arena());
    ASSERT_TRUE(h.handler.fits_buffers());
    h.ec.testeq(to_csubstr(h.src_copy), to_csubstr(h.arena), h.actual.data(), h.required_size_actual);
}

TEST_P(IntEventsTest, fixed_size_null)
{
    IntEventsTestHelper h(GetParam());
    h.run_with_size(0, 0);
    ASSERT_GT(h.required_size_actual, h.actual.size());
    h.run_with_size(h.required_size_actual, h.handler.required_size_arena());
    ASSERT_TRUE(h.handler.fits_buffers());
    h.ec.testeq(to_csubstr(h.src_copy), to_csubstr(h.arena), h.actual.data(), h.required_size_actual);
}


void test_dynamic_size(IntEventsCase const& ec, bool transfer_ownership)
{
    extra::ievt::ParseHandlerIevt<dynamic_size> handler;
    ParseEngine<extra::ievt::ParseHandlerIevt<dynamic_size>> parser(&handler, ec.opts);
    std::vector<char> src(ec.yaml.begin(), ec.yaml.end());
    handler.reset(to_substr(src));
    parser.parse_in_place_ev("(testyaml)", to_substr(src));
    extra::ievt::TestBuffers buf;
    buf.get_buffers(handler, transfer_ownership);
    EXPECT_EQ(buf.owned, transfer_ownership);
    ec.testeq(to_csubstr(src), buf.arena, buf.evts.ptr, (size_t)buf.evts.len);
}

TEST_P(IntEventsTest, dynamic_size_notransfer)
{
    test_dynamic_size(GetParam(), false);
}

TEST_P(IntEventsTest, dynamic_size_transfer)
{
    test_dynamic_size(GetParam(), true);
}

INSTANTIATE_TEST_SUITE_P(IntEvents, IntEventsTest, testing::ValuesIn(test_cases), &IntEventsTest::name2str);


} // namespace extra
} // namespace yml
} // namespace c4

// NOLINTEND(*-signed-bitwise)
