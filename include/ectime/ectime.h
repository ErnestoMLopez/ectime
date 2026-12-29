/**
 * @file ectime.h
 * @brief Public interface of the ectime library.
 *
 * @author Ernesto M. López (ernesto.lopez@ing.unlp.edu.ar)
 * @date 2026-11-18
 */

#ifndef ECTIME_H_
#define ECTIME_H_

#include <ectime/ectimeconfig.h>

#ifdef __cplusplus
extern "C" {
#endif

/* =======================================================================
 * [INCLUDES]
 * =======================================================================
 */

#include <stddef.h>
#include <stdint.h>


/* =======================================================================
 * [MACROS]
 * =======================================================================
 */

/**
 * @addtogroup ectime_model
 * @{
 */

/** SI seconds in one hour. */
#define ECT_SECONDS_PER_HOUR 3600

/** SI seconds in one nominal day. */
#define ECT_SECONDS_PER_DAY 86400

/** Milliseconds in one SI second. */
#define ECT_MS_PER_SECOND 1000

/** Microseconds in one SI second. */
#define ECT_US_PER_SECOND 1000000

/** Nanoseconds in one SI second. */
#define ECT_NS_PER_SECOND 1000000000

/** Picoseconds in one SI second. */
#define ECT_PS_PER_SECOND 1000000000000ULL

/** Picoseconds in one hour. */
#define ECT_PS_PER_HOUR (ECT_PS_PER_SECOND * ECT_SECONDS_PER_HOUR)

/** Picoseconds in one nominal day. */
#define ECT_PS_PER_DAY (ECT_PS_PER_SECOND * ECT_SECONDS_PER_DAY)

/** Picoseconds in one week. */
#define ECT_PS_PER_WEEK (7ULL * ECT_PS_PER_DAY)

/**
 * @def ECT_ENABLE_FEATURE_CALENDAR
 * @brief Compile-time switch for Gregorian calendar types and conversions.
 *
 * The generated configuration header defines this macro when the calendar representation and its
 * conversion functions are enabled. When it is not defined, the types and functions are omitted
 * from the public interface and the library. Applications must not define this macro directly.
 */

/**
 * @def ECT_ENABLE_FEATURE_JULIAN
 * @brief Compile-time switch for two-part Julian Date types and conversions.
 *
 * The generated configuration header defines this macro when the Julian Date representation and
 * its conversion functions are enabled. When it is not defined, the types and functions are
 * omitted from the public interface and the library. Applications must not define this macro
 * directly.
 */

/**
 * @def ECT_ENABLE_FEATURE_UT1
 * @brief Compile-time switch for UT1 conversion functions.
 *
 * The generated configuration header defines this macro when UT1 conversions are enabled. UT1
 * requires either the calendar or the Julian Date feature, or both. The enabled representation
 * selects the available UT1 functions. Applications must not define this macro directly.
 */

/**
 * @def ECT_ENABLE_FEATURE_GNSS
 * @brief Compile-time switch for GNSS time scales and conversions.
 *
 * The generated configuration header defines this macro when the GNSS time representation and its
 * conversion functions are enabled. When it is not defined, the GNSS types and functions are
 * omitted from the public interface and the library. The generic scale conversion functions also
 * reject GNSS scales with ECT_STATUS_UNSUPPORTED_SCALE. The GNSS scale identifiers remain in
 * ect_time_scale_t regardless of this feature. Applications must not define this macro directly.
 */

#if defined(ECT_ENABLE_FEATURE_UT1) && !defined(ECT_ENABLE_FEATURE_CALENDAR) \
        && !defined(ECT_ENABLE_FEATURE_JULIAN)
#error "ECT_ENABLE_FEATURE_UT1 requires ECT_ENABLE_FEATURE_CALENDAR or ECT_ENABLE_FEATURE_JULIAN"
#endif

/** @} */

/**
 * @brief Maximum number of entries in the global leap-second table.
 * @ingroup ectime_leap
 */
#define ECT_LEAP_MAX_ENTRIES 32


/* =======================================================================
 * [TYPEDEF]
 * =======================================================================
 */

/**
 * @brief Result codes of the public interface.
 * @ingroup ectime_model
 */
typedef enum ect_status {
    ECT_STATUS_OK = 0,            ///< The operation completed successfully.
    ECT_STATUS_NULL_ARGUMENT,     ///< A required pointer is NULL.
    ECT_STATUS_INVALID_ARGUMENT,  ///< An argument has an invalid value.
    ECT_STATUS_INVALID_CALENDAR,  ///< The calendar fields do not give a valid date and time.
    ECT_STATUS_OUT_OF_RANGE,      ///< A value is outside its permitted range.
    ECT_STATUS_OVERFLOW,          ///< An integer operation overflowed.
    ECT_STATUS_UNSUPPORTED_SCALE  ///< The time scale is not supported.
} ect_status_t;

/**
 * @brief Identifiers of the supported time scales.
 *
 * @details A time scale identifier tells how to interpret the input or output fields that give a
 * time instant or epoch.
 * @ingroup ectime_time_scales
 */
typedef enum ect_time_scale {
    ECT_SCALE_TAI,   ///< International Atomic Time.
    ECT_SCALE_TT,    ///< Terrestrial Time.
    ECT_SCALE_UTC,   ///< Coordinated Universal Time.
    ECT_SCALE_GPST,  ///< GPS Time.
    ECT_SCALE_GST,   ///< Galileo Time.
    ECT_SCALE_BDT,   ///< BeiDou Time.
    ECT_SCALE_GLOT,  ///< GLONASS Time.
    ECT_SCALE_UT1,   ///< Universal Time UT1.
} ect_time_scale_t;

/**
 * @brief Time instant in the TAI scale with 1 ps resolution.
 *
 * @details An epoch represents one unambiguous time instant. mjd is the TAI Modified Julian Day.
 * MJD 0 is 1858-11-17 00:00:00 TAI. psOfDay is the number of picoseconds since 00:00 TAI and is
 * always normalized to [0, ECT_PS_PER_DAY). If you set the fields directly, call
 * ::ectEpochNormalize.
 * @ingroup ectime_epoch
 */
typedef struct ect_epoch {
    int32_t mjd;       ///< TAI Modified Julian Day.
    uint64_t psOfDay;  ///< Picoseconds since 00:00 TAI.
} ect_epoch_t;

/**
 * @brief Signed duration with 1 ps resolution.
 *
 * @details A duration is a time interval. You can add it to an epoch or subtract it from an epoch.
 * The normalized form uses a floor day count. psOfDay is always in [0, ECT_PS_PER_DAY). Thus, -1 ps
 * is {-1, ECT_PS_PER_DAY - 1}.
 * @ingroup ectime_duration
 */
typedef struct ect_duration {
    int32_t days;      ///< Signed day count.
    uint64_t psOfDay;  ///< Picoseconds from the start of the day.
} ect_duration_t;

#ifdef ECT_ENABLE_FEATURE_CALENDAR
/**
 * @brief Civil Gregorian calendar date and time.
 *
 * @details A calendar gives a date and time in any time scale. The caller must know the time scale
 * of the calendar. The year range permits optimized 32-bit algorithms. second can be 60 for a UTC
 * or GLOT leap second. The library validates each field when it creates an epoch from a calendar in
 * a given time scale.
 * @ingroup ectime_calendar
 */
typedef struct ect_calendar {
    int32_t year;         ///< Proleptic Gregorian year in [1, 9999].
    uint8_t month;        ///< Month in [1, 12].
    uint8_t day;          ///< Day of month in [1, 31].
    uint8_t hour;         ///< Hour in [0, 23].
    uint8_t minute;       ///< Minute in [0, 59].
    uint8_t second;       ///< Second in [0, 59], or 60 for a leap second.
    uint64_t psOfSecond;  ///< Picoseconds in the second, in [0, ECT_PS_PER_SECOND).
} ect_calendar_t;
#endif

#ifdef ECT_ENABLE_FEATURE_JULIAN
/**
 * @brief Two-part Julian Date.
 *
 * @details This type gives a time instant in any time scale and is compatible with the SOFA
 * routines. This type is lossy with respect to an epoch. The caller must know the time scale of the
 * Julian Date. jd1 is 2400000.5 + MJD. jd2 is the fraction of the scale day. The resolution is
 * about 10 ps. For UTC and GLOT, jd2 uses the actual day length as its denominator. The day length
 * is 86399 s, 86400 s or 86401 s, and depends on the leap-second step in effect.
 * @ingroup ectime_julian
 */
typedef struct ect_julian_date {
    double jd1;  ///< Day part, 2400000.5 + MJD.
    double jd2;  ///< Fraction of day in [0, 1).
} ect_julian_date_t;
#endif

#ifdef ECT_ENABLE_FEATURE_GNSS
/**
 * @brief Unambiguous GNSS time.
 *
 * @details This type gives an absolute time instant in a GNSS time scale. It uses the natural
 * units of that scale.
 *
 * For ECT_SCALE_GPST, ECT_SCALE_GST and ECT_SCALE_BDT, epoch is the full week count from the scale
 * reference epoch. psOfEpoch is in [0, ECT_PS_PER_WEEK).
 *
 * For ECT_SCALE_GLOT, epoch is the full GLONASS day count from 1996-01-01. The first day is 0. This
 * value is not the GLONASS day NT/NA in [1, 1461]. psOfEpoch is the elapsed time in that GLOT day.
 * Correct the encoded civil time of day for a leap second before you convert it to elapsed time. A
 * GLOT day can contain a positive leap second or can omit one after a negative step. The library
 * validates psOfEpoch against the actual day length: 86399 s, 86400 s or 86401 s.
 *
 * @warning This type must always contain an unambiguous GNSS time. To use a modulo epoch, use the
 * constructor functions. The GLONASS time scale origin is 1996-01-01 00:00:00 UTC+3. This is
 * 1995-12-31 21:00:00 UTC. Thus, the GLONASS time fields are always 3 h ahead of UTC. For
 * interoperability, convert to a TAI epoch and use the TAI epoch.
 *
 * @see ::ectGnssTimeFromEncodedWithRollovers ::ectGnssTimeFromEncodedBounded ::ectEpochFromGnssTime
 * @ingroup ectime_gnss
 */
typedef struct ect_gnss_time {
    ect_time_scale_t scale;  ///< GNSS time scale.
    uint32_t epoch;          ///< Full week, or full GLOT day.
    uint64_t psOfEpoch;      ///< Elapsed picoseconds in the week or GLOT day.
} ect_gnss_time_t;

/**
 * @brief Rollover state for encoded GNSS epochs.
 *
 * @details gpst, gst and bdt are the counts of completed week rollovers for each GNSS system time.
 * glot is the absolute GLONASS four-year interval number (field N4 of the almanac). It starts at 1
 * for 1996-01-01.
 *
 * The user must create and keep an instance of this structure to construct a GNSS time from an
 * ambiguous format. The user can derive it from an absolute TAI epoch or set default values for the
 * current era at compile time.
 *
 * @see ::ectGnssRolloversFromReference
 * @ingroup ectime_gnss
 */
typedef struct ect_gnss_rollover {
    uint32_t gpst;  ///< Number of completed GPS 1024-week rollovers.
    uint32_t gst;   ///< Number of completed Galileo 4096-week rollovers.
    uint32_t bdt;   ///< Number of completed BeiDou 8192-week rollovers.
    uint32_t glot;  ///< GLONASS four-year interval N4, starting at 1.
} ect_gnss_rollover_t;
#endif

/**
 * @brief Platform lock hooks for the internal global leap-second table.
 *
 * @details The library can add entries to the internal leap-second table and can reset the table to
 * the default entries. The user can define lock and unlock hooks to make table access thread-safe.
 * The library calls lock() before it reads or updates the table and calls unlock() after it. The
 * user argument goes to both hooks unchanged. It can be NULL if the hooks do not need a context,
 * for example when they use a file-scope mutex.
 *
 * A conversion holds the lock for all of its table lookups. Thus, the table cannot change between
 * lookups in one conversion.
 *
 * @warning Do not call the lock hooks directly after you install them. This rule prevents nested
 * locks. Not all conversions use the leap-second table, so not all conversions take the lock. Do
 * not use the API from interrupt service routines. The lock operations can block. The library
 * does not report a lock failure.
 * @ingroup ectime_leap
 */
typedef struct ect_leap_lock_ops {
    void (*lock)(void* user);    ///< Acquire the leap-table lock.
    void (*unlock)(void* user);  ///< Release the leap-table lock.
    void* user;                  ///< Opaque context passed to both hooks, if needed.
} ect_leap_lock_ops_t;


/* =======================================================================
 * [EXTERNAL DATA DECLARATION]
 * =======================================================================
 */

/* Ideally, this section should never be used on a public interface */

/* =======================================================================
 * [PUBLIC INTERFACE PROTOTYPES]
 * =======================================================================
 */

/**
 * @addtogroup ectime_time_scales
 * @{
 */

/**
 * @brief Tell if a time scale has leap seconds.
 *
 * @details ECT_SCALE_UTC and ECT_SCALE_GLOT have leap seconds. All other values do not.
 *
 * @param scale Time scale identifier
 * @return 1 if the time scale has leap seconds, 0 otherwise
 */
int ectIsLeapSecondsScale(const ect_time_scale_t scale);

/** @} */

#ifdef ECT_ENABLE_FEATURE_CALENDAR
/**
 * @addtogroup ectime_calendar
 * @{
 */

/**
 * @brief Tell if a year is a leap year in the proleptic Gregorian calendar.
 *
 * @param year Gregorian year
 * @return 1 if year is a leap year, 0 otherwise
 */
int ectIsLeapYear(const int32_t year);

/**
 * @brief Return the number of days in a month.
 *
 * @param year Gregorian year
 * @param month Month number in the range [1, 12]
 * @return Number of days in the month, in [28, 31], or 0 if month is not valid
 */
uint8_t ectDaysInMonth(const int32_t year, const uint8_t month);

/**
 * @brief Return the day number in a year.
 *
 * @param year Gregorian year
 * @param month Month number in the range [1, 12]
 * @param day Day of month in the range [1, 31]
 * @return Day of year in [1, 366], or 0 if month or day is outside its valid range
 */
uint16_t ectDayOfYear(const int32_t year, const uint8_t month, const uint8_t day);

/** @} */
#endif

/**
 * @addtogroup ectime_leap
 * @{
 */

/**
 * @brief Initialize the leap-second table and install optional lock hooks.
 *
 * @details This function restores the built-in table and copies lockOps into internal storage. To
 * run without synchronization, pass NULL or a structure with both hooks NULL. Use this mode only in
 * a single-threaded application. The function rejects a structure with only one hook. In that
 * case, the current hooks and table do not change.
 *
 * @warning The user context and the lock object that it refers to must stay valid while the hooks
 * are installed. The platform lock must be initialized before this call. Call ectLeapInit() one
 * time, before any other thread uses the library. Do not change the hooks after this call.
 *
 * @param lockOps Pointer to the structure with the lock and unlock hooks. Can be NULL if
 * synchronization is not needed.
 * @retval ECT_STATUS_INVALID_ARGUMENT if lockOps is not NULL and only one of lockOps->lock and
 * lockOps->unlock is NULL
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectLeapInit(const ect_leap_lock_ops_t* lockOps);

/**
 * @brief Restore the built-in leap-second table.
 *
 * @details The default entries contain the IERS leap-second table from 1972-01-01 through
 * 2017-01-01. The function discards entries that ectLeapAdd() added. The lock hooks installed by
 * ectLeapInit() protect the operation.
 */
void ectLeapReset(void);

/**
 * @brief Append an entry to the leap-second table.
 *
 * @details dat is Delta Atomic Time (TAI - UTC) in seconds. Keep Delta Atomic Time positive. The
 * function does not check this condition. The new MJD must be later than the MJD of the last
 * entry. dat must differ from the previous value by exactly 1 s. A +1 step adds a leap second to
 * the UTC day before the entry. That day has 86401 s. A -1 step removes 1 s from that day. That
 * day has 86399 s. Add entries in time order.
 *
 * The lock hooks installed by ectLeapInit() protect the operation. Do not add your own leap-table
 * lock around this call.
 *
 * @param mjd UTC Modified Julian Day of the new entry
 * @param dat Delta Atomic Time [s] of the new entry
 * @retval ECT_STATUS_OUT_OF_RANGE if the table is full
 * @retval ECT_STATUS_INVALID_ARGUMENT if one of the following conditions is true:
 * - The DAT step is not +1 or -1.
 * - The new MJD is not later than the last entry.
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectLeapAdd(const int32_t mjd, const uint32_t dat);

/**
 * @brief Look-up Delta Atomic Time and the UTC day length.
 *
 * @details This function reads the TAI - UTC offset from the table. If lod is not NULL, it also
 * gives the length of the UTC day that starts at utcMjd: 86399 s, 86400 s or 86401 s. This is a
 * read-only query over the same table that the time-scale conversions use. UTC before 1972-01-01 is
 * outside the supported range and causes ECT_STATUS_OUT_OF_RANGE.
 *
 * The function writes dat when the lookup succeeds. If lod is not NULL, the function also writes
 * the day length. The lookup fails if the UTC MJD is before the first table entry. In that case,
 * the function does not change dat and sets lod to 86400 when lod is not NULL. If dat is NULL, the
 * function returns ECT_STATUS_NULL_ARGUMENT and does not change lod. Use dat only when the return
 * status is ECT_STATUS_OK.
 *
 * The lock hooks installed by ectLeapInit() protect the lookup. Do not add your own leap-table lock
 * around this call.
 *
 * @param[in] utcMjd UTC Modified Julian Day for the lookup
 * @param[out] dat Pointer to store the Delta Atomic Time [s]
 * @param[out] lod Pointer to store the length of day [s]. Can be NULL.
 * @retval ECT_STATUS_NULL_ARGUMENT if dat is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if the UTC MJD is before the first recorded leap second
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectLeapGetDeltaAtomicTime(const int32_t utcMjd, uint32_t* dat, uint32_t* lod);

/** @} */

/**
 * @addtogroup ectime_duration
 * @{
 */

/**
 * @brief Construct a normalized duration from a signed number of picoseconds.
 *
 * @param ps Picosecond count (signed)
 * @return Normalized duration with psOfDay in [0, ECT_PS_PER_DAY)
 */
ect_duration_t ectDurationFromPs(const int64_t ps);

/**
 * @brief Construct a normalized duration from days and picoseconds.
 *
 * @details The function adds each complete day in psOfDay to days. The result is always normalized.
 *
 * @param[in] days Day count (signed)
 * @param[in] psOfDay Picosecond count (signed)
 * @param[out] duration Pointer to store the normalized duration
 * @retval ECT_STATUS_NULL_ARGUMENT if duration is NULL
 * @retval ECT_STATUS_OVERFLOW if the result is outside the days field range
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectDurationFromParts(const int32_t days, const int64_t psOfDay, ect_duration_t* duration);

/**
 * @brief Split a duration into its days and psOfDay fields and validate its normalization.
 *
 * @param[in] duration Pointer to the duration to split
 * @param[out] days Pointer to store the days field
 * @param[out] psOfDay Pointer to store the psOfDay field
 * @retval ECT_STATUS_NULL_ARGUMENT if duration, days or psOfDay is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if psOfDay is not lower than ECT_PS_PER_DAY
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectDurationToParts(const ect_duration_t* duration, int32_t* days, uint64_t* psOfDay);

/**
 * @brief Convert a duration to signed seconds as a double.
 *
 * @details The result is the duration rounded to the nearest double. The function splits the
 * picosecond field before the conversion. Thus, it keeps precision near a day boundary. A double
 * cannot hold 1 ps over long spans. The absolute error is half an ulp, about 1 ps for a value of
 * about 9000 s (2.5 h). Use ectDurationToParts() when you need an exact value.
 *
 * @param[in] duration Pointer to the duration to convert
 * @param[out] seconds Pointer to store the signed number of seconds
 * @retval ECT_STATUS_NULL_ARGUMENT if duration or seconds is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if psOfDay is not lower than ECT_PS_PER_DAY
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectDurationToSeconds(const ect_duration_t* duration, double* seconds);

/**
 * @brief Normalize a duration.
 *
 * @details This function changes psOfDay to the range [0, ECT_PS_PER_DAY). You need this function
 * only after manual operations on a duration. The library always returns normalized durations.
 *
 * @param[in,out] duration Pointer to the duration to normalize
 * @retval ECT_STATUS_NULL_ARGUMENT if duration is NULL
 * @retval ECT_STATUS_OVERFLOW if the result is outside the days field range
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectDurationNormalize(ect_duration_t* duration);

/**
 * @brief Add two durations: r = a + b.
 *
 * @param[in] a Pointer to the first duration
 * @param[in] b Pointer to the second duration
 * @param[out] result Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if a, b or result is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if a or b is not normalized
 * @retval ECT_STATUS_OVERFLOW if the result is outside the days field range
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectDurationAdd(const ect_duration_t* a, const ect_duration_t* b, ect_duration_t* result);

/**
 * @brief Subtract two durations: r = a - b.
 *
 * @param[in] a Pointer to the first duration
 * @param[in] b Pointer to the second duration
 * @param[out] result Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if a, b or result is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if a or b is not normalized
 * @retval ECT_STATUS_OVERFLOW if the result is outside the days field range
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectDurationSub(const ect_duration_t* a, const ect_duration_t* b, ect_duration_t* result);

/**
 * @brief Negate a duration: r = -d.
 *
 * @param[in] duration Pointer to the duration to negate
 * @param[out] result Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if duration or result is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if duration is not normalized
 * @retval ECT_STATUS_OVERFLOW if the result is outside the days field range
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectDurationNeg(const ect_duration_t* duration, ect_duration_t* result);

/**
 * @brief Compare two durations.
 *
 * @param[in] a Pointer to the first duration
 * @param[in] b Pointer to the second duration
 * @param[out] result Pointer to store the comparison result: -1, 0 or 1 when a is less than, equal
 * to or greater than b
 * @retval ECT_STATUS_NULL_ARGUMENT if a, b or result is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if a or b is not normalized
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectDurationComp(const ect_duration_t* a, const ect_duration_t* b, int* result);

/** @} */

/**
 * @addtogroup ectime_time_scales
 * @{
 */

/**
 * @brief Construct an epoch from an MJD day and picoseconds of day in a time scale.
 *
 * @details The result is always an absolute TAI instant. The input must be canonical for the time
 * scale. psOfDay must give an instant in the day. The valid range depends on the time scale and on
 * a leap second. The function validates psOfDay and does not normalize it.
 *
 * - ECT_SCALE_TAI and ECT_SCALE_TT accept psOfDay in [0, ECT_PS_PER_DAY).
 * - ECT_SCALE_GPST, ECT_SCALE_GST and ECT_SCALE_BDT accept psOfDay in [0, ECT_PS_PER_DAY). They
 *   reject a date before the scale origin (MJD 44244, 51412 and 53736).
 * - ECT_SCALE_UTC and ECT_SCALE_GLOT accept psOfDay in the range of the day length. GLOT also
 *   rejects a date before its origin (MJD 50083).
 * - ECT_SCALE_UT1 needs an observed dUT1 value. This interface does not support it.
 *
 * The function does not store the input scale with the epoch. This is intentional. An epoch is
 * always a TAI instant.
 *
 * @param[in] scale Time scale identifier that tells how to interpret the input
 * @param[in] mjd Modified Julian Day in the given scale
 * @param[in] psOfDay Picoseconds of day in the given scale, in [0, length of day)
 * @param[out] epoch Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if one of the following conditions is true:
 * - psOfDay is outside the valid range.
 * - scale is a GNSS scale and the date is before its origin.
 * - scale has leap seconds and the table lookup fails.
 * @retval ECT_STATUS_OVERFLOW if the result is outside the mjd field range
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if scale is ECT_SCALE_UT1 or an unknown value
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectEpochFromMjd(
        const ect_time_scale_t scale,
        const int32_t mjd,
        const uint64_t psOfDay,
        ect_epoch_t* epoch);

/**
 * @brief Convert an epoch to an MJD day and picoseconds of day in a time scale.
 *
 * @details The epoch argument is always an absolute TAI instant. The output pair is canonical for
 * the time scale. psOfDay is always less than the length of that day in the selected scale.
 *
 * - ECT_SCALE_TAI and ECT_SCALE_TT give psOfDay in [0, ECT_PS_PER_DAY).
 * - ECT_SCALE_GPST, ECT_SCALE_GST and ECT_SCALE_BDT give psOfDay in [0, ECT_PS_PER_DAY). They
 *   reject a date before the scale origin (MJD 44244, 51412 and 53736).
 * - ECT_SCALE_UTC and ECT_SCALE_GLOT can contain leap seconds. psOfDay is in [0, ECT_PS_PER_DAY)
 *   on a normal day, in [0, ECT_PS_PER_DAY + ECT_PS_PER_SECOND) on a positive leap day, or in [0,
 *   ECT_PS_PER_DAY - ECT_PS_PER_SECOND) on a negative leap day. GLOT also rejects a date before its
 *   origin (MJD 50083).
 * - ECT_SCALE_UT1 needs an observed dUT1 value. This interface does not support it.
 *
 * The conversion does not lose information. A valid output pair gives the same epoch when you
 * pass it to ectEpochFromMjd().
 *
 * The function does not store the output scale with the pair. This is intentional to prevent
 * missuse of epochs, as an epoch is always a TAI instant.
 *
 * @param[in] epoch Pointer to the input epoch to convert
 * @param[in] scale Time scale identifier in which to express the output
 * @param[out] mjd Modified Julian Day in the given scale
 * @param[out] psOfDay Picoseconds of day in the given scale, in [0, length of day)
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch, mjd or psOfDay is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if one of the following conditions is true:
 * - epoch is not normalized.
 * - scale is a GNSS scale and the date is before its origin.
 * - scale has leap seconds and the table lookup fails.
 * @retval ECT_STATUS_OVERFLOW if the result is outside the mjd type range
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if scale is ECT_SCALE_UT1 or an unknown value
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectEpochToMjd(
        const ect_epoch_t* epoch,
        const ect_time_scale_t scale,
        int32_t* mjd,
        uint64_t* psOfDay);

/** @} */

/**
 * @addtogroup ectime_epoch
 * @{
 */

/**
 * @brief Normalize an epoch in place.
 *
 * @details This function changes psOfDay to the range [0, ECT_PS_PER_DAY). You need this function
 * only after manual operations on an epoch. The library always returns normalized epochs.
 *
 * @param epoch Pointer to the epoch to normalize
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch is NULL
 * @retval ECT_STATUS_OVERFLOW if the result is outside the mjd field range
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectEpochNormalize(ect_epoch_t* epoch);

/**
 * @brief Add a duration to an epoch: r = e + d.
 *
 * @param[in] epoch Pointer to the initial epoch
 * @param[in] duration Pointer to the duration to add
 * @param[out] result Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch, duration or result is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if epoch or duration is not normalized
 * @retval ECT_STATUS_OVERFLOW if the result is outside the mjd field range
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochAdd(const ect_epoch_t* epoch, const ect_duration_t* duration, ect_epoch_t* result);

/**
 * @brief Subtract a duration from an epoch: r = e - d.
 *
 * @param[in] epoch Pointer to the initial epoch
 * @param[in] duration Pointer to the duration to subtract
 * @param[out] result Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch, duration or result is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if epoch or duration is not normalized
 * @retval ECT_STATUS_OVERFLOW if the result is outside the mjd field range
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochSub(const ect_epoch_t* epoch, const ect_duration_t* duration, ect_epoch_t* result);

/**
 * @brief Calculate the difference between two epochs as a duration: r = m - s.
 *
 * @param[in] minuend Pointer to the minuend epoch
 * @param[in] subtrahend Pointer to the subtrahend epoch
 * @param[out] result Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if minuend, subtrahend or result is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if minuend or subtrahend is not normalized
 * @retval ECT_STATUS_OVERFLOW if the result is outside the days field range
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochDiff(const ect_epoch_t* minuend, const ect_epoch_t* subtrahend, ect_duration_t* result);

/**
 * @brief Compare two epochs.
 *
 * @param[in] a Pointer to the first epoch
 * @param[in] b Pointer to the second epoch
 * @param[out] result Pointer to store the comparison result: -1, 0 or 1 when a is earlier than,
 * equal to or later than b
 * @retval ECT_STATUS_NULL_ARGUMENT if a, b or result is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if a or b is not normalized
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectEpochComp(const ect_epoch_t* a, const ect_epoch_t* b, int* result);

/** @} */

#ifdef ECT_ENABLE_FEATURE_CALENDAR
/**
 * @addtogroup ectime_calendar
 * @{
 */

/**
 * @brief Construct an epoch from calendar fields in a time scale.
 *
 * @details The result is always an absolute TAI instant. scale selects the time scale of the
 * calendar. The function accepts a leap second only at the correct position on a leap day. For UTC
 * and GLOT, 23:59:60 and 02:59:60 are valid input times when the date has a positive leap second.
 * The function always rejects leap seconds for TAI, TT, GPST, GST and BDT. GNSS scales reject a
 * date before their origin. ECT_SCALE_UT1 needs an observed dUT1 value, so this interface does not
 * support it.
 *
 * @warning The calendar year must be in [1, 9999]. This range permits algorithm optimizations.
 *
 * @see ::ectEpochFromUt1Calendar
 *
 * @param[in] calendar Pointer to the input calendar
 * @param[in] scale Time scale identifier that tells how to interpret the input
 * @param[out] epoch Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if calendar or epoch is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if one of the following conditions is true:
 * - The calendar year is outside [1, 9999].
 * - scale is a GNSS scale and the date is before its origin.
 * - scale has leap seconds, second is not 60, and the table lookup fails.
 * @retval ECT_STATUS_INVALID_CALENDAR if one of the following conditions is true:
 * - A calendar field is outside its valid range.
 * - A leap second is not at 23:59:60 UTC or 02:59:60 GLOT.
 * - A leap second is on a date that has no positive leap second.
 * - The time is the skipped second of a negative leap second day.
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if scale is ECT_SCALE_UT1 or an unknown value
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectEpochFromCalendar(
        const ect_calendar_t* calendar,
        const ect_time_scale_t scale,
        ect_epoch_t* epoch);

/**
 * @brief Convert an epoch to calendar fields in a time scale.
 *
 * @details The epoch argument is always an absolute TAI instant. scale selects the time scale of
 * the calendar. The output calendar is canonical for the time scale. For UTC and GLOT, 23:59:60 and
 * 02:59:60 are valid output times. GNSS scales reject a date before their origin. ECT_SCALE_UT1
 * needs an observed dUT1 value, so this interface does not support it.
 *
 * @warning The calendar year is in [1, 9999]. This range permits algorithm optimizations.
 *
 * @see ::ectEpochToUt1Calendar
 *
 * @param[in] epoch Pointer to the input epoch
 * @param[in] scale Time scale identifier in which to express the calendar
 * @param[out] calendar Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch or calendar is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if one of the following conditions is true:
 * - epoch is not normalized.
 * - scale is a GNSS scale and the date is before its origin.
 * - scale has leap seconds and the table lookup fails.
 * - The result has a calendar year outside [1, 9999].
 * @retval ECT_STATUS_OVERFLOW if an intermediate value is outside the mjd field range
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if scale is ECT_SCALE_UT1 or an unknown value
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectEpochToCalendar(
        const ect_epoch_t* epoch,
        const ect_time_scale_t scale,
        ect_calendar_t* calendar);

/** @} */
#endif

#ifdef ECT_ENABLE_FEATURE_JULIAN
/**
 * @addtogroup ectime_julian
 * @{
 */

/**
 * @brief Construct an epoch from a two-part Julian Date in a time scale.
 *
 * @details The result is always an absolute TAI instant. scale selects the time scale of the
 * Julian Date. jd1 must contain 2400000.5 + MJD and jd2 must contain the fraction of the day. The
 * function normalizes the sum of jd1 and jd2. If you use SOFA, use this convention. UTC leap
 * seconds use a quasi-JD fraction of the actual day. The day can be 86399 s, 86400 s or 86401 s
 * long. ECT_SCALE_UT1 needs an observed dUT1 value, so this interface does not support it.
 *
 * @warning A double fraction limits the conversion. The resolution is about 10 ps for one day. Use
 * MJD and picoseconds when you need an exact round trip.
 *
 * @see ::ectEpochFromUt1JulianDate
 *
 * @param[in] jd Pointer to the input Julian Date
 * @param[in] scale Time scale identifier that tells how to interpret the input
 * @param[out] epoch Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if jd or epoch is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if one of the following conditions is true:
 * - jd is outside the representable range.
 * - scale has leap seconds and the table lookup fails.
 * - scale is a GNSS scale and the date is before its origin.
 * @retval ECT_STATUS_OVERFLOW if an intermediate value or the result is outside the mjd field
 * range
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if scale is ECT_SCALE_UT1 or an unknown value
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectEpochFromJulianDate(
        const ect_julian_date_t* jd,
        const ect_time_scale_t scale,
        ect_epoch_t* epoch);

/**
 * @brief Convert an epoch to a two-part Julian Date in a time scale.
 *
 * @details The epoch argument is always an absolute TAI instant. scale selects the time scale of
 * the Julian Date. jd1 contains 2400000.5 + MJD and jd2 contains the fraction of the day. UTC leap
 * seconds use a quasi-JD fraction of the actual day. The day can be 86399 s, 86400 s or 86401 s
 * long. ECT_SCALE_UT1 needs an observed dUT1 value, so this interface does not support it.
 *
 * @warning A double fraction limits the conversion. The resolution is about 10 ps for one day. Use
 * MJD and picoseconds when you need an exact round trip.
 *
 * @see ::ectEpochToUt1JulianDate
 *
 * @param[in] epoch Pointer to the input epoch
 * @param[in] scale Time scale identifier in which to express the Julian Date
 * @param[out] jd Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch or jd is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if one of the following conditions is true:
 * - epoch is not normalized.
 * - scale has leap seconds and the table lookup fails.
 * - scale is a GNSS scale and the date is before its origin.
 * @retval ECT_STATUS_OVERFLOW if an intermediate value is outside the mjd field range
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if scale is ECT_SCALE_UT1 or an unknown value
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochToJulianDate(const ect_epoch_t* epoch, const ect_time_scale_t scale, ect_julian_date_t* jd);

/** @} */
#endif

#ifdef ECT_ENABLE_FEATURE_UT1
/**
 * @addtogroup ectime_ut1
 * @{
 */

#ifdef ECT_ENABLE_FEATURE_CALENDAR
/**
 * @brief Construct an epoch from calendar fields in the UT1 time scale with a known dUT1 offset.
 *
 * @details The result is always an absolute TAI instant. The function interprets the input calendar
 * as UT1. dUT1 is the UT1 - UTC offset. The function subtracts dUT1 from the input to get UTC.
 * Then it converts UTC to TAI with the leap-second table. This function rejects a leap second.
 *
 * @warning The calendar year must be in [1, 9999]. This range permits algorithm optimizations.
 *
 * @see ::ectEpochFromCalendar
 *
 * @param[in] calendar Pointer to the input calendar
 * @param[in] dut1Ps Offset UT1 - UTC [ps]
 * @param[out] epoch Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if calendar or epoch is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if one of the following conditions is true:
 * - The calendar year is outside [1, 9999].
 * - The UTC date is before the start of the leap-second table.
 * - The UTC time is outside the valid range of its UTC day.
 * @retval ECT_STATUS_INVALID_CALENDAR if a calendar field is invalid or second is 60
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochFromUt1Calendar(const ect_calendar_t* calendar, const int64_t dut1Ps, ect_epoch_t* epoch);

/**
 * @brief Convert an epoch to calendar fields in the UT1 time scale.
 *
 * @details The epoch argument is always an absolute TAI instant. The function converts the epoch to
 * UTC and applies dUT1. The output calendar is canonical, so second is always less than 60.
 *
 * @warning The calendar year is in [1, 9999]. This range permits algorithm optimizations.
 *
 * @see ::ectEpochToCalendar
 *
 * @param[in] epoch Pointer to the input epoch
 * @param[in] dut1Ps Offset UT1 - UTC [ps]
 * @param[out] calendar Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch or calendar is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if one of the following conditions is true:
 * - epoch is not normalized.
 * - The UTC date is before the start of the leap-second table.
 * - The result has a calendar year outside [1, 9999].
 * @retval ECT_STATUS_OVERFLOW if an intermediate value is outside the mjd field range
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochToUt1Calendar(const ect_epoch_t* epoch, const int64_t dut1Ps, ect_calendar_t* calendar);
#endif

#ifdef ECT_ENABLE_FEATURE_JULIAN
/**
 * @brief Construct an epoch from a two-part Julian Date in the UT1 time scale.
 *
 * @details The result is always an absolute TAI instant. jd1 must contain 2400000.5 + MJD and jd2
 * must contain the fraction of the day. The function normalizes the sum of jd1 and jd2. If you use
 * SOFA, use this convention. The function interprets the input as UT1. dUT1 is the UT1 - UTC
 * offset. The function subtracts dUT1 from the input to get UTC. Then it converts UTC to TAI with
 * the leap-second table.
 *
 * @warning A double fraction limits the conversion. The resolution is about 10 ps for one day. Use
 * MJD and picoseconds when you need an exact round trip.
 *
 * @see ::ectEpochFromJulianDate
 *
 * @param[in] jd Pointer to the input Julian Date
 * @param[in] dut1Ps Offset UT1 - UTC [ps]
 * @param[out] epoch Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if jd or epoch is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if one of the following conditions is true:
 * - jd is outside the representable range.
 * - The UTC date is before the start of the leap-second table.
 * - The UTC time is outside the valid range of its UTC day.
 * @retval ECT_STATUS_OVERFLOW if an intermediate value or the result is outside the mjd field
 * range
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochFromUt1JulianDate(const ect_julian_date_t* jd, const int64_t dut1Ps, ect_epoch_t* epoch);

/**
 * @brief Convert an epoch to a two-part Julian Date in the UT1 time scale.
 *
 * @details The epoch argument is always an absolute TAI instant. The function converts the epoch to
 * UTC and applies dUT1. jd1 contains 2400000.5 + MJD and jd2 contains the fraction of the day.
 *
 * @warning A double fraction limits the conversion. The resolution is about 10 ps for one day. Use
 * MJD and picoseconds when you need an exact round trip.
 *
 * @see ::ectEpochToJulianDate
 *
 * @param[in] epoch Pointer to the input epoch
 * @param[in] dut1Ps Offset UT1 - UTC [ps]
 * @param[out] jd Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch or jd is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if one of the following conditions is true:
 * - epoch is not normalized.
 * - The UTC date is before the start of the leap-second table.
 * @retval ECT_STATUS_OVERFLOW if an intermediate value is outside the mjd field range
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochToUt1JulianDate(const ect_epoch_t* epoch, const int64_t dut1Ps, ect_julian_date_t* jd);
#endif

/** @} */
#endif

#ifdef ECT_ENABLE_FEATURE_GNSS
/**
 * @addtogroup ectime_gnss
 * @{
 */

/**
 * @brief Construct an epoch from an unambiguous GNSS time.
 *
 * @details The result is always an absolute TAI instant. gnss must contain the full epoch count:
 * the week for GPST, GST and BDT, or the day for GLOT. For GLOT, the valid range of psOfEpoch
 * includes a leap second when the day has one.
 *
 * @param[in] gnss Pointer to the input unambiguous GNSS time
 * @param[out] epoch Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if gnss or epoch is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if one of the following conditions is true:
 * - gnss is not normalized.
 * - gnss->scale is GLOT and the table lookup fails.
 * - The date is before the scale origin.
 * @retval ECT_STATUS_OVERFLOW if an intermediate value or the result is outside the mjd field
 * range
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if gnss->scale is not a GNSS scale or is an unknown value
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectEpochFromGnssTime(const ect_gnss_time_t* gnss, ect_epoch_t* epoch);

/**
 * @brief Convert an epoch to an unambiguous GNSS time in a scale.
 *
 * @details The epoch argument is always an absolute TAI instant. scale selects the GNSS time scale
 * of the output.
 *
 * @param[in] epoch Pointer to the input epoch
 * @param[in] scale Time scale identifier in which to express the GNSS fields
 * @param[out] gnss Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch or gnss is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if one of the following conditions is true:
 * - epoch is not normalized.
 * - scale is GLOT and the table lookup fails.
 * - The date is before the scale origin.
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if scale is not a GNSS scale or is an unknown value
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochToGnssTime(const ect_epoch_t* epoch, const ect_time_scale_t scale, ect_gnss_time_t* gnss);

/**
 * @brief Convert between GNSS scales through an absolute TAI epoch.
 *
 * @details This function converts source to TAI and then converts TAI to target.
 *
 * @param[in] source Pointer to the input GNSS time
 * @param[in] target Time scale identifier in which to express the GNSS fields
 * @param[out] result Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if source or result is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if one of the following conditions is true:
 * - source is not normalized.
 * - source->scale or target is GLOT and the table lookup fails.
 * - The date is before the target scale origin.
 * @retval ECT_STATUS_OVERFLOW if a GNSS epoch is too large for the mjd field range
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if source->scale or target is not a GNSS scale or is an
 * unknown value
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectGnssTimeToGnssTime(
        const ect_gnss_time_t* source,
        const ect_time_scale_t target,
        ect_gnss_time_t* result);

/**
 * @brief Construct a GNSS time from an encoded epoch and explicit rollovers.
 *
 * @details Use this function to construct an unambiguous GNSS time when you know the GNSS era from
 * an external source, for example from default values at compile time. The rollover state selects
 * a fixed era. It must belong to the same era as the transmitted data.
 *
 * For GPST, GST and BDT, psOfEpoch is the elapsed time in the week, in [0, ECT_PS_PER_WEEK).
 * encodedEpoch is the transmitted week number in [0, 1024), [0, 4096) or [0, 8192). The function
 * uses the matching rollover count in rollover:
 *
 *     fullEpoch = count * modulus + encodedEpoch
 *
 * For GLOT, encodedEpoch is the GLONASS day NT/NA in [1, 1461] and rollover->glot is the four-year
 * interval N4, which starts at 1. psOfEpoch is the elapsed time in the GLOT day, in the range of
 * the actual day length: 86399 s, 86400 s or 86401 s. Correct the encoded civil time of day for a
 * leap second before you convert it to elapsed time. The function calculates:
 *
 *     fullEpoch = (N4 - 1) * 1461 + (NT - 1)
 *
 * @param[in] scale Time scale identifier in which to express the GNSS fields
 * @param[in] encodedEpoch GPST/GST/BDT week in modulo form, or GLOT NT/NA day in a 4-year interval
 * @param[in] psOfEpoch Elapsed picoseconds in the week or day, in the valid range for scale
 * @param[in] rollover Pointer to the rollover state
 * @param[out] gnss Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if rollover or gnss is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if one of the following conditions is true:
 * - encodedEpoch is outside its range.
 * - psOfEpoch is outside the valid range for scale.
 * - scale is GLOT and the table lookup fails.
 * @retval ECT_STATUS_INVALID_ARGUMENT if scale is GLOT and rollover->glot is 0
 * @retval ECT_STATUS_OVERFLOW if the full epoch is too large for the mjd field range
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if scale is not a GNSS scale or is an unknown value
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectGnssTimeFromEncodedWithRollovers(
        const ect_time_scale_t scale,
        const uint32_t encodedEpoch,
        const uint64_t psOfEpoch,
        const ect_gnss_rollover_t* rollover,
        ect_gnss_time_t* gnss);

/**
 * @brief Construct a GNSS time from an encoded epoch bounded by a reference epoch.
 *
 * @details Use this function to construct an unambiguous GNSS time when you know the GNSS era from
 * another internal source, for example from a receiver time that is already unambiguous. reference
 * selects the rollover era. The result is the full week or GLOT day that matches encodedEpoch and
 * is nearest to reference->epoch. If two results are at the same distance, the function selects the
 * later one. reference->scale selects the interpretation of encodedEpoch and the scale of the
 * result. Thus, reference must use the same scale as the encoded message.
 *
 * The function uses only reference->scale and reference->epoch. It ignores reference->psOfEpoch.
 * For reliable resolution, reference must be within half a rollover period of the transmitted
 * epoch: about 512 weeks for GPST, 2048 weeks for GST, 4096 weeks for BDT and 730.5 days for GLOT.
 *
 * The input encoded data must be in the valid range for the scale. For GPST, GST and BDT, psOfEpoch
 * must be in [0, ECT_PS_PER_WEEK). For GLOT, psOfEpoch must be in [0, length of day). The function
 * rejects values that would carry into the next week or day. It does not normalize them.
 *
 * @see ::ectGnssTimeFromEncodedWithRollovers
 *
 * @param[in] reference Pointer to the reference GNSS time used to disambiguate the encoded epoch
 * @param[in] encodedEpoch GPST/GST/BDT week in modulo form, or GLOT NT/NA day in a 4-year interval
 * @param[in] psOfEpoch Picoseconds in the week or day, in the valid range for the scale
 * @param[out] gnss Pointer to store the result
 * @retval ECT_STATUS_NULL_ARGUMENT if reference or gnss is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if one of the following conditions is true:
 * - encodedEpoch or psOfEpoch is outside its range.
 * - The resolved full epoch is less than 0.
 * - reference->scale is GLOT and the table lookup fails.
 * @retval ECT_STATUS_OVERFLOW if the full epoch is too large for the mjd field range
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if reference->scale is not a GNSS scale or is an unknown
 * value
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectGnssTimeFromEncodedBounded(
        const ect_gnss_time_t* reference,
        const uint32_t encodedEpoch,
        const uint64_t psOfEpoch,
        ect_gnss_time_t* gnss);


/**
 * @brief Derive GNSS rollover state from an absolute TAI reference epoch.
 *
 * @details The function converts reference to each GNSS scale and stores the era that contains it:
 * gpst = week / 1024, gst = week / 4096, bdt = week / 8192 and glot = day / 1461 + 1. The function
 * uses only the elapsed week or day count. It ignores psOfEpoch, the elapsed time within the week
 * or day.
 *
 * If the origin of a scale is later than reference, the function reports the first era of that
 * scale: gpst/gst/bdt = 0 and glot = 1. A GNSS time before the origin is not representable, and
 * this era is the nearest valid era.
 *
 * @param[in] reference Pointer to the reference epoch
 * @param[out] rollovers Pointer to store the rollover state
 * @retval ECT_STATUS_NULL_ARGUMENT if reference or rollovers is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if reference is not normalized
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectGnssRolloversFromReference(
        const ect_epoch_t* reference,
        ect_gnss_rollover_t* rollovers);

/** @} */
#endif

#ifdef __cplusplus
}
#endif

#endif /* ECTIME_H_ */
