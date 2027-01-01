#ifndef C4_YML_TREE_RESOLVER_HPP_
#include "c4/yml/tree_resolver.hpp"
#endif
#ifndef C4_YML_TREE_HPP_
#include "c4/yml/tree.hpp"
#endif
#ifndef C4_YML_DETAIL_LOOKUP_ANCHOR_HPP_
#include "c4/yml/detail/lookup_anchor.hpp"
#endif
#ifndef C4_YML_DETAIL_EMIT_SCALAR_HPP_
#include "c4/yml/detail/emit_scalar.hpp"
#endif
#ifndef C4_YML_DETAIL_DBGPRINT_HPP_
#include "c4/yml/detail/dbgprint.hpp"
#endif

#ifdef RYML_DBG
#ifndef C4_YML_DETAIL_PRINT_HPP_
#include "c4/yml/detail/print.hpp"
#endif
#define rymlwithdbg_(...) __VA_ARGS__
#else
#define rymlwithdbg_(...)
#define _c4dbg_tree(...)
#define _c4dbg_node(...)
#endif


namespace c4 {
namespace yml {

/** @cond dev */

TreeResolver::TreeResolver(Callbacks const& cb)
    : m_anchors(cb)
    , m_known_keys(cb)
    , m_tree(nullptr)
    , m_opts()
    , m_size_limit()
{
    #if RYML_USE_ASSERT
    ResolveParams p = {};
    C4_SUPPRESS_WARNING_GCC_WITH_PUSH("-Wuseless-cast")
    RYML_ASSERT_BASIC_CB_(cb, m_anchors.m_small_limit == static_cast<id_type>(p.anchor_map_linear_threshold));
    RYML_ASSERT_BASIC_CB_(cb, m_known_keys.m_known_keys.m_small_limit == static_cast<id_type>(p.known_keys_linear_threshold));
    C4_SUPPRESS_WARNING_GCC_POP
    #endif
}

void TreeResolver::reset_(Tree *t_, ResolveOptions const& opts, ResolveParams const& p)
{
    m_tree = t_;
    m_opts = opts;
    m_size_limit = m_opts.max_size(m_tree->size());
    m_anchors.clear();
    m_anchors.m_small_limit = static_cast<id_type>(p.anchor_map_linear_threshold);
    m_known_keys.clear();
    m_known_keys.opts(m_opts);
    m_known_keys.m_known_keys.m_small_limit = static_cast<id_type>(p.known_keys_linear_threshold);
    grow_branch_size_mem_();
}

void TreeResolver::grow_branch_size_mem_()
{
    id_type curr = m_branch_size.size();
    id_type next = m_tree->capacity();
    m_branch_size.resize(next);
    for(id_type i = curr; i < next; ++i)
        m_branch_size[i] = 0;
}

id_type TreeResolver::branch_size_(id_type node)
{
    C4_SUPPRESS_WARNING_GCC_WITH_PUSH("-Wuseless-cast")
    RYML_ASSERT_BASIC_CB_(m_tree->m_callbacks, node < m_branch_size.size());
    uint32_t sz = m_branch_size[node];
    if(!sz)
    {
        sz = 1;
        for(id_type ch = m_tree->first_child(node); ch != NONE; ch = m_tree->next_sibling(ch))
            sz += static_cast<uint32_t>(branch_size_(ch));
        m_branch_size[node] = sz;
    }
    return static_cast<id_type>(sz);
    C4_SUPPRESS_WARNING_GCC_POP
}

void TreeResolver::check_size_limit_(id_type node_to_dup)
{
    if(!m_size_limit)
        return;
    const id_type next_size = m_tree->size() + branch_size_(node_to_dup);
    _c4dbgpf("tree_size={} target={} branch_size={} next_size={} limit={} mult={}",
             m_tree->size(), node_to_dup, branch_size_(node_to_dup), next_size, m_size_limit, m_opts.max_size_multiplier());
    if C4_UNLIKELY(next_size > m_size_limit)
         RYML_ERR_VISIT_CB_(m_tree->m_callbacks, m_tree, node_to_dup, "aliasing would exceed max size limit");
}

bool TreeResolver::is_merge_elm_(id_type child) const
{
    NodeType ty = m_tree->type(child);
    if(ty.is_key_quoted() || m_tree->key(child) != "<<")
    {
        return false;
    }
    else if(ty.is_val_ref())
    {
        return true;
    }
    else if(ty.is_seq())
    {
        bool has_merge_elms = false;
        for(id_type gch = m_tree->first_child(child); gch != NONE; gch = m_tree->next_sibling(gch))
        {
            if(m_tree->is_val_ref(gch))
                has_merge_elms = true;
            else if(has_merge_elms)
                RYML_ERR_VISIT_CB_(m_tree->m_callbacks, m_tree, gch, "malformed ref in inheriting seq");
        }
        return has_merge_elms;
    }
    return false;
}

namespace {

bool parent_is_flow(Tree const* tree, id_type node)
{
    return tree->has_parent(node) && tree->is_flow(tree->parent(node));
}

void adapt_plain(Tree *tree, id_type node, bool as_key, bool flow)
{
    const char quote = detail::plain_scalar_quote_(as_key ? tree->key(node) : tree->val(node), as_key, flow);
    if(quote && as_key)
        tree->set_key_style(node, quote == '"' ? KEY_DQUO : KEY_SQUO);
    else if(quote)
        tree->set_val_style(node, quote == '"' ? VAL_DQUO : VAL_SQUO);
}

// quote the plain scalars of a node merged from another map, when needed
void adapt_plain_merged(Tree *tree, id_type node, id_type src)
{
    // scalars from another flow map can stay as they are
    const bool flow = parent_is_flow(tree, node) && !parent_is_flow(tree, src);
    if(tree->is_key_plain(node))
        adapt_plain(tree, node, /*as_key*/true, flow);
    if(tree->is_val_plain(node))
        adapt_plain(tree, node, /*as_key*/false, flow);
}

} // namespace

id_type TreeResolver::insert_merge_node_(id_type dst_map, id_type ref_node, id_type after, id_type visit_count)
{
    C4_SUPPRESS_WARNING_PUSH
    C4_SUPPRESS_WARNING_CLANG("-Wnull-dereference")
    #if defined(__GNUC__) && __GNUC__ >= 6
    C4_SUPPRESS_WARNING_GCC("-Wnull-dereference")
    #endif
    RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, m_tree->is_val_ref(ref_node), m_tree, ref_node);
    AnchorData const* anchor = lookup_anchor_(ref_node, visit_count, m_tree->val_ref(ref_node));
    RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, !!anchor, m_tree, ref_node);
    RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, anchor, m_tree, ref_node); // this must have been checked before
    RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, m_tree->is_map(anchor->node), m_tree, anchor->node);
    check_size_limit_(anchor->node);
    for(id_type ch = m_tree->first_child(anchor->node); ch != NONE; ch = m_tree->next_sibling(ch))
    {
        after = m_tree->duplicate(ch, dst_map, after);
        adapt_plain_merged(m_tree, after, ch);
        remove_anchors_tree_only_(after);
    }
    grow_branch_size_mem_();
    return after;
    C4_SUPPRESS_WARNING_POP
}

bool TreeResolver::add_keys_mergedin_(id_type ref_node, id_type visit_count)
{
    RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, m_tree->is_val_ref(ref_node), m_tree, ref_node);
    AnchorData const* anchor = lookup_anchor_(ref_node, visit_count, m_tree->val_ref(ref_node));
    if(!anchor)
        return false;
    if C4_LIKELY (m_tree->is_map(anchor->node))
    {
        for(id_type ch = m_tree->first_child(anchor->node); ch != NONE; ch = m_tree->next_sibling(ch))
            m_known_keys.add(m_tree->key(ch), ch, detail::KnownKeys::MERGEDIN);
        return true;
    }
    RYML_ERR_VISIT_CB_(m_tree->m_callbacks, m_tree, anchor->node, "merge elements must be maps");
}

void TreeResolver::insert_without_merge_(id_type node, id_type visit_count)
{
    RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, m_tree->is_map(node), m_tree, node);
    // when set to keep all keys, it's simpler: just insert the full
    // merge element targets in place
    id_type after = NONE;
    for(id_type ch = m_tree->first_child(node); ch != NONE; ++visit_count)
    {
        if(!is_merge_elm_(ch))
        {
            visit_count += branch_size_(ch);
            ch = m_tree->next_sibling(ch);
        }
        else
        {
            after = ch;
            if(m_tree->has_val(ch))
            {
                after = insert_merge_node_(node, ch, after, visit_count); // NOLINT(*deadcode.DeadStores)
            }
            else
            {
                RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, m_tree->is_seq(ch), m_tree, ch);
                for(id_type gch = m_tree->first_child(ch); gch != NONE; gch = m_tree->next_sibling(gch))
                    after = insert_merge_node_(node, gch, after, visit_count);
            }
            // now remove the merge element
            // but watchout the loop continuation!
            id_type to_remove = ch;
            ch = m_tree->next_sibling(ch);
            m_tree->remove(to_remove);
        }
    }
}

bool TreeResolver::requires_merge_(id_type node, id_type visit_count)
{
    RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, m_tree->is_map(node), m_tree, node);
    _c4dbgpf("reqmerge[{}]: ...", node);
    if(!m_opts.merge_always() && !has_merge_elms_(node))
    {
        _c4dbgpf("reqmerge[{}]: no need.", node);
        return false;
    }
    rymlwithdbg_(id_type nch = m_tree->num_children(node), chcount = 0;)
    _c4dbgpf("reqmerge[{}]: keymap needed. #children={} treesz={}", node, nch, m_tree->size());
    m_known_keys.start_adding();
    for(id_type ch = m_tree->first_child(node); ch != NONE; rymlwithdbg_(++chcount))
    {
        _c4dbgpf("reqmerge[{}]: ch={} #={}/{}. vcount={}. #entries={}, key={}", node, ch, chcount, nch, visit_count, m_known_keys.m_known_keys.m_arr.m_size, prs_(m_tree->key(ch)));
        if(!is_merge_elm_(ch))
        {
            _c4dbgpf("reqmerge[{}]: ch={} #={}/{}. vcount={} is a vanilla key={}", node, ch, chcount, nch, visit_count, prs_(m_tree->key(ch)));
            m_known_keys.add(m_tree->key(ch), ch, detail::KnownKeys::ORIGINAL);
            visit_count += branch_size_(ch);
            ch = m_tree->next_sibling(ch);
        }
        else
        {
            _c4dbgpf("reqmerge[{}]: ch={} #={}/{}. vcount={} is mergeelm!", node, ch, chcount, nch, visit_count);
            NodeType ty = m_tree->type(ch);
            bool has_all_anchors = true;
            if(ty.has_val()) // it's a merge node `<<: *a`
            {
                has_all_anchors = add_keys_mergedin_(ch, visit_count++);
            }
            else // it's a merge node `<<: [*a,*b]`
            {
                RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, ty.is_seq(), m_tree, ch);
                ++visit_count;
                for(id_type gch = m_tree->first_child(ch); gch != NONE; gch = m_tree->next_sibling(gch))
                {
                    if C4_LIKELY (m_tree->is_val_ref(gch))
                    {
                        if(!add_keys_mergedin_(gch, visit_count++))
                        {
                            has_all_anchors = false;
                            break;
                        }
                    }
                    else
                    {
                        RYML_ERR_VISIT_CB_(m_tree->m_callbacks, m_tree, gch, "malformed merge elm");
                    }
                }
            }
            if(has_all_anchors)
            {
                // finally, remove the merge element.
                // but watchout the loop continuation!
                id_type to_remove = ch;
                ch = m_tree->next_sibling(ch);
                m_tree->remove(to_remove);
            }
            else // this can only happen with ignore_missing_anchors
            {
                RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, m_opts.ignore_missing_anchors(), m_tree, node);
                ch = m_tree->next_sibling(ch);
            }
        }
    }
    _c4dbgpf("reqmerge[{}]: map complete. #children={} #entries={}", node, nch, m_known_keys.m_known_keys.m_arr.m_size);
    m_known_keys.adding_is_complete();
    _c4dbgpf("reqmerge[{}]: map complete. #children={} #entries={} -> unique={}", node, nch, m_known_keys.m_known_keys.m_arr.m_size, m_known_keys.m_unique_keys.m_size);
    if(!m_known_keys.requires_merge())
    {
        _c4dbgpf("reqmerge[{}]: not required", node);
        return false;
    }
    _c4dbgpf("reqmerge[{}]: required!", node);
    detail::KnownKeys::Entry const* first_badkey = m_known_keys.first_bad_key();
    if C4_LIKELY (!first_badkey)
        return true;
    RYML_ERR_VISIT_CB_(m_tree->m_callbacks, m_tree, node, "repeated keys. first={}", m_tree->key(static_cast<id_type>(first_badkey->id)));
}

bool TreeResolver::has_merge_elms_(id_type node) const
{
    RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, m_tree->is_map(node), m_tree, node);
    for(id_type ch = m_tree->first_child(node); ch != NONE; ch = m_tree->next_sibling(ch))
        if(is_merge_elm_(ch))
            return true;
    return false;
}

void TreeResolver::maybe_merge_keys_(id_type node, id_type visit_count)
{
    RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, m_tree->is_map(node), m_tree, node);
    if(!requires_merge_(node, visit_count))
        return;
    _c4dbgpf("merge[{}]: merging keys...", node);
    using KNK = detail::KnownKeys;
    KNK::KnownKeyIdRange_ rng;
    id_type after = NONE; // keep track where to insert nodes
    bool has_nodes_to_remove = false;
    auto kv = [this](id_type entry){ return m_known_keys.kv(entry); };
    for(id_type i = 0; i < m_known_keys.m_unique_keys.m_size; ++i)
    {
        id_type selected_entry = m_known_keys.select(i, &rng);
        RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, selected_entry != NONE, m_tree, node);
        id_type sid = static_cast<id_type>(kv(selected_entry).val.id);
        RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, rng.hi > rng.lo, m_tree, node);
        _c4dbgpf("merge[{}]: unqkey[{}/{}] selected.id={} #candidates={} {}",
                 node, i, m_known_keys.m_unique_keys.m_size, selected_entry, rng.hi-rng.lo,
                 prs_(kv(rng.lo).key));
        bool done = false;
        for(id_type r = rng.lo; r < rng.hi; ++r)
        {
            if(kv(r).val.status & KNK::ORIGINAL)
            {
                _c4dbgpf("merge[{}]: unqkey[{}/{}] selected.id={} candidate.id={}[{}/{}]. ORIGINAL", node, i, m_known_keys.m_unique_keys.m_size, sid, r, r-rng.lo, rng.hi-rng.lo);
                const id_type dst = static_cast<id_type>(kv(r).val.id);
                RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, node == m_tree->parent(dst), m_tree, node);
                if(r != selected_entry)
                {
                    if( ! done)
                    {
                        if(kv(selected_entry).val.status & KNK::ORIGINAL)
                        {
                            _c4dbgpf("merge[{}]: unqkey[{}/{}]: selected={} is original. dst={}", node, i, m_known_keys.m_unique_keys.m_size, sid, dst);
                            m_tree->move(sid, m_tree->prev_sibling(dst));
                            has_nodes_to_remove = true; // remove later
                            after = dst;
                            done = true;
                        }
                        else
                        {
                            _c4dbgpf("merge[{}]: unqkey[{}/{}]: selected={} is merged-in. dst={}", node, i, m_known_keys.m_unique_keys.m_size, sid, dst);
                            has_nodes_to_remove = true; // remove later
                        }
                    }
                    else // !selected and !done
                    {
                        _c4dbgpf("merge[{}]: unqkey[{}/{}]: selected={} remove {} (later).", node, i, m_known_keys.m_unique_keys.m_size, sid, dst);
                        has_nodes_to_remove = true; // remove later
                    }
                }
                else if( ! done) // selected, but not done
                {
                    done = true;
                    after = sid;
                }
            }
            rymlwithdbg_(else {
                _c4dbgpf("merge[{}]: unqkey[{}/{}] selected.id={} candidate.id={}[{}/{}]. MERGEDIN", node, i, m_known_keys.m_unique_keys.m_size, sid, kv(r).val.id, r-rng.lo, rng.hi-rng.lo);
            })
        }
        // maybe the selected key is mergedin?
        if( ! done)
        {
            _c4dbgpf("merge[{}]: unqkey[{}/{}] selected={} after={}", node, i, m_known_keys.m_unique_keys.m_size, sid, after);
            RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, (kv(selected_entry).val.status & KNK::MERGEDIN), m_tree, node);
            check_size_limit_(sid);
            after = m_tree->duplicate(sid, node, after);
            adapt_plain_merged(m_tree, after, sid);
            grow_branch_size_mem_();
            _c4dbgpf("merge[{}]: unqkey[{}/{}] selected={} created_dup={}", node, i, m_known_keys.m_unique_keys.m_size, sid, after);
            // don't duplicate anchors!
            if( ! m_opts.clear_anchors())
                remove_anchors_tree_only_(after);
        }
    }
    // now we can remove nodes
    if(has_nodes_to_remove)
    {
        for(id_type i = 0; i < m_known_keys.m_unique_keys.m_size; ++i)
        {
            id_type selected_entry = m_known_keys.select(i, &rng);
            for(id_type r = rng.lo; r < rng.hi; ++r)
            {
                _c4dbgpf("merge[{}]: unqkey[{}/{}] ... id={} remove? key={}", node, i, m_known_keys.m_unique_keys.m_size, kv(r).val.id, prs_(kv(r).key));
                if((r != selected_entry) && (kv(r).val.status & KNK::ORIGINAL))
                {
                    id_type dst = static_cast<id_type>(kv(r).val.id);
                    _c4dbgpf("merge[{}]: unqkey[{}/{}]: selected={} remove {}", node, i, m_known_keys.m_unique_keys.m_size, selected_entry, kv(r).val.id);
                    remove_(dst);
                }
            }
        }
    }
    _c4dbgpf("merge[{}]: merge finished.", node);
}

void TreeResolver::remove_anchors_tree_only_(id_type node)
{
    if(m_tree->has_val_anchor(node))
        m_tree->rem_val_anchor(node);
    if(m_tree->has_key_anchor(node))
        m_tree->rem_key_anchor(node);
    for(id_type ch = m_tree->first_child(node); ch != NONE; ch = m_tree->next_sibling(ch))
        remove_anchors_tree_only_(ch);
}

void TreeResolver::remove_anchors_(id_type node)
{
    NodeType ty = m_tree->type(node);
    if(ty.has_val_anchor())
    {
        AnchorData const* anch = lookup_anchor_(node, node, m_tree->val_anchor(node));
        RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, !!anch, m_tree, node);
        anch->removed = true;
    }
    if(ty.has_key_anchor())
    {
        AnchorData const* anch = lookup_anchor_(node, node, m_tree->key_anchor(node));
        RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, !!anch, m_tree, node);
        anch->removed = true;
    }
    for(id_type ch = m_tree->first_child(node); ch != NONE; ch = m_tree->next_sibling(ch))
        remove_anchors_(ch);
}

void TreeResolver::remove_(id_type node)
{
    remove_anchors_(node);
    m_tree->remove(node);
}

id_type TreeResolver::gather_anchors_(id_type node, id_type visit_count, bool *hasrefs)
{
    NodeType ty = m_tree->type(node);
    if(ty.has_key_anchor())
    {
        _c4dbgpf("node[{}]: anchor[{}]: keyanch='{}' vcount={}", node, m_anchors.m_arr.size(), m_tree->key_anchor(node), visit_count);
        add_anchor_(m_tree->key_anchor(node), node, visit_count, /*val_anchor*/false);
    }
    else if(ty.is_key_ref())
    {
        *hasrefs = true;
    }
    if(ty.has_val_anchor())
    {
        _c4dbgpf("node[{}]: anchor[{}]: valanch='{}' vcount={}", node, m_anchors.m_arr.size(), m_tree->val_anchor(node), visit_count);
        add_anchor_(m_tree->val_anchor(node), node, visit_count, /*val_anchor*/true);
    }
    else if(ty.is_val_ref())
    {
        *hasrefs = true;
    }
    ++visit_count;
    for(id_type ch = m_tree->first_child(node); ch != NONE; ch = m_tree->next_sibling(ch))
    {
        visit_count = gather_anchors_(ch, visit_count, hasrefs);
    }
    return visit_count;
}

void TreeResolver::clear_anchors_(id_type node)
{
    _c4dbgpf("clearing anchors: {}", node);
    NodeType ty = m_tree->type(node);
    if(ty.has_key_anchor())
        m_tree->rem_key_anchor(node);
    if(ty.has_val_anchor())
        m_tree->rem_val_anchor(node);
    for(id_type ch = m_tree->first_child(node); ch != NONE; ch = m_tree->next_sibling(ch))
    {
        clear_anchors_(ch);
    }
}

id_type TreeResolver::resolve_(id_type node, id_type visit_count)
{
    NodeType ty = m_tree->type(node);
    _c4dbgpf("resolve[{}]: enter, vcount={}", node, visit_count);
    if(ty.is_key_ref())
    {
        _c4dbgpf("node[{}]: ... key ref: '{}'", node, m_tree->key_ref(node));
        AnchorData const* anch = lookup_anchor_(node, visit_count, m_tree->key_ref(node));
        if C4_LIKELY (anch != nullptr)
            handle_key_ref_(node, *anch);
    }
    if(ty.is_val_ref())
    {
        _c4dbgpf("node[{}]: val ref: '{}'", node, m_tree->val_ref(node));
        AnchorData const* anch = lookup_anchor_(node, visit_count, m_tree->val_ref(node));
        if C4_LIKELY (anch != nullptr)
            handle_val_ref_(node, *anch);
    }
    ++visit_count;
    if(ty.is_map())
    {
        if(m_opts.keep_repeated_keys())
        {
            _c4dbgpf("node[{}]: map! no merge needed, from opts", node);
            insert_without_merge_(node, visit_count);
        }
        else
        {
            _c4dbgpf("node[{}]: map! merge keys?", node);
            maybe_merge_keys_(node, visit_count);
        }
    }
    for(id_type ch = m_tree->first_child(node); ch != NONE; ch = m_tree->next_sibling(ch))
    {
        visit_count = resolve_(ch, visit_count);
    }
    return visit_count;
}

auto TreeResolver::lookup_anchor_(id_type ref_node, id_type visit_count, csubstr ref) // NOLINT(*-member-function-const)
    -> TreeResolver::AnchorData const*
{
    _c4dbgpf("lookup anchor: refnode={}, vcount={}", ref_node, visit_count);
    AnchorData const* anchor = detail::lookup_anchor(m_anchors, visit_count, ref, m_opts);
    _c4dbgpf("lookup anchor: refnode={}, vcount={}: anchor.vcount={}", ref_node, visit_count, anchor ? anchor->visit_count : id_type{});
    // reject cyclic references to prevent a blowout:
    bool ancestor = anchor && m_tree->is_ancestor(ref_node, anchor->node);
    // the branches are organized to keep happy cases first
    if C4_LIKELY (anchor && ( ! ancestor) && ( ! anchor->removed))
    {
        return anchor;
    }
    else if(( ! anchor) && m_opts.ignore_missing_anchors())
    {
        return nullptr;
    }
    else if( ! anchor)
    {
        RYML_ERR_VISIT_CB_(m_tree->m_callbacks, m_tree, ref_node, "missing anchor: {}", ref);
    }
    else if(anchor->removed)
    {
        RYML_ERR_VISIT_CB_(m_tree->m_callbacks, m_tree, ref_node,
                           "anchor '{}' has been removed while merging: node={}", ref, anchor->node);
    }
    else
    {
        RYML_ERR_VISIT_CB_(m_tree->m_callbacks, m_tree, ref_node,
                           "cyclic reference: anchor '{}' is on ancestor node={}", ref, anchor->node);
    }
}

void TreeResolver::handle_val_ref_(id_type ref_node, AnchorData const& anchor)
{
    _c4dbgpf("node[{}] is val ref. anchor at {}", ref_node, anchor.node);
    NodeType aty = m_tree->type(anchor.node);
    if(anchor.val_anchor)
    {
        _c4dbgpf("node[{}]: valanchor[{}]={}. duplicate contents to val", ref_node, anchor.node, m_tree->val_anchor(anchor.node));
        RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, !m_tree->is_ancestor(ref_node, anchor.node), m_tree, anchor.node);
        check_size_limit_(anchor.node);
        const type_bits next = (m_tree->type(ref_node).m_bits & ~(VAL_STYLE|CONTAINER_STYLE|VAL|VALREF))
            | (aty.m_bits & (VAL_STYLE|CONTAINER_STYLE|VAL|SEQ|MAP|VALTAG));
        m_tree->duplicate_contents(anchor.node, ref_node);
        m_tree->_p(ref_node)->m_type = next;
        grow_branch_size_mem_();
    }
    else
    {
        _c4dbgpf("node[{}] target.anchor==key.anchor=={}", ref_node, m_tree->key_anchor(anchor.node));
        RYML_CHECK_VISIT_CB_(m_tree->m_callbacks, !aty.is_container(), m_tree, anchor.node);
        RYML_CHECK_VISIT_CB_(m_tree->m_callbacks, aty.has_val(), m_tree, anchor.node);
        // keys cannot be containers, so don't inherit container flags
        const type_bits existing_style_flags = (KEY_STYLE) & aty.m_bits;
        static_assert((KEY_STYLE << 1u) == (VAL_STYLE), "bad flags");
        m_tree->_p(ref_node)->m_val.scalar = m_tree->key(anchor.node);
        m_tree->_add_flags(ref_node, VAL | (existing_style_flags << 1u));
        if(aty.has_key_tag())
            m_tree->set_val_tag(ref_node, m_tree->key_tag(anchor.node));
    }
    m_tree->_rem_flags(ref_node, VALREF);
    if(m_tree->is_val_plain(ref_node))
        adapt_plain(m_tree, ref_node, /*as_key*/false, parent_is_flow(m_tree, ref_node));
    for(id_type ch = m_tree->first_child(ref_node); ch != NONE; ch = m_tree->next_sibling(ch))
        remove_anchors_tree_only_(ch);
}

void TreeResolver::handle_key_ref_(id_type ref_node, AnchorData const& anchor) // NOLINT(*-member-function-const)
{
    _c4dbgpf("node[{}] is key ref. anchor={}", ref_node, anchor.node);
    NodeType aty = m_tree->type(anchor.node);
    if C4_LIKELY (anchor.val_anchor ? aty.has_val() : aty.has_key())
    {
        if(anchor.val_anchor)
        {
            _c4dbgpf("node[{}]: anchor={} was on val", ref_node, anchor.node);
            RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, m_tree->val_anchor(anchor.node) == m_tree->key_ref(ref_node), m_tree, anchor.node);
            const type_bits existing_style_flags = VAL_STYLE & aty.m_bits;
            static_assert((VAL_STYLE >> 1u) == (KEY_STYLE), "bad flags");
            m_tree->_add_flags(ref_node, KEY | (existing_style_flags >> 1u));
            m_tree->_p(ref_node)->m_key.scalar = m_tree->val(anchor.node);
            if(aty.m_bits & VALTAG)
                m_tree->set_key_tag(ref_node, m_tree->val_tag(anchor.node));
        }
        else
        {
            _c4dbgpf("node[{}]: anchor={} was on key", ref_node, anchor.node);
            RYML_ASSERT_VISIT_CB_(m_tree->m_callbacks, m_tree->key_anchor(anchor.node) == m_tree->key_ref(ref_node), m_tree, anchor.node);
            m_tree->_p(ref_node)->m_key.scalar = m_tree->key(anchor.node);
            // keys cannot be containers, so don't inherit container flags
            const type_bits existing_style_flags = KEY_STYLE & aty.m_bits;
            m_tree->_add_flags(ref_node, KEY | existing_style_flags);
            if(aty.m_bits & KEYTAG)
                m_tree->set_key_tag(ref_node, m_tree->key_tag(anchor.node));
        }
        m_tree->_rem_flags(ref_node, KEYREF);
        if(m_tree->is_key_plain(ref_node))
            adapt_plain(m_tree, ref_node, /*as_key*/true, parent_is_flow(m_tree, ref_node));
    }
    else
    {
        RYML_ERR_VISIT_CB_(m_tree->m_callbacks, m_tree, ref_node,
                           "key references must be to scalars. anchor node={}", anchor.node);
    }
}

void TreeResolver::resolve(Tree *tree, ResolveOptions const& opts, ResolveParams const& params)
{
    _c4dbgp("resolving references...");

    reset_(tree, opts, params);
    _c4dbg_tree("unresolved tree", *m_tree);

    bool has_refs = false;
    gather_anchors_(m_tree->root_id(), 0, &has_refs);
    if(has_refs || !m_opts.keep_repeated_keys())
    {
        m_anchors.sort();
        resolve_(m_tree->root_id(), 0);
        _c4dbg_tree("resolved tree", *m_tree);
    }

    if(m_opts.clear_anchors() && !m_anchors.m_arr.empty())
    {
        clear_anchors_(m_tree->root_id());
        _c4dbg_tree("final resolved tree", *m_tree);
    }

    m_tree = nullptr;
    _c4dbgp("resolving references: finished");
}

/** @endcond */

} // namespace ryml
} // namespace c4
