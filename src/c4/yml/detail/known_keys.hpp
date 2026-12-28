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
        FROMFLOW = 8u, ///< key is from a flow map (only used when merging events)
    } StatusBits_e;

    struct Entry
    {
        count_type  id;       /// id of the key in the tree/evts arr
        count_type  unqcount; /// count of unique keys when this was added
        count_type  count;    /// count of other keys when this was added
        status_bits status;
    };

    using UniqueKeys = stack<csubstr>;
    using KnownKeysMap = small_map<csubstr, Entry, RYML_KNOWN_KEYS_SSO_SIZE, /*stable*/true>;
    using KeyEntry = KnownKeysMap::value_type;

public:

    KnownKeysMap   m_known_keys;
    UniqueKeys     m_unique_keys;
    status_bits    m_all_entries;
    ResolveOptions m_opts;

    using KnownKeyRange_ = KnownKeysMap::const_range_type;
    using KnownKeyIdRange_ = small_map_range<id_type>;

public:

    KnownKeys(Callbacks const& cb) // NOLINT(*explicit*)
        : m_known_keys(cb)
        , m_unique_keys(cb)
        , m_all_entries()
        , m_opts()
    {}

    void opts(ResolveOptions opts_) noexcept { m_opts = opts_; }

    void clear()
    {
        m_known_keys.clear();
        m_unique_keys.clear();
        m_all_entries = {};
    }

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

    bool requires_merge() const noexcept
    {
        return (m_all_entries & MERGEDIN) ||
            ((m_all_entries & CONFLICT) && !m_opts.keep_repeated_keys());
    }

    id_type num_unique_keys() const noexcept
    {
        return m_unique_keys.size();
    }

public:

    id_type select(id_type unique_key, KnownKeyIdRange_ *rng=nullptr) const RYML_NOEXCEPT;
    id_type select(csubstr key, KnownKeyIdRange_ *rng=nullptr) const RYML_NOEXCEPT;

    KeyEntry const& kv(id_type id) const RYML_NOEXCEPT { return m_known_keys.m_arr[id]; }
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

    using keymap_id = int;

public:

    // this class works with indices because merges can be nested,
    // causing a resize of this array, and thus cause clients to have
    // stale data if they held a pointer while this is resized.

    C4_ALWAYS_INLINE KnownKeys& get(keymap_id id) const RYML_NOEXCEPT { RYML_ASSERT_BASIC_(id < m_num_actv); return m_ptr[id]; }
    C4_ALWAYS_INLINE KnownKeys const& cget(keymap_id id) const RYML_NOEXCEPT { RYML_ASSERT_BASIC_(id < m_num_actv); return m_ptr[id]; }

    keymap_id push(Callbacks const& cb)
    {
        if C4_LIKELY (m_num_actv < m_num_cted)
            return m_num_actv++;
        grow_(cb);
        RYML_ASSERT_BASIC_CB_(cb, m_num_actv < m_num_cted);
        return m_num_actv++;
    }
    void pop(keymap_id id)
    {
        RYML_ASSERT_BASIC_(id + 1 == m_num_actv);(void)id;
        RYML_ASSERT_BASIC_(m_num_actv > 0);
        RYML_ASSERT_BASIC_(m_num_actv <= m_num_cted);
        --m_num_actv;
    }
    void clear()
    {
        m_num_actv = 0;
    }

public:

    void grow_(Callbacks const& cb);
    void destroy_(Callbacks const& cb) noexcept;

public:

    KnownKeys *m_ptr;
    keymap_id  m_num_actv; ///< number of active objects
    keymap_id  m_num_cted; ///< number of constructed objects
    keymap_id  m_cap;      ///< buffer size
};

} // namespace detail
} // namespace yml
} // namespace c4

/** @endcond */

#endif /* C4_YML_DETAIL_KNOWN_KEYS_HPP_ */
