#ifndef C4_YML_EXTRA_IEVT_IEVT_UTILS_HPP_
#define C4_YML_EXTRA_IEVT_IEVT_UTILS_HPP_

#ifndef C4_YML_EXTRA_IEVT_IEVT_EVENT_HPP_
#include "c4/yml/extra/ievt/ievt_event.hpp"
#endif
#include <cstdio>


namespace c4 {
namespace yml {
namespace extra {
namespace ievt {

/** @addtogroup doc_event_handlers_ints
 * @{ */

/** Convert bit mask of @ref EventBits to text. */
RYML_EXPORT size_t to_str(substr buf, evt_bits flags) noexcept;
/** Convert bit mask of @ref EventBits to text. */
RYML_EXPORT csubstr to_str_sub(substr buf, evt_bits flags);

/** Print integer events to file/stdout */
RYML_EXPORT void ievt_print(cievtbufs const& C4_RESTRICT bufs,
                            bool indent=true,
                            FILE *file=nullptr);

/** @} */

} // namespace ievt


/** @cond dev */
RYML_DEPRECATED("use ievt::events_ints_print")
inline void events_ints_print(csubstr parsed_yaml, csubstr arena,
                              ievt::evt_bits const* evts_ints,
                              ievt::evt_size evts_ints_sz)

{
    ievt::cievtbufs bufs(
        ievt::cievtbuf{evts_ints, evts_ints_sz},
        parsed_yaml,
        arena
    );
    ievt::ievt_print(bufs);
}
/** @endcond */

} // namespace extra
} // namespace yml
} // namespace c4

#endif /* C4_YML_EXTRA_IEVT_IEVT_UTILS_HPP_ */
