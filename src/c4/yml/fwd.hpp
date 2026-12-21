#ifndef C4_YML_FWD_HPP_
#define C4_YML_FWD_HPP_

/** @file fwd.hpp forward declarations */

namespace c4 {
namespace yml {

struct NodeScalar;
struct NodeInit;
struct NodeData;
struct NodeType;
class NodeRef;
class ConstNodeRef;
class Tree;
struct TreeResolver;
template<class EventHandler> class ParseEngine;
struct ParseHandlerTree;
using Parser = ParseEngine<ParseHandlerTree>;
struct ParseOptions;
struct EmitOptions;
struct ResolveOptions;

} // namespace c4
} // namespace yml

#endif /* C4_YML_FWD_HPP_ */
