#ifdef RYML_SINGLE_HEADER
#include <ryml_all.hpp>
#else
#include <c4/yml/std/vector.hpp>
#include <c4/yml/detail/print.hpp>
#include <c4/yml/parse.hpp>
#include <c4/yml/emit.hpp>
#include <c4/yml/file.hpp>
#include <c4/yml/common.hpp>
#include <c4/yml/parse_engine.hpp>
#include <c4/yml/error.def.hpp>
#include <c4/yml/extra/ievt/ievt_parse_handler.hpp>
#include <c4/yml/extra/ievt/ievt_resolver.hpp>
#include <c4/yml/extra/ievt/ievt_emitter.hpp>
#include <c4/yml/extra/ievt/ievt_emitter.def.hpp>
#include <c4/yml/extra/ievt/ievt_utils.hpp>
#include <c4/yml/extra/ievt/ievt_to_testsuite.hpp>
// to use the ievt emitter:
#include <c4/yml/writer_buf.hpp>
#include <c4/yml/writer_file.hpp>
#endif
#include <testsuite/testsuite_events.hpp>
#include <c4/fs/fs.hpp>

#include <cstdio>
#include <chrono>

#ifdef C4_EXCEPTIONS
#include <stdexcept>
#else
#include <csetjmp>
std::jmp_buf jmp_env = {};
c4::csubstr jmp_msg = {};
#endif


C4_SUPPRESS_WARNING_PUSH
C4_SUPPRESS_WARNING_GCC_CLANG("-Wold-style-cast")
C4_SUPPRESS_WARNING_GCC("-Wuseless-cast")
C4_SUPPRESS_WARNING_CLANG("-Wdeprecated-declarations") // fopen is deprecated
C4_SUPPRESS_WARNING_MSVC(4996) // This function or variable may be unsafe


//-----------------------------------------------------------------------------

using namespace c4;
using namespace c4::yml;

namespace /*anon*/ {

using charbuf = std::vector<char>;

template<class T>
void read_arg(csubstr arg, csubstr arglong, T *var)
{
    if(!from_chars(arg, var))
        RYML_ERR_BASIC_("{}: could not read '{}'", arglong, arg);
}
bool is_arg0(csubstr arg, csubstr argshort, csubstr arglong) noexcept
{
    return (arg == argshort) || (arg == arglong);
}
bool is_arg1(csubstr arg, csubstr argshort, csubstr arglong, int i, int argc)
{
    if(is_arg0(arg, argshort, arglong))
    {
        if(i + 2 >= argc)
            RYML_ERR_BASIC_("missing argument value: {}", arg);
        return true;
    }
    return false;
}
struct Args
{
    csubstr filename = "-";
    csubstr output = {};
    id_type reserve_size = {};
    bool parse_as_json = false;
    bool resolve_tags = false;
    bool resolve_refs = false;
    bool keep_refs = false;
    bool clear_sty = false;
    bool print_tree = false;
    bool quiet = false;
    bool testsuite = false;
    bool emit_as_json = false;
    bool emit_to_string = false;
    bool ievt_parser = false;
    bool timed_sections = false;
};
bool handle_arg(int argc, const char *argv[], int &i, Args &args)
{
    csubstr arg = to_csubstr(argv[i]);
    if /**/(is_arg1(arg, "-e" , "--reserve"   , i, argc)) read_arg(argv[++i], "--reserve", &args.reserve_size);
    else if(is_arg1(arg, "-o" , "--output"    , i, argc)) args.output = argv[++i];
    else if(is_arg0(arg, "-rt", "--resolve-tags"       )) args.resolve_tags = true;
    else if(is_arg0(arg, "-rr", "--resolve-refs"       )) args.resolve_refs = true;
    else if(is_arg0(arg, "-r" , "--resolve"            )) args.resolve_refs = args.resolve_tags = true;
    else if(is_arg0(arg, "-k" , "--keep-refs"          )) args.keep_refs = true;
    else if(is_arg0(arg, "-c" , "--clear-sty"          )) args.clear_sty = true;
    else if(is_arg0(arg, "-p" , "--print-tree"         )) args.print_tree = true;
    else if(is_arg0(arg, "-q" , "--quiet"              )) args.quiet = true;
    else if(is_arg0(arg, "-j" , "--json"               )) args.emit_as_json = true;
    else if(is_arg0(arg, "-u" , "--testsuite"          )) args.testsuite = true;
    else if(is_arg0(arg, "-s" , "--string"             )) args.emit_to_string = true;
    else if(is_arg0(arg, "-t" , "--timed"              )) args.timed_sections = true;
    else if(is_arg0(arg, "-i" , "--ints"               )) args.ievt_parser = true;
    else if(is_arg0(arg, "-jp", "--json-parse"         )) args.parse_as_json = true;
    else return false;
    return true;
}
void print_usage(const char *exename)
{
    const Args defs = {};
    (void)fprintf(stderr, R"(usage:

   %s <options> <path/to/file.yaml>

Parse yaml from file (or stdin when file is `-`) and emit to stdout.

Options:

  -h,--help              print this message
  -e <N>,--reserve <N>   reserve before parsing (default: N=%d):
                             0: do not reserve
                             1: reserve by estimating size
                             all other values: reserve with value
  -i,--ievt,--ints       use the ievt parser, and print the ievt events (default: %s)
  -jp,--json-parse       parse in json mode (default: %s)
  -rt,--resolve-tags     resolve tags (default: %s)
  -rr,--resolve-refs     resolve references (default: %s)
  -r,--resolve           resolve tags and references (default: %s)
  -k,--keep-refs         keep refs and anchors after resolving (default: %s)
  -c,--clear-sty         clear styles before emitting (default: %s)
  -p,--print-tree        print parsed rapidyaml tree/ievts before emitting (default: %s)
  -q,--quiet             do not emit (default: %s)
  -j,--json              emit json instead of yaml (default: %s)
  -u,--testsuite         emit yaml test suite events (default: %s)
  -s,--string            emit to string before dumping to stdout/file.
                         otherwise, emit directly to stdout (default: %s)
  -t,--timed             time sections (print timings to stderr) (default: %s)
  -o,--output <filename> emit to the given filename (default: %s)

)",
            to_csubstr(exename).basename().str,
            (int)defs.reserve_size,
            defs.ievt_parser ? "ievt parser" : "tree parser",
            defs.parse_as_json ? "parse as json" : "parse as yaml",
            defs.resolve_tags ? "resolve tags" : "do not resolve tags",
            defs.resolve_refs ? "resolve refs" : "do not resolve refs",
            defs.resolve_tags && defs.resolve_refs ? "yes" : "no",
            defs.keep_refs ? "keep refs" : "remove refs",
            defs.clear_sty ? "clear styles" : "do not clear styles",
            defs.print_tree ? "print tree" : "do not print tree",
            defs.quiet ? "do not emit" : "emit",
            defs.emit_as_json ? "emit as json" : "emit as yaml",
            defs.testsuite ? "emit to testsuite" : "no",
            defs.emit_to_string ? "emit to string" : "no",
            defs.timed_sections ? "show timings" : "no",
            defs.output.empty() ? "emit to stdout" : defs.output.str
        );
}
bool timing_enabled = false;
bool parse_args(int argc, const char *argv[], Args &args)
{
    args = {};
    args.filename = to_csubstr(argv[argc - 1]);
    for(int i = 1; i < argc; ++i)
    {
        csubstr arg = to_csubstr(argv[i]);
        if(handle_arg(argc, argv, i, args))
        {
            ;
        }
        else if(is_arg0(arg, "-h", "--help"))
        {
            print_usage(argv[0]);
            return false;
        }
        else if(i+1 < argc)
        {
            print_usage(argv[0]); RYML_ERR_BASIC_("unknown argument: {}", arg);
        }
    }
    if(argc < 2)
    {
        print_usage(argv[0]); RYML_ERR_BASIC_("missing filename (use - to read from stdin)"); // LCOV_EXCL_LINE --- lcov fail!
    }
    timing_enabled = args.timed_sections;
    args.filename = to_csubstr(argv[argc - 1]);
    if(args.filename == "-") args.filename = "stdin";
    return true;
}

void read_file(csubstr filename, charbuf *buf)
{
    buf->clear();
    if(filename == "stdin") // read from stdin
    {
        stdin_get_contents(buf);
    }
    else
    {
        if(!fs::path_exists(filename.str))
            RYML_ERR_BASIC_("file not found: {} (cwd={})", filename, fs::cwd<charbuf>()); // LCOV_EXCL_LINE --- lcov fail!
        file_get_contents(buf, filename.str);
    }
}

void dump(csubstr s, FILE *out)
{
    if(s.len)
        fwrite(s.str, 1, s.len, out); // NOLINT
    fflush(out); // NOLINT
}
void dump(charbuf const& s, FILE *out)
{
    dump(to_csubstr(s), out);
}
void dump2stderr(csubstr s)
{
    dump(s, stderr);
}
struct withfile_ // NOLINT
{
    FILE *file;
    withfile_(withfile_ const&) = delete;
    withfile_(const char* filename) : file(fopen(filename, "wb")) {} // NOLINT
    ~withfile_() noexcept { if(file) (void)fclose(file); }
};
template<class Fn>
void dump2file(const char* filename, Fn &&fn)
{
    withfile_ wf(filename);
    if(!wf.file)
        RYML_ERR_BASIC_("could not open file: {}", filename);
    std::forward<Fn>(fn)(wf.file);
}

void throwerr(csubstr msg)
{
    fflush(nullptr); // NOLINT
    C4_IF_EXCEPTIONS(
        throw std::runtime_error({msg.str, msg.len});
        ,
        jmp_msg.assign(msg.str, msg.len);
        std::longjmp(jmp_env, 1);
        );
}

Callbacks create_custom_callbacks()
{
    return Callbacks{}
        .set_allocate([](size_t len, void* , void *){
            return malloc(len);
        })
        .set_free([](void* mem, size_t, void *){
            free(mem);
        })
        .set_error_basic([](csubstr msg, ErrorDataBasic const& errdata, void *){
            err_basic_format(dump2stderr, msg, errdata);
            throwerr(msg);
        })                        // LCOV_EXCL_LINE
        .set_error_parse([](csubstr msg, ErrorDataParse const& errdata, void *){
            err_parse_format(dump2stderr, msg, errdata);
            throwerr(msg);
        })                        // LCOV_EXCL_LINE
        .set_error_visit([](csubstr msg, ErrorDataVisit const& errdata, void *){
            err_visit_format(dump2stderr, msg, errdata);
            throwerr(msg);
        });
}


#define TS(name) timed_section C4_XCAT(C4_XCAT(name, __LINE__), _)(#name)
#define TSB(name, numbytes) timed_section C4_XCAT(C4_XCAT(name, __LINE__), _)(#name, numbytes)
struct timed_section // NOLINT
{
    using myclock = std::chrono::steady_clock;
    using msecs = std::chrono::duration<double, std::milli>;

    csubstr name;
    size_t num_bytes;
    myclock::time_point start;

    msecs since() const { return myclock::now() - start; }
    timed_section(csubstr name_, size_t num_bytes_=0) noexcept
        : name(name_)
        , num_bytes(num_bytes_)
        , start(timing_enabled ? myclock::now() : myclock::time_point{})
    {}
    ~timed_section() noexcept
    {
        if(timing_enabled)
        {
            const auto time = since().count();
            fprintf(stderr, "%.6fms: %.*s", time, (int)name.len, name.str); // NOLINT
            if(num_bytes)
                fprintf(stderr, " %.1fMB/s %zukB", ((double)num_bytes * 1.e-6) / (time * 1.e-3), num_bytes >> 10); // NOLINT
            fprintf(stderr, "\n"); // NOLINT
            fflush(stderr); // NOLINT
        }
    }
};

void ievt_emit_file(EmitType_e ty, FILE *f, extra::ievt::cievtbufs ints, EmitOptions opts={})
{
    extra::ievt::IevtEmitter<WriterFile> em(opts, f);
    em.emit_as(ty, ints);
}
size_t ievt_emit_buf(EmitType_e ty, substr buf, extra::ievt::cievtbufs ints, EmitOptions opts={})
{
    extra::ievt::IevtEmitter<WriterBuf> em(opts, buf);
    em.emit_as(ty, ints);
    return em.get_result(/*err_on_excess*/false).len;
}
template<class Container>
void ievt_emitrs(EmitType_e ty, Container &result, extra::ievt::cievtbufs ints, EmitOptions opts={})
{
    TSB(ievt_emitrs, ints.src.len);
    result.resize(result.capacity());
    size_t len = result.size();
    size_t req = ievt_emit_buf(ty, to_substr(result), ints, opts);
    result.resize(req);
    if(req > len)
    {
        TSB(ievt_emitrs_retry, ints.src.len);
        size_t now = ievt_emit_buf(ty, to_substr(result), ints, opts);
        RYML_CHECK_BASIC_(now <= req);
    }
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

void process_file_tree(Args const& args, ParseOptions opts, substr contents)
{
    TSB(process_file_tree, contents.len);
    Tree tree(get_callbacks());
    if(args.reserve_size)
    {
        TSB(tree_reserve, contents.len);
        id_type cap = args.reserve_size;
        if(args.reserve_size == 1)
        {
            TSB(estimate_capacity, contents.len);
            cap = estimate_tree_capacity(to_csubstr(contents));
        }
        tree.reserve(cap);
        if(args.timed_sections)
            fprintf(stderr, "tree: reserving capacity=%zu\n", (size_t)cap); // NOLINT
    }
    {
        TSB(parse_yml, contents.len);
        if(!args.parse_as_json)
            parse_in_place(args.filename, to_substr(contents), &tree, opts);
        else
            parse_json_in_place(args.filename, to_substr(contents), &tree, opts);
    }
    if(args.clear_sty)
    {
        TSB(clear_sty, contents.len);
        tree.clear_style(tree.root_id(), /*recursive*/true);
    }
    if(args.print_tree)
    {
        TSB(print_tree_original, contents.len);
        print_tree(args.filename.str, tree); // safe because we are getting from argv which is zero-terminated
    }
    if(args.resolve_refs)
    {
        TSB(resolve_refs, contents.len);
        tree.resolve();
        if(args.print_tree)
        {
            TS(print_tree_resolved);
            print_tree("resolved tree", tree);
        }
    }
    charbuf output;
    if(args.reserve_size)
        output.resize(contents.len * 2);
    if(args.testsuite)
    {
        {
            TSB(tsevts, contents.len);
            emit_events_from_tree(&output, tree);
        }
        if(!args.quiet)
        {
            TSB(tsevts_print, output.size());
            dump(output, stdout);
        }
    }
    else if(args.emit_to_string)
    {
        {
            TSB(emit_to_buffer, contents.len);
            if(!args.emit_as_json)
                emitrs_yaml(tree, &output);
            else
                emitrs_json(tree, &output);
        }
        if(!args.quiet)
        {
            TSB(print_buf_stdout, output.size());
            dump(output, stdout);
        }
    }
    else if(!args.quiet)
    {
        if(args.output.empty())
        {
            TSB(emit_to_stdout, contents.len);
            if(!args.emit_as_json)
                emit_yaml(tree);
            else
                emit_json(tree);
        }
        else
        {
            dump2file(args.output.str, [&](FILE *file){
                TSB(emit_to_file, contents.len);
                if(!args.emit_as_json)
                    emit_yaml(tree, file);
                else
                    emit_json(tree, file);
            });
        }
    }
}


void process_file_ievt(Args const& args, ParseOptions opts, substr contents)
{
    TS(process_file_ievt);
    using namespace extra::ievt;
    ParseHandlerIevt<true> handler;
    ParseEngine<ParseHandlerIevt<true>> parser(&handler, opts);
    handler.reset(contents);
    if(args.reserve_size)
    {
        TSB(reserve, contents.len);
        id_type cap = args.reserve_size;
        if(args.reserve_size == 1)
        {
            TSB(estimate_size, contents.len);
            cap = (id_type)extra::ievt::ievt_estimate_events_size(to_csubstr(contents));
        }
        handler.reserve_evts((extra::ievt::evt_size)cap);
        handler.reserve_arena(contents.len);
        if(args.timed_sections)
            fprintf(stderr, "ievt: reserving capacity=%zu\n", (size_t)cap); // NOLINT
    }
    {
        TSB(parse_ievt, contents.len);
        if(!args.parse_as_json)
            parser.parse_in_place_ev(args.filename, contents);
        else
            parser.parse_json_in_place_ev(args.filename, contents);
    }
    ievtbufs ints = {};
    handler.get_buffers(&ints, /*transfer_ownership*/true);
    EmitType_e ety = args.emit_as_json ? EMIT_JSON : EMIT_YAML;
    if(args.clear_sty)
    {
        TSB(clear_sty, contents.len);
        namespace xi = extra::ievt;
        enum : xi::evt_bits { // NOLINT
            stymask = xi::PLAI|xi::SQUO|xi::DQUO|xi::LITL|xi::FOLD,
        };
        for(xi::evt_size pos = 0; pos < ints.evts.len; pos = xi::nextpos(ints.evts.ptr, pos))
            ints.evts.ptr[pos] &= ~stymask;
    }
    if(args.print_tree)
    {
        TSB(print_ievt, contents.len);
        ievt_print(ints);
    }
    if(args.resolve_refs)
    {
        TSB(resolve_refs, contents.len);
        IevtResolver resolver;
        ievtbuf resolved = {};
        resolver.resolve_resize(ints, &resolved);
        // replace the events
        if(resolved.ptr != ints.evts.ptr)
            extra::ievt::detail::destroy(ints.evts, get_callbacks());
        ints.evts = resolved;
        if(args.print_tree)
        {
            TS(print_ievt_resolved);
            ievt_print(ints);
        }
    }
    charbuf output;
    if(args.reserve_size)
        output.resize(contents.len * 2);
    if(args.testsuite)
    {
        {
            TSB(tsevts, contents.len);
            extra::ievt::ievt_to_testsuite(ints, &output);
        }
        if(!args.quiet)
        {
            TSB(tsevts_print, output.size());
            dump(output, stdout);
        }
    }
    else if(args.emit_to_string)
    {
        {
            TSB(emit_to_buffer, contents.len);
            ievt_emitrs(ety, output, ints);
        }
        if(!args.quiet)
        {
            TSB(print_buf_stdout, output.size());
            dump(output, stdout);
        }
    }
    else if(!args.quiet)
    {
        if(args.output.empty())
        {
            TSB(emit_to_stdout, contents.len);
            ievt_emit_file(ety, stdout, ints);
        }
        else
        {
            dump2file(args.output.str, [&](FILE *file){
                TSB(emit_to_file, contents.len);
                ievt_emit_file(ety, file, ints);
            });
        }
    }
    extra::ievt::detail::destroy(ints.evts, get_callbacks());
    ints.arena = yml::detail::destroy(ints.arena, get_callbacks());
}
} // namespace /*anon*/


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

int main(int argc, const char *argv[])
{
    charbuf contents;
    set_callbacks(create_custom_callbacks());
    C4_IF_EXCEPTIONS_(try, if(setjmp(jmp_env) == 0))
    {
        Args args;
        if(!parse_args(argc, argv, args))
            return 0;
        ParseOptions opts;
        if(args.resolve_tags)
            opts = opts.resolve_tags(true)
                       .resolve_tags_all(true);
        {
            TS(read_file);
            read_file(args.filename, &contents);
        }
        if(args.ievt_parser)
            process_file_ievt(args, opts, to_substr(contents));
        else
            process_file_tree(args, opts, to_substr(contents));
    }
    C4_IF_EXCEPTIONS_(catch(std::exception const& exc), else)
    {
        C4_IF_EXCEPTIONS(
            dump2stderr(to_csubstr(exc.what()));
        ,
            dump2stderr(to_csubstr(jmp_msg));
        );
        return 1;
    }
    return 0;
}

C4_SUPPRESS_WARNING_POP
