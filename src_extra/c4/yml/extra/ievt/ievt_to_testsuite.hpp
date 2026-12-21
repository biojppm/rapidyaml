#ifndef C4_YML_EXTRA_IEVT_IEVT_TO_TESTSUITE_HPP_
#define C4_YML_EXTRA_IEVT_IEVT_TO_TESTSUITE_HPP_

#ifndef C4_YML_EXTRA_IEVT_IEVT_EVENT_HPP_
#include "c4/yml/extra/ievt/ievt_event.hpp"
#endif


namespace c4 {
namespace yml {
namespace extra {
namespace ievt {


/** @addtogroup doc_event_handlers_ints
 * @{ */


/** Create a testsuite event string from integer events.
 *
 * This overload receives a buffer where the string is to be written,
 * and returns the size needed to accomodate the result. The size of
 * the buffer is strictly respected. The caller must check that the
 * returned size is smaller than the buffer's size to ensure that the
 * result is complete. If that's not the case, the user must resize
 * the buffer and call again. */
C4_NODISCARD RYML_EXPORT
size_t ievt_to_testsuite(cievtbufs const& C4_RESTRICT bufs, substr evts_testsuite);


/** Create a testsuite event string from integer events, writing into
 * an output container. */
template<class Container>
void ievt_to_testsuite(cievtbufs const& C4_RESTRICT bufs, Container *evts_testsuite)
{
    size_t len = ievt_to_testsuite(bufs, to_substr(*evts_testsuite));
    if(len > evts_testsuite->size())
    {
        evts_testsuite->resize(len);
        len = ievt_to_testsuite(bufs, to_substr(*evts_testsuite));
    }
    evts_testsuite->resize(len);
}


/** Create a testsuite event string from integer events, returning a
 * new container with the result. */
template<class Container>
Container ievt_to_testsuite(cievtbufs const& C4_RESTRICT bufs)
{
    Container ret;
    ievt_to_testsuite(bufs, &ret);
    return ret;
} // LCOV_EXCL_LINE

/** @} */

} // namespace ievt
} // namespace extra
} // namespace yml
} // namespace c4

#endif /* C4_YML_EXTRA_INTS_IEVT_IEVT_TO_TESTSUITE_HPP_ */
