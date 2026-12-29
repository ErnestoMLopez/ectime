#ifndef DOXYGEN_H_
#define DOXYGEN_H_

/**
 * @file doxygen.h
 * @brief Doxygen documentation and commands file.
 */

/**
 * @mainpage ectime: A precise time manipulation C library for embedded systems
 *
 * @author Ernesto M. López
 * @date 2026
 * @remarks UIDET SENyT (Sistemas Electrónicos de Navegación y Telecomunicaciones)
 * @remarks Departamento de Electrotecnia, Facultad de Ingeniería, Universidad Nacional de La Plata
 *
 * @section overview Overview
 *
 * `ectime` represents time with 1 ps resolution using integer values. It supports atomic, civil,
 * GNSS and UT1 time scales and provides conversions between epochs, Modified Julian Date, Gregorian
 * calendars, two-part Julian Dates and GNSS time. The library is written in C99, does not allocate
 * memory dynamically and does not depend on an operating-system time-zone database.
 *
 * @section usage Usage
 *
 * Include `ectime/ectime.h`, link with the `ectime` static library and initialize the leap-second
 * table before using UTC or GLOT conversions:
 *
 * @code {.c}
 * #include <ectime/ectime.h>
 * #include <stdio.h>
 *
 * int main(void)
 * {
 *     const ect_calendar_t utc = {
 *         .year = 2026, .month = 12, .day = 18,
 *         .hour = 12, .minute = 0, .second = 0, .psOfSecond = 0
 *     };
 *     ect_epoch_t epoch;
 *     ect_epoch_t later;
 *     ect_gnss_time_t gps;
 *
 *     if (ectLeapInit(NULL) != ECT_STATUS_OK) {
 *         return 1;
 *     }
 *
 *     if (ectEpochFromCalendar(&utc, ECT_SCALE_UTC, &epoch) != ECT_STATUS_OK) {
 *         return 1;
 *     }
 *
 *     const ect_duration_t twoHours = ectDurationFromPs(2LL * (int64_t)ECT_PS_PER_HOUR);
 *
 *     if (ectEpochAdd(&epoch, &twoHours, &later) != ECT_STATUS_OK) {
 *         return 1;
 *     }
 *
 *     if (ectEpochToGnssTime(&later, ECT_SCALE_GPST, &gps) != ECT_STATUS_OK) {
 *         return 1;
 *     }
 *
 *     printf("GPST week %u, elapsed ps %llu\n",
 *            gps.epoch, (unsigned long long)gps.psOfEpoch);
 *     return 0;
 * }
 * @endcode
 *
 * @subsection usage_features Compile-time feature flags
 *
 * The calendar, Julian Date, UT1 and GNSS modules are optional. Features are presence-only: define
 * the corresponding flag before including `ectime/ectime.h` and compile the library with the same
 * definition. An undefined flag disables the module and omits its types, declarations and symbols.
 * Defining a flag to any value, including `0`, enables it:
 *
 * - `ECT_ENABLE_FEATURE_CALENDAR` enables the Gregorian calendar representation and conversions.
 * - `ECT_ENABLE_FEATURE_JULIAN` enables the two-part Julian Date representation and conversions.
 * - `ECT_ENABLE_FEATURE_UT1` enables UT1 conversions for the enabled representation. It requires
 *   calendar, Julian Date or both. UT1 calendar functions require both UT1 and calendar; UT1 Julian
 *   Date functions require both UT1 and Julian Date.
 * - `ECT_ENABLE_FEATURE_GNSS` enables the GPST, GST, BDT and GLOT scales, the GNSS time types and
 *   GNSS conversions. It is independent of the other optional modules.
 *
 * The base configuration always contains epochs, durations, the leap-second table and conversions
 * between MJD with picoseconds and TAI, TT or UTC. Identifiers of time scales not included (due
 * to disabled features) are rejected with `ECT_STATUS_UNSUPPORTED_SCALE`. CMake exposes the
 * matching cache options and publishes enabled definitions to consumers. The test suite always
 * builds and links an all-features copy of the library.
 *
 * Always check the returned `ect_status_t` before using an output value. The project README gives
 * a complete build and usage quick start.
 *
 * @section model Data model
 *
 * An `ect_epoch_t` is always an absolute TAI instant with 1 ps resolution. The time scale is not
 * stored in the epoch; it is supplied only when converting to or from another representation.
 * Epochs and durations use normalized day-and-picosecond fields. Calendar and Julian Date values
 * are representations of an instant in a caller-selected time scale, not independent time bases.
 *
 * All scale conversions pass through the TAI epoch. This keeps arithmetic independent of leap
 * seconds and gives one conversion path for every supported input and output format.
 *
 * @section implementation Implementation overview
 *
 * - The core time and duration operations use fixed-width integer arithmetic. Overflow and
 *   out-of-range conditions are reported with status codes.
 * - The leap-second table is the only mutable global state. Platform lock hooks can make table
 *   access thread-safe.
 * - Julian Date is the only time/date representation that uses floating-point arithmetic. It uses a
 *   two-part SOFA-compatible value and is lossy compared with MJD plus picoseconds.
 * - The calendar algorithms use 32-bit intermediates over the supported year range.
 * - UT1 conversion needs an externally supplied dUT1 value. The library does not include an
 *   Earth-orientation model.
 *
 * @section topics Documentation topics
 *
 * - @ref ectime_model "Data model and conventions"
 * - @ref ectime_duration "Durations"
 * - @ref ectime_epoch "Epochs and arithmetic"
 * - @ref ectime_time_scales "Time scales and MJD conversion"
 * - @ref ectime_calendar "Gregorian calendar"
 * - @ref ectime_julian "Julian Date"
 * - @ref ectime_leap "Leap-second table"
 * - @ref ectime_gnss "GNSS time"
 * - @ref ectime_ut1 "UT1 conversions"
 *
 * @section coverage_report Coverage report
 *
 * <a href="coverage/index.html">View the test coverage report</a>
 */

/**
 * @defgroup ectime_api ectime public API
 * @brief Root of the public documentation topics.
 *
 * @details
 * The library is organized by data type and conversion family. Start with @ref
 * ectime_model for the common representation rules. The remaining topics cover one part of the API
 * and include implementation notes that are not repeated in every function reference.
 */

/**
 * @defgroup ectime_model Data model and conventions
 * @ingroup ectime_api
 * @brief Representation, precision, normalization and status conventions.
 *
 * @details
 * Time values have two layers. The `ect_epoch_t` type is always an absolute instant in TAI and is
 * the recommended representation for time operations. The calendar, Julian Date and GNSS
 * representations carry a time scale supplied by the caller at the conversion boundary. Durations
 * are independent signed intervals. Each alternative representation can be converted to an absolute
 * epoch for interoperability with other epochs.
 *
 * Epochs and durations store a day count and a picosecond count. The day fields are `int32_t` and
 * the picosecond fields are `uint64_t`. Normalized values keep the picosecond count in
 * `[0, ECT_PS_PER_DAY)`. The library always returns normalized values and validates inputs before
 * it uses them.
 *
 * @par Implementation notes
 * - Core arithmetic uses integers. The only time/date representation that uses floating point is
 *   `ect_julian_date_t`. `ectDurationToSeconds()` is a separate convenience conversion to `double`.
 * - A scale has no storage in an epoch. This prevents an epoch from carrying a stale or ambiguous
 *   scale after arithmetic.
 * - A conversion does not allocate memory, access files or read the system clock.
 * - The leap-second table is a mutable global state. Read @ref ectime_leap before using UTC or GLOT
 *   conversions in a multithreaded application.
 */

/**
 * @defgroup ectime_time_scales Time scales
 * @ingroup ectime_api
 * @brief Supported time scales and conversions to epochs from MJD+ps representation.
 *
 * @details
 * The library supports the core TAI, TT and UTC scales and, when enabled, the GNSS scales GPST,
 * GST, BDT and GLOT and the UT1 scale. All conversions use a TAI epoch as the intermediate value.
 * The generic scale-aware functions accept every scale except UT1; UT1 needs an external dUT1
 * value and has its own topic in @ref ectime_ut1.
 *
 * The implementation relations are:
 * - TAI is the reference scale.
 * - TT = TAI + 32.184 s.
 * - UTC = TAI - DAT, where DAT is read from the leap-second table.
 * - GPST and GST are 19 s behind TAI at their respective week zero.
 * - BDT is 33 s behind TAI at its week zero.
 * - GLOT is 3 h ahead of UTC. Its day zero is 1996-01-01 00:00:00 GLOT = 1995-12-31 21:00:00 UTC.
 * - UT1 = UTC + dUT1, with dUT1 supplied by the caller.
 *
 * @par Implementation notes
 * - GPST week zero is 1980-01-06, GST week zero is 1999-08-22 and BDT week zero is 2006-01-01.
 *   These scales have no leap seconds.
 * - UTC and, when GNSS is enabled, GLOT use the leap-second table. Their days can contain 86399 s,
 *   86400 s or 86401 s.
 * - GNSS scales and dates before a GNSS scale origin require `ECT_ENABLE_FEATURE_GNSS`. When GNSS
 *   is disabled, the generic functions return `ECT_STATUS_UNSUPPORTED_SCALE` for GNSS scales.
 * - `ECT_SCALE_UT1` is present in `ect_time_scale_t`, but the generic functions return
 *   `ECT_STATUS_UNSUPPORTED_SCALE` for it. Use the UT1-specific functions instead.
 * - A valid MJD and picosecond input round-trips through an epoch without information loss, except
 *   for the range checks imposed by the selected scale.
 */

/**
 * @defgroup ectime_epoch Epochs
 * @ingroup ectime_api
 * @brief Absolute TAI instants, normalization, arithmetic and comparison.
 *
 * @details
 * `ect_epoch_t` represents one unambiguous instant in TAI with a Modified Julian Day and a
 * picosecond count. The picosecond field is always normalized to `[0, ECT_PS_PER_DAY)`. Arithmetic
 * with durations carries whole days and checks the `int32_t` day range.
 *
 * @par Implementation notes
 * - TAI has no leap seconds. Epoch arithmetic is therefore ordinary elapsed-time arithmetic.
 * - The library returns normalized epochs. Call `ectEpochNormalize()` only after setting the fields
 *   directly.
 * - Scale conversions are grouped with their source or target representation:
 *   @ref ectime_calendar for calendars, @ref ectime_julian for Julian Dates and @ref ectime_gnss
 *   for GNSS time.
 */

/**
 * @defgroup ectime_duration Durations
 * @ingroup ectime_api
 * @brief Signed time intervals with 1 ps resolution.
 *
 * @details
 * `ect_duration_t` stores a day count and a picosecond count. Normalization uses a floor day count,
 * so the picosecond field is always non-negative. For example, -1 ps is stored as
 * `{-1, ECT_PS_PER_DAY - 1}`. This makes addition, subtraction and comparison straightforward.
 *
 * @par Implementation notes
 * - Functions validate that inputs are normalized and report overflow if the day count cannot
 *   represent the result.
 * - `ectDurationToSeconds()` splits the picosecond field before converting to `double`. This keeps
 *   precision near a day boundary, but the final result is still limited by `double` precision.
 *   Use `ectDurationToParts()` when an exact value is needed.
 * - Durations are intervals. They do not carry a time scale and do not include leap seconds.
 */

/**
 * @defgroup ectime_calendar Gregorian calendar
 * @ingroup ectime_api
 * @brief Proleptic Gregorian calendar representation and conversions.
 *
 * @details
 * `ect_calendar_t` contains a proleptic Gregorian date and time. The caller selects the time scale
 * when converting between a calendar and an epoch. The supported calendar years are 1 through 9999.
 * UTC and, when GNSS is enabled, GLOT calendars can represent a positive leap second. This topic
 * is available when `ECT_ENABLE_FEATURE_CALENDAR` is defined.
 *
 * @par Implementation notes
 * - The date algorithms are adapted from Howard Hinnant's integer civil-date algorithms. The
 *   reduced year range keeps the intermediate values in 32 bits, allowing optimizations for 32 bits
 *   targets.
 * - The supported MJD range is -678575 through 2973483, which corresponds to 0001-01-01 through
 *   9999-12-31.
 * - A UTC leap second is accepted only as 23:59:60 on a positive leap day. A GLOT leap second is
 *   accepted only as 02:59:60 GLOT on a positive leap day.
 * - On a negative leap day, the omitted UTC second is 23:59:59 and the omitted GLOT second is
 *   02:59:59. The input functions reject those times.
 * - Output calendars are canonical. Invalid fields, invalid leap-second placement and years
 *   outside the supported range return `ECT_STATUS_INVALID_CALENDAR` or
 *   `ECT_STATUS_OUT_OF_RANGE`.
 * - UT1 calendars are canonical and never contain a leap second. On a UTC leap-second day, a
 *   UTC or GLOT calendar can show second 60 while the corresponding UT1 calendar uses ordinary
 *   seconds, so expect a representation change in addition to the dUT1 shift.
 */

/**
 * @defgroup ectime_julian Julian Date
 * @ingroup ectime_api
 * @brief Two-part Julian Date representation compatible with SOFA.
 *
 * @details
 * `ect_julian_date_t` uses the SOFA-compatible split `jd1 = 2400000.5 + MJD` and `jd2` as the
 * fraction of the day. Use the same convention when exchanging values with SOFA routines. Julian
 * Date is the only time/date format that uses floating-point arithmetic. This topic is available
 * when `ECT_ENABLE_FEATURE_JULIAN` is defined.
 *
 * @par Implementation notes
 * - The conversion normalizes the sum of `jd1` and `jd2`, rounds the day fraction to the nearest
 *   picosecond and clamps a rounded boundary to the last picosecond of the day.
 * - For UTC and, when GNSS is enabled, GLOT, the fraction uses the actual day length as its
 *   denominator: 86399 s, 86400 s or 86401 s. The representation is therefore a quasi-Julian Date
 *   on leap-second days.
 * - A `double` fraction has a resolution of about 10 ps per day. Use MJD plus picoseconds when an
 *   exact round trip is required.
 * - UT1 Julian Dates use the UT1-specific functions in @ref ectime_ut1 because they also need
 *   dUT1.
 */

/**
 * @defgroup ectime_gnss GNSS time
 * @ingroup ectime_api
 * @brief Unambiguous GNSS time and encoded-epoch rollover resolution.
 *
 * @details
 * This topic is available when `ECT_ENABLE_FEATURE_GNSS` is defined.
 *
 * `ect_gnss_time_t` represents an unambiguous GNSS time in the natural units of its scale.
 * GPST, GST and BDT use a full week count and picoseconds within the week. GLOT uses a full day
 * count from 1996-01-01 and picoseconds within the day.
 *
 * `ect_gnss_rollover_t` stores the era information needed to decode a modulo week or GLOT day. Use
 * `ectGnssRolloversFromReference()` to derive it from an absolute epoch, or keep it in application
 * configuration when the era is known.
 *
 * GNSS time constructors take the encoded epoch and the elapsed time within that epoch, in
 * picoseconds. GPST, GST and BDT are continuous time scales, so the time-of-week fields from a
 * navigation message can be used directly as elapsed time. GLOT has leap seconds, and its `tk`/`tb`
 * civil time fields never encode the leap second itself. Convert those civil fields to elapsed time
 * before calling a constructor:
 *
 * - Nominal days: use the civil time of day directly.
 * - Positive leap day: after the leap second, add 1 s to the civil time of day.
 * - Negative leap day: after the skipped second, subtract 1 s from the civil time of day.
 *
 * The constructors accept elapsed times across the full day length, including the leap second. A
 * time within the leap second itself can therefore be represented by propagating elapsed time from
 * the last `tk`/`tb` reference.
 *
 * @par Implementation notes
 * - GPST, GST and BDT have week moduli of 1024, 4096 and 8192 and no leap seconds. A full epoch is
 *   `rollover_count * modulus + encoded_week`.
 * - GLOT uses 1461-day four-year cycles. The ephemeris/almanac day NT/NA is in `[1, 1461]` and the
 *   cycle number N4 starts at 1. A full day is `(N4 - 1) * 1461 + (NA - 1)`, so the stored full
 *   epoch is zero-based while the encoded GLONASS day is one-based.
 * - `ectGnssTimeFromEncodedBounded()` selects the full epoch nearest to the reference epoch. A tie
 *   selects the later epoch. Keep the reference within half a rollover period of the encoded value.
 *   The function uses only `reference->scale` and `reference->epoch` to resolve the encoded epoch
 *   (week/day) to the full unambiguous epoch; it ignores `psOfEpoch`.
 * - In case a reference epoch is not known, the user can use `ectGnssTimeFromEncodedWithRollovers`
 *   to construct a GNSS time from the ambiguous encoded fields and the current rollover state.
 * - GLOT days can contain a positive or negative leap second. The validation functions use the UTC
 *   day before the GLOT day for the leap-second lookup.
 * - GNSS time values do not represent TAI, TT, UTC or UT1. Convert those scales through a TAI
 *   epoch.
 */

/**
 * @defgroup ectime_ut1 UT1 conversions
 * @ingroup ectime_api
 * @brief UT1 calendar and Julian Date conversions with an external dUT1 offset.
 *
 * @details
 * UT1 is related to UTC by the observed offset dUT1 = UT1 - UTC. The library does not calculate
 * dUT1; the caller supplies it in picoseconds. UT1 values are converted through UTC and then TAI.
 * The UT1-specific functions cover calendars and Julian Dates because those are the exposed UT1
 * representations. This topic requires `ECT_ENABLE_FEATURE_UT1` to be defined and at least one of
 * the calendar or Julian Date features. UT1 calendar functions require the calendar feature; UT1
 * Julian Date functions require the Julian Date feature.
 *
 * @par Implementation notes
 * - UT1 calendar input cannot contain a leap second. The function rejects `second == 60`.
 * - UT1 output calendars are canonical, so their second field is always below 60.
 * - On a positive UTC leap second, the sign of dUT1 selects whether a UT1 time just after UTC
 *   midnight belongs to the previous UTC day's leap second. Supply the correct IERS dUT1 value for
 *   the instant being converted.
 * - `ECT_SCALE_UT1` in the generic scale APIs returns `ECT_STATUS_UNSUPPORTED_SCALE`. Use the
 *   functions in this topic.
 * - UT1 Julian Dates share the precision and day-length notes of @ref ectime_julian.
 */

/**
 * @defgroup ectime_leap Leap-second table
 * @ingroup ectime_api
 * @brief Leap-second table management and UTC day-length lookup.
 *
 * @details
 * The leap-second table stores cumulative Delta Atomic Time (DAT = TAI - UTC) entries ordered by
 * UTC Modified Julian Day. The built-in table contains 28 entries from 1972-01-01 through
 * 2017-01-01. The table has room for `ECT_LEAP_MAX_ENTRIES` entries.
 *
 * Call `ectLeapInit()` once before using UTC, GLOT (when GNSS is enabled) or any leap-second table
 * function. `ectLeapInit()` restores the built-in table and installs `lockOps`. Pass `NULL` to
 * clear existing hooks and run without synchronization. `ectLeapReset()` restores the built-in
 * table without changing the installed hooks.
 *
 * @par Implementation notes
 * - Each new entry must have a later MJD than the previous entry and change DAT by exactly +1 s or
 *   -1 s. The function does not check that DAT stays positive; keep it positive as a precondition.
 * - The day length is derived from the current entry and the next entry. A +1 s step makes the
 *   preceding UTC day 86401 s long; a -1 s step makes it 86399 s long.
 * - A UTC date before the first table entry has no defined DAT and returns
 *   `ECT_STATUS_OUT_OF_RANGE`. The built-in table starts at 1972-01-01.
 * - A conversion holds the lock across all of its table lookups. Do not wrap a library call in the
 *   same lock. Do not call the hooks directly after installation; nested locks can deadlock.
 * - Lock operations are not used from interrupt service routines. The hooks have no failure
 *   reporting, so the platform lock must be initialized before `ectLeapInit()` is called.
 */

#endif /* DOXYGEN_H_ */
