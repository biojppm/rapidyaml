#include "./bm_common.hpp"

#include "c4/yml/extra/ievt/ievt_emitter.hpp"
#include "c4/yml/extra/ievt/ievt_emitter.def.hpp"
#include "c4/yml/writer_buf.hpp"
#include "c4/yml/writer_file.hpp"
#include "c4/yml/writer_ostream.hpp"

#include <fstream>

/** this is used by the benchmarks.
 *
 * @note We cannot declare the case as value-static as there is no guarantee
 * that the allocator's lifetime starts before and ends after the case's
 * lifetime. So use a pointer to control the lifetime. */
static BmCase * C4_RESTRICT s_bm_case = nullptr;


int main(int argc, char** argv)
{
    BmCase fixture;
    s_bm_case = &fixture;
    s_bm_case->run("EMIT", argc, argv);
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

#define ONLY_FOR_JSON \
    if(!s_bm_case->is_json) { st.SkipWithError("not a json file"); return; }

namespace {

void reset(std::ostringstream &s)
{
    s.str("");
    s.clear();
}
void reset(std::ofstream &s)
{
    s.clear();
    s.seekp(0, std::ios::beg); // back to the start!
}
void reset(FILE *f)
{
    (void)fseek(f, 0, SEEK_SET);
}


void bm_rapidjson(bm::State& st)
{
    const char *src = s_bm_case->src.data();
    rapidjson::Document doc;
    rapidjson::StringBuffer buffer;
    if(s_bm_case->is_json)
        doc.Parse(src);
    for(auto _ : st)
    {
        ONLY_FOR_JSON;
        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
        doc.Accept(writer);
    }
    s_bm_case->report(st);
}

void bm_jsoncpp(bm::State& st)
{
    const char *b = &s_bm_case->src.front(), *e = &s_bm_case->src.back();
    Json::Value root;
    Json::Reader reader;
    if(s_bm_case->is_json)
        reader.parse(b, e, root);
    std::string str;
    std::ostringstream os;
    for(auto _ : st)
    {
        ONLY_FOR_JSON;
        os << root;
        str = os.str();
        reset(os);
    }
    s_bm_case->report(st);
}

void bm_nlohmann(bm::State& st)
{
    const char* src = s_bm_case->src.data();
    nlohmann::json root;
    if(s_bm_case->is_json)
        root = nlohmann::json::parse(src);
    std::string str;
    std::ostringstream os;
    for(auto _ : st)
    {
        ONLY_FOR_JSON;
        os << root;
        str = os.str();
        reset(os);
    }
    s_bm_case->report(st);
}

#ifdef RYML_HAVE_LIBFYAML
C4_SUPPRESS_WARNING_GCC_CLANG_WITH_PUSH("-Wold-style-cast")
int fyaml_dumper_ostream(struct fy_emitter *emit, fy_emitter_write_type type, const char *str, int len, void *userdata)
{
    C4_UNUSED(emit);
    C4_UNUSED(type);
    auto *os = (std::ostringstream*)userdata;
    os->write(str, len);
    return 0;
}

int fyaml_dumper_str(struct fy_emitter *emit, fy_emitter_write_type type, const char *str, int len, void *userdata)
{
    C4_UNUSED(emit);
    C4_UNUSED(type);
    auto *s = (std::string*)userdata;
    s->append(str, len);
    return 0;
}
C4_SUPPRESS_WARNING_GCC_CLANG_POP

void bm_fyaml_ostream(bm::State& st)
{
    c4::csubstr src = c4::to_csubstr(s_bm_case->src);
    std::ostringstream os;
    std::string str;
    fy_emitter_cfg cfg = {};
    cfg.flags = FYECF_DEFAULT;
    cfg.output = &fyaml_dumper_ostream;
    cfg.userdata = &os;
    cfg.diag = nullptr;
    fy_emitter *emitter = fy_emitter_create(&cfg);
    fy_document *doc = fy_document_build_from_string(nullptr, src.str, src.len);
    for(auto _ : st)
    {
        fy_emit_document(emitter, doc);
        str = os.str();
        reset(os);
    }
    s_bm_case->report(st);
    fy_document_destroy(doc);
    fy_emitter_destroy(emitter);
}

void bm_fyaml_str(bm::State& st)
{
    c4::csubstr src = c4::to_csubstr(s_bm_case->src);
    std::string str;
    fy_emitter_cfg cfg = {};
    cfg.flags = FYECF_DEFAULT;
    cfg.output = &fyaml_dumper_str;
    cfg.userdata = &str;
    cfg.diag = nullptr;
    fy_emitter *emitter = fy_emitter_create(&cfg);
    fy_document *doc = fy_document_build_from_string(nullptr, src.str, src.len);
    for(auto _ : st)
    {
        fy_emit_document(emitter, doc);
        str.clear();
    }
    s_bm_case->report(st);
    fy_document_destroy(doc);
    fy_emitter_destroy(emitter);
}

void bm_fyaml_str_reserve(bm::State& st)
{
    c4::csubstr src = c4::to_csubstr(s_bm_case->src);
    std::string str;
    str.resize(2 * src.size());
    fy_emitter_cfg cfg = {};
    cfg.flags = FYECF_DEFAULT;
    cfg.output = &fyaml_dumper_str;
    cfg.userdata = &str;
    cfg.diag = nullptr;
    fy_emitter *emitter = fy_emitter_create(&cfg);
    fy_document *doc = fy_document_build_from_string(nullptr, src.str, src.len);
    for(auto _ : st)
    {
        fy_emit_document(emitter, doc);
        str.clear();
    }
    s_bm_case->report(st);
    fy_document_destroy(doc);
    fy_emitter_destroy(emitter);
}
#endif

void bm_yamlcpp(bm::State& st)
{
    const char* src = s_bm_case->src.data();
    YAML::Node node = YAML::Load(src);
    std::string str;
    std::ostringstream os;
    for(auto _ : st)
    {
        os << node;
        str = os.str();
        reset(os);
    }
    s_bm_case->report(st);
}


//-----------------------------------------------------------------------------

C4_ALWAYS_INLINE void parse_to_(ryml::Tree *tree, bool nosty)
{
    c4::csubstr src = c4::to_csubstr(s_bm_case->src).trimr('\0');
    ryml::parse_in_arena(s_bm_case->filename, src, tree);
    if(nosty)
        tree->clear_style(tree->root_id(), /*recurse*/true);
}

namespace xi = ryml::extra::ievt;
C4_ALWAYS_INLINE xi::cievtbufs ievt_parse(bool nosty)
{
    IevtHandlerResize handler;
    IevtParserResize parser(&handler);
    c4::csubstr orig = c4::to_substr(s_bm_case->src).trimr('\0');
    c4::substr src = c4::yml::detail::resize(c4::substr{}, orig.len, c4::yml::get_callbacks());
    if(orig.len)
        memcpy(src.str, orig.str, orig.len);
    handler.reset(src);
    parser.parse_in_place_ev(s_bm_case->filename, src);
    xi::ievtbufs ints;
    parser.m_evt_handler->get_buffers(&ints, /*transfer_ownership*/true);
    if(nosty)
    {
        enum : xi::evt_bits { // NOLINT
            stymask = xi::PLAI|xi::SQUO|xi::DQUO|xi::LITL|xi::FOLD,
        };
        for(xi::evt_size pos = 0; pos < ints.evts.len; pos = xi::nextpos(ints.evts.ptr, pos))
            ints.evts.ptr[pos] &= ~stymask;
    }
    return ints;
}
void ievt_destroy(xi::cievtbufs ints)
{
    xi::detail::destroy(ints.evts, ryml::get_callbacks());
    ints.arena = c4::yml::detail::destroy(ints.arena, ryml::get_callbacks());
    ints.src = c4::yml::detail::destroy(ints.src, ryml::get_callbacks());
}
void ievt_emit_file(ryml::EmitType_e ty, FILE *f, xi::cievtbufs ints, ryml::EmitOptions opts={})
{
    xi::IevtEmitter<ryml::WriterFile> em(opts, f);
    em.emit_as(ty, ints);
}
template<class OStream>
void ievt_emit_stream(ryml::EmitType_e ty, OStream &s, xi::cievtbufs ints, ryml::EmitOptions opts={})
{
    xi::IevtEmitter<ryml::WriterOStream<OStream>> em(opts, &s);
    em.emit_as(ty, ints);
}
size_t ievt_emit_buf(ryml::EmitType_e ty, ryml::substr buf, xi::cievtbufs ints, ryml::EmitOptions opts={})
{
    xi::IevtEmitter<ryml::WriterBuf> em(opts, buf);
    em.emit_as(ty, ints);
    return em.get_result(/*err_on_excess*/false).len;
}
template<class Container>
void ievt_emitrs(ryml::EmitType_e ty, Container &result, xi::cievtbufs ints, ryml::EmitOptions opts={})
{
    {
        size_t max = result.capacity() > ints.src.len ? result.capacity() : ints.src.len;
        if(result.size() < max)
            result.resize(max);
    }
    size_t len = result.size();
    size_t req = ievt_emit_buf(ty, ryml::to_substr(result), ints, opts);
    result.resize(req);
    if(req > len)
    {
        size_t now = ievt_emit_buf(ty, ryml::to_substr(result), ints, opts);
        RYML_CHECK_BASIC_MSG_CB_(ryml::get_callbacks(), now <= req, "src={} sz={} sz2={}", ints.src.len, req, now);
    }
}


//-----------------------------------------------------------------------------

void bm_ryml_yaml_tree_ostream_impl_(bm::State& st, bool nosty=false)
{
    ryml::Tree tree;
    parse_to_(&tree, nosty);
    std::string str;
    std::ostringstream os;
    for(auto _ : st)
    {
        os << tree;
        str = os.str();
        reset(os);
    }
    s_bm_case->report(st);
}
void bm_ryml_yaml_ievt_ostream_impl_(bm::State& st, bool nosty=false)
{
    xi::cievtbufs ievt = ievt_parse(nosty);
    std::string str;
    std::ostringstream os;
    for(auto _ : st)
    {
        ievt_emit_stream(ryml::EMIT_YAML, os, ievt);
        str = os.str();
        reset(os);
    }
    s_bm_case->report(st);
    ievt_destroy(ievt);
}
C4_ALWAYS_INLINE void bm_ryml_yaml_tree_ostream(bm::State& st)
{
    bm_ryml_yaml_tree_ostream_impl_(st);
}
C4_ALWAYS_INLINE void bm_ryml_yaml_tree_nosty_ostream(bm::State& st)
{
    bm_ryml_yaml_tree_ostream_impl_(st, /*nosty*/true);
}
C4_ALWAYS_INLINE void bm_ryml_yaml_ievt_ostream(bm::State& st)
{
    bm_ryml_yaml_ievt_ostream_impl_(st);
}
C4_ALWAYS_INLINE void bm_ryml_yaml_ievt_nosty_ostream(bm::State& st)
{
    bm_ryml_yaml_ievt_ostream_impl_(st, /*nosty*/true);
}


void bm_ryml_yaml_tree_ofstream_impl_(bm::State& st, bool nosty=false)
{
    ryml::Tree tree;
    parse_to_(&tree, nosty);
    std::ofstream os(c4::fs::tmpnam<std::string>());
    for(auto _ : st)
    {
        os << tree;
        reset(os);
    }
    s_bm_case->report(st);
}
void bm_ryml_yaml_ievt_ofstream_impl_(bm::State& st, bool nosty=false)
{
    xi::cievtbufs ievt = ievt_parse(nosty);
    std::ofstream os(c4::fs::tmpnam<std::string>());
    for(auto _ : st)
    {
        ievt_emit_stream(ryml::EMIT_YAML, os, ievt);
        reset(os);
    }
    s_bm_case->report(st);
    ievt_destroy(ievt);
}
C4_ALWAYS_INLINE void bm_ryml_yaml_tree_ofstream(bm::State& st)
{
    bm_ryml_yaml_tree_ofstream_impl_(st);
}
C4_ALWAYS_INLINE void bm_ryml_yaml_tree_nosty_ofstream(bm::State& st)
{
    bm_ryml_yaml_tree_ofstream_impl_(st, true);
}
C4_ALWAYS_INLINE void bm_ryml_yaml_ievt_ofstream(bm::State& st)
{
    bm_ryml_yaml_ievt_ofstream_impl_(st);
}
C4_ALWAYS_INLINE void bm_ryml_yaml_ievt_nosty_ofstream(bm::State& st)
{
    bm_ryml_yaml_ievt_ofstream_impl_(st, true);
}


void bm_ryml_yaml_tree_file_impl_(bm::State& st, bool nosty=false)
{
    ryml::Tree tree;
    parse_to_(&tree, nosty);
    std::string name = c4::fs::tmpnam<std::string>();
    FILE *f = fopen(name.c_str(), "wb");
    C4_CHECK(f);
    for(auto _ : st)
    {
        emit_yaml(tree, f);
        reset(f);
    }
    (void)fclose(f);
    s_bm_case->report(st);
}
void bm_ryml_yaml_ievt_file_impl_(bm::State& st, bool nosty=false)
{
    xi::cievtbufs ievt = ievt_parse(nosty);
    std::string name = c4::fs::tmpnam<std::string>();
    FILE *f = fopen(name.c_str(), "wb");
    C4_CHECK(f);
    for(auto _ : st)
    {
        ievt_emit_file(ryml::EMIT_YAML, f, ievt);
        reset(f);
    }
    (void)fclose(f);
    s_bm_case->report(st);
    ievt_destroy(ievt);
}
void bm_ryml_yaml_tree_file(bm::State& st)
{
    bm_ryml_yaml_tree_file_impl_(st);
}
void bm_ryml_yaml_tree_nosty_file(bm::State& st)
{
    bm_ryml_yaml_tree_file_impl_(st, /*nosty*/true);
}
void bm_ryml_yaml_ievt_file(bm::State& st)
{
    bm_ryml_yaml_ievt_file_impl_(st);
}
void bm_ryml_yaml_ievt_nosty_file(bm::State& st)
{
    bm_ryml_yaml_ievt_file_impl_(st, /*nosty*/true);
}


void bm_ryml_yaml_tree_str_file_impl_(bm::State& st, bool nosty=false)
{
    ryml::Tree tree;
    parse_to_(&tree, nosty);
    std::string name = c4::fs::tmpnam<std::string>();
    FILE *f = fopen(name.c_str(), "wb");
    C4_CHECK(f);
    std::string str;
    for(auto _ : st)
    {
        emitrs_yaml(tree, &str);
        ryml::file_put_contents(str, f, name.c_str());
        reset(f);
    }
    (void)fclose(f);
    s_bm_case->report(st);
}
void bm_ryml_yaml_ievt_str_file_impl_(bm::State& st, bool nosty=false)
{
    xi::cievtbufs ievt = ievt_parse(nosty);
    std::string name = c4::fs::tmpnam<std::string>();
    FILE *f = fopen(name.c_str(), "wb");
    C4_CHECK(f);
    std::string str;
    for(auto _ : st)
    {
        ievt_emitrs(ryml::EMIT_YAML, str, ievt);
        ryml::file_put_contents(str, f, name.c_str());
        reset(f);
    }
    (void)fclose(f);
    s_bm_case->report(st);
    ievt_destroy(ievt);
}
void bm_ryml_yaml_tree_str_file(bm::State& st)
{
    bm_ryml_yaml_tree_str_file_impl_(st);
}
void bm_ryml_yaml_tree_nosty_str_file(bm::State& st)
{
    bm_ryml_yaml_tree_str_file_impl_(st, /*nosty*/true);
}
void bm_ryml_yaml_ievt_str_file(bm::State& st)
{
    bm_ryml_yaml_ievt_str_file_impl_(st);
}
void bm_ryml_yaml_ievt_nosty_str_file(bm::State& st)
{
    bm_ryml_yaml_ievt_str_file_impl_(st, /*nosty*/true);
}


void bm_ryml_json_tree_ostream_impl_(bm::State& st, bool nosty=false)
{
    ryml::Tree tree;
    parse_to_(&tree, nosty);
    std::string str;
    std::ostringstream os;
    for(auto _ : st)
    {
        os << ryml::as_json(tree);
        str = os.str();
        reset(os);
    }
    s_bm_case->report(st);
}
void bm_ryml_json_ievt_ostream_impl_(bm::State& st, bool nosty=false)
{
    xi::cievtbufs ievt = ievt_parse(nosty);
    std::string str;
    std::ostringstream os;
    for(auto _ : st)
    {
        ievt_emit_stream(ryml::EMIT_JSON, os, ievt);
        str = os.str();
        reset(os);
    }
    s_bm_case->report(st);
    ievt_destroy(ievt);
}
void bm_ryml_json_tree_ostream(bm::State& st)
{
    bm_ryml_json_tree_ostream_impl_(st);
}
void bm_ryml_json_tree_nosty_ostream(bm::State& st)
{
    bm_ryml_json_tree_ostream_impl_(st, /*nosty*/true);
}
void bm_ryml_json_ievt_ostream(bm::State& st)
{
    bm_ryml_json_ievt_ostream_impl_(st);
}
void bm_ryml_json_ievt_nosty_ostream(bm::State& st)
{
    bm_ryml_json_ievt_ostream_impl_(st, /*nosty*/true);
}


void bm_ryml_json_tree_ofstream_impl_(bm::State& st, bool nosty=false)
{
    ryml::Tree tree;
    parse_to_(&tree, nosty);
    std::ofstream os(c4::fs::tmpnam<std::string>());
    for(auto _ : st)
    {
        os << ryml::as_json(tree);
        reset(os);
    }
    s_bm_case->report(st);
}
void bm_ryml_json_ievt_ofstream_impl_(bm::State& st, bool nosty=false)
{
    xi::cievtbufs ievt = ievt_parse(nosty);
    std::ofstream os(c4::fs::tmpnam<std::string>());
    for(auto _ : st)
    {
        ievt_emit_stream(ryml::EMIT_JSON, os, ievt);
        reset(os);
    }
    s_bm_case->report(st);
    ievt_destroy(ievt);
}
void bm_ryml_json_tree_ofstream(bm::State& st)
{
    bm_ryml_json_tree_ofstream_impl_(st);
}
void bm_ryml_json_tree_nosty_ofstream(bm::State& st)
{
    bm_ryml_json_tree_ofstream_impl_(st, /*nosty*/true);
}
void bm_ryml_json_ievt_ofstream(bm::State& st)
{
    bm_ryml_json_ievt_ofstream_impl_(st);
}
void bm_ryml_json_ievt_nosty_ofstream(bm::State& st)
{
    bm_ryml_json_ievt_ofstream_impl_(st, /*nosty*/true);
}


void bm_ryml_json_tree_file_impl_(bm::State& st, bool nosty=false)
{
    ryml::Tree tree;
    parse_to_(&tree, nosty);
    std::string name = c4::fs::tmpnam<std::string>();
    FILE *f = fopen(name.c_str(), "wb");
    C4_CHECK(f);
    for(auto _ : st)
    {
        emit_json(tree, f);
        reset(f);
    }
    (void)fclose(f);
    s_bm_case->report(st);
}
void bm_ryml_json_ievt_file_impl_(bm::State& st, bool nosty=false)
{
    xi::cievtbufs ievt = ievt_parse(nosty);
    std::string name = c4::fs::tmpnam<std::string>();
    FILE *f = fopen(name.c_str(), "wb");
    C4_CHECK(f);
    for(auto _ : st)
    {
        ievt_emit_file(ryml::EMIT_JSON, f, ievt);
        reset(f);
    }
    (void)fclose(f);
    s_bm_case->report(st);
    ievt_destroy(ievt);
}
void bm_ryml_json_tree_file(bm::State& st)
{
    bm_ryml_json_tree_file_impl_(st);
}
void bm_ryml_json_tree_nosty_file(bm::State& st)
{
    bm_ryml_json_tree_file_impl_(st, /*nosty*/true);
}
void bm_ryml_json_ievt_file(bm::State& st)
{
    bm_ryml_json_ievt_file_impl_(st);
}
void bm_ryml_json_ievt_nosty_file(bm::State& st)
{
    bm_ryml_json_ievt_file_impl_(st, /*nosty*/true);
}


void bm_ryml_json_tree_str_file_impl_(bm::State& st, bool nosty=false)
{
    ryml::Tree tree;
    parse_to_(&tree, nosty);
    std::string name = c4::fs::tmpnam<std::string>();
    FILE *f = fopen(name.c_str(), "wb");
    C4_CHECK(f);
    std::string str;
    for(auto _ : st)
    {
        emitrs_json(tree, &str);
        ryml::file_put_contents(str, f, name.c_str());
        reset(f);
    }
    (void)fclose(f);
    s_bm_case->report(st);
}
void bm_ryml_json_ievt_str_file_impl_(bm::State& st, bool nosty=false)
{
    xi::cievtbufs ievt = ievt_parse(nosty);
    std::string name = c4::fs::tmpnam<std::string>();
    FILE *f = fopen(name.c_str(), "wb");
    C4_CHECK(f);
    std::string str;
    for(auto _ : st)
    {
        ievt_emitrs(ryml::EMIT_JSON, str, ievt);
        ryml::file_put_contents(str, f, name.c_str());
        reset(f);
    }
    (void)fclose(f);
    s_bm_case->report(st);
    ievt_destroy(ievt);
}
void bm_ryml_json_tree_str_file(bm::State& st)
{
    bm_ryml_json_tree_str_file_impl_(st);
}
void bm_ryml_json_tree_nosty_str_file(bm::State& st)
{
    bm_ryml_json_tree_str_file_impl_(st, /*nosty*/true);
}
void bm_ryml_json_ievt_str_file(bm::State& st)
{
    bm_ryml_json_ievt_str_file_impl_(st);
}
void bm_ryml_json_ievt_nosty_str_file(bm::State& st)
{
    bm_ryml_json_ievt_str_file_impl_(st, /*nosty*/true);
}


void bm_ryml_yaml_tree_str_impl_(bm::State& st, bool nosty=false)
{
    ryml::Tree tree;
    parse_to_(&tree, nosty);
    std::string str;
    for(auto _ : st)
    {
        emitrs_yaml(tree, &str);
    }
    s_bm_case->report(st);
}
void bm_ryml_yaml_ievt_str_impl_(bm::State& st, bool nosty=false)
{
    xi::cievtbufs ievt = ievt_parse(nosty);
    std::string str;
    for(auto _ : st)
    {
        ievt_emitrs(ryml::EMIT_YAML, str, ievt);
    }
    s_bm_case->report(st);
    ievt_destroy(ievt);
}
void bm_ryml_yaml_tree_str(bm::State& st)
{
    bm_ryml_yaml_tree_str_impl_(st);
}
void bm_ryml_yaml_tree_nosty_str(bm::State& st)
{
    bm_ryml_yaml_tree_str_impl_(st, /*nosty*/true);
}
void bm_ryml_yaml_ievt_str(bm::State& st)
{
    bm_ryml_yaml_ievt_str_impl_(st);
}
void bm_ryml_yaml_ievt_nosty_str(bm::State& st)
{
    bm_ryml_yaml_ievt_str_impl_(st, /*nosty*/true);
}


void bm_ryml_json_tree_str_impl_(bm::State& st, bool nosty=false)
{
    ryml::Tree tree;
    parse_to_(&tree, nosty);
    std::string str;
    for(auto _ : st)
    {
        emitrs_json(tree, &str);
    }
    s_bm_case->report(st);
}
void bm_ryml_json_ievt_str_impl_(bm::State& st, bool nosty=false)
{
    xi::cievtbufs ievt = ievt_parse(nosty);
    std::string str;
    for(auto _ : st)
    {
        ievt_emitrs(ryml::EMIT_JSON, str, ievt);
    }
    s_bm_case->report(st);
    ievt_destroy(ievt);
}
void bm_ryml_json_tree_str(bm::State& st)
{
    bm_ryml_json_tree_str_impl_(st);
}
void bm_ryml_json_tree_nosty_str(bm::State& st)
{
    bm_ryml_json_tree_str_impl_(st, /*nosty*/true);
}
void bm_ryml_json_ievt_str(bm::State& st)
{
    bm_ryml_json_ievt_str_impl_(st);
}
void bm_ryml_json_ievt_nosty_str(bm::State& st)
{
    bm_ryml_json_ievt_str_impl_(st, /*nosty*/true);
}


void bm_ryml_yaml_tree_str_reserve_impl_(bm::State& st, bool nosty=false)
{
    ryml::Tree tree;
    parse_to_(&tree, nosty);
    std::string str;
    str.resize(2 * s_bm_case->src.size());
    for(auto _ : st)
    {
        emitrs_yaml(tree, &str);
    }
    s_bm_case->report(st);
}
void bm_ryml_yaml_ievt_str_reserve_impl_(bm::State& st, bool nosty=false)
{
    MAKE_RESIDENT();
    xi::cievtbufs ievt = ievt_parse(nosty);
    std::string str;
    str.resize(3 * s_bm_case->src.size());
    for(auto _ : st)
    {
        ievt_emitrs(ryml::EMIT_YAML, str, ievt);
    }
    s_bm_case->report(st);
    ievt_destroy(ievt);
}
void bm_ryml_yaml_tree_str_reserve(bm::State& st)
{
    bm_ryml_yaml_tree_str_reserve_impl_(st);
}
void bm_ryml_yaml_tree_nosty_str_reserve(bm::State& st)
{
    bm_ryml_yaml_tree_str_reserve_impl_(st, /*nosty*/false);
}
void bm_ryml_yaml_ievt_str_reserve(bm::State& st)
{
    bm_ryml_yaml_ievt_str_reserve_impl_(st);
}
void bm_ryml_yaml_ievt_nosty_str_reserve(bm::State& st)
{
    bm_ryml_yaml_ievt_str_reserve_impl_(st, /*nosty*/false);
}

void bm_ryml_json_tree_str_reserve_impl_(bm::State& st, bool nosty=false)
{
    ryml::Tree tree;
    parse_to_(&tree, nosty);
    std::string str;
    str.resize(3 * s_bm_case->src.size());
    for(auto _ : st)
    {
        emitrs_json(tree, &str);
    }
    s_bm_case->report(st);
}
void bm_ryml_json_ievt_str_reserve_impl_(bm::State& st, bool nosty=false)
{
    MAKE_RESIDENT();
    xi::cievtbufs ievt = ievt_parse(nosty);
    std::string str;
    str.resize(3 * s_bm_case->src.size());
    for(auto _ : st)
    {
        ievt_emitrs(ryml::EMIT_JSON, str, ievt);
    }
    s_bm_case->report(st);
    ievt_destroy(ievt);
}
void bm_ryml_json_tree_str_reserve(bm::State& st)
{
    bm_ryml_json_tree_str_reserve_impl_(st);
}
void bm_ryml_json_tree_nosty_str_reserve(bm::State& st)
{
    bm_ryml_json_tree_str_reserve_impl_(st, /*nosty*/false);
}
void bm_ryml_json_ievt_str_reserve(bm::State& st)
{
    bm_ryml_json_ievt_str_reserve_impl_(st);
}
void bm_ryml_json_ievt_nosty_str_reserve(bm::State& st)
{
    bm_ryml_json_ievt_str_reserve_impl_(st, /*nosty*/false);
}


BENCHMARK(bm_ryml_yaml_ievt_str_reserve);
BENCHMARK(bm_ryml_yaml_ievt_str);
BENCHMARK(bm_ryml_yaml_ievt_ostream);
BENCHMARK(bm_ryml_yaml_ievt_ofstream);
BENCHMARK(bm_ryml_yaml_ievt_file);
BENCHMARK(bm_ryml_yaml_ievt_str_file);

BENCHMARK(bm_ryml_yaml_tree_str_reserve);
BENCHMARK(bm_ryml_yaml_tree_str);
BENCHMARK(bm_ryml_yaml_tree_ostream);
BENCHMARK(bm_ryml_yaml_tree_ofstream);
BENCHMARK(bm_ryml_yaml_tree_file);
BENCHMARK(bm_ryml_yaml_tree_str_file);

BENCHMARK(bm_ryml_yaml_ievt_nosty_str_reserve);
BENCHMARK(bm_ryml_yaml_ievt_nosty_str);
BENCHMARK(bm_ryml_yaml_ievt_nosty_ostream);
BENCHMARK(bm_ryml_yaml_ievt_nosty_ofstream);
BENCHMARK(bm_ryml_yaml_ievt_nosty_file);
BENCHMARK(bm_ryml_yaml_ievt_nosty_str_file);

BENCHMARK(bm_ryml_yaml_tree_nosty_str_reserve);
BENCHMARK(bm_ryml_yaml_tree_nosty_str);
BENCHMARK(bm_ryml_yaml_tree_nosty_ostream);
BENCHMARK(bm_ryml_yaml_tree_nosty_ofstream);
BENCHMARK(bm_ryml_yaml_tree_nosty_file);
BENCHMARK(bm_ryml_yaml_tree_nosty_str_file);


BENCHMARK(bm_ryml_json_ievt_str_reserve);
BENCHMARK(bm_ryml_json_ievt_str);
BENCHMARK(bm_ryml_json_ievt_ostream);
BENCHMARK(bm_ryml_json_ievt_ofstream);
BENCHMARK(bm_ryml_json_ievt_file);
BENCHMARK(bm_ryml_json_ievt_str_file);

BENCHMARK(bm_ryml_json_tree_str_reserve);
BENCHMARK(bm_ryml_json_tree_str);
BENCHMARK(bm_ryml_json_tree_ostream);
BENCHMARK(bm_ryml_json_tree_ofstream);
BENCHMARK(bm_ryml_json_tree_file);
BENCHMARK(bm_ryml_json_tree_str_file);

BENCHMARK(bm_ryml_json_ievt_nosty_str_reserve);
BENCHMARK(bm_ryml_json_ievt_nosty_str);
BENCHMARK(bm_ryml_json_ievt_nosty_ostream);
BENCHMARK(bm_ryml_json_ievt_nosty_ofstream);
BENCHMARK(bm_ryml_json_ievt_nosty_file);
BENCHMARK(bm_ryml_json_ievt_nosty_str_file);

BENCHMARK(bm_ryml_json_tree_nosty_str_reserve);
BENCHMARK(bm_ryml_json_tree_nosty_str);
BENCHMARK(bm_ryml_json_tree_nosty_ostream);
BENCHMARK(bm_ryml_json_tree_nosty_ofstream);
BENCHMARK(bm_ryml_json_tree_nosty_file);
BENCHMARK(bm_ryml_json_tree_nosty_str_file);


#ifdef RYML_HAVE_LIBFYAML
BENCHMARK(bm_fyaml_str_reserve);
BENCHMARK(bm_fyaml_str);
BENCHMARK(bm_fyaml_ostream);
#endif
BENCHMARK(bm_yamlcpp);
BENCHMARK(bm_rapidjson);
BENCHMARK(bm_jsoncpp);
BENCHMARK(bm_nlohmann);

} // namespace anon
