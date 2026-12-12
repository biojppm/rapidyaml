#ifndef C4_YML_DETAIL_KNOWN_KEYS_HPP_
#define C4_YML_DETAIL_KNOWN_KEYS_HPP_

#ifndef C4_YML_RESOLVE_OPTIONS_HPP_
#include "c4/yml/resolve_options.hpp"
#endif
#ifndef C4_YML_DETAIL_SMALL_MAP_HPP_
#include "c4/yml/detail/small_map.hpp"
#endif

#ifndef RYML_KNOWN_KEYS_SSO_SIZE
#define RYML_KNOWN_KEYS_SSO_SIZE (32)
#endif

/** @cond dev */

namespace c4 {
namespace yml {
namespace detail {


struct KnownKeys
{
    using count_type = int32_t;
    using status_bits = uint32_t;

    typedef enum : status_bits { // NOLINT
        ORIGINAL = 1u, ///< key is from member of the target map
        MERGEDIN = 2u, ///< key is from member of an alias (merged-in) map
        CONFLICT = 4u, ///< there are other similar named keys
        MGINANCH = 8u, ///< there are merged-in anchors (maybe in a child of a merged-in element)
    } StatusBits_e;

    struct Entry
    {
        count_type  id;       /// id of the key in the tree/evts arr
        count_type  unqcount; /// count of unique keys when this was added
        count_type  count;    /// count of other keys when this was added
        status_bits status;
    };

    using KnownKeysMap = small_map<csubstr, Entry, RYML_KNOWN_KEYS_SSO_SIZE, /*stable*/true>;
    using UniqueKeys = stack<csubstr>;

public:

    KnownKeysMap   m_known_keys;
    UniqueKeys     m_unique_keys;
    status_bits    m_all_entries;
    ResolveOptions m_opts;

    using KnownKeyRange_ = KnownKeysMap::const_range_type;

public:

    KnownKeys(Callbacks const& cb)
        : m_known_keys(cb)
        , m_unique_keys(cb)
        , m_all_entries()
        , m_opts()
    {}

    void reset(ResolveOptions opts_) noexcept { m_opts = opts_; }

public:

    void start_adding() noexcept
    {
        m_known_keys.clear();
        m_unique_keys.clear();
        m_all_entries = {};
    }

    void add(csubstr key, id_type id, status_bits status) noexcept;

    void adding_is_complete();

    // return the first conflicting key triggering an error according to opts
    Entry const* first_bad_key() const noexcept;

public:

    bool has_key_conflict() const noexcept
    {
        return (m_all_entries & CONFLICT);
    }

    bool has_mergedin_anchors() const noexcept
    {
        return (m_all_entries & MGINANCH);
    }

    bool requires_merge() const noexcept
    {
        return (m_all_entries & (MERGEDIN|MGINANCH)) ||
            ((m_all_entries & CONFLICT) && !m_opts.keep_repeated_keys());
    }

    id_type num_unique_keys() const noexcept
    {
        return m_unique_keys.size();
    }

    Entry const* select(id_type unique_key, KnownKeyRange_ *rng=nullptr) const RYML_NOEXCEPT;
    Entry const* select(csubstr key, KnownKeyRange_ *rng=nullptr) const RYML_NOEXCEPT;
};


// extract pos to be used in the stable sort
C4_ALWAYS_INLINE KnownKeys::count_type getpos(KnownKeys::Entry const& kk) noexcept
{
    return kk.count;
}


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

struct Keymaps
{
    Keymaps();
    ~Keymaps() noexcept;
    Keymaps(Keymaps &&) = default;
    Keymaps(Keymaps const&) = delete;
    Keymaps& operator=(Keymaps &&) = default;
    Keymaps& operator=(Keymaps const&) = delete;

public:

    KnownKeys& push(Callbacks const& cb)
    {
        if C4_LIKELY (m_num_actv < m_num_cted)
            return m_ptr[m_num_actv++];
        grow_(cb);
        RYML_ASSERT_BASIC_CB_(cb, m_num_actv < m_num_cted);
        return m_ptr[m_num_actv++];
    }
    void pop(KnownKeys const& kk)
    {
        RYML_ASSERT_BASIC_CB_(kk.m_known_keys.m_arr.m_callbacks, m_num_actv > 0);
        RYML_ASSERT_BASIC_CB_(kk.m_known_keys.m_arr.m_callbacks, m_num_actv <= m_num_cted);
        RYML_ASSERT_BASIC_CB_(kk.m_known_keys.m_arr.m_callbacks, &kk == &m_ptr[m_num_actv - 1]);
        --m_num_actv; (void)kk;
    }
    void clear()
    {
        m_num_actv = 0;
    }

private:

    void grow_(Callbacks const& cb);
    void destroy_();

public:

    KnownKeys *m_ptr;
    int        m_num_actv; ///< number of active objects
    int        m_num_cted; ///< number of constructed objects
    int        m_cap;      ///< buffer size
};

} // namespace detail
} // namespace yml
} // namespace c4

/** @endcond */

#endif /* C4_YML_DETAIL_KNOWN_KEYS_HPP_ */
