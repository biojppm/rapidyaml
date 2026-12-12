#include <stdio.h>
#include <c4/fs/fs.hpp>
#include <chrono>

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

void test_one_file(const char *filename, cvec *buf)
{
    const char* basename = c4::to_csubstr(filename).basename().str;
    fuzzlog("%s: [%zu/%zu] ... ", filename, curr_file, num_files);
    C4_CHECK(c4::fs::is_file(filename));
    c4::fs::file_get_contents(filename, buf);
    namespace stdc = std::chrono;
    using clock = stdc::steady_clock;
    using duration = stdc::duration<uint32_t, std::micro>;
    auto tstart = clock::now();
    int ret = LLVMFuzzerTestOneInput(reinterpret_cast<const uint8_t*>(buf->data()), buf->size());
    duration micros = stdc::duration_cast<duration>(clock::now() - tstart);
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
retry:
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
    printf("%s: %zu files found. entering directory...\n", dirname, num_files);
    for(const char *filename : entries)
        test_one_file(filename, buf);
    printf("%s: tested %zu files\n", dirname, entries.names.required_size);
}
} // namespace


int main(int argc, const char *argv[])
{
    if(argc < 2)
    {
        printf("error: missing target file/folder\n");
        return 1;
    }
    if(!c4::fs::path_exists(argv[1]))
    {
        printf("%s: path not found\n", argv[1]);
        return 1;
    }
    cvec buf(4096);
    if(c4::fs::is_dir(argv[1]))
    {
        test_directory_files(argv[1], &buf);
    }
    else
    {
        test_one_file(argv[1], &buf);
    }
    printf("%s: success!\n", argv[1]);
    return 0;
}
