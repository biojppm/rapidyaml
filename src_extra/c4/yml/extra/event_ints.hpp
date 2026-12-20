#ifndef C4_YML_EXTRA_EVENT_INTS_HPP_
#define C4_YML_EXTRA_EVENT_INTS_HPP_

/** @file event_ints.hpp */

#ifndef RYML_SINGLE_HEADER
#ifndef C4_YML_COMMON_HPP_
#include <c4/yml/common.hpp>
#endif
#ifndef C4_YML_ERROR_HPP_
#include <c4/yml/error.hpp>
#endif
#endif
#include <stdint.h>


C4_SUPPRESS_WARNING_PUSH
C4_SUPPRESS_WARNING_MSVC(4146) // unary minus operator applied to unsigned
C4_SUPPRESS_WARNING_MSVC(4251) // needs to have dll-interface to be used by clients
C4_SUPPRESS_WARNING_MSVC(4307) // signed integral constant overflow
// NOLINTBEGIN(*-signed-bitwise,*avoid-c-style-cast)

namespace c4 {
namespace yml {
struct EmitOptions;
namespace extra {
namespace ievt {

/** @addtogroup doc_event_handlers_ints
 *
 * An event handler used by @ref ParseEngine to create an integer
 * buffer with a very compact representation of the YAML tree in a
 * source buffer. This feature is an extra and is not part of the main
 * rapidyaml library. It is meant for use by other programming
 * languages, and supports container keys (unlike the ryml tree). It
 * parses faster than the ryml tree parser, because the resulting data
 * structure is much simpler.
 *
 * The resulting integer buffer is a linear array of integers
 * containing encoded YAML events (as a mask of @ref ievt::EventBits),
 * which in some cases (eg scalars) are followed by an encoded string
 * (encoded as an offset and length to the parsed source buffer).
 *
 * For example, parsing `[a, bb, ccc]` results in the following event
 * buffer (grouped to highlight the event sequence structure):
 *
 * ```c++
 * using namespace c4::yml::extra::ievt;
 * const evt_bits arr[] = {       // result of parsing: [a, bb, ccc]
 *   BSTR,                        // begin stream
 *   BDOC,                        // begin doc
 *   VAL_|BSEQ|FLOW,              // begin seq as val, flow
 *   VAL_|SCLR|PLAI,      1, 1,   // val scalar, plain style, "a":
 *                                // ... string starts at offset 1 and has length 1
 *   VAL_|SCLR|PLAI|PEX2, 4, 2,   // val scalar, plain style, "bb" :
 *                                // ... string starts at offset 4 and has length 2;
 *                                // ... preceded by a string event, 2 extra ints (PEX2)
 *   VAL_|SCLR|PLAI|PEX2, 8, 3,   // val scalar, plain style, "ccc":
 *                                // ... string starts at offset 8 and has length 3;
 *                                // ... preceded by a string event, 2 extra ints (PEX2)
 *   ESEQ|PEX2,                   // end seq; preceded by a string event, 2 extra ints (PEX2)
 *   EDOC,                        // end doc
 *   ESTR,                        // end stream
 * };
 * ```
 *
 * Here is a sketch clarifying the meaning of this event sequence:
 *
@code
source  : [a, bb, ccc]
                                               has a string........
                                               |               offset "a"
                                               |               |  length "a"
                                               |               |  |
           event0   event1  event2 [           event3 "a"......|..|
           |        |       |                  |               |  |
(start)    +--------+-------+------------------+---------------+--+-----> (continued)
arr[i] :   BSTR     BDOC    VAL_|BSEQ|FLOW     VAL_|SCLR|PLAI..1..1
i      :   0        1       2                  3               4  5


                has a string.............              has a string.............
                |                    offset "bb"       |                    offset "ccc"
                |                    |  length "bb"    |                    |  length "ccc"
                |                    |  |              |                    |  |
                event4 "bb"..........|..|              event5 "ccc".........|..|
                |                    |  |              |                    |  |
 (cont)--> -----+--------------------+--+--------------+--------------------+--+-----> (continued)
arr[i] :        VAL_|SCLR|PLAI|PEX2..4..2              VAL_|SCLR|PLAI|PEX2..8..3
i      :        6              |     7  8              9              |     10 11
                               |                                      |
                               prev event has string                  prev event has string
                               (to get to prev, jump                  (to get to prev, jump
                               back 3 slots: ie 6->3)                 back 3 slots: ie 9->6)



                event6 ]      event7   event8
                |             |        |
 (cont)--> -----+-------------+--------+-----|    (end)
arr[i] :        ESEQ|PEX2     EDOC     ESTR
i      :        12   |        13       14
                     |
                     prev event has string
                     (to get to it, jump
                     back 3 slots: ie 12->9)
@endcode
 *
 * Note that the buffer contains both events (encoded as bit masks)
 * and strings (encoded as integer pairs). That is, events that have
 * an associated string are immediately followed by two integers
 * providing the offset and length of that string in the source
 * buffer. (In the example above, this happens in the events for the
 * strings `a`, `bb`, and `ccc` at positions 3, 6 and 9,
 * respectively).
 *
 * The flag @ref ievt::PEX2 and the mask @ref ievt::WSTR are provided to
 * enable easier iteration over the array: you can use them to test for
 * presence of a string when iterating over the array.
 *
 * The flag @ref ievt::PEX2 announces that an event is *preceded* by a
 * string. That is, the previous event has a string, so that when this
 * flag is found while iterating right-to-left, a jump of -3 should be
 * used to get at the bitmask of the previous event. (In the example
 * above, this flag is present for the events for `bb` and `ccc`, but not
 * `a` because it is not preceded by a string).
 *
 * Likewise, to signify that the current event is *followed* by a string,
 * there is the mask @ref ievt::WSTR, which is a mask of all the flags of
 * events that have a string: @ref ievt::SCLR, @ref ievt::ALIA, @ref
 * ievt::ANCH and @ref ievt::TAG_. While iterating left-to-right in the
 * array, presence of any of the bits in the mask @ref ievt::WSTR means
 * that a jump of +3 should be employed to get to the next
 * event.
 *
 * Here's another example with the result of parsing `a: bb`
 * ```c++
 * const evt_bits arr[] = {       // result of parsing: `a: bb`
 *   BSTR,                        // begin stream
 *   BDOC,                        // begin doc
 *   VAL_|BMAP|BLCK,              // begin map as val, block
 *   KEY_|SCLR|PLAI,      0, 1,   // key scalar, plain style: "a"
 *                                // ... starts at offset 0 and has length 1
 *   VAL_|SCLR|PLAI|PEX2, 3, 2,   // val scalar, plain style: "bb"
 *                                // ... starts at offset 3 and has length 2
 *   EMAP|PEX2,                   // end map, preceded by extra2 ints (PEX2)
 *   EDOC,                        // end doc
 *   ESTR,                        // end stream
 * };
 * ```
 *
 * Typical code to iterate left-to-right over the array will look like
 * this:
 *
 * ```c++
 * // source buffer, modified in place during parsing (IMPORTANT!)
 * substr src = ...;
 * substr arena = ...; // arena used for scalars/tags that are extended during filtering
 * // events resulting from parsing
 * const int events[] = {...};
 * int events_size = ...;
 * for(int i = 0; i < events_size; ++i)
 * {
 *     if(events[i] & ievt::WSTR) // this event has a string following it
 *     {
 *         size_t offset = (size_t)events[i+1];
 *         size_t length = (size_t)events[i+2];
 *         csubstr region = (events[i] & ievt::AREN) ? arena : src; // is the string in the arena?
 *         csubstr str = region.sub(offset, length); // get the string
 *         ...
 *         i += 2; // skip the two ints of the string
 *                 // (the jump is three places; the loop adds the other place)
 *     }
 *     else  // this is a single-int event
 *     {
 *         ...
 *     }
 * }
 * ```
 *
 * @{ */

/** data type for integer events size. This is set to an int32_t integer
 * to allow compatibility with a wide range of processing languages. */
using evt_size = int32_t;

/** data type for integer events bits. This is set to an int32_t integer
 * to allow compatibility with a wide range of processing languages. */
using evt_bits = int32_t;

/** enumeration of integer event bits. */
typedef enum : evt_bits { // NOLINT

    //-------------------------------------------------------------------------
    // YAML flags

    // YAML structure flags
    KEY_ = (1 <<  0),  ///< as key
    VAL_ = (1 <<  1),  ///< as value

    // YAML event scopes
    BEG_ = (1 <<  2),  ///< scope: begin
    END_ = (1 <<  3),  ///< scope: end
    SEQ_ = (1 <<  4),  ///< scope: seq
    MAP_ = (1 <<  5),  ///< scope: map
    DOC_ = (1 <<  6),  ///< scope: doc
    STRM = (1 <<  7),  ///< scope: stream
    BSEQ = BEG_|SEQ_,  ///< begin seq    (+SEQ in test suite events)
    ESEQ = END_|SEQ_,  ///< end seq      (-SEQ in test suite events)
    BMAP = BEG_|MAP_,  ///< begin map    (+MAP in test suite events)
    EMAP = END_|MAP_,  ///< end map      (-MAP in test suite events)
    BDOC = BEG_|DOC_,  ///< begin doc    (+DOC in test suite events)
    EDOC = END_|DOC_,  ///< end doc      (-DOC in test suite events)
    BSTR = BEG_|STRM,  ///< begin stream (+STR in test suite events)
    ESTR = END_|STRM,  ///< end stream   (-STR in test suite events)

    // YAML string events
    SCLR = (1 <<  8),  ///< scalar (=VAL in test suite events)
    ALIA = (1 <<  9),  ///< alias: *anchor
    ANCH = (1 << 10),  ///< &anchor
    TAG_ = (1 << 11),  ///< !tag
    // directives
    YAML = (1 << 12),  ///< yaml directive: `\%YAML <version>`
    TAGH = (1 << 13),  ///< tag directive, handle: `\%TAG <handle> ........`
    TAGP = (1 << 14),  ///< tag directive, prefix: `\%TAG ........ <prefix>`

    // YAML style flags
    PLAI = (1 << 15),  ///< scalar: plain
    SQUO = (1 << 16),  ///< scalar: single-quoted (')
    DQUO = (1 << 17),  ///< scalar: double-quoted ("")
    LITL = (1 << 18),  ///< scalar: block literal (|)
    FOLD = (1 << 19),  ///< scalar: block folded (>)

    UNFL = (1 << 20),  ///< scalar: unfiltered

    FLOW = (1 << 21),  ///< For containers (@ref BSEQ or @ref BMAP): flow
                       ///< style. If this flag is not set, the container's
                       ///< style is block.
                       ///<
                       ///< For docs: explicit mark (`---` in @ref BDOC and
                       ///< `...` @ref EDOC).
    EXPL = FLOW,       ///< Alias for use with docs

    //-------------------------------------------------------------------------
    // NON-YAML FLAGS

    /// WithSTRing: mask of all events that encode a string following
    /// the event. For such events, the next two integers after the
    /// event specify respectively the string's offset and length. See
    /// also @ref EXT2 and @ref PEX2 .
    WSTR = SCLR|ALIA|ANCH|TAG_|TAGH|TAGP|YAML,

    /// Special flag to mark events whose string was placed in the
    /// arena. This happens when the filtered string is larger than
    /// the original string in the YAML code (eg from tags that
    /// resolve to a larger string, or from "\L" or "\P" in double
    /// quoted scalars, which expand from two to three bytes). Because
    /// of this size expansion, the filtered string cannot be placed
    /// in the original source buffer and needs to be placed in the
    /// arena buffer. Implies presence of @ref WSTR .
    AREN = (1 << 22),

    /// Resolved Reference: an alias that was resolved, specifying the
    /// range of the referred events. This event is followed by two
    /// extra integers: the positions of the first and last (past one)
    /// events that are referred. See also @ref EXT2 and @ref PEX2 .
    RREF = (1 << 23),

    /// unused: reserved for future use (to enable rope-like buffers)
    /// TODO: remove
    JUMP = (1 << 24),

    /// unused: reserved for future use (to enable 64 bit integers)
    /// TODO: remove
    QWRD = (1 << 25),

    /// Special flag to enable look-back in the event array. It
    /// signifies that the previous event is followed by two extra
    /// ints, meaning that the jump back to that event is 3
    /// positions. Without this flag it would be impossible to jump
    /// back to the previous event. See also @ref EXT2 .
    PEX2 = (1 << 26),

    /// EXTra2: mask of all events that are followed by two extra
    /// integers. See also @ref PEX2
    EXT2 = WSTR|RREF|JUMP,

    // flow style flags
    FSL_ = (1 << 27), ///< same as @ref c4::yml::FLOW_SL. TODO: remove
    FML1 = (1 << 28), ///< same as @ref c4::yml::FLOW_ML1
    FMLN = (1 << 29), ///< same as @ref c4::yml::FLOW_MLN
    FMLX = FML1|FMLN, ///< same as @ref c4::yml::FLOW_MLX
    FSPC = (1 << 30), ///< same as @ref c4::yml::FLOW_SPC

    // if adding a (1<<31) flag here, don't use (1<<31)!
    // use instead -0x80000000 or -2147483648

    /// the last flag defined above                                  // LCOV_EXCL_LINE
    LAST = FSPC,
                                                                     // LCOV_EXCL_LINE
    /// a mask of all bits in this enumeration
    /// dealing with two's complement sign quirks
    MASK = (LAST != (-0x80000000)) // same as (1<<31), without overflow
           ? ((LAST < (1 << 30)) // avoid overflow in the formula
              ? (LAST << 1) - 1 // this is the standard formula
              : 0x7fffffff) // mask for LAST==(1<<30)
           : -1, // all bits enabled. mask for LAST==(1<<31)

} EventBits;



C4_HOT C4_ALWAYS_INLINE evt_size nextstep(evt_bits bits) noexcept
{
    return (bits & ievt::EXT2) ? 3 : 1;
}
C4_HOT C4_ALWAYS_INLINE evt_size prevstep(evt_bits bits) noexcept
{
    return (bits & ievt::PEX2) ? 3 : 1;
}


C4_HOT C4_ALWAYS_INLINE evt_size nextpos(evt_bits const *C4_RESTRICT arr, evt_size pos) noexcept
{
    return pos + ((arr[pos] & ievt::EXT2) ? 3 : 1);
}                                                                     // LCOV_EXCL_LINE
C4_HOT C4_ALWAYS_INLINE evt_size prevpos(evt_bits const *C4_RESTRICT arr, evt_size pos) noexcept
{                                                                     // LCOV_EXCL_LINE
    return pos - ((arr[pos] & ievt::PEX2) ? 3 : 1);
}                                                                     // LCOV_EXCL_LINE
                                                                      // LCOV_EXCL_LINE
                                                                      // LCOV_EXCL_LINE
//----------------------------------------------------------------------------- // LCOV_EXCL_LINE
//----------------------------------------------------------------------------- // LCOV_EXCL_LINE
//----------------------------------------------------------------------------- // LCOV_EXCL_LINE

/** Read YAML source and, without undergoing a full parse, estimate
 * the size of the integer buffer required for @ref
 * EventHandlerInts. This estimation is meant to exceed the actual
 * number of required events, and is typically used with @ref
 * EventHandlerIntsNoResize.
 *
 * @note This function must overpredict. It does so for every case in
 * the hundreds/thousands of extensive tests of rapidyaml. If you find
 * a case where that does not hold, it is a bug: please report it at
 * https://github.com/biojppm/rapidyaml/issues */
RYML_EXPORT evt_size estimate_events_size(csubstr src);


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

struct RYML_EXPORT cevtbuf
{
    evt_bits const* C4_RESTRICT ptr = {};
    evt_size                    len = {};
    evt_size                    cap = {};
};

struct RYML_EXPORT evtbuf
{
    evt_bits *C4_RESTRICT ptr = {};
    evt_size              len = {};
    evt_size              cap = {};

    // auto convert to cevtbuf
    C4_ALWAYS_INLINE operator cevtbuf const& () const noexcept { return reinterpret_cast<cevtbuf const&>(*this); } // NOLINT
};


struct RYML_EXPORT ConstBuffers
{
    cevtbuf evts;
    csubstr src;
    csubstr arena;
    ConstBuffers() noexcept : evts(), src(), arena() {}
    ConstBuffers(cevtbuf evts_, substr src_, substr arena_={}) noexcept : evts(evts_), src(src_), arena(arena_) {}
    C4_HOT C4_ALWAYS_INLINE csubstr getstr(evt_size pos) const RYML_NOEXCEPT
    {
        RYML_ASSERT_BASIC_(pos + 2 < evts.len);
        RYML_ASSERT_BASIC_(evts.ptr[pos] & ievt::WSTR);
        csubstr region = !(evts.ptr[pos] & ievt::AREN) ? src : arena;
        RYML_ASSERT_BASIC_(static_cast<size_t>(evts.ptr[pos + 1]) <= region.len);
        RYML_ASSERT_BASIC_(static_cast<size_t>(evts.ptr[pos + 1] + evts.ptr[pos + 2]) <= region.len);
        region.str += evts.ptr[pos + 1];
        region.len = static_cast<size_t>(evts.ptr[pos + 2]);
        return region;
    }
};

struct RYML_EXPORT Buffers
{
    evtbuf evts;
    substr src;
    substr arena;
    Buffers() noexcept : evts(), src(), arena() {}
    Buffers(evtbuf evts_, substr src_, substr arena_={}) noexcept : evts(evts_), src(src_), arena(arena_) {}
    C4_HOT C4_ALWAYS_INLINE csubstr getstr(evt_size pos) const RYML_NOEXCEPT
    {
        RYML_ASSERT_BASIC_(pos + 2 < evts.len);
        RYML_ASSERT_BASIC_(evts.ptr[pos] & ievt::WSTR);
        csubstr region = !(evts.ptr[pos] & ievt::AREN) ? src : arena;
        RYML_ASSERT_BASIC_(static_cast<size_t>(evts.ptr[pos + 1]) <= region.len);
        RYML_ASSERT_BASIC_(static_cast<size_t>(evts.ptr[pos + 1] + evts.ptr[pos + 2]) <= region.len);
        region.str += evts.ptr[pos + 1];
        region.len = static_cast<size_t>(evts.ptr[pos + 2]);
        return region;
    }

    // auto convert to ConstBuffers
    C4_ALWAYS_INLINE operator ConstBuffers const& () const noexcept { return reinterpret_cast<ConstBuffers const&>(*this); } // NOLINT
};


/** @} */ // doc_event_handlers_ints


//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

/** @cond dev */
namespace detail {

RYML_EXPORT evtbuf resize(evtbuf buf, evt_size cap, Callbacks const& cb);
RYML_EXPORT evtbuf destroy(evtbuf buf, Callbacks const& cb);

enum : evt_bits { // NOLINT
    mask_open_close = ievt::BEG_|ievt::END_|ievt::SEQ_|ievt::MAP_|ievt::DOC_|ievt::STRM,
    mask_seqmap = ievt::SEQ_|ievt::MAP_,
    mask_begend = ievt::BEG_|ievt::END_,
};

C4_HOT C4_ALWAYS_INLINE bool hasall(evt_bits evt, evt_bits bits) noexcept
{
    return (evt & bits) == bits;
}
C4_HOT C4_ALWAYS_INLINE bool hasnone(evt_bits evt, evt_bits bits) noexcept
{
    return (evt & bits) == 0;
}
C4_HOT C4_ALWAYS_INLINE bool seqormap(evt_bits evt) noexcept
{
    return (evt & ievt::BEG_) && (evt & detail::mask_seqmap);
}
inline bool isentry(evt_bits mask) noexcept
{
    return (mask & (ievt::SCLR|ievt::ALIA|ievt::RREF)) ||
        ((mask & ievt::BEG_) && (mask & detail::mask_seqmap));
}


struct MaybeParent
{
    explicit operator bool() const noexcept { return pos != 0; }
    evt_size pos;
};
RYML_EXPORT_TEST MaybeParent find_parent_(evt_bits const* C4_RESTRICT evts, evt_size pos) noexcept;
RYML_EXPORT      bool has_next_doc_and_is_expl_(evt_bits const* C4_RESTRICT evts, evt_size evts_size, evt_size pos) RYML_NOEXCEPT;
RYML_EXPORT      evt_bits get_all_bits_key_or_val_(evt_bits const* C4_RESTRICT evts, evt_size evts_size, evt_size pos) RYML_NOEXCEPT;
RYML_EXPORT      evt_size find_matching_open_(evt_bits const* C4_RESTRICT evts, evt_size pos);
RYML_EXPORT_TEST evt_size find_matching_close_(evt_bits const* C4_RESTRICT evts, evt_size sz, evt_size pos);
RYML_EXPORT      evt_size find_next_entry_(evt_bits const* C4_RESTRICT evts, evt_size sz, evt_size pos, evt_bits key_or_val);
RYML_EXPORT      evt_bits scalar_style_choose_json_ievt(csubstr scalar) noexcept;
RYML_EXPORT      evt_bits scalar_style_choose_block_ievt(csubstr scalar) noexcept;
RYML_EXPORT      evt_bits scalar_style_choose_flow_ievt(csubstr scalar) noexcept;


inline evt_size find_next_sibling(evt_bits const* evts, evt_size sz, evt_size pos)
{
    if(evts[pos] & ievt::BEG_)
        pos = detail::find_matching_close_(evts, sz, pos);
    return ievt::nextpos(evts, pos);
}


struct EmitKickoff
{
    detail::MaybeParent parent;
    evt_size keypos, valpos;
    bool emit_dash, emit_key;
};
RYML_EXPORT EmitKickoff kickoff_emit(evt_bits const* evts, evt_size sz, evt_size pos, EmitOptions const& m_opts);


} // namespace detail
/** @endcond */
} // namespace ievt

/** @cond dev */
// LCOV_EXCL_START
RYML_DEPRECATED("use ievt::estimate_events_size")
inline ievt::evt_size estimate_events_ints_size(csubstr src)
{
    return ievt::estimate_events_size(src);
}
// LCOV_EXCL_STOP
/** @endcond */

} // namespace extra
} // namespace yml
} // namespace c4



// NOLINTEND(*-signed-bitwise,*avoid-c-style-cast)
C4_SUPPRESS_WARNING_POP


#endif /* C4_YML_EXTRA_EVENT_INTS_HPP_ */
