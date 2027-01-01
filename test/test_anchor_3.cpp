#include "./test_lib/tree_and_ints.hpp"
#ifndef C4_YML_TREE_RESOLVER_HPP_
#include "c4/yml/tree_resolver.hpp"
#endif

RYML_DEFINE_TEST_MAIN()

namespace c4 {
namespace yml {


static const ResolveOptions opts_pri_orig = {};

static const ResolveOptions opts_whole_scope = ResolveOptions{}.whole_scope(true);
static const ResolveOptions opts_noclear = ResolveOptions{}.clear_anchors(false);
static const ResolveOptions opts_repeat = ResolveOptions{}.keep_repeated_keys(true);
static const ResolveOptions opts_pri_merg = ResolveOptions{}.priority_original(false).priority_mergedin(true);
static const ResolveOptions opts_pri_none = ResolveOptions{}.priority_original(false);
static const ResolveOptions opts_pri_both = ResolveOptions{}.priority_mergedin(true);
static const ResolveOptions opts_pri_orig_all = ResolveOptions{opts_pri_orig}.merge_always(true);
static const ResolveOptions opts_pri_merg_all = ResolveOptions{opts_pri_merg}.merge_always(true);
static const ResolveOptions opts_pri_none_all = ResolveOptions{opts_pri_none}.merge_always(true);
static const ResolveOptions opts_pri_both_all = ResolveOptions{opts_pri_both}.merge_always(true);

static const ResolveOptions opts_pri_orig_last = ResolveOptions{opts_pri_orig}.pick_last(true);
static const ResolveOptions opts_pri_merg_last = ResolveOptions{opts_pri_merg}.pick_last(true);
static const ResolveOptions opts_pri_none_last = ResolveOptions{opts_pri_none}.pick_last(true);
static const ResolveOptions opts_pri_both_last = ResolveOptions{opts_pri_both}.pick_last(true);
static const ResolveOptions opts_pri_orig_all_last = ResolveOptions{opts_pri_orig_all}.pick_last(true);
static const ResolveOptions opts_pri_merg_all_last = ResolveOptions{opts_pri_merg_all}.pick_last(true);
static const ResolveOptions opts_pri_none_all_last = ResolveOptions{opts_pri_none_all}.pick_last(true);
static const ResolveOptions opts_pri_both_all_last = ResolveOptions{opts_pri_both_all}.pick_last(true);


TEST(anchors, resolve_options)
{
    EXPECT_FALSE(opts_noclear.clear_anchors());
    EXPECT_TRUE(opts_whole_scope.whole_scope());

    #define TEST_RESOLVE_OPTIONS(opts, priority_original_, priority_mergedin_, pick_last_, keep_repeated_keys_, merge_always_) \
        EXPECT_##priority_original_((opts).priority_original());        \
        EXPECT_##priority_mergedin_((opts).priority_mergedin());        \
        EXPECT_##pick_last_((opts).pick_last());                        \
        EXPECT_##keep_repeated_keys_((opts).keep_repeated_keys());      \
        EXPECT_##merge_always_((opts).merge_always())

    TEST_RESOLVE_OPTIONS(opts_repeat, TRUE,  FALSE, FALSE, TRUE, FALSE);

    TEST_RESOLVE_OPTIONS(opts_pri_orig, TRUE,  FALSE, FALSE, FALSE, FALSE);
    TEST_RESOLVE_OPTIONS(opts_pri_merg, FALSE, TRUE,  FALSE, FALSE, FALSE);
    TEST_RESOLVE_OPTIONS(opts_pri_none, FALSE, FALSE, FALSE, FALSE, FALSE);
    TEST_RESOLVE_OPTIONS(opts_pri_both, TRUE,  TRUE,  FALSE, FALSE, FALSE);
    TEST_RESOLVE_OPTIONS(opts_pri_orig_all, TRUE,  FALSE, FALSE, FALSE, TRUE);
    TEST_RESOLVE_OPTIONS(opts_pri_merg_all, FALSE, TRUE,  FALSE, FALSE, TRUE);
    TEST_RESOLVE_OPTIONS(opts_pri_none_all, FALSE, FALSE, FALSE, FALSE, TRUE);
    TEST_RESOLVE_OPTIONS(opts_pri_both_all, TRUE,  TRUE,  FALSE, FALSE, TRUE);

    TEST_RESOLVE_OPTIONS(opts_pri_orig_last, TRUE,  FALSE, TRUE, FALSE, FALSE);
    TEST_RESOLVE_OPTIONS(opts_pri_merg_last, FALSE, TRUE,  TRUE, FALSE, FALSE);
    TEST_RESOLVE_OPTIONS(opts_pri_none_last, FALSE, FALSE, TRUE, FALSE, FALSE);
    TEST_RESOLVE_OPTIONS(opts_pri_both_last, TRUE,  TRUE,  TRUE, FALSE, FALSE);
    TEST_RESOLVE_OPTIONS(opts_pri_orig_all_last, TRUE,  FALSE, TRUE, FALSE, TRUE);
    TEST_RESOLVE_OPTIONS(opts_pri_merg_all_last, FALSE, TRUE,  TRUE, FALSE, TRUE);
    TEST_RESOLVE_OPTIONS(opts_pri_none_all_last, FALSE, FALSE, TRUE, FALSE, TRUE);
    TEST_RESOLVE_OPTIONS(opts_pri_both_all_last, TRUE,  TRUE,  TRUE, FALSE, TRUE);

    #undef TEST_RESOLVE_OPTIONS
}

TEST(anchors, cyclic2)
{
    test_resolve_err_("- &x [a,b]\n- &y [*x,*y]\n");
}
TEST(anchors, cyclic3)
{
    test_resolve_err_("- &x [a,b]\n- &y [*y,*y]\n");
}
TEST(anchors, cyclic4)
{
    test_resolve_with_options0("- &x [a,b]\n- &y [*x,*x]\n",
                               "- [a,b]\n- [[a,b],[a,b]]\n");
}
TEST(anchors, cyclic5)
{
    test_resolve_with_options0("{&z x: *z}",
                               "{x: x}");
}
TEST(anchors, cyclic6)
{
    test_resolve_err_("&z {&x x: a, *x : *z}\n");
}
TEST(anchors, cyclic7)
{
    test_resolve_err_("&z {&x x: a, *z : *x}\n");
}
TEST(anchors, cyclic8)
{
    test_resolve_with_options0("- &a0\n- &a1\n  - *a0\n",
                               "- \n- - \n");
}
TEST(anchors, cyclic9)
{
    test_resolve_err("- &a0\n- &a1\n  - *a1\n");
}
TEST(anchors, cyclic10)
{
    test_resolve_with_options0("- &a0\n"
                               "  - - - - &a1\n"
                               "        - *a1\n"
                               ,
                               "- - - - - \n"
                               "        - \n"
                               "");
}
TEST(anchors, cyclic11)
{
    test_resolve_err("- &a0\n"
                     "  - - - - &a1\n"
                     "        - *a0\n");
}

TEST(anchors, repeated_doc)
{
    std::string yaml = ""
        "--- &merg1\nrep: m11\nrep: m12\n"
        "--- &merg2\nrep: m21\nrep: m22\n"
        "---\nrep: O1\nbar: a\nrep: O2\nrep: O3\n"
        "---\n<<: *merg1\nrep: o1\nbar: a00\nrep: o2\nrep: o3\n<<: *merg2\n"
        "---\nrep: o1\n<<: *merg1\nbar: a01\nrep: o2\n<<: *merg2\nrep: o3\n"
        "---\nrep: o1\nbar: a02\n<<: *merg1\n<<: *merg2\nrep: o2\nrep: o3\n"
        "---\nrep: o1\nbar: a03\n<<: *merg2\nrep: o2\n<<: *merg1\nrep: o3\n"
        "---\nrep: o1\n<<: *merg2\nbar: a04\nrep: o2\nrep: o3\n<<: *merg1\n"
        "---\n<<: [*merg1,*merg2]\nrep: o1\nbar: a05\nrep: o2\nrep: o3\n"
        "---\n<<: [*merg2,*merg1]\nrep: o1\nbar: a06\nrep: o2\nrep: o3\n"
        "---\n<<: *merg1\n<<: *merg2\nrep: o1\nbar: a07\nrep: o2\nrep: o3\n"
        "---\n<<: *merg2\n<<: *merg1\nrep: o1\nbar: a08\nrep: o2\nrep: o3\n"
        "---\nrep: o1\n<<: [*merg1,*merg2]\nbar: a09\nrep: o2\nrep: o3\n"
        "---\nrep: o1\n<<: [*merg2,*merg1]\nbar: a10\nrep: o2\nrep: o3\n"
        "---\nrep: o1\n<<: *merg1\n<<: *merg2\nbar: a11\nrep: o2\nrep: o3\n"
        "---\nrep: o1\n<<: *merg2\n<<: *merg1\nbar: a12\nrep: o2\nrep: o3\n"
        "---\nrep: o1\nbar: a13\n<<: [*merg1,*merg2]\nrep: o2\nrep: o3\n"
        "---\nrep: o1\nbar: a14\n<<: [*merg2,*merg1]\nrep: o2\nrep: o3\n"
        "---\nrep: o1\nbar: a15\n<<: *merg1\n<<: *merg2\nrep: o2\nrep: o3\n"
        "---\nrep: o1\nbar: a16\n<<: *merg2\n<<: *merg1\nrep: o2\nrep: o3\n"
        "---\nrep: o1\nbar: a17\nrep: o2\n<<: [*merg1,*merg2]\nrep: o3\n"
        "---\nrep: o1\nbar: a18\nrep: o2\n<<: [*merg2,*merg1]\nrep: o3\n"
        "---\nrep: o1\nbar: a19\nrep: o2\n<<: *merg1\n<<: *merg2\nrep: o3\n"
        "---\nrep: o1\nbar: a20\nrep: o2\n<<: *merg2\n<<: *merg1\nrep: o3\n"
        "---\nrep: o1\nbar: a21\nrep: o2\nrep: o3\n<<: [*merg1,*merg2]\n"
        "---\nrep: o1\nbar: a22\nrep: o2\nrep: o3\n<<: [*merg2,*merg1]\n"
        "---\nrep: o1\nbar: a23\nrep: o2\nrep: o3\n<<: *merg1\n<<: *merg2\n"
        "---\nrep: o1\nbar: a24\nrep: o2\nrep: o3\n<<: *merg2\n<<: *merg1\n"
        "";
    test_resolve_with_options_(yaml, opts_repeat,
        "---\nrep: m11\nrep: m12\n"
        "---\nrep: m21\nrep: m22\n"
        "---\nrep: O1\nbar: a\nrep: O2\nrep: O3\n"
        "---\nrep: m11\nrep: m12\nrep: o1\nbar: a00\nrep: o2\nrep: o3\nrep: m21\nrep: m22\n"
        "---\nrep: o1\nrep: m11\nrep: m12\nbar: a01\nrep: o2\nrep: m21\nrep: m22\nrep: o3\n"
        "---\nrep: o1\nbar: a02\nrep: m11\nrep: m12\nrep: m21\nrep: m22\nrep: o2\nrep: o3\n"
        "---\nrep: o1\nbar: a03\nrep: m21\nrep: m22\nrep: o2\nrep: m11\nrep: m12\nrep: o3\n"
        "---\nrep: o1\nrep: m21\nrep: m22\nbar: a04\nrep: o2\nrep: o3\nrep: m11\nrep: m12\n"
        "---\nrep: m11\nrep: m12\nrep: m21\nrep: m22\nrep: o1\nbar: a05\nrep: o2\nrep: o3\n"
        "---\nrep: m21\nrep: m22\nrep: m11\nrep: m12\nrep: o1\nbar: a06\nrep: o2\nrep: o3\n"
        "---\nrep: m11\nrep: m12\nrep: m21\nrep: m22\nrep: o1\nbar: a07\nrep: o2\nrep: o3\n"
        "---\nrep: m21\nrep: m22\nrep: m11\nrep: m12\nrep: o1\nbar: a08\nrep: o2\nrep: o3\n"
        "---\nrep: o1\nrep: m11\nrep: m12\nrep: m21\nrep: m22\nbar: a09\nrep: o2\nrep: o3\n"
        "---\nrep: o1\nrep: m21\nrep: m22\nrep: m11\nrep: m12\nbar: a10\nrep: o2\nrep: o3\n"
        "---\nrep: o1\nrep: m11\nrep: m12\nrep: m21\nrep: m22\nbar: a11\nrep: o2\nrep: o3\n"
        "---\nrep: o1\nrep: m21\nrep: m22\nrep: m11\nrep: m12\nbar: a12\nrep: o2\nrep: o3\n"
        "---\nrep: o1\nbar: a13\nrep: m11\nrep: m12\nrep: m21\nrep: m22\nrep: o2\nrep: o3\n"
        "---\nrep: o1\nbar: a14\nrep: m21\nrep: m22\nrep: m11\nrep: m12\nrep: o2\nrep: o3\n"
        "---\nrep: o1\nbar: a15\nrep: m11\nrep: m12\nrep: m21\nrep: m22\nrep: o2\nrep: o3\n"
        "---\nrep: o1\nbar: a16\nrep: m21\nrep: m22\nrep: m11\nrep: m12\nrep: o2\nrep: o3\n"
        "---\nrep: o1\nbar: a17\nrep: o2\nrep: m11\nrep: m12\nrep: m21\nrep: m22\nrep: o3\n"
        "---\nrep: o1\nbar: a18\nrep: o2\nrep: m21\nrep: m22\nrep: m11\nrep: m12\nrep: o3\n"
        "---\nrep: o1\nbar: a19\nrep: o2\nrep: m11\nrep: m12\nrep: m21\nrep: m22\nrep: o3\n"
        "---\nrep: o1\nbar: a20\nrep: o2\nrep: m21\nrep: m22\nrep: m11\nrep: m12\nrep: o3\n"
        "---\nrep: o1\nbar: a21\nrep: o2\nrep: o3\nrep: m11\nrep: m12\nrep: m21\nrep: m22\n"
        "---\nrep: o1\nbar: a22\nrep: o2\nrep: o3\nrep: m21\nrep: m22\nrep: m11\nrep: m12\n"
        "---\nrep: o1\nbar: a23\nrep: o2\nrep: o3\nrep: m11\nrep: m12\nrep: m21\nrep: m22\n"
        "---\nrep: o1\nbar: a24\nrep: o2\nrep: o3\nrep: m21\nrep: m22\nrep: m11\nrep: m12\n"
        "");

    {
        std::string expected =
            ""
            "---\nrep: m11\nrep: m12\n"
            "---\nrep: m21\nrep: m22\n"
            "---\nrep: O1\nbar: a\nrep: O2\nrep: O3\n"
            "---\nrep: o1\nbar: a00\n"
            "---\nrep: o1\nbar: a01\n"
            "---\nrep: o1\nbar: a02\n"
            "---\nrep: o1\nbar: a03\n"
            "---\nrep: o1\nbar: a04\n"
            "---\nrep: o1\nbar: a05\n"
            "---\nrep: o1\nbar: a06\n"
            "---\nrep: o1\nbar: a07\n"
            "---\nrep: o1\nbar: a08\n"
            "---\nrep: o1\nbar: a09\n"
            "---\nrep: o1\nbar: a10\n"
            "---\nrep: o1\nbar: a11\n"
            "---\nrep: o1\nbar: a12\n"
            "---\nrep: o1\nbar: a13\n"
            "---\nrep: o1\nbar: a14\n"
            "---\nrep: o1\nbar: a15\n"
            "---\nrep: o1\nbar: a16\n"
            "---\nrep: o1\nbar: a17\n"
            "---\nrep: o1\nbar: a18\n"
            "---\nrep: o1\nbar: a19\n"
            "---\nrep: o1\nbar: a20\n"
            "---\nrep: o1\nbar: a21\n"
            "---\nrep: o1\nbar: a22\n"
            "---\nrep: o1\nbar: a23\n"
            "---\nrep: o1\nbar: a24\n"
            "";
        test_resolve_with_options0(yaml, expected);
        test_resolve_with_options_(yaml, opts_pri_orig, expected);
    }

    test_resolve_with_options_(yaml, opts_pri_merg,
        "---\nrep: m11\nrep: m12\n"
        "---\nrep: m21\nrep: m22\n"
        "---\nrep: O1\nbar: a\nrep: O2\nrep: O3\n"
        "---\nrep: m11\nbar: a00\n"
        "---\nrep: m11\nbar: a01\n"
        "---\nrep: m11\nbar: a02\n"
        "---\nrep: m21\nbar: a03\n"
        "---\nrep: m21\nbar: a04\n"
        "---\nrep: m11\nbar: a05\n"
        "---\nrep: m21\nbar: a06\n"
        "---\nrep: m11\nbar: a07\n"
        "---\nrep: m21\nbar: a08\n"
        "---\nrep: m11\nbar: a09\n"
        "---\nrep: m21\nbar: a10\n"
        "---\nrep: m11\nbar: a11\n"
        "---\nrep: m21\nbar: a12\n"
        "---\nrep: m11\nbar: a13\n"
        "---\nrep: m21\nbar: a14\n"
        "---\nrep: m11\nbar: a15\n"
        "---\nrep: m21\nbar: a16\n"
        "---\nrep: m11\nbar: a17\n"
        "---\nrep: m21\nbar: a18\n"
        "---\nrep: m11\nbar: a19\n"
        "---\nrep: m21\nbar: a20\n"
        "---\nrep: m11\nbar: a21\n"
        "---\nrep: m21\nbar: a22\n"
        "---\nrep: m11\nbar: a23\n"
        "---\nrep: m21\nbar: a24\n"
        "");

    test_resolve_with_options2(
        yaml, opts_pri_none, opts_pri_both,
        "---\nrep: m11\nrep: m12\n"
        "---\nrep: m21\nrep: m22\n"
        "---\nrep: O1\nbar: a\nrep: O2\nrep: O3\n"
        "---\nrep: m11\nbar: a00\n"
        "---\nrep: o1\nbar: a01\n"
        "---\nrep: o1\nbar: a02\n"
        "---\nrep: o1\nbar: a03\n"
        "---\nrep: o1\nbar: a04\n"
        "---\nrep: m11\nbar: a05\n"
        "---\nrep: m21\nbar: a06\n"
        "---\nrep: m11\nbar: a07\n"
        "---\nrep: m21\nbar: a08\n"
        "---\nrep: o1\nbar: a09\n"
        "---\nrep: o1\nbar: a10\n"
        "---\nrep: o1\nbar: a11\n"
        "---\nrep: o1\nbar: a12\n"
        "---\nrep: o1\nbar: a13\n"
        "---\nrep: o1\nbar: a14\n"
        "---\nrep: o1\nbar: a15\n"
        "---\nrep: o1\nbar: a16\n"
        "---\nrep: o1\nbar: a17\n"
        "---\nrep: o1\nbar: a18\n"
        "---\nrep: o1\nbar: a19\n"
        "---\nrep: o1\nbar: a20\n"
        "---\nrep: o1\nbar: a21\n"
        "---\nrep: o1\nbar: a22\n"
        "---\nrep: o1\nbar: a23\n"
        "---\nrep: o1\nbar: a24\n"
        "");

    test_resolve_with_options_(
        yaml, opts_pri_orig_all,
        "---\nrep: m11\n"
        "---\nrep: m21\n"
        "---\nrep: O1\nbar: a\n"
        "---\nrep: o1\nbar: a00\n"
        "---\nrep: o1\nbar: a01\n"
        "---\nrep: o1\nbar: a02\n"
        "---\nrep: o1\nbar: a03\n"
        "---\nrep: o1\nbar: a04\n"
        "---\nrep: o1\nbar: a05\n"
        "---\nrep: o1\nbar: a06\n"
        "---\nrep: o1\nbar: a07\n"
        "---\nrep: o1\nbar: a08\n"
        "---\nrep: o1\nbar: a09\n"
        "---\nrep: o1\nbar: a10\n"
        "---\nrep: o1\nbar: a11\n"
        "---\nrep: o1\nbar: a12\n"
        "---\nrep: o1\nbar: a13\n"
        "---\nrep: o1\nbar: a14\n"
        "---\nrep: o1\nbar: a15\n"
        "---\nrep: o1\nbar: a16\n"
        "---\nrep: o1\nbar: a17\n"
        "---\nrep: o1\nbar: a18\n"
        "---\nrep: o1\nbar: a19\n"
        "---\nrep: o1\nbar: a20\n"
        "---\nrep: o1\nbar: a21\n"
        "---\nrep: o1\nbar: a22\n"
        "---\nrep: o1\nbar: a23\n"
        "---\nrep: o1\nbar: a24\n"
        "");

    test_resolve_with_options_(
        yaml, opts_pri_merg_all,
        "---\nrep: m11\n"
        "---\nrep: m21\n"
        "---\nrep: O1\nbar: a\n"
        "---\nrep: m11\nbar: a00\n"
        "---\nrep: m11\nbar: a01\n"
        "---\nrep: m11\nbar: a02\n"
        "---\nrep: m21\nbar: a03\n"
        "---\nrep: m21\nbar: a04\n"
        "---\nrep: m11\nbar: a05\n"
        "---\nrep: m21\nbar: a06\n"
        "---\nrep: m11\nbar: a07\n"
        "---\nrep: m21\nbar: a08\n"
        "---\nrep: m11\nbar: a09\n"
        "---\nrep: m21\nbar: a10\n"
        "---\nrep: m11\nbar: a11\n"
        "---\nrep: m21\nbar: a12\n"
        "---\nrep: m11\nbar: a13\n"
        "---\nrep: m21\nbar: a14\n"
        "---\nrep: m11\nbar: a15\n"
        "---\nrep: m21\nbar: a16\n"
        "---\nrep: m11\nbar: a17\n"
        "---\nrep: m21\nbar: a18\n"
        "---\nrep: m11\nbar: a19\n"
        "---\nrep: m21\nbar: a20\n"
        "---\nrep: m11\nbar: a21\n"
        "---\nrep: m21\nbar: a22\n"
        "---\nrep: m11\nbar: a23\n"
        "---\nrep: m21\nbar: a24\n"
        "");

    test_resolve_with_options2(
        yaml, opts_pri_none_all, opts_pri_both_all,
        "---\nrep: m11\n"
        "---\nrep: m21\n"
        "---\nrep: O1\nbar: a\n"
        "---\nrep: m11\nbar: a00\n"
        "---\nrep: o1\nbar: a01\n"
        "---\nrep: o1\nbar: a02\n"
        "---\nrep: o1\nbar: a03\n"
        "---\nrep: o1\nbar: a04\n"
        "---\nrep: m11\nbar: a05\n"
        "---\nrep: m21\nbar: a06\n"
        "---\nrep: m11\nbar: a07\n"
        "---\nrep: m21\nbar: a08\n"
        "---\nrep: o1\nbar: a09\n"
        "---\nrep: o1\nbar: a10\n"
        "---\nrep: o1\nbar: a11\n"
        "---\nrep: o1\nbar: a12\n"
        "---\nrep: o1\nbar: a13\n"
        "---\nrep: o1\nbar: a14\n"
        "---\nrep: o1\nbar: a15\n"
        "---\nrep: o1\nbar: a16\n"
        "---\nrep: o1\nbar: a17\n"
        "---\nrep: o1\nbar: a18\n"
        "---\nrep: o1\nbar: a19\n"
        "---\nrep: o1\nbar: a20\n"
        "---\nrep: o1\nbar: a21\n"
        "---\nrep: o1\nbar: a22\n"
        "---\nrep: o1\nbar: a23\n"
        "---\nrep: o1\nbar: a24\n"
        "");

    test_resolve_with_options_(
        yaml, opts_pri_orig_last,
        "---\nrep: m11\nrep: m12\n"
        "---\nrep: m21\nrep: m22\n"
        "---\nrep: O1\nbar: a\nrep: O2\nrep: O3\n"
        "---\nrep: o3\nbar: a00\n"
        "---\nrep: o3\nbar: a01\n"
        "---\nrep: o3\nbar: a02\n"
        "---\nrep: o3\nbar: a03\n"
        "---\nrep: o3\nbar: a04\n"
        "---\nrep: o3\nbar: a05\n"
        "---\nrep: o3\nbar: a06\n"
        "---\nrep: o3\nbar: a07\n"
        "---\nrep: o3\nbar: a08\n"
        "---\nrep: o3\nbar: a09\n"
        "---\nrep: o3\nbar: a10\n"
        "---\nrep: o3\nbar: a11\n"
        "---\nrep: o3\nbar: a12\n"
        "---\nrep: o3\nbar: a13\n"
        "---\nrep: o3\nbar: a14\n"
        "---\nrep: o3\nbar: a15\n"
        "---\nrep: o3\nbar: a16\n"
        "---\nrep: o3\nbar: a17\n"
        "---\nrep: o3\nbar: a18\n"
        "---\nrep: o3\nbar: a19\n"
        "---\nrep: o3\nbar: a20\n"
        "---\nrep: o3\nbar: a21\n"
        "---\nrep: o3\nbar: a22\n"
        "---\nrep: o3\nbar: a23\n"
        "---\nrep: o3\nbar: a24\n"
        "");

    test_resolve_with_options_(
        yaml, opts_pri_merg_last,
        "---\nrep: m11\nrep: m12\n"
        "---\nrep: m21\nrep: m22\n"
        "---\nrep: O1\nbar: a\nrep: O2\nrep: O3\n"
        "---\nrep: m22\nbar: a00\n"
        "---\nrep: m22\nbar: a01\n"
        "---\nrep: m22\nbar: a02\n"
        "---\nrep: m12\nbar: a03\n"
        "---\nrep: m12\nbar: a04\n"
        "---\nrep: m22\nbar: a05\n"
        "---\nrep: m12\nbar: a06\n"
        "---\nrep: m22\nbar: a07\n"
        "---\nrep: m12\nbar: a08\n"
        "---\nrep: m22\nbar: a09\n"
        "---\nrep: m12\nbar: a10\n"
        "---\nrep: m22\nbar: a11\n"
        "---\nrep: m12\nbar: a12\n"
        "---\nrep: m22\nbar: a13\n"
        "---\nrep: m12\nbar: a14\n"
        "---\nrep: m22\nbar: a15\n"
        "---\nrep: m12\nbar: a16\n"
        "---\nrep: m22\nbar: a17\n"
        "---\nrep: m12\nbar: a18\n"
        "---\nrep: m22\nbar: a19\n"
        "---\nrep: m12\nbar: a20\n"
        "---\nrep: m22\nbar: a21\n"
        "---\nrep: m12\nbar: a22\n"
        "---\nrep: m22\nbar: a23\n"
        "---\nrep: m12\nbar: a24\n"
        "");

    test_resolve_with_options2(
        yaml, opts_pri_none_last, opts_pri_both_last,
        "---\nrep: m11\nrep: m12\n"
        "---\nrep: m21\nrep: m22\n"
        "---\nrep: O1\nbar: a\nrep: O2\nrep: O3\n"
        "---\nrep: m22\nbar: a00\n"
        "---\nrep: o3\nbar: a01\n"
        "---\nrep: o3\nbar: a02\n"
        "---\nrep: o3\nbar: a03\n"
        "---\nrep: m12\nbar: a04\n"
        "---\nrep: o3\nbar: a05\n"
        "---\nrep: o3\nbar: a06\n"
        "---\nrep: o3\nbar: a07\n"
        "---\nrep: o3\nbar: a08\n"
        "---\nrep: o3\nbar: a09\n"
        "---\nrep: o3\nbar: a10\n"
        "---\nrep: o3\nbar: a11\n"
        "---\nrep: o3\nbar: a12\n"
        "---\nrep: o3\nbar: a13\n"
        "---\nrep: o3\nbar: a14\n"
        "---\nrep: o3\nbar: a15\n"
        "---\nrep: o3\nbar: a16\n"
        "---\nrep: o3\nbar: a17\n"
        "---\nrep: o3\nbar: a18\n"
        "---\nrep: o3\nbar: a19\n"
        "---\nrep: o3\nbar: a20\n"
        "---\nrep: m22\nbar: a21\n"
        "---\nrep: m12\nbar: a22\n"
        "---\nrep: m22\nbar: a23\n"
        "---\nrep: m12\nbar: a24\n"
        "");

    test_resolve_with_options_(
        yaml, opts_pri_orig_all_last,
        "---\nrep: m12\n"
        "---\nrep: m22\n"
        "---\nrep: O3\nbar: a\n"
        "---\nrep: o3\nbar: a00\n"
        "---\nrep: o3\nbar: a01\n"
        "---\nrep: o3\nbar: a02\n"
        "---\nrep: o3\nbar: a03\n"
        "---\nrep: o3\nbar: a04\n"
        "---\nrep: o3\nbar: a05\n"
        "---\nrep: o3\nbar: a06\n"
        "---\nrep: o3\nbar: a07\n"
        "---\nrep: o3\nbar: a08\n"
        "---\nrep: o3\nbar: a09\n"
        "---\nrep: o3\nbar: a10\n"
        "---\nrep: o3\nbar: a11\n"
        "---\nrep: o3\nbar: a12\n"
        "---\nrep: o3\nbar: a13\n"
        "---\nrep: o3\nbar: a14\n"
        "---\nrep: o3\nbar: a15\n"
        "---\nrep: o3\nbar: a16\n"
        "---\nrep: o3\nbar: a17\n"
        "---\nrep: o3\nbar: a18\n"
        "---\nrep: o3\nbar: a19\n"
        "---\nrep: o3\nbar: a20\n"
        "---\nrep: o3\nbar: a21\n"
        "---\nrep: o3\nbar: a22\n"
        "---\nrep: o3\nbar: a23\n"
        "---\nrep: o3\nbar: a24\n"
        "");

    test_resolve_with_options_(
        yaml, opts_pri_merg_all_last,
        "---\nrep: m12\n"
        "---\nrep: m22\n"
        "---\nrep: O3\nbar: a\n"
        "---\nrep: m22\nbar: a00\n"
        "---\nrep: m22\nbar: a01\n"
        "---\nrep: m22\nbar: a02\n"
        "---\nrep: m12\nbar: a03\n"
        "---\nrep: m12\nbar: a04\n"
        "---\nrep: m22\nbar: a05\n"
        "---\nrep: m12\nbar: a06\n"
        "---\nrep: m22\nbar: a07\n"
        "---\nrep: m12\nbar: a08\n"
        "---\nrep: m22\nbar: a09\n"
        "---\nrep: m12\nbar: a10\n"
        "---\nrep: m22\nbar: a11\n"
        "---\nrep: m12\nbar: a12\n"
        "---\nrep: m22\nbar: a13\n"
        "---\nrep: m12\nbar: a14\n"
        "---\nrep: m22\nbar: a15\n"
        "---\nrep: m12\nbar: a16\n"
        "---\nrep: m22\nbar: a17\n"
        "---\nrep: m12\nbar: a18\n"
        "---\nrep: m22\nbar: a19\n"
        "---\nrep: m12\nbar: a20\n"
        "---\nrep: m22\nbar: a21\n"
        "---\nrep: m12\nbar: a22\n"
        "---\nrep: m22\nbar: a23\n"
        "---\nrep: m12\nbar: a24\n"
        "");

    test_resolve_with_options2(
        yaml, opts_pri_none_all_last, opts_pri_both_all_last,
        "---\nrep: m12\n"
        "---\nrep: m22\n"
        "---\nrep: O3\nbar: a\n"
        "---\nrep: m22\nbar: a00\n"
        "---\nrep: o3\nbar: a01\n"
        "---\nrep: o3\nbar: a02\n"
        "---\nrep: o3\nbar: a03\n"
        "---\nrep: m12\nbar: a04\n"
        "---\nrep: o3\nbar: a05\n"
        "---\nrep: o3\nbar: a06\n"
        "---\nrep: o3\nbar: a07\n"
        "---\nrep: o3\nbar: a08\n"
        "---\nrep: o3\nbar: a09\n"
        "---\nrep: o3\nbar: a10\n"
        "---\nrep: o3\nbar: a11\n"
        "---\nrep: o3\nbar: a12\n"
        "---\nrep: o3\nbar: a13\n"
        "---\nrep: o3\nbar: a14\n"
        "---\nrep: o3\nbar: a15\n"
        "---\nrep: o3\nbar: a16\n"
        "---\nrep: o3\nbar: a17\n"
        "---\nrep: o3\nbar: a18\n"
        "---\nrep: o3\nbar: a19\n"
        "---\nrep: o3\nbar: a20\n"
        "---\nrep: m22\nbar: a21\n"
        "---\nrep: m12\nbar: a22\n"
        "---\nrep: m22\nbar: a23\n"
        "---\nrep: m12\nbar: a24\n"
        "");
}

TEST(anchors, repeated_map)
{
    std::string yaml = R"(map:
  foo: 0
  foo: 1
)";
    test_resolve_with_options0(yaml,                "map:\n  foo: 0\n  foo: 1\n");
    test_resolve_with_options_(yaml, opts_pri_orig, "map:\n  foo: 0\n  foo: 1\n");
    test_resolve_with_options_(yaml, opts_pri_merg, "map:\n  foo: 0\n  foo: 1\n");
    test_resolve_with_options_(yaml, opts_pri_none, "map:\n  foo: 0\n  foo: 1\n");
    test_resolve_with_options_(yaml, opts_pri_both, "map:\n  foo: 0\n  foo: 1\n");
}

TEST(anchors, repeated_seq)
{
    std::string yaml = R"(-
  foo: 0
  foo: 1
)";
    test_resolve_with_options0(yaml,                "- foo: 0\n  foo: 1\n");
    test_resolve_with_options_(yaml, opts_pri_orig, "- foo: 0\n  foo: 1\n");
    test_resolve_with_options_(yaml, opts_pri_merg, "- foo: 0\n  foo: 1\n");
    test_resolve_with_options_(yaml, opts_pri_none, "- foo: 0\n  foo: 1\n");
    test_resolve_with_options_(yaml, opts_pri_both, "- foo: 0\n  foo: 1\n");
}


//-----------------------------------------------------------------------------

TEST(anchors, proximity0_0)
{
    std::string yaml = "{base: v0, &a1, <<: *base, base: &base {subk: foo}}";
    test_resolve_with_options2(yaml,
                               opts_whole_scope,
                               ResolveOptions{opts_whole_scope}.priority_mergedin(true),
                               "{base: v0,: ,subk: foo}");
}
TEST(anchors, proximity0_1)
{
    std::string yaml = "{base: v0, &a1, <<: *base, base: &base {subk: foo}}";
    test_resolve_err_with_options_(yaml, ResolveOptions{}); // anchor not found
}


TEST(anchors, proximity1_0)
{
    std::string yaml = "{base: v0, &a1, <<: *base, base: &base {base: foo}}";
    test_resolve_with_options_(yaml,
                               opts_whole_scope,
                               "{base: v0,: }");
}
TEST(anchors, proximity1_1)
{
    std::string yaml = "{base: v0, &a1, <<: *base, base: &base {base: foo}}";
    test_resolve_with_options_(yaml,
                               ResolveOptions{opts_pri_merg}.whole_scope(true),
                               "{base: foo,: }");
}
TEST(anchors, proximity1_2)
{
    std::string yaml = "{base: v0, &a1, <<: *base, base: &base {base: foo}}";
    test_resolve_err_with_options_(yaml, ResolveOptions{}); // anchor not found
}


//-----------------------------------------------------------------------------

static void test_resolve_err_tree_pass_ints(ResolveOptions opts,
                                            txtbuf const& yaml,
                                            txtbuf const& expected_ints)
{
    TreeAndInts ti(yaml);
    test_resolve_err_tree_(ti.tree, opts);
    test_resolve_ints_(ti.ints, opts);
    test_emit_yaml_ints_(ti.ints, 0, expected_ints);
}

TEST(anchors, removed_while_merging_0_0)
{
    const txtbuf yaml = ""
        "rem: a\n" // this node prevails over the next
        "rem: &rem b\n" // ... causing this anchor to be removed
        "sub:\n"
        "  miss: *rem\n"
        "";
    const txtbuf resolved_ints = ""
        "rem: a\n"
        "sub:\n"
        "  miss: b\n"
        "";
    SCOPED_CALL(test_resolve_err_tree_pass_ints,
                (ResolveOptions{}.merge_always(true), yaml, resolved_ints));
}

TEST(anchors, removed_while_merging_0_1)
{
    const txtbuf yaml = ""
        "rem: a\n" // this node prevails over the next
        "rem: &rem b\n" // ... causing this anchor to be removed
        "sub:\n"
        "  *rem : miss\n"
        "";
    const txtbuf resolved_ints = ""
        "rem: a\n"
        "sub:\n"
        "  b: miss\n"
        "";
    SCOPED_CALL(test_resolve_err_tree_pass_ints,
                (ResolveOptions{}.merge_always(true), yaml, resolved_ints));
}

TEST(anchors, removed_while_merging_1_0)
{
    txtbuf yaml = ""
        "proto: &p\n"
        "  a: b\n"
        "merge:\n"
        "  rem: a\n" // this node prevails over the other rem
        "  <<: *proto\n"
        "  rem: &rem b\n" // ... causing this anchor to be removed
        "sub:\n"
        "  miss: *rem\n" // ... and a lookup error here
        "";
    test_resolve_err_(yaml);
}

TEST(anchors, removed_while_merging_1_1)
{
    txtbuf yaml = ""
        "proto: &p\n"
        "  a: b\n"
        "merge:\n"
        "  rem: a\n" // this node prevails over the other rem
        "  <<: *proto\n"
        "  rem: &rem b\n" // ... causing this anchor to be removed
        "sub:\n"
        "  *rem : miss\n" // ... and a lookup error here
        "";
    test_resolve_err_(yaml);
}


//-----------------------------------------------------------------------------

TEST(anchors, issue_484_0)
{
    csubstr cases[] = {
        csubstr("base_1: &base_1\n  a: 10\n  b: 10\n"
                "base_2: &base_2\n  b: 20\n"
                "k1:\n  <<: [*base_1,*base_2]\n"
                "k2:\n  <<: [*base_2,*base_1]\n"
                "k3:\n  a: 100\n  <<: [*base_1,*base_2]\n"
                "k4:\n  <<: [*base_1,*base_2]\n  a: 100\n"
                "k5:\n  a: 100\n  <<: [*base_2,*base_1]\n"
                "k6:\n  <<: [*base_2,*base_1]\n  a: 100\n"
                ""),
        csubstr(""
                "base_1: &base_1\n  a: 10\n  b: 10\n"
                "base_2: &base_2\n  b: 20\nk1:\n"
                "  <<: *base_1\n  <<: *base_2\n"
                "k2:\n  <<: *base_2\n  <<: *base_1\n"
                "k3:\n  a: 100\n  <<: *base_1\n  <<: *base_2\n"
                "k4:\n  <<: *base_1\n  <<: *base_2\n  a: 100\n"
                "k5:\n  a: 100\n  <<: *base_2\n  <<: *base_1\n"
                "k6:\n  <<: *base_2\n  <<: *base_1\n  a: 100\n"
                ""),
        csubstr(""
                "base_1: &base_1\n  a: 10\n  b: 10\n"
                "base_2: &base_2\n  b: 20\n"
                "k1:\n  !!merge <<: [*base_1,*base_2]\n"
                "k2:\n  !!merge <<: [*base_2,*base_1]\n"
                "k3:\n  a: 100\n  !!merge <<: [*base_1,*base_2]\n"
                "k4:\n  !!merge <<: [*base_1,*base_2]\n  a: 100\n"
                "k5:\n  a: 100\n  !!merge <<: [*base_2,*base_1]\n"
                "k6:\n  !!merge <<: [*base_2,*base_1]\n  a: 100\n"
                ""),
        csubstr(""
                "base_1: &base_1\n  a: 10\n  b: 10\n"
                "base_2: &base_2\n  b: 20\n"
                "k1:\n  !!merge <<: *base_1\n  !!merge <<: *base_2\n"
                "k2:\n  !!merge <<: *base_2\n  !!merge <<: *base_1\n"
                "k3:\n  a: 100\n  !!merge <<: *base_1\n  !!merge <<: *base_2\n"
                "k4:\n  !!merge <<: *base_1\n  !!merge <<: *base_2\n  a: 100\n"
                "k5:\n  a: 100\n  !!merge <<: *base_2\n  !!merge <<: *base_1\n"
                "k6:\n  !!merge <<: *base_2\n  !!merge <<: *base_1\n  a: 100\n"
                ""),
    };
    size_t count = 0;
    for(csubstr yaml : cases)
    {
        RYML_TRACE_FMT("case #{}", count++);
        TreeAndInts ti(to_csubstr(yaml));
        test_resolve_(ti);
        if(testing::Test::HasFailure()) break;
        test_emit_yaml_(ti,
                        "base_1:\n  a: 10\n  b: 10\n"
                        "base_2:\n  b: 20\n"
                        "k1:\n  a: 10\n  b: 10\n"
                        "k2:\n  b: 20\n  a: 10\n"
                        "k3:\n  a: 100\n  b: 10\n"
                        "k4:\n  a: 100\n  b: 10\n"
                        "k5:\n  a: 100\n  b: 20\n"
                        "k6:\n  b: 20\n  a: 100\n"
                        "");
        if(testing::Test::HasFailure()) break;
    }
}

TEST(anchors, issue_484_0_flow_sl)
{
    csubstr cases[] = {
        csubstr(""
                "[\n"
                "  {base_1: &base_1 {a: 10,b: 10}},\n"
                "  {base_2: &base_2 {b: 20}},\n"
                "  {k1: {<<: [*base_1,*base_2]}},\n"
                "  {k2: {<<: [*base_2,*base_1]}},\n"
                "  {k3: {a: 100,<<: [*base_1,*base_2]}},\n"
                "  {k4: {<<: [*base_1,*base_2],a: 100}},\n"
                "  {k5: {a: 100,<<: [*base_2,*base_1]}},\n"
                "  {k6: {<<: [*base_2,*base_1],a: 100}}\n"
                "]"
                ""),
        csubstr(""
                "[\n"
                "  {base_1: &base_1 {a: 10,b: 10}},\n"
                "  {base_2: &base_2 {b: 20}},\n"
                "  {k1: {<<: *base_1,<<: *base_2}},\n"
                "  {k2: {<<: *base_2,<<: *base_1}},\n"
                "  {k3: {a: 100,<<: *base_1,<<: *base_2}},\n"
                "  {k4: {<<: *base_1,<<: *base_2,a: 100}},\n"
                "  {k5: {a: 100,<<: *base_2,<<: *base_1}},\n"
                "  {k6: {<<: *base_2,<<: *base_1,a: 100}}\n"
                "]"
                ""),
        csubstr(""
                "[\n"
                "  {base_1: &base_1 {a: 10,b: 10}},\n"
                "  {base_2: &base_2 {b: 20}},\n"
                "  {k1: {!!merge <<: [*base_1,*base_2]}},\n"
                "  {k2: {!!merge <<: [*base_2,*base_1]}},\n"
                "  {k3: {a: 100,!!merge <<: [*base_1,*base_2]}},\n"
                "  {k4: {!!merge <<: [*base_1,*base_2],a: 100}},\n"
                "  {k5: {a: 100,!!merge <<: [*base_2,*base_1]}},\n"
                "  {k6: {!!merge <<: [*base_2,*base_1],a: 100}}\n"
                "]"
                ""),
        csubstr(""
                "[\n"
                "  {base_1: &base_1 {a: 10,b: 10}},\n"
                "  {base_2: &base_2 {b: 20}},\n"
                "  {k1: {!!merge <<: *base_1,!!merge <<: *base_2}},\n"
                "  {k2: {!!merge <<: *base_2,!!merge <<: *base_1}},\n"
                "  {k3: {a: 100,!!merge <<: *base_1,!!merge <<: *base_2}},\n"
                "  {k4: {!!merge <<: *base_1,!!merge <<: *base_2,a: 100}},\n"
                "  {k5: {a: 100,!!merge <<: *base_2,!!merge <<: *base_1}},\n"
                "  {k6: {!!merge <<: *base_2,!!merge <<: *base_1,a: 100}}\n"
                "]"
                ""),
    };
    size_t count = 0;
    for(csubstr yaml : cases)
    {
        RYML_TRACE_FMT("case #{}", count++);
        TreeAndInts ti(to_csubstr(yaml));
        test_resolve_(ti);
        if(testing::Test::HasFailure()) break;
        test_emit_yaml_(ti,
                        ""
                        "[\n"
                        "  {base_1: {a: 10,b: 10}},\n"
                        "  {base_2: {b: 20}},\n"
                        "  {k1: {a: 10,b: 10}},\n"
                        "  {k2: {b: 20,a: 10}},\n"
                        "  {k3: {a: 100,b: 10}},\n"
                        "  {k4: {a: 100,b: 10}},\n"
                        "  {k5: {a: 100,b: 20}},\n"
                        "  {k6: {b: 20,a: 100}}\n"
                        "]\n"
                        "");
        if(testing::Test::HasFailure()) break;
    }
}

TEST(anchors, issue_484_0_flow_ml)
{
    csubstr cases[] = {
        csubstr(""
                "[\n"
                "  {\nbase_1: &base_1 {\na: 10,b: 10}},\n"
                "  {\nbase_2: &base_2 {\nb: 20}},\n"
                "  {\nk1: {\n<<: [*base_1,*base_2]}},\n"
                "  {\nk2: {\n<<: [*base_2,*base_1]}},\n"
                "  {\nk3: {\na: 100,<<: [*base_1,*base_2]}},\n"
                "  {\nk4: {\n<<: [*base_1,*base_2],a: 100}},\n"
                "  {\nk5: {\na: 100,<<: [*base_2,*base_1]}},\n"
                "  {\nk6: {\n<<: [*base_2,*base_1],a: 100}}\n"
                "]"
                ""),
        csubstr(""
                "[\n"
                "  {\nbase_1: &base_1 {\na: 10,b: 10}},\n"
                "  {\nbase_2: &base_2 {\nb: 20}},\n"
                "  {\nk1: {\n<<: *base_1,<<: *base_2}},\n"
                "  {\nk2: {\n<<: *base_2,<<: *base_1}},\n"
                "  {\nk3: {\na: 100,<<: *base_1,<<: *base_2}},\n"
                "  {\nk4: {\n<<: *base_1,<<: *base_2,a: 100}},\n"
                "  {\nk5: {\na: 100,<<: *base_2,<<: *base_1}},\n"
                "  {\nk6: {\n<<: *base_2,<<: *base_1,a: 100}}\n"
                "]"
                ""),
        csubstr(""
                "[\n"
                "  {\nbase_1: &base_1 {\na: 10,b: 10}},\n"
                "  {\nbase_2: &base_2 {\nb: 20}},\n"
                "  {\nk1: {\n!!merge <<: [*base_1,*base_2]}},\n"
                "  {\nk2: {\n!!merge <<: [*base_2,*base_1]}},\n"
                "  {\nk3: {\na: 100,!!merge <<: [*base_1,*base_2]}},\n"
                "  {\nk4: {\n!!merge <<: [*base_1,*base_2],a: 100}},\n"
                "  {\nk5: {\na: 100,!!merge <<: [*base_2,*base_1]}},\n"
                "  {\nk6: {\n!!merge <<: [*base_2,*base_1],a: 100}}\n"
                "]"
                ""),
        csubstr(""
                "[\n"
                "  {\nbase_1: &base_1 {\na: 10,b: 10}},\n"
                "  {\nbase_2: &base_2 {\nb: 20}},\n"
                "  {\nk1: {\n!!merge <<: *base_1,!!merge <<: *base_2}},\n"
                "  {\nk2: {\n!!merge <<: *base_2,!!merge <<: *base_1}},\n"
                "  {\nk3: {\na: 100,!!merge <<: *base_1,!!merge <<: *base_2}},\n"
                "  {\nk4: {\n!!merge <<: *base_1,!!merge <<: *base_2,a: 100}},\n"
                "  {\nk5: {\na: 100,!!merge <<: *base_2,!!merge <<: *base_1}},\n"
                "  {\nk6: {\n!!merge <<: *base_2,!!merge <<: *base_1,a: 100}}\n"
                "]"
                ""),
    };
    size_t count = 0;
    for(csubstr yaml : cases)
    {
        RYML_TRACE_FMT("case #{}", count++);
        TreeAndInts ti(to_csubstr(yaml));
        test_resolve_(ti);
        if(testing::Test::HasFailure()) break;
        test_emit_yaml_(ti,
                        ""
                        "[\n"
                        "  {\n    base_1: {\n      a: 10,\n      b: 10\n    }\n  },\n"
                        "  {\n    base_2: {\n      b: 20\n    }\n  },\n"
                        "  {\n    k1: {\n      a: 10,\n      b: 10\n    }\n  },\n"
                        "  {\n    k2: {\n      b: 20,\n      a: 10\n    }\n  },\n"
                        "  {\n    k3: {\n      a: 100,\n      b: 10\n    }\n  },\n"
                        "  {\n    k4: {\n      a: 100,\n      b: 10\n    }\n  },\n"
                        "  {\n    k5: {\n      a: 100,\n      b: 20\n    }\n  },\n"
                        "  {\n    k6: {\n      b: 20,\n      a: 100\n    }\n  }\n"
                        "]\n"
                        "");
        if(testing::Test::HasFailure()) break;
    }
}


TEST(anchors, issue_484_1)
{
    std::string yaml = ""
        "base_1: &base_1\n  a: a1\n"
        "base_2: &base_2\n  b: b2\n"
        "k1:\n  <<: *base_1\n  <<: *base_2\n"
        "k2:\n  <<: *base_2\n  <<: *base_1\n"
        "k3:\n  a: ak3\n  <<: *base_1\n  <<: *base_2\n"
        "k4:\n  <<: *base_1\n  <<: *base_2\n  a: ak4\n"
        "";
    test_resolve_with_options0(yaml,
                               "base_1:\n  a: a1\n"
                               "base_2:\n  b: b2\n"
                               "k1:\n  a: a1\n  b: b2\n"
                               "k2:\n  b: b2\n  a: a1\n"
                               "k3:\n  a: ak3\n  b: b2\n"
                               "k4:\n  a: ak4\n  b: b2\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig,
                               "base_1:\n  a: a1\n"
                               "base_2:\n  b: b2\n"
                               "k1:\n  a: a1\n  b: b2\n"
                               "k2:\n  b: b2\n  a: a1\n"
                               "k3:\n  a: ak3\n  b: b2\n"
                               "k4:\n  a: ak4\n  b: b2\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg,
                               "base_1:\n  a: a1\n"
                               "base_2:\n  b: b2\n"
                               "k1:\n  a: a1\n  b: b2\n"
                               "k2:\n  b: b2\n  a: a1\n"
                               "k3:\n  a: a1\n  b: b2\n"
                               "k4:\n  a: a1\n  b: b2\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both, opts_pri_none,
                               "base_1:\n  a: a1\n"
                               "base_2:\n  b: b2\n"
                               "k1:\n  a: a1\n  b: b2\n"
                               "k2:\n  b: b2\n  a: a1\n"
                               "k3:\n  a: ak3\n  b: b2\n"
                               "k4:\n  a: a1\n  b: b2\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig_last,
                               "base_1:\n  a: a1\n"
                               "base_2:\n  b: b2\n"
                               "k1:\n  a: a1\n  b: b2\n"
                               "k2:\n  b: b2\n  a: a1\n"
                               "k3:\n  a: ak3\n  b: b2\n"
                               "k4:\n  a: ak4\n  b: b2\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg_last,
                               "base_1:\n  a: a1\n"
                               "base_2:\n  b: b2\n"
                               "k1:\n  a: a1\n  b: b2\n"
                               "k2:\n  b: b2\n  a: a1\n"
                               "k3:\n  a: a1\n  b: b2\n"
                               "k4:\n  a: a1\n  b: b2\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both_last, opts_pri_none_last,
                               "base_1:\n  a: a1\n"
                               "base_2:\n  b: b2\n"
                               "k1:\n  a: a1\n  b: b2\n"
                               "k2:\n  b: b2\n  a: a1\n"
                               "k3:\n  a: a1\n  b: b2\n"
                               "k4:\n  a: ak4\n  b: b2\n"
                               "");
}

TEST(anchors, issue_484_1_tags)
{
    std::string yaml = ""
        "base_1: &base_1\n  !ta1 a: !tva1 a1\n"
        "base_2: &base_2\n  !tb2 b: !tvb2 b2\n"
        "k1:\n  <<: *base_1\n  <<: *base_2\n"
        "k2:\n  <<: *base_2\n  <<: *base_1\n"
        "k3:\n  !tak3 a: !tvak3 ak3\n  <<: *base_1\n  <<: *base_2\n"
        "k4:\n  <<: *base_1\n  <<: *base_2\n  !tak4 a: !tvak4 ak4\n"
        "";
    test_resolve_with_options0(yaml,
                               "base_1:\n  !ta1 a: !tva1 a1\n"
                               "base_2:\n  !tb2 b: !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !tak3 a: !tvak3 ak3\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !tak4 a: !tvak4 ak4\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig,
                               "base_1:\n  !ta1 a: !tva1 a1\n"
                               "base_2:\n  !tb2 b: !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !tak3 a: !tvak3 ak3\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !tak4 a: !tvak4 ak4\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg,
                               "base_1:\n  !ta1 a: !tva1 a1\n"
                               "base_2:\n  !tb2 b: !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both, opts_pri_none,
                               "base_1:\n  !ta1 a: !tva1 a1\n"
                               "base_2:\n  !tb2 b: !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !tak3 a: !tvak3 ak3\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig_last,
                               "base_1:\n  !ta1 a: !tva1 a1\n"
                               "base_2:\n  !tb2 b: !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !tak3 a: !tvak3 ak3\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !tak4 a: !tvak4 ak4\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg_last,
                               "base_1:\n  !ta1 a: !tva1 a1\n"
                               "base_2:\n  !tb2 b: !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both_last, opts_pri_none_last,
                               "base_1:\n  !ta1 a: !tva1 a1\n"
                               "base_2:\n  !tb2 b: !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !tak4 a: !tvak4 ak4\n  !tb2 b: !tvb2 b2\n"
                               "");
}

TEST(anchors, issue_484_1_anchors_tags_clearanch)
{
    std::string yaml = ""
        "base_1: &base_1\n  &aa1 !ta1 a: &ava1 !tva1 a1\n"
        "base_2: &base_2\n  !tb2 &ab2 b: !tvb2 &avb2 b2\n"
        "k1:\n  <<: *base_1\n  <<: *base_2\n"
        "k2:\n  <<: *base_2\n  <<: *base_1\n"
        "k3:\n  &aak3 !tak3 a: &avak3 !tvak3 ak3\n  <<: *base_1\n  <<: *base_2\n"
        "k4:\n  <<: *base_1\n  <<: *base_2\n  !tak4 &aak4 a: !tvak4 &avak4 ak4\n"
        "";
    test_resolve_with_options0(yaml,
                               "base_1:\n  !ta1 a: !tva1 a1\n"
                               "base_2:\n  !tb2 b: !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !tak3 a: !tvak3 ak3\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !tak4 a: !tvak4 ak4\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig,
                               "base_1:\n  !ta1 a: !tva1 a1\n"
                               "base_2:\n  !tb2 b: !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !tak3 a: !tvak3 ak3\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !tak4 a: !tvak4 ak4\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg,
                               "base_1:\n  !ta1 a: !tva1 a1\n"
                               "base_2:\n  !tb2 b: !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both, opts_pri_none,
                               "base_1:\n  !ta1 a: !tva1 a1\n"
                               "base_2:\n  !tb2 b: !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !tak3 a: !tvak3 ak3\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig_last,
                               "base_1:\n  !ta1 a: !tva1 a1\n"
                               "base_2:\n  !tb2 b: !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !tak3 a: !tvak3 ak3\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !tak4 a: !tvak4 ak4\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg_last,
                               "base_1:\n  !ta1 a: !tva1 a1\n"
                               "base_2:\n  !tb2 b: !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both_last, opts_pri_none_last,
                               "base_1:\n  !ta1 a: !tva1 a1\n"
                               "base_2:\n  !tb2 b: !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !tak4 a: !tvak4 ak4\n  !tb2 b: !tvb2 b2\n"
                               "");
}

TEST(anchors, issue_484_1_anchors_tags_clearanch_nested)
{
    std::string yaml = ""
        "base_1: &base_1\n  &aa1 !ta1 a: [&ava11 !tva11 a11,&ava12 !tva12 a12]\n"
        "base_2: &base_2\n  !tb2 &ab2 b: [!tvb21 &avb21 b21,!tvb22 &avb22 b22]\n"
        "k1:\n  <<: *base_1\n  <<: *base_2\n"
        "k2:\n  <<: *base_2\n  <<: *base_1\n"
        "k3:\n  &aak3 !tak3 a: [&avak31 !tvak31 ak31,&avak32 !tvak32 ak32]\n  <<: *base_1\n  <<: *base_2\n"
        "k4:\n  <<: *base_1\n  <<: *base_2\n  !tak4 &aak4 a: [!tvak41 &avak41 ak41,!tvak42 &avak42 ak42]\n"
        "";
    test_resolve_with_options0(yaml,
                               "base_1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "base_2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "k3:\n  !tak3 a: [!tvak31 ak31,!tvak32 ak32]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k4:\n  !tak4 a: [!tvak41 ak41,!tvak42 ak42]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig,
                               "base_1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "base_2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "k3:\n  !tak3 a: [!tvak31 ak31,!tvak32 ak32]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k4:\n  !tak4 a: [!tvak41 ak41,!tvak42 ak42]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg,
                               "base_1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "base_2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "k3:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k4:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both, opts_pri_none,
                               "base_1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "base_2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "k3:\n  !tak3 a: [!tvak31 ak31,!tvak32 ak32]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k4:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig_last,
                               "base_1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "base_2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "k3:\n  !tak3 a: [!tvak31 ak31,!tvak32 ak32]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k4:\n  !tak4 a: [!tvak41 ak41,!tvak42 ak42]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg_last,
                               "base_1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "base_2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "k3:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k4:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both_last, opts_pri_none_last,
                               "base_1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "base_2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "k3:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k4:\n  !tak4 a: [!tvak41 ak41,!tvak42 ak42]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "");
}

TEST(anchors, issue_484_1_anchors)
{
    std::string yaml = ""
        "base_1: &base_1\n  &aa1 a: &ava1 a1\n"
        "base_2: &base_2\n  &ab2 b: &avb2 b2\n"
        "k1:\n  <<: *base_1\n  <<: *base_2\n"
        "k2:\n  <<: *base_2\n  <<: *base_1\n"
        "k3:\n  &aak3 a: &avak3 ak3\n  <<: *base_1\n  <<: *base_2\n"
        "k4:\n  <<: *base_1\n  <<: *base_2\n  &aak4 a: &avak4 ak4\n"
        "";
    test_resolve_with_options_(yaml, ResolveOptions{}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 a: &ava1 a1\n"
                               "base_2: &base_2\n  &ab2 b: &avb2 b2\n"
                               "k1:\n  a: a1\n  b: b2\n"
                               "k2:\n  b: b2\n  a: a1\n"
                               "k3:\n  &aak3 a: &avak3 ak3\n  b: b2\n"
                               "k4:\n  &aak4 a: &avak4 ak4\n  b: b2\n"
                               "");
    test_resolve_with_options_(yaml, ResolveOptions{opts_pri_orig}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 a: &ava1 a1\n"
                               "base_2: &base_2\n  &ab2 b: &avb2 b2\n"
                               "k1:\n  a: a1\n  b: b2\n"
                               "k2:\n  b: b2\n  a: a1\n"
                               "k3:\n  &aak3 a: &avak3 ak3\n  b: b2\n"
                               "k4:\n  &aak4 a: &avak4 ak4\n  b: b2\n"
                               "");
    test_resolve_with_options_(yaml, ResolveOptions{opts_pri_merg}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 a: &ava1 a1\n"
                               "base_2: &base_2\n  &ab2 b: &avb2 b2\n"
                               "k1:\n  a: a1\n  b: b2\n"
                               "k2:\n  b: b2\n  a: a1\n"
                               "k3:\n  a: a1\n  b: b2\n"
                               "k4:\n  a: a1\n  b: b2\n"
                               "");
    test_resolve_with_options2(yaml,
                               ResolveOptions{opts_pri_both}.clear_anchors(false),
                               ResolveOptions{opts_pri_none}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 a: &ava1 a1\n"
                               "base_2: &base_2\n  &ab2 b: &avb2 b2\n"
                               "k1:\n  a: a1\n  b: b2\n"
                               "k2:\n  b: b2\n  a: a1\n"
                               "k3:\n  &aak3 a: &avak3 ak3\n  b: b2\n"
                               "k4:\n  a: a1\n  b: b2\n"
                               "");
    test_resolve_with_options_(yaml, ResolveOptions{opts_pri_orig_last}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 a: &ava1 a1\n"
                               "base_2: &base_2\n  &ab2 b: &avb2 b2\n"
                               "k1:\n  a: a1\n  b: b2\n"
                               "k2:\n  b: b2\n  a: a1\n"
                               "k3:\n  &aak3 a: &avak3 ak3\n  b: b2\n"
                               "k4:\n  &aak4 a: &avak4 ak4\n  b: b2\n"
                               "");
    test_resolve_with_options_(yaml, ResolveOptions{opts_pri_merg_last}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 a: &ava1 a1\n"
                               "base_2: &base_2\n  &ab2 b: &avb2 b2\n"
                               "k1:\n  a: a1\n  b: b2\n"
                               "k2:\n  b: b2\n  a: a1\n"
                               "k3:\n  a: a1\n  b: b2\n"
                               "k4:\n  a: a1\n  b: b2\n"
                               "");
    test_resolve_with_options2(yaml,
                               ResolveOptions{opts_pri_both_last}.clear_anchors(false),
                               ResolveOptions{opts_pri_none_last}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 a: &ava1 a1\n"
                               "base_2: &base_2\n  &ab2 b: &avb2 b2\n"
                               "k1:\n  a: a1\n  b: b2\n"
                               "k2:\n  b: b2\n  a: a1\n"
                               "k3:\n  a: a1\n  b: b2\n"
                               "k4:\n  &aak4 a: &avak4 ak4\n  b: b2\n"
                               "");
}

TEST(anchors, issue_484_1_anchors_nested)
{
    std::string yaml = ""
        "base_1: &base_1\n  &aa1 a: [&ava11 a11,&ava12 a12]\n"
        "base_2: &base_2\n  &ab2 b: [&avb21 b21,&avb22 b22]\n"
        "k1:\n  <<: *base_1\n  <<: *base_2\n"
        "k2:\n  <<: *base_2\n  <<: *base_1\n"
        "k3:\n  &aak3 a: [&avak31 ak31,&avak32 ak32]\n  <<: *base_1\n  <<: *base_2\n"
        "k4:\n  <<: *base_1\n  <<: *base_2\n  &aak4 a: [&avak41 ak41,&avak42 ak42]\n"
        "";
    test_resolve_with_options_(yaml, ResolveOptions{}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 a: [&ava11 a11,&ava12 a12]\n"
                               "base_2: &base_2\n  &ab2 b: [&avb21 b21,&avb22 b22]\n"
                               "k1:\n  a: [a11,a12]\n  b: [b21,b22]\n"
                               "k2:\n  b: [b21,b22]\n  a: [a11,a12]\n"
                               "k3:\n  &aak3 a: [&avak31 ak31,&avak32 ak32]\n  b: [b21,b22]\n"
                               "k4:\n  &aak4 a: [&avak41 ak41,&avak42 ak42]\n  b: [b21,b22]\n"
                               "");
    test_resolve_with_options_(yaml, ResolveOptions{opts_pri_orig}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 a: [&ava11 a11,&ava12 a12]\n"
                               "base_2: &base_2\n  &ab2 b: [&avb21 b21,&avb22 b22]\n"
                               "k1:\n  a: [a11,a12]\n  b: [b21,b22]\n"
                               "k2:\n  b: [b21,b22]\n  a: [a11,a12]\n"
                               "k3:\n  &aak3 a: [&avak31 ak31,&avak32 ak32]\n  b: [b21,b22]\n"
                               "k4:\n  &aak4 a: [&avak41 ak41,&avak42 ak42]\n  b: [b21,b22]\n"
                               "");
    test_resolve_with_options_(yaml, ResolveOptions{opts_pri_merg}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 a: [&ava11 a11,&ava12 a12]\n"
                               "base_2: &base_2\n  &ab2 b: [&avb21 b21,&avb22 b22]\n"
                               "k1:\n  a: [a11,a12]\n  b: [b21,b22]\n"
                               "k2:\n  b: [b21,b22]\n  a: [a11,a12]\n"
                               "k3:\n  a: [a11,a12]\n  b: [b21,b22]\n"
                               "k4:\n  a: [a11,a12]\n  b: [b21,b22]\n"
                               "");
    test_resolve_with_options2(yaml,
                               ResolveOptions{opts_pri_both}.clear_anchors(false),
                               ResolveOptions{opts_pri_none}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 a: [&ava11 a11,&ava12 a12]\n"
                               "base_2: &base_2\n  &ab2 b: [&avb21 b21,&avb22 b22]\n"
                               "k1:\n  a: [a11,a12]\n  b: [b21,b22]\n"
                               "k2:\n  b: [b21,b22]\n  a: [a11,a12]\n"
                               "k3:\n  &aak3 a: [&avak31 ak31,&avak32 ak32]\n  b: [b21,b22]\n"
                               "k4:\n  a: [a11,a12]\n  b: [b21,b22]\n"
                               "");
    test_resolve_with_options_(yaml, ResolveOptions{opts_pri_orig_last}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 a: [&ava11 a11,&ava12 a12]\n"
                               "base_2: &base_2\n  &ab2 b: [&avb21 b21,&avb22 b22]\n"
                               "k1:\n  a: [a11,a12]\n  b: [b21,b22]\n"
                               "k2:\n  b: [b21,b22]\n  a: [a11,a12]\n"
                               "k3:\n  &aak3 a: [&avak31 ak31,&avak32 ak32]\n  b: [b21,b22]\n"
                               "k4:\n  &aak4 a: [&avak41 ak41,&avak42 ak42]\n  b: [b21,b22]\n"
                               "");
    test_resolve_with_options_(yaml, ResolveOptions{opts_pri_merg_last}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 a: [&ava11 a11,&ava12 a12]\n"
                               "base_2: &base_2\n  &ab2 b: [&avb21 b21,&avb22 b22]\n"
                               "k1:\n  a: [a11,a12]\n  b: [b21,b22]\n"
                               "k2:\n  b: [b21,b22]\n  a: [a11,a12]\n"
                               "k3:\n  a: [a11,a12]\n  b: [b21,b22]\n"
                               "k4:\n  a: [a11,a12]\n  b: [b21,b22]\n"
                               "");
    test_resolve_with_options2(yaml,
                               ResolveOptions{opts_pri_both_last}.clear_anchors(false),
                               ResolveOptions{opts_pri_none_last}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 a: [&ava11 a11,&ava12 a12]\n"
                               "base_2: &base_2\n  &ab2 b: [&avb21 b21,&avb22 b22]\n"
                               "k1:\n  a: [a11,a12]\n  b: [b21,b22]\n"
                               "k2:\n  b: [b21,b22]\n  a: [a11,a12]\n"
                               "k3:\n  a: [a11,a12]\n  b: [b21,b22]\n"
                               "k4:\n  &aak4 a: [&avak41 ak41,&avak42 ak42]\n  b: [b21,b22]\n"
                               "");
}

TEST(anchors, issue_484_1_anchors_tags)
{
    std::string yaml = ""
        "base_1: &base_1\n  &aa1 !ta1 a: &ava1 !tva1 a1\n"
        "base_2: &base_2\n  !tb2 &ab2 b: !tvb2 &avb2 b2\n"
        "k1:\n  <<: *base_1\n  <<: *base_2\n"
        "k2:\n  <<: *base_2\n  <<: *base_1\n"
        "k3:\n  &aak3 !tak3 a: &avak3 !tvak3 ak3\n  <<: *base_1\n  <<: *base_2\n"
        "k4:\n  <<: *base_1\n  <<: *base_2\n  !tak4 &aak4 a: !tvak4 &avak4 ak4\n"
        "";
    test_resolve_with_options_(yaml, ResolveOptions{}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 !ta1 a: &ava1 !tva1 a1\n"
                               "base_2: &base_2\n  &ab2 !tb2 b: &avb2 !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  &aak3 !tak3 a: &avak3 !tvak3 ak3\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  &aak4 !tak4 a: &avak4 !tvak4 ak4\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options_(yaml, ResolveOptions{opts_pri_orig}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 !ta1 a: &ava1 !tva1 a1\n"
                               "base_2: &base_2\n  &ab2 !tb2 b: &avb2 !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  &aak3 !tak3 a: &avak3 !tvak3 ak3\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  &aak4 !tak4 a: &avak4 !tvak4 ak4\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options_(yaml, ResolveOptions{opts_pri_merg}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 !ta1 a: &ava1 !tva1 a1\n"
                               "base_2: &base_2\n  &ab2 !tb2 b: &avb2 !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options2(yaml,
                               ResolveOptions{opts_pri_both}.clear_anchors(false),
                               ResolveOptions{opts_pri_none}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 !ta1 a: &ava1 !tva1 a1\n"
                               "base_2: &base_2\n  &ab2 !tb2 b: &avb2 !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  &aak3 !tak3 a: &avak3 !tvak3 ak3\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options_(yaml, ResolveOptions{opts_pri_orig_last}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 !ta1 a: &ava1 !tva1 a1\n"
                               "base_2: &base_2\n  &ab2 !tb2 b: &avb2 !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  &aak3 !tak3 a: &avak3 !tvak3 ak3\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  &aak4 !tak4 a: &avak4 !tvak4 ak4\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options_(yaml, ResolveOptions{opts_pri_merg_last}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 !ta1 a: &ava1 !tva1 a1\n"
                               "base_2: &base_2\n  &ab2 !tb2 b: &avb2 !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "");
    test_resolve_with_options2(yaml,
                               ResolveOptions{opts_pri_both_last}.clear_anchors(false),
                               ResolveOptions{opts_pri_none_last}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 !ta1 a: &ava1 !tva1 a1\n"
                               "base_2: &base_2\n  &ab2 !tb2 b: &avb2 !tvb2 b2\n"
                               "k1:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k2:\n  !tb2 b: !tvb2 b2\n  !ta1 a: !tva1 a1\n"
                               "k3:\n  !ta1 a: !tva1 a1\n  !tb2 b: !tvb2 b2\n"
                               "k4:\n  &aak4 !tak4 a: &avak4 !tvak4 ak4\n  !tb2 b: !tvb2 b2\n"
                               "");
}

TEST(anchors, issue_484_1_anchors_tags_nested)
{
    std::string yaml = ""
        "base_1: &base_1\n  &aa1 !ta1 a: [&ava11 !tva11 a11,&ava12 !tva12 a12]\n"
        "base_2: &base_2\n  !tb2 &ab2 b: [!tvb21 &avb21 b21,!tvb22 &avb22 b22]\n"
        "k1:\n  <<: *base_1\n  <<: *base_2\n"
        "k2:\n  <<: *base_2\n  <<: *base_1\n"
        "k3:\n  &aak3 !tak3 a: [&avak31 !tvak31 ak31,&avak32 !tvak32 ak32]\n  <<: *base_1\n  <<: *base_2\n"
        "k4:\n  <<: *base_1\n  <<: *base_2\n  !tak4 &aak4 a: [!tvak41 &avak41 ak41,!tvak42 &avak42 ak42]\n"
        "";
    test_resolve_with_options_(yaml, ResolveOptions{}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 !ta1 a: [&ava11 !tva11 a11,&ava12 !tva12 a12]\n"
                               "base_2: &base_2\n  &ab2 !tb2 b: [&avb21 !tvb21 b21,&avb22 !tvb22 b22]\n"
                               "k1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "k3:\n  &aak3 !tak3 a: [&avak31 !tvak31 ak31,&avak32 !tvak32 ak32]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k4:\n  &aak4 !tak4 a: [&avak41 !tvak41 ak41,&avak42 !tvak42 ak42]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "");
    test_resolve_with_options_(yaml, ResolveOptions{opts_pri_orig}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 !ta1 a: [&ava11 !tva11 a11,&ava12 !tva12 a12]\n"
                               "base_2: &base_2\n  &ab2 !tb2 b: [&avb21 !tvb21 b21,&avb22 !tvb22 b22]\n"
                               "k1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "k3:\n  &aak3 !tak3 a: [&avak31 !tvak31 ak31,&avak32 !tvak32 ak32]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k4:\n  &aak4 !tak4 a: [&avak41 !tvak41 ak41,&avak42 !tvak42 ak42]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "");
    test_resolve_with_options_(yaml, ResolveOptions{opts_pri_merg}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 !ta1 a: [&ava11 !tva11 a11,&ava12 !tva12 a12]\n"
                               "base_2: &base_2\n  &ab2 !tb2 b: [&avb21 !tvb21 b21,&avb22 !tvb22 b22]\n"
                               "k1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "k3:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k4:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "");
    test_resolve_with_options2(yaml,
                               ResolveOptions{opts_pri_both}.clear_anchors(false),
                               ResolveOptions{opts_pri_none}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 !ta1 a: [&ava11 !tva11 a11,&ava12 !tva12 a12]\n"
                               "base_2: &base_2\n  &ab2 !tb2 b: [&avb21 !tvb21 b21,&avb22 !tvb22 b22]\n"
                               "k1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "k3:\n  &aak3 !tak3 a: [&avak31 !tvak31 ak31,&avak32 !tvak32 ak32]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k4:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "");
    test_resolve_with_options_(yaml, ResolveOptions{opts_pri_orig_last}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 !ta1 a: [&ava11 !tva11 a11,&ava12 !tva12 a12]\n"
                               "base_2: &base_2\n  &ab2 !tb2 b: [&avb21 !tvb21 b21,&avb22 !tvb22 b22]\n"
                               "k1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "k3:\n  &aak3 !tak3 a: [&avak31 !tvak31 ak31,&avak32 !tvak32 ak32]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k4:\n  &aak4 !tak4 a: [&avak41 !tvak41 ak41,&avak42 !tvak42 ak42]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "");
    test_resolve_with_options_(yaml, ResolveOptions{opts_pri_merg_last}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 !ta1 a: [&ava11 !tva11 a11,&ava12 !tva12 a12]\n"
                               "base_2: &base_2\n  &ab2 !tb2 b: [&avb21 !tvb21 b21,&avb22 !tvb22 b22]\n"
                               "k1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "k3:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k4:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "");
    test_resolve_with_options2(yaml,
                               ResolveOptions{opts_pri_both_last}.clear_anchors(false),
                               ResolveOptions{opts_pri_none_last}.clear_anchors(false),
                               "base_1: &base_1\n  &aa1 !ta1 a: [&ava11 !tva11 a11,&ava12 !tva12 a12]\n"
                               "base_2: &base_2\n  &ab2 !tb2 b: [&avb21 !tvb21 b21,&avb22 !tvb22 b22]\n"
                               "k1:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k2:\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n  !ta1 a: [!tva11 a11,!tva12 a12]\n"
                               "k3:\n  !ta1 a: [!tva11 a11,!tva12 a12]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "k4:\n  &aak4 !tak4 a: [&avak41 !tvak41 ak41,&avak42 !tvak42 ak42]\n  !tb2 b: [!tvb21 b21,!tvb22 b22]\n"
                               "");
}

TEST(anchors, issue_484_1_flow_sl)
{
    std::string yaml = ""
        "[\n"
        "  {base_1: &base_1 {a: a1}},\n"
        "  {base_2: &base_2 {b: b2}},\n"
        "  {k1: {<<: *base_1,<<: *base_2}},\n"
        "  {k2: {<<: *base_2,<<: *base_1}},\n"
        "  {k3: {a: ak3,<<: *base_1,<<: *base_2}},\n"
        "  {k4: {<<: *base_1,<<: *base_2,a: ak4}}\n"
        "]\n"
        "";
    test_resolve_with_options0(yaml,
                               "[\n"
                               "  {base_1: {a: a1}},\n"
                               "  {base_2: {b: b2}},\n"
                               "  {k1: {a: a1,b: b2}},\n"
                               "  {k2: {b: b2,a: a1}},\n"
                               "  {k3: {a: ak3,b: b2}},\n"
                               "  {k4: {a: ak4,b: b2}}\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig,
                               "[\n"
                               "  {base_1: {a: a1}},\n"
                               "  {base_2: {b: b2}},\n"
                               "  {k1: {a: a1,b: b2}},\n"
                               "  {k2: {b: b2,a: a1}},\n"
                               "  {k3: {a: ak3,b: b2}},\n"
                               "  {k4: {a: ak4,b: b2}}\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg,
                               "[\n"
                               "  {base_1: {a: a1}},\n"
                               "  {base_2: {b: b2}},\n"
                               "  {k1: {a: a1,b: b2}},\n"
                               "  {k2: {b: b2,a: a1}},\n"
                               "  {k3: {a: a1,b: b2}},\n"
                               "  {k4: {a: a1,b: b2}}\n"
                               "]\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both, opts_pri_none,
                               "[\n"
                               "  {base_1: {a: a1}},\n"
                               "  {base_2: {b: b2}},\n"
                               "  {k1: {a: a1,b: b2}},\n"
                               "  {k2: {b: b2,a: a1}},\n"
                               "  {k3: {a: ak3,b: b2}},\n"
                               "  {k4: {a: a1,b: b2}}\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig_last,
                               "[\n"
                               "  {base_1: {a: a1}},\n"
                               "  {base_2: {b: b2}},\n"
                               "  {k1: {a: a1,b: b2}},\n"
                               "  {k2: {b: b2,a: a1}},\n"
                               "  {k3: {a: ak3,b: b2}},\n"
                               "  {k4: {a: ak4,b: b2}}\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg_last,
                               "[\n"
                               "  {base_1: {a: a1}},\n"
                               "  {base_2: {b: b2}},\n"
                               "  {k1: {a: a1,b: b2}},\n"
                               "  {k2: {b: b2,a: a1}},\n"
                               "  {k3: {a: a1,b: b2}},\n"
                               "  {k4: {a: a1,b: b2}}\n"
                               "]\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both_last, opts_pri_none_last,
                               "[\n"
                               "  {base_1: {a: a1}},\n"
                               "  {base_2: {b: b2}},\n"
                               "  {k1: {a: a1,b: b2}},\n"
                               "  {k2: {b: b2,a: a1}},\n"
                               "  {k3: {a: a1,b: b2}},\n"
                               "  {k4: {a: ak4,b: b2}}\n"
                               "]\n"
                               "");
}

TEST(anchors, issue_484_1_flow_ml)
{
    std::string yaml = ""
        "[\n"
        "  {\nbase_1: &base_1 {\na: a1}},\n"
        "  {\nbase_2: &base_2 {\nb: b2}},\n"
        "  {\nk1: {\n<<: *base_1,<<: *base_2}},\n"
        "  {\nk2: {\n<<: *base_2,<<: *base_1}},\n"
        "  {\nk3: {\na: ak3,<<: *base_1,<<: *base_2}},\n"
        "  {\nk4: {\n<<: *base_1,<<: *base_2,a: ak4}}\n"
        "]\n"
        "";
    test_resolve_with_options0(yaml,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1\n    }\n  },\n"
                               "  {\n    base_2: {\n      b: b2\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a1,\n      b: b2\n    }\n  },\n"
                               "  {\n    k2: {\n      b: b2,\n      a: a1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: ak3,\n      b: b2\n    }\n  },\n"
                               "  {\n    k4: {\n      a: ak4,\n      b: b2\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1\n    }\n  },\n"
                               "  {\n    base_2: {\n      b: b2\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a1,\n      b: b2\n    }\n  },\n"
                               "  {\n    k2: {\n      b: b2,\n      a: a1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: ak3,\n      b: b2\n    }\n  },\n"
                               "  {\n    k4: {\n      a: ak4,\n      b: b2\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1\n    }\n  },\n"
                               "  {\n    base_2: {\n      b: b2\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a1,\n      b: b2\n    }\n  },\n"
                               "  {\n    k2: {\n      b: b2,\n      a: a1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: a1,\n      b: b2\n    }\n  },\n"
                               "  {\n    k4: {\n      a: a1,\n      b: b2\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both, opts_pri_none,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1\n    }\n  },\n"
                               "  {\n    base_2: {\n      b: b2\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a1,\n      b: b2\n    }\n  },\n"
                               "  {\n    k2: {\n      b: b2,\n      a: a1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: ak3,\n      b: b2\n    }\n  },\n"
                               "  {\n    k4: {\n      a: a1,\n      b: b2\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig_last,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1\n    }\n  },\n"
                               "  {\n    base_2: {\n      b: b2\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a1,\n      b: b2\n    }\n  },\n"
                               "  {\n    k2: {\n      b: b2,\n      a: a1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: ak3,\n      b: b2\n    }\n  },\n"
                               "  {\n    k4: {\n      a: ak4,\n      b: b2\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg_last,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1\n    }\n  },\n"
                               "  {\n    base_2: {\n      b: b2\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a1,\n      b: b2\n    }\n  },\n"
                               "  {\n    k2: {\n      b: b2,\n      a: a1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: a1,\n      b: b2\n    }\n  },\n"
                               "  {\n    k4: {\n      a: a1,\n      b: b2\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both_last, opts_pri_none_last,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1\n    }\n  },\n"
                               "  {\n    base_2: {\n      b: b2\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a1,\n      b: b2\n    }\n  },\n"
                               "  {\n    k2: {\n      b: b2,\n      a: a1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: a1,\n      b: b2\n    }\n  },\n"
                               "  {\n    k4: {\n      a: ak4,\n      b: b2\n    }\n  }\n"
                               "]\n"
                               "");
}

TEST(anchors, issue_484_2)
{
    std::string yaml = ""
        "base_1: &base_1\n  a: a1\n  b: b1\n"
        "base_2: &base_2\n  a: a2\n"
        "k1:\n  <<: *base_1\n  <<: *base_2\n"
        "k2:\n  <<: *base_2\n  <<: *base_1\n"
        "k3:\n  a: ak3\n  <<: *base_1\n  <<: *base_2\n"
        "k4:\n  <<: *base_1\n  <<: *base_2\n  a: ak4\n"
        "";
    test_resolve_with_options0(yaml,
                               "base_1:\n  a: a1\n  b: b1\n"
                               "base_2:\n  a: a2\n"
                               "k1:\n  a: a1\n  b: b1\n"
                               "k2:\n  a: a2\n  b: b1\n"
                               "k3:\n  a: ak3\n  b: b1\n"
                               "k4:\n  a: ak4\n  b: b1\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig,
                               "base_1:\n  a: a1\n  b: b1\n"
                               "base_2:\n  a: a2\n"
                               "k1:\n  a: a1\n  b: b1\n"
                               "k2:\n  a: a2\n  b: b1\n"
                               "k3:\n  a: ak3\n  b: b1\n"
                               "k4:\n  a: ak4\n  b: b1\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg,
                               "base_1:\n  a: a1\n  b: b1\n"
                               "base_2:\n  a: a2\n"
                               "k1:\n  a: a1\n  b: b1\n"
                               "k2:\n  a: a2\n  b: b1\n"
                               "k3:\n  a: a1\n  b: b1\n"
                               "k4:\n  a: a1\n  b: b1\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both, opts_pri_none,
                               "base_1:\n  a: a1\n  b: b1\n"
                               "base_2:\n  a: a2\n"
                               "k1:\n  a: a1\n  b: b1\n"
                               "k2:\n  a: a2\n  b: b1\n"
                               "k3:\n  a: ak3\n  b: b1\n"
                               "k4:\n  a: a1\n  b: b1\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig_last,
                               "base_1:\n  a: a1\n  b: b1\n"
                               "base_2:\n  a: a2\n"
                               "k1:\n  a: a2\n  b: b1\n"
                               "k2:\n  a: a1\n  b: b1\n"
                               "k3:\n  a: ak3\n  b: b1\n"
                               "k4:\n  a: ak4\n  b: b1\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg_last,
                               "base_1:\n  a: a1\n  b: b1\n"
                               "base_2:\n  a: a2\n"
                               "k1:\n  a: a2\n  b: b1\n"
                               "k2:\n  a: a1\n  b: b1\n"
                               "k3:\n  a: a2\n  b: b1\n"
                               "k4:\n  a: a2\n  b: b1\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both_last, opts_pri_none_last,
                               "base_1:\n  a: a1\n  b: b1\n"
                               "base_2:\n  a: a2\n"
                               "k1:\n  a: a2\n  b: b1\n"
                               "k2:\n  a: a1\n  b: b1\n"
                               "k3:\n  a: a2\n  b: b1\n"
                               "k4:\n  a: ak4\n  b: b1\n"
                               "");
}

TEST(anchors, issue_484_2_flow_sl)
{
    std::string yaml = ""
        "[\n"
        "  {base_1: &base_1 {a: a1,b: b1}},\n"
        "  {base_2: &base_2 {a: a2}},\n"
        "  {k1: {<<: *base_1,<<: *base_2}},\n"
        "  {k2: {<<: *base_2,<<: *base_1}},\n"
        "  {k3: {a: ak3,<<: *base_1,<<: *base_2}},\n"
        "  {k4: {<<: *base_1,<<: *base_2,a: ak4}},\n"
        "]\n"
        "";
    test_resolve_with_options0(yaml,
                               "[\n"
                               "  {base_1: {a: a1,b: b1}},\n"
                               "  {base_2: {a: a2}},\n"
                               "  {k1: {a: a1,b: b1}},\n"
                               "  {k2: {a: a2,b: b1}},\n"
                               "  {k3: {a: ak3,b: b1}},\n"
                               "  {k4: {a: ak4,b: b1}}\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig,
                               "[\n"
                               "  {base_1: {a: a1,b: b1}},\n"
                               "  {base_2: {a: a2}},\n"
                               "  {k1: {a: a1,b: b1}},\n"
                               "  {k2: {a: a2,b: b1}},\n"
                               "  {k3: {a: ak3,b: b1}},\n"
                               "  {k4: {a: ak4,b: b1}}\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg,
                               "[\n"
                               "  {base_1: {a: a1,b: b1}},\n"
                               "  {base_2: {a: a2}},\n"
                               "  {k1: {a: a1,b: b1}},\n"
                               "  {k2: {a: a2,b: b1}},\n"
                               "  {k3: {a: a1,b: b1}},\n"
                               "  {k4: {a: a1,b: b1}}\n"
                               "]\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both, opts_pri_none,
                               "[\n"
                               "  {base_1: {a: a1,b: b1}},\n"
                               "  {base_2: {a: a2}},\n"
                               "  {k1: {a: a1,b: b1}},\n"
                               "  {k2: {a: a2,b: b1}},\n"
                               "  {k3: {a: ak3,b: b1}},\n"
                               "  {k4: {a: a1,b: b1}}\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig_last,
                               "[\n"
                               "  {base_1: {a: a1,b: b1}},\n"
                               "  {base_2: {a: a2}},\n"
                               "  {k1: {a: a2,b: b1}},\n"
                               "  {k2: {a: a1,b: b1}},\n"
                               "  {k3: {a: ak3,b: b1}},\n"
                               "  {k4: {a: ak4,b: b1}}\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg_last,
                               "[\n"
                               "  {base_1: {a: a1,b: b1}},\n"
                               "  {base_2: {a: a2}},\n"
                               "  {k1: {a: a2,b: b1}},\n"
                               "  {k2: {a: a1,b: b1}},\n"
                               "  {k3: {a: a2,b: b1}},\n"
                               "  {k4: {a: a2,b: b1}}\n"
                               "]\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both_last, opts_pri_none_last,
                               "[\n"
                               "  {base_1: {a: a1,b: b1}},\n"
                               "  {base_2: {a: a2}},\n"
                               "  {k1: {a: a2,b: b1}},\n"
                               "  {k2: {a: a1,b: b1}},\n"
                               "  {k3: {a: a2,b: b1}},\n"
                               "  {k4: {a: ak4,b: b1}}\n"
                               "]\n"
                               "");
}

TEST(anchors, issue_484_2_flow_ml)
{
    std::string yaml = ""
        "[\n"
        "  {\nbase_1: &base_1 {\na: a1,b: b1}},\n"
        "  {\nbase_2: &base_2 {\na: a2}},\n"
        "  {\nk1: {\n<<: *base_1,<<: *base_2}},\n"
        "  {\nk2: {\n<<: *base_2,<<: *base_1}},\n"
        "  {\nk3: {\na: ak3,<<: *base_1,<<: *base_2}},\n"
        "  {\nk4: {\n<<: *base_1,<<: *base_2,a: ak4}},\n"
        "]\n"
        "";
    test_resolve_with_options0(yaml,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    base_2: {\n      a: a2\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    k2: {\n      a: a2,\n      b: b1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: ak3,\n      b: b1\n    }\n  },\n"
                               "  {\n    k4: {\n      a: ak4,\n      b: b1\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    base_2: {\n      a: a2\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    k2: {\n      a: a2,\n      b: b1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: ak3,\n      b: b1\n    }\n  },\n"
                               "  {\n    k4: {\n      a: ak4,\n      b: b1\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    base_2: {\n      a: a2\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    k2: {\n      a: a2,\n      b: b1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    k4: {\n      a: a1,\n      b: b1\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both, opts_pri_none,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    base_2: {\n      a: a2\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    k2: {\n      a: a2,\n      b: b1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: ak3,\n      b: b1\n    }\n  },\n"
                               "  {\n    k4: {\n      a: a1,\n      b: b1\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig_last,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    base_2: {\n      a: a2\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a2,\n      b: b1\n    }\n  },\n"
                               "  {\n    k2: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: ak3,\n      b: b1\n    }\n  },\n"
                               "  {\n    k4: {\n      a: ak4,\n      b: b1\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg_last,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    base_2: {\n      a: a2\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a2,\n      b: b1\n    }\n  },\n"
                               "  {\n    k2: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: a2,\n      b: b1\n    }\n  },\n"
                               "  {\n    k4: {\n      a: a2,\n      b: b1\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both_last, opts_pri_none_last,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    base_2: {\n      a: a2\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a2,\n      b: b1\n    }\n  },\n"
                               "  {\n    k2: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: a2,\n      b: b1\n    }\n  },\n"
                               "  {\n    k4: {\n      a: ak4,\n      b: b1\n    }\n  }\n"
                               "]\n"
                               "");
}

TEST(anchors, issue_484_3)
{
    std::string yaml = ""
        "base_1: &base_1\n" "  a: a1\n" "  b: b1\n"
        "base_2: &base_2\n" "  a: a2\n"
        "base_3: &base_3\n" "  b: b3\n"
        "k1:\n" "  <<: *base_1\n" "  <<: *base_2\n" "  <<: *base_3\n"
        "k2:\n" "  <<: *base_3\n" "  <<: *base_2\n" "  <<: *base_1\n"
        "k3:\n" "  a: ak3\n" "  <<: *base_1\n" "  <<: *base_2\n" "  <<: *base_3\n"
        "k4:\n" "  <<: *base_1\n" "  a: ak4\n" "  <<: *base_2\n" "  <<: *base_3\n"
        "k5:\n" "  <<: *base_1\n" "  <<: *base_2\n" "  <<: *base_3\n" "  a: ak5\n"
        "";
    test_resolve_with_options0(yaml,
                               "base_1:\n  a: a1\n  b: b1\n"
                               "base_2:\n  a: a2\n"
                               "base_3:\n  b: b3\n"
                               "k1:\n  a: a1\n  b: b1\n"
                               "k2:\n  b: b3\n  a: a2\n"
                               "k3:\n  a: ak3\n  b: b1\n"
                               "k4:\n  a: ak4\n  b: b1\n"
                               "k5:\n  a: ak5\n  b: b1\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig,
                               "base_1:\n  a: a1\n  b: b1\n"
                               "base_2:\n  a: a2\n"
                               "base_3:\n  b: b3\n"
                               "k1:\n  a: a1\n  b: b1\n"
                               "k2:\n  b: b3\n  a: a2\n"
                               "k3:\n  a: ak3\n  b: b1\n"
                               "k4:\n  a: ak4\n  b: b1\n"
                               "k5:\n  a: ak5\n  b: b1\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg,
                               "base_1:\n  a: a1\n  b: b1\n"
                               "base_2:\n  a: a2\n"
                               "base_3:\n  b: b3\n"
                               "k1:\n  a: a1\n  b: b1\n"
                               "k2:\n  b: b3\n  a: a2\n"
                               "k3:\n  a: a1\n  b: b1\n"
                               "k4:\n  a: a1\n  b: b1\n"
                               "k5:\n  a: a1\n  b: b1\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both, opts_pri_none,
                               "base_1:\n  a: a1\n  b: b1\n"
                               "base_2:\n  a: a2\n"
                               "base_3:\n  b: b3\n"
                               "k1:\n  a: a1\n  b: b1\n"
                               "k2:\n  b: b3\n  a: a2\n"
                               "k3:\n  a: ak3\n  b: b1\n"
                               "k4:\n  a: a1\n  b: b1\n"
                               "k5:\n  a: a1\n  b: b1\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig_last,
                               "base_1:\n  a: a1\n  b: b1\n"
                               "base_2:\n  a: a2\n"
                               "base_3:\n  b: b3\n"
                               "k1:\n  a: a2\n  b: b3\n"
                               "k2:\n  b: b1\n  a: a1\n"
                               "k3:\n  a: ak3\n  b: b3\n"
                               "k4:\n  a: ak4\n  b: b3\n"
                               "k5:\n  a: ak5\n  b: b3\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg_last,
                               "base_1:\n  a: a1\n  b: b1\n"
                               "base_2:\n  a: a2\n"
                               "base_3:\n  b: b3\n"
                               "k1:\n  a: a2\n  b: b3\n"
                               "k2:\n  b: b1\n  a: a1\n"
                               "k3:\n  a: a2\n  b: b3\n"
                               "k4:\n  a: a2\n  b: b3\n"
                               "k5:\n  a: a2\n  b: b3\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both_last, opts_pri_none_last,
                               "base_1:\n  a: a1\n  b: b1\n"
                               "base_2:\n  a: a2\n"
                               "base_3:\n  b: b3\n"
                               "k1:\n  a: a2\n  b: b3\n"
                               "k2:\n  b: b1\n  a: a1\n"
                               "k3:\n  a: a2\n  b: b3\n"
                               "k4:\n  a: a2\n  b: b3\n"
                               "k5:\n  a: ak5\n  b: b3\n"
                               "");
}

TEST(anchors, issue_484_3_flow_sl)
{
    std::string yaml = ""
        "[\n"
        "  {base_1: &base_1 {a: a1,b: b1}},\n"
        "  {base_2: &base_2 {a: a2}},\n"
        "  {base_3: &base_3 {b: b3}},\n"
        "  {k1: {<<: *base_1,<<: *base_2,<<: *base_3}},\n"
        "  {k2: {<<: *base_3,<<: *base_2,<<: *base_1}},\n"
        "  {k3: {a: ak3,<<: *base_1,<<: *base_2,<<: *base_3}},\n"
        "  {k4: {<<: *base_1,a: ak4,<<: *base_2,<<: *base_3}},\n"
        "  {k5: {<<: *base_1,<<: *base_2,<<: *base_3,a: ak5}}\n"
        "]\n"
        "";
    test_resolve_with_options0(yaml,
                               "[\n"
                               "  {base_1: {a: a1,b: b1}},\n"
                               "  {base_2: {a: a2}},\n"
                               "  {base_3: {b: b3}},\n"
                               "  {k1: {a: a1,b: b1}},\n"
                               "  {k2: {b: b3,a: a2}},\n"
                               "  {k3: {a: ak3,b: b1}},\n"
                               "  {k4: {a: ak4,b: b1}},\n"
                               "  {k5: {a: ak5,b: b1}}\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig,
                               "[\n"
                               "  {base_1: {a: a1,b: b1}},\n"
                               "  {base_2: {a: a2}},\n"
                               "  {base_3: {b: b3}},\n"
                               "  {k1: {a: a1,b: b1}},\n"
                               "  {k2: {b: b3,a: a2}},\n"
                               "  {k3: {a: ak3,b: b1}},\n"
                               "  {k4: {a: ak4,b: b1}},\n"
                               "  {k5: {a: ak5,b: b1}}\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg,
                               "[\n"
                               "  {base_1: {a: a1,b: b1}},\n"
                               "  {base_2: {a: a2}},\n"
                               "  {base_3: {b: b3}},\n"
                               "  {k1: {a: a1,b: b1}},\n"
                               "  {k2: {b: b3,a: a2}},\n"
                               "  {k3: {a: a1,b: b1}},\n"
                               "  {k4: {a: a1,b: b1}},\n"
                               "  {k5: {a: a1,b: b1}}\n"
                               "]\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both, opts_pri_none,
                               "[\n"
                               "  {base_1: {a: a1,b: b1}},\n"
                               "  {base_2: {a: a2}},\n"
                               "  {base_3: {b: b3}},\n"
                               "  {k1: {a: a1,b: b1}},\n"
                               "  {k2: {b: b3,a: a2}},\n"
                               "  {k3: {a: ak3,b: b1}},\n"
                               "  {k4: {a: a1,b: b1}},\n"
                               "  {k5: {a: a1,b: b1}}\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig_last,
                               "[\n"
                               "  {base_1: {a: a1,b: b1}},\n"
                               "  {base_2: {a: a2}},\n"
                               "  {base_3: {b: b3}},\n"
                               "  {k1: {a: a2,b: b3}},\n"
                               "  {k2: {b: b1,a: a1}},\n"
                               "  {k3: {a: ak3,b: b3}},\n"
                               "  {k4: {a: ak4,b: b3}},\n"
                               "  {k5: {a: ak5,b: b3}}\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg_last,
                               "[\n"
                               "  {base_1: {a: a1,b: b1}},\n"
                               "  {base_2: {a: a2}},\n"
                               "  {base_3: {b: b3}},\n"
                               "  {k1: {a: a2,b: b3}},\n"
                               "  {k2: {b: b1,a: a1}},\n"
                               "  {k3: {a: a2,b: b3}},\n"
                               "  {k4: {a: a2,b: b3}},\n"
                               "  {k5: {a: a2,b: b3}}\n"
                               "]\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both_last, opts_pri_none_last,
                               "[\n"
                               "  {base_1: {a: a1,b: b1}},\n"
                               "  {base_2: {a: a2}},\n"
                               "  {base_3: {b: b3}},\n"
                               "  {k1: {a: a2,b: b3}},\n"
                               "  {k2: {b: b1,a: a1}},\n"
                               "  {k3: {a: a2,b: b3}},\n"
                               "  {k4: {a: a2,b: b3}},\n"
                               "  {k5: {a: ak5,b: b3}}\n"
                               "]\n"
                               "");
}

TEST(anchors, issue_484_3_flow_ml)
{
    std::string yaml = ""
        "[\n"
        "  {\n    base_1: &base_1 {\na: a1,b: b1}},\n"
        "  {\n    base_2: &base_2 {\na: a2}},\n"
        "  {\n    base_3: &base_3 {\nb: b3}},\n"
        "  {\n    k1: {\n<<: *base_1,<<: *base_2,<<: *base_3}},\n"
        "  {\n    k2: {\n<<: *base_3,<<: *base_2,<<: *base_1}},\n"
        "  {\n    k3: {\na: ak3,<<: *base_1,<<: *base_2,<<: *base_3}},\n"
        "  {\n    k4: {\n<<: *base_1,a: ak4,<<: *base_2,<<: *base_3}},\n"
        "  {\n    k5: {\n<<: *base_1,<<: *base_2,<<: *base_3,a: ak5}}\n"
        "]\n"
        "";
    test_resolve_with_options0(yaml,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    base_2: {\n      a: a2\n    }\n  },\n"
                               "  {\n    base_3: {\n      b: b3\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    k2: {\n      b: b3,\n      a: a2\n    }\n  },\n"
                               "  {\n    k3: {\n      a: ak3,\n      b: b1\n    }\n  },\n"
                               "  {\n    k4: {\n      a: ak4,\n      b: b1\n    }\n  },\n"
                               "  {\n    k5: {\n      a: ak5,\n      b: b1\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    base_2: {\n      a: a2\n    }\n  },\n"
                               "  {\n    base_3: {\n      b: b3\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    k2: {\n      b: b3,\n      a: a2\n    }\n  },\n"
                               "  {\n    k3: {\n      a: ak3,\n      b: b1\n    }\n  },\n"
                               "  {\n    k4: {\n      a: ak4,\n      b: b1\n    }\n  },\n"
                               "  {\n    k5: {\n      a: ak5,\n      b: b1\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    base_2: {\n      a: a2\n    }\n  },\n"
                               "  {\n    base_3: {\n      b: b3\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    k2: {\n      b: b3,\n      a: a2\n    }\n  },\n"
                               "  {\n    k3: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    k4: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    k5: {\n      a: a1,\n      b: b1\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both, opts_pri_none,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    base_2: {\n      a: a2\n    }\n  },\n"
                               "  {\n    base_3: {\n      b: b3\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    k2: {\n      b: b3,\n      a: a2\n    }\n  },\n"
                               "  {\n    k3: {\n      a: ak3,\n      b: b1\n    }\n  },\n"
                               "  {\n    k4: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    k5: {\n      a: a1,\n      b: b1\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_orig_last,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    base_2: {\n      a: a2\n    }\n  },\n"
                               "  {\n    base_3: {\n      b: b3\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a2,\n      b: b3\n    }\n  },\n"
                               "  {\n    k2: {\n      b: b1,\n      a: a1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: ak3,\n      b: b3\n    }\n  },\n"
                               "  {\n    k4: {\n      a: ak4,\n      b: b3\n    }\n  },\n"
                               "  {\n    k5: {\n      a: ak5,\n      b: b3\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_pri_merg_last,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    base_2: {\n      a: a2\n    }\n  },\n"
                               "  {\n    base_3: {\n      b: b3\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a2,\n      b: b3\n    }\n  },\n"
                               "  {\n    k2: {\n      b: b1,\n      a: a1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: a2,\n      b: b3\n    }\n  },\n"
                               "  {\n    k4: {\n      a: a2,\n      b: b3\n    }\n  },\n"
                               "  {\n    k5: {\n      a: a2,\n      b: b3\n    }\n  }\n"
                               "]\n"
                               "");
    test_resolve_with_options2(yaml, opts_pri_both_last, opts_pri_none_last,
                               "[\n"
                               "  {\n    base_1: {\n      a: a1,\n      b: b1\n    }\n  },\n"
                               "  {\n    base_2: {\n      a: a2\n    }\n  },\n"
                               "  {\n    base_3: {\n      b: b3\n    }\n  },\n"
                               "  {\n    k1: {\n      a: a2,\n      b: b3\n    }\n  },\n"
                               "  {\n    k2: {\n      b: b1,\n      a: a1\n    }\n  },\n"
                               "  {\n    k3: {\n      a: a2,\n      b: b3\n    }\n  },\n"
                               "  {\n    k4: {\n      a: a2,\n      b: b3\n    }\n  },\n"
                               "  {\n    k5: {\n      a: ak5,\n      b: b3\n    }\n  }\n"
                               "]\n"
                               "");
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

TEST(anchors, keep_repeated_0)
{
    std::string yaml = ""
        "{\n"
        "  m0: &m0 {k0: 00,k1: 01,k2: 02,k3: 03},\n"
        "  m1: &m1 {k0: 10,k1: 11,k2: 12,k3: 13},\n"
        "  m2: &m2 {k0: 20,k1: 21,k2: 22,k3: 23},\n"
        "  m3: &m3 {k0: 30,k1: 31,k2: 32,k3: 33},\n"
        "  r0: {first: y,<<: *m0,foo: b,<<: *m1,bar: b,<<: *m2,baz: b,<<: *m3,last: y},\n"
        "  r1: {first: y,<<: *m3,foo: b,<<: *m2,bar: b,<<: *m1,baz: b,<<: *m0,last: y},\n"
        "  r2: {first: y,<<: [*m0,*m1,*m2,*m3],last: y},\n"
        "  r3: {first: y,<<: [*m3,*m2,*m1,*m0],last: y},\n"
        "}\n"
        "";
    test_resolve_with_options0(yaml,
                               "{\n"
                               "  m0: {k0: 00,k1: 01,k2: 02,k3: 03},\n"
                               "  m1: {k0: 10,k1: 11,k2: 12,k3: 13},\n"
                               "  m2: {k0: 20,k1: 21,k2: 22,k3: 23},\n"
                               "  m3: {k0: 30,k1: 31,k2: 32,k3: 33},\n"
                               "  r0: {first: y,k0: 00,k1: 01,k2: 02,k3: 03,foo: b,bar: b,baz: b,last: y},\n"
                               "  r1: {first: y,k0: 30,k1: 31,k2: 32,k3: 33,foo: b,bar: b,baz: b,last: y},\n"
                               "  r2: {first: y,k0: 00,k1: 01,k2: 02,k3: 03,last: y},\n"
                               "  r3: {first: y,k0: 30,k1: 31,k2: 32,k3: 33,last: y}\n"
                               "}\n"
                               "");
    test_resolve_with_options_(yaml, opts_repeat,
                               "{\n"
                               "  m0: {k0: 00,k1: 01,k2: 02,k3: 03},\n"
                               "  m1: {k0: 10,k1: 11,k2: 12,k3: 13},\n"
                               "  m2: {k0: 20,k1: 21,k2: 22,k3: 23},\n"
                               "  m3: {k0: 30,k1: 31,k2: 32,k3: 33},\n"
                               "  r0: {first: y,k0: 00,k1: 01,k2: 02,k3: 03,foo: b,k0: 10,k1: 11,k2: 12,k3: 13,bar: b,k0: 20,k1: 21,k2: 22,k3: 23,baz: b,k0: 30,k1: 31,k2: 32,k3: 33,last: y},\n"
                               "  r1: {first: y,k0: 30,k1: 31,k2: 32,k3: 33,foo: b,k0: 20,k1: 21,k2: 22,k3: 23,bar: b,k0: 10,k1: 11,k2: 12,k3: 13,baz: b,k0: 00,k1: 01,k2: 02,k3: 03,last: y},\n"
                               "  r2: {first: y,k0: 00,k1: 01,k2: 02,k3: 03,k0: 10,k1: 11,k2: 12,k3: 13,k0: 20,k1: 21,k2: 22,k3: 23,k0: 30,k1: 31,k2: 32,k3: 33,last: y},\n"
                               "  r3: {first: y,k0: 30,k1: 31,k2: 32,k3: 33,k0: 20,k1: 21,k2: 22,k3: 23,k0: 10,k1: 11,k2: 12,k3: 13,k0: 00,k1: 01,k2: 02,k3: 03,last: y}\n"
                               "}\n"
                               "");
}

TEST(anchors, keep_repeated_1_anch_tag)
{
    std::string yaml = ""
        "[\n"
        "  &m0 {k0: 0,k1: 1,k2: 2,k3: 3},\n"
        "  {k0: y,&anc <<: *m0},\n"
        "  {k0: y,!tag <<: *m0},\n"
        "  {k0: y,&a2 !tag <<: *m0},\n"
        "]\n"
        "";
    test_resolve_with_options0(yaml,
                               "[\n"
                               "  {k0: 0,k1: 1,k2: 2,k3: 3},\n"
                               "  {k0: y,k1: 1,k2: 2,k3: 3},\n"
                               "  {k0: y,k1: 1,k2: 2,k3: 3},\n"
                               "  {k0: y,k1: 1,k2: 2,k3: 3}\n"
                               "]\n"
                               "");
    test_resolve_with_options_(yaml, opts_repeat,
                               "[\n"
                               "  {k0: 0,k1: 1,k2: 2,k3: 3},\n"
                               "  {k0: y,k0: 0,k1: 1,k2: 2,k3: 3},\n"
                               "  {k0: y,k0: 0,k1: 1,k2: 2,k3: 3},\n"
                               "  {k0: y,k0: 0,k1: 1,k2: 2,k3: 3}\n"
                               "]\n"
                               "");
}

TEST(anchors, keep_repeated_2_anchor_tag)
{
    std::string yaml = ""
        "{\n"
        "  m0: &m0 {&a00 !t00 k0: &av00 !tv00 00,!t01 &a01 k1: !tv01 &av01 01,&a02 !t02 k2: &av02 !tv02 02,!t03 &a03 k3: !tv03 &av03 03},\n"
        "  m1: &m1 {&a10 !t10 k0: &av10 !tv10 10,!t11 &a11 k1: !tv11 &av11 11,&a12 !t12 k2: &av12 !tv12 12,!t13 &a13 k3: !tv13 &av13 13},\n"
        "  m2: &m2 {&a20 !t20 k0: &av20 !tv20 20,!t21 &a21 k1: !tv21 &av21 21,&a22 !t22 k2: &av22 !tv22 22,!t23 &a23 k3: !tv23 &av23 23},\n"
        "  m3: &m3 {&a30 !t30 k0: &av30 !tv30 30,!t31 &a31 k1: !tv31 &av31 31,&a32 !t32 k2: &av32 !tv32 32,!t33 &a33 k3: !tv33 &av33 33},\n"
        "  r0: {&fi0 !fi first: &fvi0 !fvi y,<<: *m0,!fo &fo0 foo: !fvo &fvo0 b,<<: *m1,&br0 !br bar: &bvr0 !bvr b,<<: *m2,&bz0 !bz baz: &bvz0 !bvz b,<<: *m3,!la &la0 last: !lva &lva0 y},\n"
        "  r1: {&fi1 !fi first: &fvi1 !fvi y,<<: *m3,!fo &fo1 foo: !fvo &fvo1 b,<<: *m2,&br1 !br bar: &bvr1 !bvr b,<<: *m1,&bz1 !bz baz: &bvz1 !bvz b,<<: *m0,!la &la1 last: !lva &lva1 y},\n"
        "  r2: {&fi2 !fi first: &fvi2 !fvi y,<<: [*m0,*m1,*m2,*m3],!la &la2 last: !lva &lva2 y},\n"
        "  r3: {&fi3 !fi first: &fvi3 !fvi y,<<: [*m3,*m2,*m1,*m0],!la &la3 last: !lva &lva3 y},\n"
        "}\n"
        "";
    if(0)
    {
    test_resolve_with_options_(yaml, opts_noclear,
        "{\n"
        "  m0: &m0 {&a00 !t00 k0: &av00 !tv00 00,&a01 !t01 k1: &av01 !tv01 01,&a02 !t02 k2: &av02 !tv02 02,&a03 !t03 k3: &av03 !tv03 03},\n"
        "  m1: &m1 {&a10 !t10 k0: &av10 !tv10 10,&a11 !t11 k1: &av11 !tv11 11,&a12 !t12 k2: &av12 !tv12 12,&a13 !t13 k3: &av13 !tv13 13},\n"
        "  m2: &m2 {&a20 !t20 k0: &av20 !tv20 20,&a21 !t21 k1: &av21 !tv21 21,&a22 !t22 k2: &av22 !tv22 22,&a23 !t23 k3: &av23 !tv23 23},\n"
        "  m3: &m3 {&a30 !t30 k0: &av30 !tv30 30,&a31 !t31 k1: &av31 !tv31 31,&a32 !t32 k2: &av32 !tv32 32,&a33 !t33 k3: &av33 !tv33 33},\n"
        "  r0: {&fi0 !fi first: &fvi0 !fvi y,!t00 k0: !tv00 00,!t01 k1: !tv01 01,!t02 k2: !tv02 02,!t03 k3: !tv03 03,&fo0 !fo foo: &fvo0 !fvo b,&br0 !br bar: &bvr0 !bvr b,&bz0 !bz baz: &bvz0 !bvz b,&la0 !la last: &lva0 !lva y},\n"
        "  r1: {&fi1 !fi first: &fvi1 !fvi y,!t30 k0: !tv30 30,!t31 k1: !tv31 31,!t32 k2: !tv32 32,!t33 k3: !tv33 33,&fo1 !fo foo: &fvo1 !fvo b,&br1 !br bar: &bvr1 !bvr b,&bz1 !bz baz: &bvz1 !bvz b,&la1 !la last: &lva1 !lva y},\n"
        "  r2: {&fi2 !fi first: &fvi2 !fvi y,!t00 k0: !tv00 00,!t01 k1: !tv01 01,!t02 k2: !tv02 02,!t03 k3: !tv03 03,&la2 !la last: &lva2 !lva y},\n"
        "  r3: {&fi3 !fi first: &fvi3 !fvi y,!t30 k0: !tv30 30,!t31 k1: !tv31 31,!t32 k2: !tv32 32,!t33 k3: !tv33 33,&la3 !la las&la3 t: &lva3 &lva3 !lva y}\n"
        "}\n"
        "");
    test_resolve_with_options0(yaml,
        "{\n"
        "  m0: {!t00 k0: !tv00 00,!t01 k1: !tv01 01,!t02 k2: !tv02 02,!t03 k3: !tv03 03},\n"
        "  m1: {!t10 k0: !tv10 10,!t11 k1: !tv11 11,!t12 k2: !tv12 12,!t13 k3: !tv13 13},\n"
        "  m2: {!t20 k0: !tv20 20,!t21 k1: !tv21 21,!t22 k2: !tv22 22,!t23 k3: !tv23 23},\n"
        "  m3: {!t30 k0: !tv30 30,!t31 k1: !tv31 31,!t32 k2: !tv32 32,!t33 k3: !tv33 33},\n"
        "  r0: {!fi first: !fvi y,!t00 k0: !tv00 00,!t01 k1: !tv01 01,!t02 k2: !tv02 02,!t03 k3: !tv03 03,!fo foo: !fvo b,!br bar: !bvr b,!bz baz: !bvz b,!la last: !lva y},\n"
        "  r1: {!fi first: !fvi y,!t30 k0: !tv30 30,!t31 k1: !tv31 31,!t32 k2: !tv32 32,!t33 k3: !tv33 33,!fo foo: !fvo b,!br bar: !bvr b,!bz baz: !bvz b,!la last: !lva y},\n"
        "  r2: {!fi first: !fvi y,!t00 k0: !tv00 00,!t01 k1: !tv01 01,!t02 k2: !tv02 02,!t03 k3: !tv03 03,!la last: !lva y},\n"
        "  r3: {!fi first: !fvi y,!t30 k0: !tv30 30,!t31 k1: !tv31 31,!t32 k2: !tv32 32,!t33 k3: !tv33 33,!la last: !lva y}\n"
        "}\n"
        "");
    test_resolve_with_options_(yaml, opts_repeat,
        "{\n"
        "  m0: {!t00 k0: !tv00 00,!t01 k1: !tv01 01,!t02 k2: !tv02 02,!t03 k3: !tv03 03},\n"
        "  m1: {!t10 k0: !tv10 10,!t11 k1: !tv11 11,!t12 k2: !tv12 12,!t13 k3: !tv13 13},\n"
        "  m2: {!t20 k0: !tv20 20,!t21 k1: !tv21 21,!t22 k2: !tv22 22,!t23 k3: !tv23 23},\n"
        "  m3: {!t30 k0: !tv30 30,!t31 k1: !tv31 31,!t32 k2: !tv32 32,!t33 k3: !tv33 33},\n"
        "  r0: {!fi first: !fvi y,!t00 k0: !tv00 00,!t01 k1: !tv01 01,!t02 k2: !tv02 02,!t03 k3: !tv03 03,!fo foo: !fvo b,!t10 k0: !tv10 10,!t11 k1: !tv11 11,!t12 k2: !tv12 12,!t13 k3: !tv13 13,!br bar: !bvr b,!t20 k0: !tv20 20,!t21 k1: !tv21 21,!t22 k2: !tv22 22,!t23 k3: !tv23 23,!bz baz: !bvz b,!t30 k0: !tv30 30,!t31 k1: !tv31 31,!t32 k2: !tv32 32,!t33 k3: !tv33 33,!la last: !lva y},\n"
        "  r1: {!fi first: !fvi y,!t30 k0: !tv30 30,!t31 k1: !tv31 31,!t32 k2: !tv32 32,!t33 k3: !tv33 33,!fo foo: !fvo b,!t20 k0: !tv20 20,!t21 k1: !tv21 21,!t22 k2: !tv22 22,!t23 k3: !tv23 23,!br bar: !bvr b,!t10 k0: !tv10 10,!t11 k1: !tv11 11,!t12 k2: !tv12 12,!t13 k3: !tv13 13,!bz baz: !bvz b,!t00 k0: !tv00 00,!t01 k1: !tv01 01,!t02 k2: !tv02 02,!t03 k3: !tv03 03,!la last: !lva y},\n"
        "  r2: {!fi first: !fvi y,!t00 k0: !tv00 00,!t01 k1: !tv01 01,!t02 k2: !tv02 02,!t03 k3: !tv03 03,!t10 k0: !tv10 10,!t11 k1: !tv11 11,!t12 k2: !tv12 12,!t13 k3: !tv13 13,!t20 k0: !tv20 20,!t21 k1: !tv21 21,!t22 k2: !tv22 22,!t23 k3: !tv23 23,!t30 k0: !tv30 30,!t31 k1: !tv31 31,!t32 k2: !tv32 32,!t33 k3: !tv33 33,!la last: !lva y},\n"
        "  r3: {!fi first: !fvi y,!t30 k0: !tv30 30,!t31 k1: !tv31 31,!t32 k2: !tv32 32,!t33 k3: !tv33 33,!t20 k0: !tv20 20,!t21 k1: !tv21 21,!t22 k2: !tv22 22,!t23 k3: !tv23 23,!t10 k0: !tv10 10,!t11 k1: !tv11 11,!t12 k2: !tv12 12,!t13 k3: !tv13 13,!t00 k0: !tv00 00,!t01 k1: !tv01 01,!t02 k2: !tv02 02,!t03 k3: !tv03 03,!la last: !lva y}\n"
        "}\n"
        "");
    }
    test_resolve_with_options_(yaml, ResolveOptions{opts_repeat}.clear_anchors(false),
        "{\n"
        "  m0: &m0 {&a00 !t00 k0: &av00 !tv00 00,&a01 !t01 k1: &av01 !tv01 01,&a02 !t02 k2: &av02 !tv02 02,&a03 !t03 k3: &av03 !tv03 03},\n"
        "  m1: &m1 {&a10 !t10 k0: &av10 !tv10 10,&a11 !t11 k1: &av11 !tv11 11,&a12 !t12 k2: &av12 !tv12 12,&a13 !t13 k3: &av13 !tv13 13},\n"
        "  m2: &m2 {&a20 !t20 k0: &av20 !tv20 20,&a21 !t21 k1: &av21 !tv21 21,&a22 !t22 k2: &av22 !tv22 22,&a23 !t23 k3: &av23 !tv23 23},\n"
        "  m3: &m3 {&a30 !t30 k0: &av30 !tv30 30,&a31 !t31 k1: &av31 !tv31 31,&a32 !t32 k2: &av32 !tv32 32,&a33 !t33 k3: &av33 !tv33 33},\n"
        "  r0: {&fi0 !fi first: &fvi0 !fvi y,!t00 k0: !tv00 00,!t01 k1: !tv01 01,!t02 k2: !tv02 02,!t03 k3: !tv03 03,&fo0 !fo foo: &fvo0 !fvo b,!t10 k0: !tv10 10,!t11 k1: !tv11 11,!t12 k2: !tv12 12,!t13 k3: !tv13 13,&br0 !br bar: &bvr0 !bvr b,!t20 k0: !tv20 20,!t21 k1: !tv21 21,!t22 k2: !tv22 22,!t23 k3: !tv23 23,&bz0 !bz baz: &bvz0 !bvz b,!t30 k0: !tv30 30,!t31 k1: !tv31 31,!t32 k2: !tv32 32,!t33 k3: !tv33 33,&la0 !la last: &lva0 !lva y},\n"
        "  r1: {&fi1 !fi first: &fvi1 !fvi y,!t30 k0: !tv30 30,!t31 k1: !tv31 31,!t32 k2: !tv32 32,!t33 k3: !tv33 33,&fo1 !fo foo: &fvo1 !fvo b,!t20 k0: !tv20 20,!t21 k1: !tv21 21,!t22 k2: !tv22 22,!t23 k3: !tv23 23,&br1 !br bar: &bvr1 !bvr b,!t10 k0: !tv10 10,!t11 k1: !tv11 11,!t12 k2: !tv12 12,!t13 k3: !tv13 13,&bz1 !bz baz: &bvz1 !bvz b,!t00 k0: !tv00 00,!t01 k1: !tv01 01,!t02 k2: !tv02 02,!t03 k3: !tv03 03,&la1 !la last: &lva1 !lva y},\n"
        "  r2: {&fi2 !fi first: &fvi2 !fvi y,!t00 k0: !tv00 00,!t01 k1: !tv01 01,!t02 k2: !tv02 02,!t03 k3: !tv03 03,!t10 k0: !tv10 10,!t11 k1: !tv11 11,!t12 k2: !tv12 12,!t13 k3: !tv13 13,!t20 k0: !tv20 20,!t21 k1: !tv21 21,!t22 k2: !tv22 22,!t23 k3: !tv23 23,!t30 k0: !tv30 30,!t31 k1: !tv31 31,!t32 k2: !tv32 32,!t33 k3: !tv33 33,&la2 !la last: &lva2 !lva y},\n"
        "  r3: {&fi3 !fi first: &fvi3 !fvi y,!t30 k0: !tv30 30,!t31 k1: !tv31 31,!t32 k2: !tv32 32,!t33 k3: !tv33 33,!t20 k0: !tv20 20,!t21 k1: !tv21 21,!t22 k2: !tv22 22,!t23 k3: !tv23 23,!t10 k0: !tv10 10,!t11 k1: !tv11 11,!t12 k2: !tv12 12,!t13 k3: !tv13 13,!t00 k0: !tv00 00,!t01 k1: !tv01 01,!t02 k2: !tv02 02,!t03 k3: !tv03 03,&la3 !la last: &lva3 !lva y}\n"
        "}\n"
        "");
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------


TEST(anchors, single_item_seq_0)
{
    test_resolve_with_options0(""
                               "a: &a\n"
                               "  - x\n"
                               "b: *a\n"
                               "c: *a\n"
                               ,
                               "a:\n"
                               "  - x\n"
                               "b:\n"
                               "  - x\n"
                               "c:\n"
                               "  - x\n"
                               "");
}

TEST(anchors, single_item_seq_1)
{
    test_resolve_with_options0(""
                               "a: &a\n"
                               "  - x, y\n"
                               "b:\n"
                               "  - *a\n"
                               "  - z\n"
                               ,
                               "a:\n"
                               "  - x, y\n"
                               "b:\n"
                               "  - - x, y\n"
                               "  - z\n"
                               "");
}

TEST(anchors, single_item_seq_2)
{
    test_resolve_with_options0(""
                               "a: &a\n"
                               "  - []\n"
                               "b: *a\n"
                               ,
                               "a:\n"
                               "  - []\n"
                               "b:\n"
                               "  - []\n"
                               "");
}

TEST(anchors, single_item_seq_3)
{
    test_resolve_with_options0(""
                               "a: &a x\n"
                               "b: &b\n"
                               "  - *a\n"
                               "c: *b\n"
                               "d: y\n"
                               ,
                               "a: x\n"
                               "b:\n"
                               "  - x\n"
                               "c:\n"
                               "  - x\n"
                               "d: y\n"
                               "");
}

TEST(anchors, merge_empty_map_chain_0)
{
    test_resolve_with_options0(""
                               "m0: &m0 {}\n"
                               "m1: &m1 {<<: *m0}\n"
                               "m2: {<<: *m1}\n"
                               ,
                               "m0: {}\n"
                               "m1: {}\n"
                               "m2: {}\n"
                               "");
}

TEST(anchors, merge_empty_map_chain_1)
{
    test_resolve_with_options0(""
                               "m0: &m0 {}\n"
                               "m1: &m1 {<<: *m0}\n"
                               "m2: &m2 {<<: *m1}\n"
                               "r0: {<<: *m2}\n"
                               "r1: {<<: *m2,a: 0}\n"
                               "r2: [*m2,*m2]\n"
                               ,
                               "m0: {}\n"
                               "m1: {}\n"
                               "m2: {}\n"
                               "r0: {}\n"
                               "r1: {a: 0}\n"
                               "r2: [{},{}]\n"
                               "");
}

TEST(anchors, merge_empty_map_chain_2_flow)
{
    test_resolve_with_options0(""
                               "m0: &m0 {}\n"
                               "m1: &m1 {<<: *m0}\n"
                               "m2: &m2 {<<: *m1}\n"
                               "m3: &m3 {a: 0}\n"
                               "r0: {<<: [*m2,*m3]}\n"
                               "r1: {<<: [*m3,*m2]}\n"
                               "r2: {<<: [*m1,*m3,*m0]}\n"
                               ,
                               "m0: {}\n"
                               "m1: {}\n"
                               "m2: {}\n"
                               "m3: {a: 0}\n"
                               "r0: {a: 0}\n"
                               "r1: {a: 0}\n"
                               "r2: {a: 0}\n"
                               "");
}

TEST(anchors, merge_empty_map_chain_2_block)
{
    test_resolve_with_options0(""
                               "m0: &m0 {}\n"
                               "m1: &m1 {<<: *m0}\n"
                               "m2: &m2 {<<: *m1}\n"
                               "m3: &m3 {a: 0}\n"
                               "r0:\n"
                               "  <<: [*m2,*m3]\n"
                               "r1:\n"
                               "  <<: [*m3,*m2]\n"
                               "r2:\n"
                               "  <<: [*m1,*m3,*m0]\n"
                               "r3:\n"
                               "  - <<: [*m2,*m3]\n"
                               "  - <<: [*m3,*m2]\n"
                               "  - <<: [*m1,*m3,*m0]\n"
                               ,
                               "m0: {}\n"
                               "m1: {}\n"
                               "m2: {}\n"
                               "m3: {a: 0}\n"
                               "r0:\n"
                               "  a: 0\n"
                               "r1:\n"
                               "  a: 0\n"
                               "r2:\n"
                               "  a: 0\n"
                               "r3:\n"
                               "  - a: 0\n"
                               "  - a: 0\n"
                               "  - a: 0\n"
                               "");
}

TEST(anchors, merge_chain_0)
{
    test_resolve_with_options0(""
                               "m0: &m0 {a: 0}\n"
                               "m1: &m1 {<<: *m0}\n"
                               "m2: &m2 {<<: *m1}\n"
                               "m3: {<<: *m2}\n"
                               ,
                               "m0: {a: 0}\n"
                               "m1: {a: 0}\n"
                               "m2: {a: 0}\n"
                               "m3: {a: 0}\n"
                               "");
}

TEST(anchors, merge_chain_1_flow)
{
    test_resolve_with_options0(""
                               "m0: &m0 {a: 0,b: {c: 1}}\n"
                               "m1: &m1 {<<: *m0}\n"
                               "m2: &m2 {<<: *m1}\n"
                               "m3: &m3 {<<: *m2}\n"
                               "m4: &m4 {<<: *m3}\n"
                               "m5: &m5 {<<: *m4}\n"
                               "r: [*m5,*m2]\n"
                               ,
                               "m0: {a: 0,b: {c: 1}}\n"
                               "m1: {a: 0,b: {c: 1}}\n"
                               "m2: {a: 0,b: {c: 1}}\n"
                               "m3: {a: 0,b: {c: 1}}\n"
                               "m4: {a: 0,b: {c: 1}}\n"
                               "m5: {a: 0,b: {c: 1}}\n"
                               "r: [{a: 0,b: {c: 1}},{a: 0,b: {c: 1}}]\n"
                               "");
}

TEST(anchors, merge_chain_1_block)
{
    test_resolve_with_options0(""
                               "m0: &m0\n"
                               "  a: 0\n"
                               "  b:\n"
                               "    c: 1\n"
                               "m1: &m1\n"
                               "  <<: *m0\n"
                               "m2: &m2\n"
                               "  <<: *m1\n"
                               "m3: &m3\n"
                               "  <<: *m2\n"
                               "m4: &m4\n"
                               "  <<: *m3\n"
                               "r: [*m4,*m2]\n"
                               ,
                               "m0:\n"
                               "  a: 0\n"
                               "  b:\n"
                               "    c: 1\n"
                               "m1:\n"
                               "  a: 0\n"
                               "  b:\n"
                               "    c: 1\n"
                               "m2:\n"
                               "  a: 0\n"
                               "  b:\n"
                               "    c: 1\n"
                               "m3:\n"
                               "  a: 0\n"
                               "  b:\n"
                               "    c: 1\n"
                               "m4:\n"
                               "  a: 0\n"
                               "  b:\n"
                               "    c: 1\n"
                               "r: [{a: 0,b: {c: 1}},{a: 0,b: {c: 1}}]\n"
                               "");
}

TEST(anchors, alias_to_sibling_0_block)
{
    test_resolve_with_options0(""
                               "a: &a\n"
                               "  k: &k [x]\n"
                               "  l: *k\n"
                               "r0: *a\n"
                               "r1: [*a]\n"
                               "r2: {<<: *a}\n"
                               "r3:\n"
                               "  <<: *a\n"
                               ,
                               "a:\n"
                               "  k: [x]\n"
                               "  l: [x]\n"
                               "r0:\n"
                               "  k: [x]\n"
                               "  l: [x]\n"
                               "r1: [{k: [x],l: [x]}]\n"
                               "r2: {k: [x],l: [x]}\n"
                               "r3:\n"
                               "  k: [x]\n"
                               "  l: [x]\n"
                               "");
}

TEST(anchors, alias_to_sibling_0_flow)
{
    test_resolve_with_options0(""
                               "a: &a {k: &k [x],l: *k}\n"
                               "r0: {<<: *a}\n"
                               "r1: [*a,*a]\n"
                               ,
                               "a: {k: [x],l: [x]}\n"
                               "r0: {k: [x],l: [x]}\n"
                               "r1: [{k: [x],l: [x]},{k: [x],l: [x]}]\n"
                               "");
}

TEST(anchors, alias_to_sibling_1_nested)
{
    test_resolve_with_options0(""
                               "a: &a [&k [&j [x],*j],*k]\n"
                               "r: *a\n"
                               ,
                               "a: [[[x],[x]],[[x],[x]]]\n"
                               "r: [[[x],[x]],[[x],[x]]]\n"
                               "");
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------


TEST(anchors, nested_rref0_0)
{
    std::string yaml = ""
        "{\n"
        "  base: &base {\n"
        "    base0: 0,\n"
        "    base1: 1,\n"
        "  },\n"
        "  foo: &foo {\n"
        "    <<: *base,\n"
        "    foo0: 0,\n"
        "    foo1: 1,\n"
        "  },\n"
        "}\n"
        "";
    test_resolve_with_options0(yaml,
                               "{\n"
                               "  base: {\n"
                               "    base0: 0,\n"
                               "    base1: 1\n"
                               "  },\n"
                               "  foo: {\n"
                               "    base0: 0,\n"
                               "    base1: 1,\n"
                               "    foo0: 0,\n"
                               "    foo1: 1\n"
                               "  }\n"
                               "}\n"
                               "");
}

TEST(anchors, nested_rref0_1)
{
    std::string yaml = ""
        "{\n"
        "  base: &base {\n"
        "    base0: 0,\n"
        "    base1: 1,\n"
        "  },\n"
        "  foo: &foo {\n"
        "    <<: *base,\n"
        "    foo0: 0,\n"
        "    foo1: 1,\n"
        "  },\n"
        "  res0: *foo,\n"
        "  res1: {\n"
        "    <<: *foo\n"
        "  }\n"
        "}\n"
        "";
    test_resolve_with_options0(yaml,
                               "{\n"
                               "  base: {\n"
                               "    base0: 0,\n"
                               "    base1: 1\n"
                               "  },\n"
                               "  foo: {\n"
                               "    base0: 0,\n"
                               "    base1: 1,\n"
                               "    foo0: 0,\n"
                               "    foo1: 1\n"
                               "  },\n"
                               "  res0: {\n"
                               "    base0: 0,\n"
                               "    base1: 1,\n"
                               "    foo0: 0,\n"
                               "    foo1: 1\n"
                               "  },\n"
                               "  res1: {\n"
                               "    base0: 0,\n"
                               "    base1: 1,\n"
                               "    foo0: 0,\n"
                               "    foo1: 1\n"
                               "  }\n"
                               "}\n"
                               "");
}

TEST(anchors, size_limit_0)
{
    test_resolve_with_options0(""
                               "a0: &a0 [x]\n"
                               "b0: [*a0,*a0,*a0,*a0,*a0,*a0]\n"
                               "a1: &a1 [x]\n"
                               "b1: [*a1,*a1,*a1,*a1,*a1,*a1]\n"
                               "a2: &a2 [x]\n"
                               "b2: [*a2,*a2,*a2,*a2,*a2,*a2]\n"
                               "a3: &a3 [x]\n"
                               "b3: [*a3,*a3,*a3,*a3,*a3,*a3]\n"
                               ,
                               "a0: [x]\n"
                               "b0: [[x],[x],[x],[x],[x],[x]]\n"
                               "a1: [x]\n"
                               "b1: [[x],[x],[x],[x],[x],[x]]\n"
                               "a2: [x]\n"
                               "b2: [[x],[x],[x],[x],[x],[x]]\n"
                               "a3: [x]\n"
                               "b3: [[x],[x],[x],[x],[x],[x]]\n"
                               "");
}

TEST(anchors, size_limit_1)
{
    csubstr yaml = ""
        "a: &a {k0: 0,k1: 1,k2: 2,k3: 3}\n"
        "b: &b {<<: *a}\n"
        "c: [*b,*b,*b,*b]\n"
        "";
    test_resolve_err_with_options_(yaml, ResolveOptions{}.max_size_multiplier(2u));
    test_resolve_with_options_(yaml, ResolveOptions{}.max_size_multiplier(3u),
                               "a: {k0: 0,k1: 1,k2: 2,k3: 3}\n"
                               "b: {k0: 0,k1: 1,k2: 2,k3: 3}\n"
                               "c: [{k0: 0,k1: 1,k2: 2,k3: 3},{k0: 0,k1: 1,k2: 2,k3: 3},{k0: 0,k1: 1,k2: 2,k3: 3},{k0: 0,k1: 1,k2: 2,k3: 3}]\n"
                               "");
}

TEST(anchors, size_limit_2)
{
    csubstr yaml = ""
        "- &a {k0: 0,k1: 1}\n"
        "- &b {y: &y {z: 1}}\n"
        "- {<<: [*b,*a]}\n"
        "- [*b,*b]\n"
        "";
    test_resolve_with_options_(yaml, ResolveOptions{}.clear_anchors(false).max_size_multiplier(2u),
                               "- &a {k0: 0,k1: 1}\n"
                               "- &b {y: &y {z: 1}}\n"
                               "- {y: {z: 1},k0: 0,k1: 1}\n"
                               "- [{y: {z: 1}},{y: {z: 1}}]\n"
                               "");
}


TEST(anchors, block_containers_resolved_into_flow)
{
    // scalars which can be plain only in block containers
    test_resolve_with_options0("a: &k\n  - x, y\n  - ?x\n  - z\nb: [*k,*k]\nc: {d: *k}\n",
                               "a:\n  - x, y\n  - ?x\n  - z\nb: [['x, y','?x',z],['x, y','?x',z]]\nc: {d: ['x, y','?x',z]}\n");
    test_resolve_with_options0("a: &k\n  x, y: u, v\n  w:: z\n  s:\n    - t]\nb: [*k]\n",
                               "a:\n  x, y: u, v\n  w:: z\n  s:\n    - t]\nb: [{'x, y': 'u, v',w:: z,s: ['t]']}]\n");
    // merged
    test_resolve_with_options0("a: &k\n  s:\n    - t]\nb: {<<: *k}\nc: {<<: *k}\n", "a:\n  s:\n    - t]\nb: {s: ['t]']}\nc: {s: ['t]']}\n");
    // multiline
    test_resolve_with_options0("a: &k\n  - x,\n\n    y\nb: [*k]\n", "a:\n  - x,\n\n    y\nb: [[\"x,\\ny\"]]\n");
    // in multiline flow containers
    test_resolve_with_options0("a: &k\n  - x, y\n  - \nb: [\n    *k\n  ]\nc: {\n    d: *k\n  }\n",
                               "a:\n  - x, y\n  - \nb: [\n    ['x, y',null]\n  ]\nc: {\n    d: ['x, y',null]\n  }\n");
}

TEST(anchors, empty_items_resolved_into_flow)
{
    // these would vanish
    test_resolve_with_options0("a: &k\nb: [*k]\nc: [\n    *k,\n    *k\n  ]\nd: {e: *k}\n",
                               "a: \nb: [null]\nc: [\n    null,\n    null\n  ]\nd: {e: }\n");
    test_resolve_with_options0("a: &k\n  - \nb: [*k]\nc: [\n    *k\n  ]\n", "a:\n  - \nb: [[null]]\nc: [\n    [null]\n  ]\n");
    test_resolve_with_options0("a: &k !t\nb: [*k]\nc: [\n    *k\n  ]\n", "a: !t \nb: [!t ]\nc: [\n    !t \n  ]\n");
    test_resolve_with_options0("a: &k\n  - !t x\n  - \nb: [*k]\n", "a:\n  - !t x\n  - \nb: [[!t x,null]]\n");
    test_resolve_with_options0("a: &k\nb: [\n    !t x,\n    *k\n  ]\n", "a: \nb: [\n    !t x,\n    null\n  ]\n");
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

TEST(anchors, fuzzfail0)
{
    test_resolve_with_options0(""
                               "base: &base {}\n"
                               "<<: *base\n"
                               "foo: &foo \n"
                               "  <<: *base\n"
                               "  a: b\n"
                               "  a: b\n"
                               "foo: &foo2 {}\n"
                               ,
                               "base: {}\n"
                               "foo:\n"
                               "  a: b\n"
                               "");
}

TEST(anchors, fuzzfail1)
{
    test_resolve_with_options0(""
                               "k: v0\n"
                               "k: v1\n"
                               "sub1: &a\n"
                               "  k: v2\n"
                               "<<: *a\n"
                               "sub2: *a\n"
                               ,
                               "k: v0\n"
                               "sub1:\n"
                               "  k: v2\n"
                               "sub2:\n"
                               "  k: v2\n"
                               "");
}

TEST(anchors, fuzzfail2)
{
    test_resolve_err_(""
                      "{\n"
                      "  will appear the va  leofutwokeys.,  # nodel\n"
                      "  base: &btr,\n"
                      "  will appear the va  leofutwokeys.,  # nodel\n"
                      "  base: &base { ey8: aaa },\n"
                      "  <<: *base,\n"
                      "  !!valueage: aaaa!!set0000 foo: &foo { <<se, asdasdasd  },\n"
                      "  foo: &foo {\n"
                      "    <<: *base,\n"
                      "    asasd - a6:a name: Evepxone has -ame name asdasdasd\n"
                      "  },\n"
                      "  foo: &foo { <<-name asc },\n"
                      "  foo: &foo {\n"
                      "    <<: *base,\n"
                      "    00,\n"
                      "  }\n"
                      "}\n"
                      "");
}

TEST(anchors, fuzzfail3)
{
    test_resolve_with_options0(""
                               "base: &base\n"
                               "  name:  Suite 16\n"
                               "  city: E\n"
                               "bar: &bar\n"
                               "  <<: *base\n"
                               "  age: 2airs66666666oo\n"
                               "  <<: *base\n"
                               "  age: 10do Alley\n"
                               "  &keyref key: &valref val\n"
                               "*valref : *keyref\n"
                               ,
                               "base:\n"
                               "  name: Suite 16\n"
                               "  city: E\n"
                               "bar:\n"
                               "  name: Suite 16\n"
                               "  city: E\n"
                               "  age: 2airs66666666oo\n"
                               "  key: val\n"
                               "val: key\n"
                               "");
}

TEST(anchors, fuzzfail4)
{
    test_resolve_err_(""
                      "- &CENTER c: 1\n"
                      "  y: 2ig\n"
                      "- <<: *CENTER\n"
                      "- &BIG\n"
                      "  y: 2\n"
                      "  r: 10\n"
                      "  label: center/big\n"
                      "- <<: *CENTER\n"
                      "  r: 10\n"
                      "  label: ceng\n"
                      "");
}
TEST(anchors, fuzzfail4_1)
{
    txtbuf yaml = ""
        "- &CENTER {ckey: cval}: 1\n"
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
    IntBufs ints;
    parse_ints(yaml, &ints);
    test_resolve_ints_(ints);
    test_emit_yaml_ints(ints, 0, EmitOptions{},
                        "- ? {ckey: cval}\n"
                        "  : 1\n"
                        "  y: 2ig\n"
                        "- ckey: cval\n"
                        "- y: 2\n"
                        "  r: 10\n"
                        "  label: center/big\n"
                        "- ckey: cval\n"
                        "  r: 10\n"
                        "  label: ceng\n"
                        "");
}
TEST(anchors, fuzzfail4_2)
{
    txtbuf yaml = ""
        "- &CENTER {}: 1\n"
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
    IntBufs ints;
    parse_ints(yaml, &ints);
    test_resolve_ints_(ints);
    test_emit_yaml_ints(ints, 0, EmitOptions{},
                        "- ? {}\n"
                        "  : 1\n"
                        "  y: 2ig\n"
                        "- {}\n"
                        "- y: 2\n"
                        "  r: 10\n"
                        "  label: center/big\n"
                        "- r: 10\n"
                        "  label: ceng\n"
                        "");
}

TEST(anchors, fuzzfail5)
{
    txtbuf src = ""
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
    txtbuf resolved = ""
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
    test_resolve_with_options0(src, resolved);
}

} // namespace yml
} // namespace c4
