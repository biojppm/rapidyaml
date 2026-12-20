#ifndef C4_YML_EXTRA_IEVT_IEVT_FORMAT_HPP_
#define C4_YML_EXTRA_IEVT_IEVT_FORMAT_HPP_

/** @file ievt_format.hpp */

#ifndef C4_YML_EXTRA_IEVT_IEVT_EVENT_HPP_
#include <c4/yml/extra/ievt/ievt_event.hpp>
#endif

namespace c4 {
namespace yml {
namespace extra {
namespace ievt {

template<class Writer>
C4_NO_INLINE void format_ints(Writer &C4_RESTRICT writer,
                              cievtbufs const& C4_RESTRICT bufs,
                              bool indent);

template<class Writer>
C4_NO_INLINE void format_ints_as_c_data(Writer &C4_RESTRICT writer,
                                        cievtbufs const& C4_RESTRICT bufs,
                                        bool indent);

} // namespace ievt
} // namespace extra
} // namespace yml
} // namespace c4


#endif /* C4_YML_EXTRA_IEVT_IEVT_FORMAT_HPP_ */
