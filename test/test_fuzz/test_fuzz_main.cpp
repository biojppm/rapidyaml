#include <cstdio>
#include <chrono>
#ifndef C4_FS_FS_HPP_
#include <c4/fs/fs.hpp>
#endif
#ifndef TEST_FUZZ_COMMON_H
#include "test_fuzz_common.hpp"
#endif


extern "C" int LLVMFuzzerTestOneInput(const uint8_t *str, size_t len);

namespace {

using cvec = std::vector<char>;
bool quiet = false;
#define fuzzlog(...)                            \
    do {                                        \
        if(!quiet)                              \
            printf(__VA_ARGS__);                \
        (void)fflush(nullptr);                  \
    } while(0)
size_t num_files = 1;
size_t curr_file = 0;
#define CLRLINE "\33[2K\r" // https://stackoverflow.com/questions/1508490/erase-the-current-printed-console-line


namespace stdc = std::chrono;
using clock = stdc::steady_clock;
using usecs = stdc::duration<uint32_t, std::micro>;
using msecs = stdc::duration<uint32_t, std::milli>;
struct stopwatch
{
    clock::time_point tstart;
    stopwatch() noexcept : tstart(clock::now()) {}
    usecs get() const noexcept { return stdc::duration_cast<usecs>(clock::now() - tstart); }
};
struct usecsnum
{
    msecs integral;
    usecs mantissa;
    usecsnum(usecs micros) noexcept
    {
        integral = stdc::duration_cast<msecs>(micros);
        mantissa = micros - integral;
    }
};


void test_one_file(const char *filename, cvec *buf)
{
    const char* basename = c4::to_csubstr(filename).basename().str;
    fuzzlog("%s: [%zu/%zu] ... ", filename, curr_file, num_files);
    C4_CHECK(c4::fs::is_file(filename));
    c4::fs::file_get_contents(filename, buf);
    int ret;
    usecs micros;
    {
        stopwatch sw;
        ret = LLVMFuzzerTestOneInput(reinterpret_cast<const uint8_t*>(buf->data()), buf->size()); // NOLINT
        micros = sw.get();
    }
    if(num_files > 1)
        fuzzlog(CLRLINE ".../%s: [%zu/%zu] ... ", basename, curr_file, num_files);
    fuzzlog("done. exit=%d (%uus)\n", ret, micros.count());
    ++curr_file;
}


void test_directory_files(const char *dirname, cvec *buf)
{
    std::vector<char*> names(256);
    cvec arena(names.size() * 256);
    cvec scratch_(1024);
    c4::fs::maybe_buf<char> scratch;
    c4::fs::EntryList entries;
    printf("%s: reading directory...\n", dirname);
    #ifdef RYML_DBG
    bool enabled_prev = c4::yml::dbg_enabled_();
    c4::yml::dbg_set_enabled_(false);
    #endif
retry:
    {
        stopwatch sw;
        entries = {arena.data(), arena.size(), names.data(), names.size()};
        scratch = {scratch_.data(), scratch_.size()};
        if(!list_entries(dirname, &entries, &scratch))
        {
            names.resize(entries.names.required_size);
            arena.resize(entries.arena.required_size);
            scratch_.resize(scratch.required_size);
            goto retry; //NOLINT
        }
        printf("%s: sorting files...\n", dirname);
        entries.sort();
        num_files = entries.names.required_size;
        usecsnum t = sw.get();
        printf("%s: %zu files found (%u.%03ums). entering directory...\n", dirname, num_files, t.integral.count(), t.mantissa.count());
    }
    {
        stopwatch sw;
        for(const char *filename : entries)
            test_one_file(filename, buf);
        usecsnum t = sw.get();
        printf("%s: tested %zu files (%u.%03ums)\n", dirname, entries.names.required_size, t.integral.count(), t.mantissa.count());
    }
    #ifdef RYML_DBG
    c4::yml::dbg_set_enabled_(enabled_prev);
    #endif
}
} // namespace


int main(int argc, const char *argv[])
{
    if(argc < 2)
    {
        printf("error: missing target file/folder\n");
        return 1;
    }
    cvec buf(4096);
    for(int i = 1; i < argc; ++i)
    {
        c4::csubstr arg = argv[i];
        if(arg == "-q" || arg == "--quiet")
        {
            quiet = true;
            continue;
        }
        if(!c4::fs::path_exists(arg.str))
        {
            printf("%s: path not found\n", arg.str);
            return 1;
        }
        if(c4::fs::is_dir(arg.str))
        {
            test_directory_files(arg.str, &buf);
        }
        else
        {
            test_one_file(arg.str, &buf);
        }
        printf("%s: success!\n", arg.str);
    }
    return 0;
}
