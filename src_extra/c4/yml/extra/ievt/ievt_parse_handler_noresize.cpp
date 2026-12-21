#ifndef C4_YML_PARSE_ENGINE_DEF_HPP_
#include <c4/yml/parse_engine.def.hpp>
#endif
#ifndef C4_YML_EXTRA_IEVT_IEVT_PARSE_HANDLER_HPP_
#include "c4/yml/extra/ievt/ievt_parse_handler.hpp"
#endif

namespace c4 {
namespace yml {

// instantiate the template
template class RYML_EXPORT ParseEngine<extra::ievt::ParseHandlerIevtNoResize>;

} // namespace yml
} // namespace c4
