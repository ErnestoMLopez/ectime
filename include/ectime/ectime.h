/**
 * @file ectime.h
 * @brief Public interface for the ectime library.
 *
 * @author Ernesto M. López (ernesto.lopez@ing.unlp.edu.ar)
 * @date 2026-11-18
 */

#ifndef ECTIME_H_
#define ECTIME_H_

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

/** Picoseconds in one weeek. */
#define ECT_PS_PER_WEEK (7ULL * ECT_PS_PER_DAY)

/** Maximum number of entries held by the global leap-second table. */
#define ECT_LEAP_MAX_ENTRIES 32


/* =======================================================================
 * [TYPEDEF]
 * =======================================================================
 */

/**
 * @brief Result codes of public interfaces.
 */
typedef enum ect_status {
    ECT_STATUS_OK = 0,            ///< Operation completed successfully.
    ECT_STATUS_NULL_ARGUMENT,     ///< A required pointer was NULL.
    ECT_STATUS_INVALID_ARGUMENT,  ///< An argument has an invalid value.
    ECT_STATUS_INVALID_CALENDAR,  ///< Calendar fields are not a valid date/time.
    ECT_STATUS_OUT_OF_RANGE,      ///< A value is outside its representable range.
    ECT_STATUS_OVERFLOW,          ///< An integer operation overflowed.
    ECT_STATUS_UNSUPPORTED_SCALE  ///< The requested time scale is not supported.
} ect_status_t;

/**
 * @brief Identifiers for the supported time scales.
 *
 * @details Timescales identifiers in ectime are used to express in which scale are expressed the
 * input/output fields needed to construct/deconstruct an unambiguous time instant or epoch.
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
 * @brief Time instant in TAI scale with one-picosecond resolution.
 *
 * @details An epoch is used to represent an unambiguous time instant. The MJD is the TAI Modified
 * Julian Day, with MJD 0 at 1858-11-17 00:00:00 TAI, and psOfDay is always normalized to [0,
 * ECT_PS_PER_DAY). If not (by manual creation), use ::ectEpochNormalize.
 */
typedef struct ect_epoch {
    int32_t mjd;       ///< TAI Modified Julian Day.
    uint64_t psOfDay;  ///< Picoseconds since 00:00 TAI.
} ect_epoch_t;

/**
 * @brief Signed duration with one-picosecond resolution.
 *
 * @details A duration represent a time interval and can be used to perform arithmetic operations
 * over an epoch. The normalized representation uses a floor day count: psOfDay is always normalized
 * to [0, ECT_PS_PER_DAY), so -1 ps is represented as {-1, ECT_PS_PER_DAY - 1}.
 */
typedef struct ect_duration {
    int32_t days;      ///< Signed day count.
    uint64_t psOfDay;  ///< Picoseconds since the start of the day.
} ect_duration_t;

/**
 * @brief Civil Gregorian calendar date and time.
 *
 * @details A calendar can be used to represent a time instant in any time scale, i.e. a calendar
 * must always be interpreted accordingly to a user-known time scale. The year field is restricted
 * in range to allow for 32-bits optimized algorithms. The second field may be 60 in order to
 * represent a UTC leap second. Validation of each field is performed implicitly at the creation of
 * an epoch from a calendar in a given time scale.
 */
typedef struct ect_calendar {
    int32_t year;         ///< Proleptic Gregorian year in range [1, 9999].
    uint8_t month;        ///< Month in [1, 12].
    uint8_t day;          ///< Day of month in [1, 28/29/30/31].
    uint8_t hour;         ///< Hour in [0, 23].
    uint8_t minute;       ///< Minute in [0, 59].
    uint8_t second;       ///< Second in [0, 59/60].
    uint64_t psOfSecond;  ///< Picoseconds within the second.
} ect_calendar_t;

/**
 * @brief Two-part Julian Date.
 *
 * @details This is a lossy time instant representation in any time scale, compatible with the SOFA
 * routines. A Julian Date must be always be interpreted accordingly to a user-known time scale.
 * Part jd1 is 2400000.5 + MJD while part jd2 is the fraction of the scale day, giving a resolution
 * on the order of 10 ps. For UTC and GLOT, jd2 is a quasi-JD fraction whose denominator is the
 * actual day length: 86399, 86400 or 86401 SI seconds depending on the leap-second step in effect.
 */
typedef struct ect_julian_date {
    double jd1;  ///< Day part, 2400000.5 + MJD.
    double jd2;  ///< Fraction of day in [0, 1).
} ect_julian_date_t;

/**
 * @brief Unambiguous GNSS time.
 *
 * @details This is an absolute representation of a time instant in a GNSS time scale, expressed in
 * the GNSS natural units. For ECT_SCALE_GPST, ECT_SCALE_GST and ECT_SCALE_BDT, epoch is the full
 * week count since the scale reference epoch and psOfEpoch normalized to [0, ECT_PS_PER_WEEK). For
 * ECT_SCALE_GLOT, epoch is the full GLONASS day count since 1996-01-01 starting at 0 (notice that
 * it is not directly the GLONASS day NT/NA in [1, 1461]), and psOfEpoch is the elapsed time within
 * that GLOT day. GLOT days may contain a positive leap second or omit one after a negative step, so
 * psOfEpoch is validated against the actual day length (86399 s, 86400 s or 86401 s).
 *
 * @warning This data type shall always hold an unambiguous GNSS time. To handle epochs in they
 * modulo form see the constructor-like functions. Note also that the GLONASS time scale origin is
 * 1996-01-01 00:00:00 UTC+3, i.e. 1995-12-31 21:00:00 UTC, so a GLONASS time will always be shifted
 * 3 hours from the rest of the timescales. For interoperability, the user is adviced to convert to
 * a TAI epoch and operate unambiguously with it.
 *
 * @see ::ectGnssTimeFromEncodedWithRollovers ::ectGnssTimeFromEncodedBounded ::ectEpochFromGnssTime
 */
typedef struct ect_gnss_time {
    ect_time_scale_t scale;  ///< GNSS time scale.
    uint32_t epoch;          ///< Full week, or full GLOT day.
    uint64_t psOfEpoch;      ///< Picoseconds within the week or GLOT day.
} ect_gnss_time_t;

/**
 * @brief Rollover state used to resolve encoded GNSS epochs.
 *
 * @details Fields gpst, gst and bdt are the number of completed week rollovers for each GNSS system
 * time. Field glot is the absolute GLONASS four-year interval number (field N4 of its almanac),
 * starting at 1 for 1996-01-01.
 *
 * The user is responsible to create and mantain an instance of this structure if constructing a
 * GNSS time from an ambiguous format is needed. It can be derived from an absolute TAI epoch, or
 * initialize it directly with default values, tipically dependant of the current era at compile
 * time.
 *
 * @see ::ectGnssRolloversFromReference
 */
typedef struct ect_gnss_rollover {
    uint32_t gpst;  ///< GPS 1024-week rollovers.
    uint32_t gst;   ///< Galileo 4096-week rollovers.
    uint32_t bdt;   ///< BeiDou 8192-week rollovers.
    uint32_t glot;  ///< GLONASS four-year interval N4, starting at 1.
} ect_gnss_rollover_t;

/**
 * @brief Platform lock hooks for the internal global leap-second table.
 *
 * @details The internal leap seconds table can be modified by adding entries or resetting it to the
 * default table. To make its lookup thread-safe, the user can define hooks for locking/unlocking
 * mechanisms available in its platform. The library calls lock() before and unlock() after every
 * access to the leap-second table. Argument user is passed unchanged to both hooks and may be NULL
 * when the hooks do not need context, for example when they use a file-scope mutex. Locking is
 * internally applied around a whole conversion, so a conversion that performs several lookups will
 * not observe a table update between them.
 *
 * @warning The lock mechanism shall not be used outside ectime after its hooks are setted, to
 * prevent nested locking. Not every conversion makes use of the lock, but as a general rule the API
 * is should not be used from interrupt service routines, to avoid potential conflicts. The lock
 * operations are expected to block; lock failure is not reported.
 */
typedef struct ect_leap_lock_ops {
    void (*lock)(void* user);    ///< Acquire the leap-table lock.
    void (*unlock)(void* user);  ///< Release the leap-table lock.
    void* user;                  ///< Opaque context passed to both hooks (if needed).
} ect_leap_lock_ops_t;

/**
 * @brief Presence of the CCSDS time code preamble field (P-field).
 *
 * @details With an implicit P-field only the T-field is encoded and the time code parameters are
 * taken from the caller-provided structure. With an explicit P-field the code starts with a P-field
 * octet with the time code parameters.
 */
typedef enum ect_ccsds_preamble {
    ECT_CCSDS_PFIELD_IMPLICIT = 0,  ///< T-field only; options come from the structure.
    ECT_CCSDS_PFIELD_EXPLICIT = 1   ///< P-field followed by the T-field.
} ect_ccsds_preamble_t;

/**
 * @brief CCSDS Unsegmented Time Code (CUC), Level 1.
 *
 * @details CUC counts TAI seconds from 1958-01-01 00:00:00 TAI. The code is continuous and does
 * not contain leap seconds. The T-field holds a coarse count of whole seconds followed by an
 * optional binary fraction of a second, given a fixed point time representation. This is a generic
 * decoded representation, for an encoded version see the associated functions below.
 *
 * coarseOctets and fineOctets select the encoded field widths. Currently, only the base Level 1
 * CCSDS P-field widths are supported: coarseOctets is in [1, 4] and fineOctets is in [0, 3].
 *
 * coarse is the number of whole seconds since the CUC epoch. fine is the binary fraction of a
 * second, left aligned to fineOctets, so the time resolution is 1 / 2^(8 * fineOctets). When
 * fineOctets is 0, fine must be 0.
 *
 * The coarse and fine fields are 64 bits wide so in the future P-field extensions support can be
 * added to carry wider counts or finer fractions without changing the structure layout.
 *
 * @see ::ectEpochToCcsdsCuc ::ectEpochFromCcsdsCuc ::ectCcsdsCucEncode ::ectCcsdsCucDecode
 */
typedef struct ect_ccsds_cuc {
    uint8_t coarseOctets;  ///< Coarse field width in octets, in [1, 4].
    uint8_t fineOctets;    ///< Fine field width in octets, in [0, 3].
    uint64_t coarse;       ///< TAI seconds since 1958-01-01.
    uint64_t fine;         ///< Fraction of second, left aligned (binary fixed point).
} ect_ccsds_cuc_t;

/**
 * @brief CCSDS Day Segmented Time Code (CDS), Level 1.
 *
 * @details CDS counts UTC days from 1958-01-01 and represents the time of day as milliseconds plus
 * an optional submillisecond segment. The format is UTC-based, so a positive leap second day has
 * 86,401,000 ms and the last valid value of msOfDay is 86,400,999; a negative leap second day has
 * 86,399,000 ms. This is a generic decoded representation, for an encoded version see the
 * associated functions below.
 *
 * dayOctets and subMsOctets select the encoded widths. dayOctets is 2 or 3. subMsOctets is 0, 2 or
 * 4:
 * - 0 = ms resolution: no submillisecond segment
 * - 2 = us resolution: subMs counts microseconds of a millisecond, in [0, 999]
 * - 4 = ps resolution: subMs counts picoseconds of a millisecond, in [0, 999999999]
 *
 * @see ::ectEpochToCcsdsCds ::ectEpochFromCcsdsCds ::ectCcsdsCdsEncode ::ectCcsdsCdsDecode
 */
typedef struct ect_ccsds_cds {
    uint8_t dayOctets;    ///< Day field width in octets, 2 or 3.
    uint8_t subMsOctets;  ///< Submillisecond width in octets, 0, 2 or 4.
    uint32_t day;         ///< UTC days since 1958-01-01.
    uint32_t msOfDay;     ///< Milliseconds since 00:00 UTC.
    uint32_t subMs;       ///< Microseconds or picoseconds of a millisecond.
} ect_ccsds_cds_t;

/**
 * @brief CCSDS Calendar Segmented Time Code (CCS), Level 1.
 *
 * @details CCS represents UTC calendar fields as BCD segments. This is a generic decoded
 * representation, for an encoded version see the associated functions below.
 *
 * mode selects the calendar variation. fractionDigits selects the number of decimal fraction
 * digits. It must be even because each subsecond segment carries two BCD digits. Twelve digits give
 * 1 ps resolution. fraction is the decimal fraction scaled to fractionDigits digits, so it must be
 * lower than 10^fractionDigits.
 *
 * second may be 60 (only at 23:59) to represent a positive UTC leap second (condition validated
 * against the leap-second table).
 *
 * year range matches the four-digit BCD year segment.
 *
 * @see ::ectEpochToCcsdsCcs ::ectEpochFromCcsdsCcs ::ectCcsdsCcsEncode ::ectCcsdsCcsDecode
 */
typedef struct ect_ccsds_ccs {
    uint8_t mode;            ///< 0: month/day, 1: day of year.
    uint8_t fractionDigits;  ///< Decimal fraction digits: 0, 2, ..., 12.
    uint16_t year;           ///< Year in [1, 9999].
    uint8_t month;           ///< Month in [1, 12] (meaningful only for month/day variation).
    uint16_t day;            ///< Day of month, or day of year.
    uint8_t hour;            ///< Hour in [0, 23].
    uint8_t minute;          ///< Minute in [0, 59].
    uint8_t second;          ///< Second in [0, 60].
    uint64_t fraction;       ///< Decimal fraction of second.
} ect_ccsds_ccs_t;

/**
 * @brief CCSDS ASCII Calendar Segmented Time Code (ASCII).
 *
 * @details The full ASCII time code A (YYYY-MM-DDThh:mm:ss[.d...][Z]) and time code B
 * (YYYY-DDDThh:mm:ss[.d...][Z]) are supported. This is a generic decoded representation, for an
 * encoded version see the associated functions below.
 *
 * mode selects the variation and fractionDigits selects 0 to 12 decimal digits. terminator selects
 * whether the optional Z is present. fraction uses the same scaling as ect_ccsds_ccs_t.
 *
 * second may be 60 (only at 23:59) to represent a positive UTC leap second (condition validated
 * against the leap-second table).
 *
 * @see ::ectEpochToCcsdsAscii ::ectEpochFromCcsdsAscii ::ectCcsdsAsciiFormat ::ectCcsdsAsciiParse
 */
typedef struct ect_ccsds_ascii {
    uint8_t mode;            ///< 0: month/day, 1: day of year.
    uint8_t fractionDigits;  ///< Decimal fraction digits, in [0, 12].
    uint8_t terminator;      ///< 1: include/expect the trailing Z.
    uint16_t year;           ///< Year in [1, 9999].
    uint8_t month;           ///< Month in [1, 12] (meaningful only for month/day variation).
    uint16_t day;            ///< Day of month, or day of year.
    uint8_t hour;            ///< Hour in [0, 23].
    uint8_t minute;          ///< Minute in [0, 59].
    uint8_t second;          ///< Second in [0, 60].
    uint64_t fraction;       ///< Decimal fraction of second.
} ect_ccsds_ascii_t;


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
 * @brief Determine if the given time scale presents leap seconds.
 *
 * @param scale Time scale identifier
 * @return 1 if timescale applies leap seconds, 0 otherwise
 */
int ectIsLeapSecondsScale(const ect_time_scale_t scale);

/**
 * @brief Determine if year is a proleptic Gregorian leap year.
 *
 * @param year Gregorian year
 * @return 1 if timescale applies leap seconds, 0 otherwise
 */
int ectIsLeapYear(const int32_t year);

/**
 * @brief Number of days in a month.
 *
 * @param year Gregorian year
 * @param month Month number in range [1; 12]
 * @return Days in month in range [28; 31] if month is valid, 0 otherwise
 */
uint8_t ectDaysInMonth(const int32_t year, const uint8_t month);

/**
 * @brief Calculate the day of year number.
 *
 * @param year Gregorian year
 * @param month Month number, in range [1; 12]
 * @param day Day of month, in range [1; 28-31]
 * @return Day of year, in range [1; 365-366], or 0 if any argument is out of the expected range
 */
uint16_t ectDayOfYear(const int32_t year, const uint8_t month, const uint8_t day);

/**
 * @brief Initialize the leap-second table and install optional lock hooks.
 *
 * @details This function restores the built-in table and copies lockOps into internal storage. Pass
 * NULL, or a structure with both hooks NULL, to run without synchronization, which is only safe for
 * a single-threaded application. Mixed hooks are rejected and the current hooks and table are left
 * unchanged.
 *
 * @warning The user context and the lock object it references must remain valid while the hooks are
 * installed. The platform lock must already be initialized when this function is called. Call
 * ectLeapInit() once, before any other thread uses the library; changing hooks afterwards is not
 * supported.
 *
 * @param lockOps Pointer to the structure with the lock/unlock hooks, can be NULL if
 * synchronization is not needed.
 * @retval ECT_STATUS_INVALID_ARGUMENT if lockOps is not NULL and either lockOps->lock or
 * lockOps->unlock are NULL
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectLeapInit(const ect_leap_lock_ops_t* lockOps);

/**
 * @brief Restore the built-in leap-second table.
 *
 * @details The defaults cover every IERS leap second from 1972-01-01 through 2017-01-01. Entries
 * added with ectLeapAdd() are discarded. The operation is protected by the lock hooks installed
 * with ectLeapInit().
 */
void ectLeapReset(void);

/**
 * @brief Append a leap-second entry.
 *
 * @details dat is Delta Atomic Time (TAI - UTC) in seconds. The new MJD must be later than the last
 * entry and dat must differ from the previous value by exactly one second. A +1 step inserts a leap
 * second (86401-second UTC day); a -1 step removes one (86399-second UTC day). Delta Atomic Time
 * must remain positive. Entries must be added in chronological order.
 *
 * The operation is protected by the lock hooks installed with ectLeapInit(). Applications must not
 * add their own leap-table lock around this call.
 *
 * @param mjd UTC Modified Julian Day of the leap second entry to add
 * @param dat Delta Atomic Time [s] of the leap second entry to add
 * @retval ECT_STATUS_OUT_OF_RANGE if the table size limit was reached
 * @retval ECT_STATUS_INVALID_ARGUMENT if the incoming leap second is not +-1
 * @retval ECT_STATUS_INVALID_ARGUMENT if the incoming leap second instant is earlier than the last
 * leap second entry
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectLeapAdd(const int32_t mjd, const uint32_t dat);

/**
 * @brief Look up Delta Atomic Time and the UTC day length.
 *
 * @details This function perform the table lookup of the TAI-UTC offset and, if needed, the length
 * of the UTC day starting at utcMjd in seconds: 86399, 86400 or 86401. This is a read-only query
 * over the same table used by the time-scale conversions. UTC before 1972-01-01 is outside the
 * supported range and returns ECT_STATUS_OUT_OF_RANGE.
 *
 * Unlike dat, lod is always updated: outside the table range the day is reported as a nominal
 * 86400-second day with no leap second. On failure dat is left untouched, so callers that need
 * Delta Atomic Time must require ECT_STATUS_OK while callers that only need the day length may use
 * lod regardless of the returned status.
 *
 * The lookup is protected by the lock hooks installed with ectLeapInit(). Applications must not add
 * their own leap-table lock around this call.
 *
 * @param[in] utcMjd UTC Modified Julian Day for lookup
 * @param[out] dat Pointer to store the Delta Atomic Time [s]
 * @param[out] lod Pointer to store the Lenght of Day [s], can be NULL if not needed
 * @retval ECT_STATUS_NULL_ARGUMENT if dat is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if the UTC MJD is before the first recorded leap second
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectLeapGetDeltaAtomicTime(const int32_t utcMjd, uint32_t* dat, uint32_t* lod);

/**
 * @brief Construct a duration from a signed amount of picoseconds.
 *
 * @param ps Picoseconds count (signed amount)
 * @return Normalized duration structure with psOfDay in [0, ECT_PS_PER_DAY).
 */
ect_duration_t ectDurationFromPs(const int64_t ps);

/**
 * @brief Construct a duration from a signed amount of days and a signed amount of picoseconds.
 *
 * @param[in] days Days count (signed)
 * @param[in] psOfDay Picoseconds count (signed)
 * @param[out] duration Pointer to store the resulting normalized duration.
 * @retval ECT_STATUS_NULL_ARGUMENT if duration is NULL
 * @retval ECT_STATUS_OVERFLOW if the resulting duration exceeds the days field width
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectDurationFromParts(const int32_t days, const int64_t psOfDay, ect_duration_t* duration);

/**
 * @brief Decompose a duration in its days and psOfDays field, validating if it is normalized.
 *
 * @param[in] duration Pointer to the duration to decompose
 * @param[out] days Pointer to store the days field
 * @param[out] psOfDay Pointer to store the psOfDay field
 * @retval ECT_STATUS_NULL_ARGUMENT if duration, days or psOfDay are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if psOfDay is not lower than ECT_PS_PER_DAY
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectDurationToParts(const ect_duration_t* duration, int32_t* days, uint64_t* psOfDay);

/**
 * @brief Convert a duration to signed seconds as a double.
 *
 * @details The result is the exact duration rounded to the nearest double. The picosecond field is
 * split before conversion, so precision is kept for durations close to a day boundary. However, a
 * double mantissa still cannot hold 1 ps over long spans: the absolute error is half an ulp, about
 * 1 ps at 9000 s of magnitude (2.5 h). Use ectDurationToParts() when an exact value is required.
 *
 * @param[in] duration Pointer to the duration to convert
 * @param[out] seconds Pointer to store the fractional amount of seconds
 * @retval ECT_STATUS_NULL_ARGUMENT if duration or seconds are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if psOfDay is not lower than ECT_PS_PER_DAY
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectDurationToSeconds(const ect_duration_t* duration, double* seconds);

/**
 * @brief Normalize a duration structure.
 *
 * @details This ensures that the psOfDay field is in range [0, ECT_PS_PER_DAY). Note that this
 * funtion is only needed when performing manual operations over duration data types. Durations
 * outputs of library calls are always normalized.
 *
 * @param[in,out] duration Pointer to the duration to normalize
 * @retval ECT_STATUS_NULL_ARGUMENT if duration is NULL
 * @retval ECT_STATUS_OVERFLOW if the resulting normalized duration exceeds the days field width
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectDurationNormalize(ect_duration_t* duration);

/**
 * @brief Add two durations: r = a + b.
 *
 * @param[in] a Pointer to the first duration
 * @param[in] b Pointer to the second duration
 * @param[out] result Pointer to store the resulting duration
 * @retval ECT_STATUS_NULL_ARGUMENT if a, b or result are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if a or b are not normalized
 * @retval ECT_STATUS_OVERFLOW if the resulting duration exceeds the days field width
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectDurationAdd(const ect_duration_t* a, const ect_duration_t* b, ect_duration_t* result);

/**
 * @brief Subtract two durations: r = a - b.
 *
 * @param[in] a Pointer to the first duration
 * @param[in] b Pointer to the second duration
 * @param[out] result Pointer to store the resulting duration
 * @retval ECT_STATUS_NULL_ARGUMENT if a, b or result are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if a or b are not normalized
 * @retval ECT_STATUS_OVERFLOW if the resulting duration exceeds the days field width
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectDurationSub(const ect_duration_t* a, const ect_duration_t* b, ect_duration_t* result);

/**
 * @brief Negate a duration: r = -d
 *
 * @param[in] duration Pointer to the duration to negate
 * @param[out] result Pointer to store the resulting duration
 * @retval ECT_STATUS_NULL_ARGUMENT if duration or result are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if duration is not normalized
 * @retval ECT_STATUS_OVERFLOW if the resulting duration exceeds the days field width
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectDurationNeg(const ect_duration_t* duration, ect_duration_t* result);

/**
 * @brief Compare two durations.
 *
 * @param[in] a Pointer to the first duration
 * @param[in] b Pointer to the second duration
 * @param[out] result Pointer to store the comparation result: -1, 0 or 1 when a is less than, equal
 * to or greater than b. *
 * @retval ECT_STATUS_NULL_ARGUMENT if a, b or result are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if a or b are not normalized
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectDurationComp(const ect_duration_t* a, const ect_duration_t* b, int* result);


/**
 * @brief Construct an epoch from an MJD day and picoseconds of day in a time scale.
 *
 * @details The resulting epoch is always an absolute TAI instant. The input must be canonical for
 * the given time scale: psOfDay addresses an instant inside the day (the valid range depends on the
 * time scale and if its a leap second day) and is never normalized:
 * - ECT_SCALE_TAI and ECT_SCALE_TT accept psOfDay in [0, ECT_PS_PER_DAY).
 * - ECT_SCALE_GPST, ECT_SCALE_GST and ECT_SCALE_BDT accept psOfDay in [0, ECT_PS_PER_DAY) and
 *   reject dates before their scale origin (MJD 44244, 51412 and 53736, respectively).
 * - ECT_SCALE_UTC and ECT_SCALE_GLOT accept psOfDay in the range of the day length in effect. GLOT
 *   also rejects dates before its scale origin (MJD 50083).
 * - ECT_SCALE_UT1 depends on an observed dUT1 so is not supported in this interface.
 *
 * Note that the input triplet is not stored together. This is a deliberate design choice to
 * prevent missuse of epoch objects, emphasizing that they are always expressed in TAI scale.
 *
 * @param[in] scale Identifier of the time scale to interpret the input
 * @param[in] mjd Modified Julian Day in the given scale
 * @param[in] psOfDay Picoseconds of day for the given scale in [0, LOD [ps])
 * @param[out] epoch Pointer to store the resulting epoch
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch is NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if psOfDay is not in the valid range
 * @retval ECT_STATUS_OUT_OF_RANGE if scale is a GNSS time and the date is before its origin
 * @retval ECT_STATUS_OUT_OF_RANGE if scale presents leap seconds and the table lookup failed
 * @retval ECT_STATUS_OVERFLOW if the resulting epoch exceeds the mjd field width
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if the time scale is ECT_SCALE_UT1 or unknown.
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
 * the given time scale: psOfDay is always lower than the length of that day in the selected scale:
 * - ECT_SCALE_TAI and ECT_SCALE_TT produce psOfDay in [0, ECT_PS_PER_DAY).
 * - ECT_SCALE_GPST, ECT_SCALE_GST and ECT_SCALE_BDT produce psOfDay in [0, ECT_PS_PER_DAY), and
 *   reject dates before their scale origin (MJD 44244, 51412 and 53736) respectively.
 * - ECT_SCALE_UTC and ECT_SCALE_GLOT present leap seconds, so psOfDay is in [0, ECT_PS_PER_DAY),
 *   [0, ECT_PS_PER_DAY+ECT_PS_PER_SECOND) or [0, ECT_PS_PER_DAY-ECT_PS_PER_SECOND), depending on
 *   the presence or not of a leap second and its sign. GLOT also rejects dates before its scale
 *   origin (MJD 50083).
 * - ECT_SCALE_UT1 depends on an observed dUT1, so is not supported in this interface.
 *
 * The conversion is lossless, so an exact 1 ps round trip through ectEpochFromMjd() is guaranteed.
 *
 * Note that the output duple and the time scale are not stored together. This is a deliberate
 * design choice to prevent missuse of epoch objects, emphasizing that they are always expressed
 * in TAI scale.
 *
 * @param[in] epoch Pointer to the input epoch to convert
 * @param[in] scale Identifier of the time scale in which the MJD+psOfDay must be expressed
 * @param[out] mjd Modified Julian Day in the given scale
 * @param[out] psOfDay Picoseconds of day for the given scale in [0, LOD [ps])
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch, mjd or psOfDay are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if epoch is not normalized
 * @retval ECT_STATUS_OUT_OF_RANGE if scale is a GNSS time and the date is before its origin
 * @retval ECT_STATUS_OUT_OF_RANGE if scale presents leap seconds and the table lookup failed
 * @retval ECT_STATUS_OVERFLOW if the resulting MJD exceeds the mjd type width
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if the time scale is ECT_SCALE_UT1 or unknown.
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectEpochToMjd(
        const ect_epoch_t* epoch,
        const ect_time_scale_t scale,
        int32_t* mjd,
        uint64_t* psOfDay);

/**
 * @brief Normalize an epoch in place.
 *
 * @details This ensures that the psOfDay field is in range [0, ECT_PS_PER_DAY). This funtion is
 * only needed when performing manual operations over epoch data types. Epoch outputs of library
 * calls are always normalized.
 *
 * @param epoch Pointer to the epoch to normalize
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch is NULL
 * @retval ECT_STATUS_OVERFLOW if the resulting epoch exceeds the mjd field width
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectEpochNormalize(ect_epoch_t* epoch);

/**
 * @brief Add a duration to an epoch: r = e + d.
 *
 * @param[in] epoch Pointer to the initial epoch
 * @param[in] duration Pointer to the duration to add
 * @param[out] result Pointer to store the resulting epoch
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch, duration or result are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if epoch or duration are not normalized
 * @retval ECT_STATUS_OVERFLOW if the resulting epoch exceeds the mjd field width
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochAdd(const ect_epoch_t* epoch, const ect_duration_t* duration, ect_epoch_t* result);

/**
 * @brief Subtract a duration from an epoch: r = e - d.
 *
 * @param[in] epoch Pointer to the initial epoch
 * @param[in] duration Pointer to the duration to subtract
 * @param[out] result Pointer to store the resulting epoch
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch, duration or result are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if epoch or duration are not normalized
 * @retval ECT_STATUS_OVERFLOW if the resulting epoch exceeds the mjd field width
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochSub(const ect_epoch_t* epoch, const ect_duration_t* duration, ect_epoch_t* result);

/**
 * @brief Calculate the difference between two epochs as a duration: r = m - s.
 *
 * @param[in] minuend Pointer to the minuend epoch
 * @param[in] subtrahend Pointer to the subtrahend epoch
 * @param[out] result Pointer to store the resulting duration
 * @retval ECT_STATUS_NULL_ARGUMENT if minuend, subtrahend or result are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if minuend or subtrahend are not normalized
 * @retval ECT_STATUS_OVERFLOW if the resulting epoch exceeds the mjd field width
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochDiff(const ect_epoch_t* minuend, const ect_epoch_t* subtrahend, ect_duration_t* result);

/**
 * @brief Compare two epochs.
 *
 * @param[in] a Pointer to the first epoch
 * @param[in] b Pointer to the second epoch
 * @param[out] result Pointer to store the comparation result: -1, 0 or 1 when a is earlier, equal
 * to or later than b.
 * @retval ECT_STATUS_NULL_ARGUMENT if a, b or result are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if a or b are not normalized
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectEpochComp(const ect_epoch_t* a, const ect_epoch_t* b, int* result);

/**
 * @brief Construct an epoch from calendar fields in a time scale.
 *
 * @details The resulting epoch is always an absolute TAI instant, scale selects the calendar
 * representation of the input. A leap second is accepted only at its valid position on a leap day,
 * so for UTC and GLOT 23:59:60 and 02:59:60 are valid input times, respectively, given that the
 * input date correspond to a positive leap second day. Leap seconds are always rejected for TAI,
 * TT, GPST, GST and BDT. GNSS times reject dates before its scale origin. UT1 depends on an
 * observed dUT1 so is not supported in this interface.
 *
 * @warning Calendar years are limited to [1, 9999] range to allow algorithm optimizations.
 *
 * @see ::ectEpochFromUt1Calendar
 *
 * @param[in] calendar Pointer to the input calendar
 * @param[in] scale Identifier of the time scale to interpret the input
 * @param[out] epoch Pointer to store the resulting epoch
 * @retval ECT_STATUS_NULL_ARGUMENT if calendar or epoch are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if calendar year is not in valid range
 * @retval ECT_STATUS_OUT_OF_RANGE if scale is a GNSS time and the date is before its origin
 * @retval ECT_STATUS_OUT_OF_RANGE if scale presents leap seconds and the table lookup failed
 * @retval ECT_STATUS_INVALID_CALENDAR if calendar fields present invalid values, including leap
 * second missrepresentation.
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if the time scale is ECT_SCALE_UT1 or unknown.
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectEpochFromCalendar(
        const ect_calendar_t* calendar,
        const ect_time_scale_t scale,
        ect_epoch_t* epoch);

/**
 * @brief Convert an epoch to calendar fields in a time scale.
 *
 * @details The epoch argument is always an absolute TAI instant, scale selects the calendar
 * representation of the output. The output calendar is canonical for the given time scale: for UTC
 * and GLOT 23:59:60 and 02:59:60 are valid output times, respectively. GNSS times reject dates
 * before its scale origin. UT1 depends on an observed dUT1 so is not supported in this interface.
 *
 * @warning Calendar years are limited to [1, 9999] range to allow algorithm optimizations.
 *
 * @see ::ectEpochToUt1Calendar
 *
 * @param[in] epoch Pointer to the input epoch
 * @param[in] scale Identifier of the time scale in which the calendar fields must be expressed
 * @param[out] calendar Pointer to store the resulting calendar
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch or calendar are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if epoch is not normalized
 * @retval ECT_STATUS_OUT_OF_RANGE if scale is a GNSS time and the date is before its origin
 * @retval ECT_STATUS_OUT_OF_RANGE if scale presents leap seconds and the table lookup failed
 * @retval ECT_STATUS_OUT_OF_RANGE if the date results in a out of range calendar year.
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if the time scale is ECT_SCALE_UT1 or unknown.
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectEpochToCalendar(
        const ect_epoch_t* epoch,
        const ect_time_scale_t scale,
        ect_calendar_t* calendar);

/**
 * @brief Construct an epoch from a two-part Julian Date in a time scale.
 *
 * @details The resulting epoch is always an absolute TAI instant, scale selects the jd
 * representation of the input. jd1 is expected to carry 2400000.5 + MJD and jd2 the fraction of
 * day, as returned by the other library constructors. If interacting with SOFA, make sure to adhere
 * to this convention. UTC leap seconds are addressed through the quasi-JD fraction of the actual
 * day, which may be 86399, 86400 or 86401 SI seconds long. UT1 depends on an observed dUT1 so is
 * not supported in this interface.
 *
 * @warning The conversion is limited by the resolution of the double fraction, which is on the
 * order of 10 ps for a day. Use MJD plus picoseconds when an exact round trip is required.
 *
 * @see ::ectEpochFromUt1JulianDate
 *
 * @param[in] jd Pointer to the input julian date
 * @param[in] scale Identifier of the time scale to interpret the input
 * @param[out] epoch Pointer to store the resulting epoch
 * @retval ECT_STATUS_NULL_ARGUMENT if jd or epoch are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if jd is not normalized
 * @retval ECT_STATUS_OUT_OF_RANGE if scale presents leap seconds and the table lookup failed
 * @retval ECT_STATUS_OUT_OF_RANGE if scale is a GNSS time and the date is before its origin
 * @retval ECT_STATUS_OVERFLOW if the resulting epoch exceeds the mjd field width
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if the time scale is ECT_SCALE_UT1 or unknown.
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectEpochFromJulianDate(
        const ect_julian_date_t* jd,
        const ect_time_scale_t scale,
        ect_epoch_t* epoch);

/**
 * @brief Convert an epoch to a two-part Julian Date in a scale.
 *
 * @details The epoch argument is always an absolute TAI instant, scale selects the calendar
 * representation of the output. jd1 field contains 2400000.5 + MJD and jd2 the fraction of
 * day. UTC leap seconds are addressed through the quasi-JD fraction of the actual
 * day, which may be 86399, 86400 or 86401 SI seconds long. UT1 depends on an observed dUT1 so is
 * not supported in this interface.
 *
 * @warning The conversion is limited by the resolution of the double fraction, which is on the
 * order of 10 ps for a day. Use MJD plus picoseconds when an exact round trip is required.
 *
 * @see ::ectEpochToUt1JulianDate
 *
 * @param[in] epoch Pointer to the input epoch
 * @param[in] scale Identifier of the time scale in which the jd fields must be expressed
 * @param[out] jd Pointer to store the resulting julian date
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch or jd are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if epoch is not normalized
 * @retval ECT_STATUS_OUT_OF_RANGE if scale presents leap seconds and the table lookup failed
 * @retval ECT_STATUS_OUT_OF_RANGE if scale is a GNSS time and the date is before its origin
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if the time scale is ECT_SCALE_UT1 or unknown.
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochToJulianDate(const ect_epoch_t* epoch, const ect_time_scale_t scale, ect_julian_date_t* jd);

/**
 * @brief Construct an epoch from calendar fields in UT1 time scale with a known dUT1 offset.
 *
 * @details The resulting epoch is always an absolute TAI instant. The input calendar is interpreted
 * as UT1. dUT1 is the UT1 - UTC offset, and is subtracted from the input to obtain UTC and then
 * convert UTC to TAI via leap seconds.
 *
 * @warning Calendar years are limited to [1, 9999] range to allow algorithm optimizations.
 *
 * @see ::ectEpochFromCalendar
 *
 * @param[in] calendar Pointer to the input calendar
 * @param[in] dut1Ps Offset UT1 - UTC [ps]
 * @param[out] epoch Pointer to store the resulting epoch
 * @retval ECT_STATUS_NULL_ARGUMENT if calendar or epoch are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if calendar year is not in valid range
 * @retval ECT_STATUS_INVALID_CALENDAR if calendar fields present invalid values, including leap
 * second missrepresentation.
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochFromUt1Calendar(const ect_calendar_t* calendar, const int64_t dut1Ps, ect_epoch_t* epoch);

/**
 * @brief Convert an epoch to calendar fields in UT1 time scale.
 *
 * @details The epoch argument is always an absolute TAI instant. The output calendar is canonical,
 * so second is always less than 60.
 *
 * @warning Calendar years are limited to [1, 9999] range to allow algorithm optimizations.
 *
 * @see ::ectEpochToCalendar
 *
 * @param[in] epoch Pointer to the input epoch
 * @param[in] dut1Ps Offset UT1 - UTC [ps]
 * @param[out] calendar Pointer to store the resulting calendar
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch or calendar are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if epoch is not normalized
 * @retval ECT_STATUS_OUT_OF_RANGE if the date results in a out of range calendar year.
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochToUt1Calendar(const ect_epoch_t* epoch, const int64_t dut1Ps, ect_calendar_t* calendar);

/**
 * @brief Construct an epoch from a two-part Julian Date in UT1 time scale.
 *
 * @details The resulting epoch is always an absolute TAI instant. jd1 is expected to carry
 * 2400000.5 + MJD and jd2 the fraction of day, as returned by the other library constructors. If
 * interacting with SOFA, make sure to adhere to this convention.
 *
 * @warning The conversion is limited by the resolution of the double fraction, which is on the
 * order of 10 ps for a day. Use MJD plus picoseconds when an exact round trip is required.
 *
 * @see ectEpochFromUt1JulianDate
 *
 * @param[in] jd Pointer to the input julian date
 * @param[in] dut1Ps Offset UT1 - UTC [ps]
 * @param[out] epoch Pointer to store the resulting epoch
 * @retval ECT_STATUS_NULL_ARGUMENT if jd or epoch are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if jd is not normalized
 * @retval ECT_STATUS_OVERFLOW if the resulting epoch exceeds the mjd field width
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochFromUt1JulianDate(const ect_julian_date_t* jd, const int64_t dut1Ps, ect_epoch_t* epoch);

/**
 * @brief Convert an epoch to a two-part Julian Date in UT1 scale.
 *
 * @details The epoch argument is always an absolute TAI instant. jd1 field contains 2400000.5 + MJD
 * and jd2 the fraction of day.
 *
 * @warning The conversion is limited by the resolution of the double fraction, which is on the
 * order of 10 ps for a day. Use MJD plus picoseconds when an exact round trip is required.
 *
 * @see ectEpochToJulianDate
 *
 * @param[in] epoch Pointer to the input epoch
 * @param[in] dut1Ps Offset UT1 - UTC [ps]
 * @param[out] jd Pointer to store the resulting julian date
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch or jd are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if epoch is not normalized
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochToUt1JulianDate(const ect_epoch_t* epoch, const int64_t dut1Ps, ect_julian_date_t* jd);

/**
 * @brief Construct an epoch from an unambiguous GNSS time.
 *
 * @details The resulting epoch is always an absolute TAI instant. The GNSS time shall be expressed
 * in its absolute epoch count (week/day for GPST-GST-BDT/GLOT, respectively). For GLOT leap seconds
 * are handled increasing the valid range of the psOfEpoch field.
 *
 * @param[in] gnss Pointer to the input unambiguous GNSS time
 * @param[out] epoch Pointer to store the resulting epoch
 * @retval ECT_STATUS_NULL_ARGUMENT if gnss or epoch are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if gnss is not normalized
 * @retval ECT_STATUS_OUT_OF_RANGE if gnss->scale is GLOT and the table lookup failed
 * @retval ECT_STATUS_OUT_OF_RANGE if the date is before the scale origin
 * @retval ECT_STATUS_OVERFLOW if the resulting epoch exceeds the mjd field width
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if the time scale is not a GNSS or unknown.
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectEpochFromGnssTime(const ect_gnss_time_t* gnss, ect_epoch_t* epoch);

/**
 * @brief Convert an epoch to an unambiguous GNSS time in a scale.
 *
 * @details The epoch argument is always an absolute TAI instant, scale selects the GNSS time scale
 * representation of the output.
 *
 * @param[in] epoch Pointer to the input epoch
 * @param[in] scale Identifier of the time scale in which the GNSS fields must be expressed
 * @param[out] gnss Pointer to store the GNSS time
 * @retval ECT_STATUS_NULL_ARGUMENT if epoch or gnss are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if epoch is not normalized
 * @retval ECT_STATUS_OUT_OF_RANGE if scale is GLOT and the table lookup failed
 * @retval ECT_STATUS_OUT_OF_RANGE if the date is before the scale origin
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if the time scale is not a GNSS or unknown.
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t
ectEpochToGnssTime(const ect_epoch_t* epoch, const ect_time_scale_t scale, ect_gnss_time_t* gnss);

/**
 * @brief Convert between GNSS scales through absolute TAI.
 *
 * @details This is a convinience wrapper to perform a source->tai tai->target chained conversion.
 *
 * @param[in] source Pointer to the input GNSS time
 * @param[in] target Identifier of the time scale in which the GNSS fields must be expressed
 * @param[out] result Pointer to store the GNSS time
 * @retval ECT_STATUS_NULL_ARGUMENT if source or result are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if source is not normalized
 * @retval ECT_STATUS_OUT_OF_RANGE if source->scale or target are GLOT and the table lookup failed
 * @retval ECT_STATUS_OUT_OF_RANGE if the date is before the target scale origin
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectGnssTimeToGnssTime(
        const ect_gnss_time_t* source,
        const ect_time_scale_t target,
        ect_gnss_time_t* result);

/**
 * @brief Construct a GNSS time from an encoded epoch and explicit rollovers.
 *
 * @details This interface is useful for constructing an unambiguous GNSS time when knowing the
 * GNSS era data from external sources, e.g. from default values obtained at compile time. The
 * rollover state selects a fixed era, so it must belong to the same era as the transmitted data.
 *
 * For GPST, GST and BDT, psOfEpoch is in [0, ECT_PS_PER_WEEK), encodedEpoch is the transmitted week
 * number in [0, 1024), [0, 4096) or [0, 8192). It is combined with the corresponding rollover count
 * from rollovers:
 *
 *     fullEpoch = rollover * modulus + encodedEpoch
 *
 * For GLOT, psOfEpoch is in [0, ECT_PS_PER_DAY/ECT_PS_PER_DAY+-ECT_PS_PER_SECOND) depending on a
 * leap second presence and sign, encodedEpoch is the GLONASS day NT/NA in [1, 1461] and
 * rollovers->glot is the four-year cycle N4 starting at 1:
 *
 *     fullEpoch = (N4 - 1) * 1461 + (NT - 1)
 *
 * @param[in] scale Identifier of the time scale in which the GNSS fields must be expressed
 * @param[in] encodedEpoch GPST/GST/BDT week in modulo form, GLOT NT/NA 4-year interval day
 * @param[in] psOfEpoch Picoseconds in week/day in [0, LOD [ps])
 * @param[in] rollovers Pointer to a rollover count lookup table
 * @param[out] gnss Pointer to store the resulting GNSS time
 * @retval ECT_STATUS_NULL_ARGUMENT if rollovers or gnss are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if the input encoded data is not normalized
 * @retval ECT_STATUS_OUT_OF_RANGE if scale is GLOT and the table lookup failed
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if the time scale is not a GNSS or unknown.
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectGnssTimeFromEncodedWithRollovers(
        const ect_time_scale_t scale,
        const uint32_t encodedEpoch,
        const uint64_t psOfEpoch,
        const ect_gnss_rollover_t* rollovers,
        ect_gnss_time_t* gnss);

/**
 * @brief Construct a GNSS time from an encoded epoch bounded by a reference epoch.
 *
 * @details This interface is useful for constructing an unambiguous GNSS time when knowing the
 * GNSS era data from another internal source, e.g. from an already disambiguated receiver time. The
 * reference selects the rollover era: the result is the full week or GLOT day congruent with
 * encodedEpoch that is closest to reference->epoch. Exact half-modulus ties select the later full
 * epoch. reference->scale determines both the interpretation of encodedEpoch and the scale of the
 * result, so the reference must be in the same scale as the encoded message.
 *
 * Only reference->scale and reference->epoch are used; reference->psOfEpoch is ignored. For
 * reliable resolution the reference must be within half a rollover period of the transmitted epoch:
 * about 512 weeks for GPST, 2048 weeks for GST, 4096 weeks for BDT and 730.5 days for GLOT.
 *
 * The input encoded data must be normalized to the corresponding length of day. Values that would
 * carry into an adjacent week or day are rejected and are not normalized.
 *
 * @see ectGnssTimeFromEncodedWithRollovers
 *
 * @param[in] reference Pointer to the reference epoch used to disambiguate the encoded epoch
 * @param[in] encodedEpoch GPST/GST/BDT week in modulo form, GLOT NT/NA 4-year interval day
 * @param[in] psOfEpoch Picoseconds in week/day in [0, LOD [ps])
 * @param[out] gnss Pointer to store the resulting GNSS time
 * @retval ECT_STATUS_NULL_ARGUMENT if reference or gnss are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if reference is not normalized
 * @retval ECT_STATUS_OUT_OF_RANGE if the input encoded data is not normalized
 * @retval ECT_STATUS_OUT_OF_RANGE if scale is GLOT and the table lookup failed
 * @retval ECT_STATUS_UNSUPPORTED_SCALE if the time scale is not a GNSS or unknown.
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
 * @details The reference is converted to each GNSS scale and the era containing it is stored: gpst
 * = week / 1024, gst = week / 4096, bdt = week / 8192 and glotN4 = day / 1461 + 1. The reference
 * time within the week or day is ignored.
 *
 * A scale whose origin is later than the reference is reported with its first era (gpst/gst/bdt =
 * 0, glotN4 = 1), because GNSS time before the origin is not representable and this is the nearest
 * valid era.
 *
 * @param[in] reference Pointer to the reference epoch
 * @param[out] rollovers Pointer to store the rollover lookup table
 * @retval ECT_STATUS_NULL_ARGUMENT if reference or rollovers are NULL
 * @retval ECT_STATUS_OUT_OF_RANGE if reference is not normalized
 * @retval ECT_STATUS_OK otherwise
 */
ect_status_t ectGnssRolloversFromReference(
        const ect_epoch_t* reference,
        ect_gnss_rollover_t* rollovers);

/**
 * @brief Construct an epoch from a CCSDS CUC time code.
 *
 * @details The resulting epoch is always an absolute TAI instant. The width fields must be valid
 * and every data field must fit its width. The conversion is exact apart from the binary fraction,
 * which is rounded to the nearest picosecond.
 *
 * @param[in] cuc Pointer to the input CUC decoded fields
 * @param[out] epoch Pointer to store the resulting epoch
 * @return ect_status_t
 */
ect_status_t ectEpochFromCcsdsCuc(const ect_ccsds_cuc_t* cuc, ect_epoch_t* epoch);

/**
 * @brief Convert an epoch to a CCSDS CUC time code.
 *
 * @details The epoch argument is always an absolute TAI instant. cuc->coarseOctets and
 * cuc->fineOctets select the encoded widths and are read before the data fields are written. The
 * result is rounded to the nearest fraction representable with fineOctets, with carry into coarse.
 * Dates before 1958-01-01 TAI, or one whose coarse value does not fit coarseOctets are rejected.
 *
 * @param[in] epoch Pointer to the input epoch
 * @param[in,out] cuc Pointer to store the CUC decoded fields, with the predefined widths
 * @return ect_status_t
 */
ect_status_t ectEpochToCcsdsCuc(const ect_epoch_t* epoch, ect_ccsds_cuc_t* cuc);

/**
 * @brief Construct an epoch from a CCSDS CDS time code.
 *
 * @details The resulting epoch is always an absolute TAI instant. The width fields must be valid
 * and every data field must fit its width and the actual length of the selected UTC day. msOfDay
 * values inside the leap second of a positive leap day are accepted; a value that does not exist on
 * a negative leap day is rejected.
 *
 * @param[in] cds Pointer to the input CDS decoded fields
 * @param[out] epoch Pointer to store the resulting epoch
 * @return ect_status_t
 */
ect_status_t ectEpochFromCcsdsCds(const ect_ccsds_cds_t* cds, ect_epoch_t* epoch);

/**
 * @brief Convert an epoch to a CCSDS CDS time code.
 *
 * @details The epoch argument is always an absolute TAI instant. cds->dayOctets and
 * cds->subMsOctets select the encoded widths and are read before the data fields are written.
 * Millisecond and microsecond resolutions are rounded to the nearest step, with carry into the next
 * millisecond, day or leap second. A 4-octet submillisecond field keeps the full picosecond
 * resolution.
 *
 * UTC is a leap-second scale, so instants before UTC is available in the leap-second table
 * (1972-01-01 with the built-in entries) return ECT_STATUS_OUT_OF_RANGE. A day that does not fit
 * dayOctets is also out of range.
 *
 * @param[in] epoch Pointer to the input epoch
 * @param[in,out] cds Pointer to store the CDS decoded fields, with the predefined widths
 * @return ect_status_t
 */
ect_status_t ectEpochToCcsdsCds(const ect_epoch_t* epoch, ect_ccsds_cds_t* cds);

/**
 * @brief Construct an epoch from a CCSDS CCS time code.
 *
 * @details The resulting epoch is always an absolute TAI instant. The variation and resolution
 * fields must be valid and the calendar fields must form a real UTC date and time. A leap second is
 * accepted only at its valid position on a leap day.
 *
 * @param[in] ccs Pointer to the input CCS decoded fields
 * @param[out] epoch Pointer to store the resulting epoch
 * @return ect_status_t
 */
ect_status_t ectEpochFromCcsdsCcs(const ect_ccsds_ccs_t* ccs, ect_epoch_t* epoch);

/**
 * @brief Convert an epoch to a CCSDS CCS time code.
 *
 * @details The epoch argument is always an absolute TAI instant. ccs->mode and ccs->fractionDigits
 * select the calendar variation and resolution and are read before the data fields are written. The
 * decimal fraction is rounded to the nearest representable digit sequence, with carry into the next
 * second, leap second or day.
 *
 * @warning Calendar years are limited to [1, 9999] range to allow algorithm optimizations.

 * @param[in] epoch Pointer to the input epoch
 * @param[in,out] ccs Pointer to store the CCS decoded fields, with the predefined widths
 * @return ect_status_t
 */
ect_status_t ectEpochToCcsdsCcs(const ect_epoch_t* epoch, ect_ccsds_ccs_t* ccs);

/**
 * @brief Construct an epoch from a CCSDS ASCII time code.
 *
 * @details The resulting epoch is always an absolute TAI instant. The variation, resolution and
 * terminator fields must be valid and the calendar fields must form a real UTC date and time. A
 * leap second is accepted only at its valid position on a leap day.
 *
 * @param[in] ascii Pointer to the input CCSDS ASCII decoded fields
 * @param[out] epoch Pointer to store the resulting epoch
 * @return ect_status_t
 */
ect_status_t ectEpochFromCcsdsAscii(const ect_ccsds_ascii_t* ascii, ect_epoch_t* epoch);

/**
 * @brief Convert an epoch to a CCSDS ASCII time code.
 *
 * @details The epoch argument is always an absolute TAI instant. ascii->mode, ascii->fractionDigits
 * and ascii->terminator select the variation, resolution and optional Z terminator and are read
 * before the data fields are written. The decimal fraction is rounded to the nearest representable
 * digit sequence, with carry into the next second, leap second or day.
 *
 * @warning Calendar years are limited to [1, 9999] range to allow algorithm optimizations.
 *
 * @param[in] epoch Pointer to the input epoch
 * @param[in,out] ascii Pointer to store the CCSDS ASCII decoded fields, with the predefined widths
 * @return ect_status_t
 */
ect_status_t ectEpochToCcsdsAscii(const ect_epoch_t* epoch, ect_ccsds_ascii_t* ascii);

/**
 * @brief Encode a CCSDS CUC time code into a caller-provided buffer.
 *
 * @details preamble selects whether the T-field is preceded by the explicit P-field. The P-field is
 * derived from cuc->coarseOctets and cuc->fineOctets. The T-field stores the coarse count and the
 * binary fraction as big-endian integers.
 *
 * size is the capacity of buffer in bytes. length, when non-NULL, receives the number of bytes
 * written; no terminator is added. A buffer that is too small returns ECT_STATUS_OUT_OF_RANGE and
 * is left untouched. The whole structure is validated before anything is written.
 *
 * @param[in] cuc Pointer to the input CUC decoded fields
 * @param[in] preamble Indicate if the preamble must be included in the output bitstream
 * @param[out] buffer Pointer to the output buffer
 * @param[in] size Size [bytes] of the provided buffer
 * @param[out] length Total length [bytes] of the resulting encoded bitstream, can be NULL if not
 * needed
 * @return ect_status_t
 */
ect_status_t ectCcsdsCucEncode(
        const ect_ccsds_cuc_t* cuc,
        const ect_ccsds_preamble_t preamble,
        uint8_t* buffer,
        const size_t size,
        size_t* length);

/**
 * @brief Decode a CCSDS CUC time code from a buffer.
 *
 * @details With ECT_CCSDS_PREAMBLE_EXPLICIT the width fields are read from the P-field and written
 * to cuc. With ECT_CCSDS_PREAMBLE_IMPLICIT, cuc->coarseOctets and cuc->fineOctets are inputs that
 * select the T-field layout and are preserved.
 *
 * Trailing bytes are allowed. consumed, when non-NULL, receives the number of bytes used. Truncated
 * input returns ECT_STATUS_OUT_OF_RANGE. An extension octet or the Level 2 epoch returns
 * ECT_STATUS_UNSUPPORTED_FORMAT; a P-field for a different time code returns
 * ECT_STATUS_INVALID_ARGUMENT. On failure cuc is left untouched.
 *
 * @param[in] buffer Pointer to the input buffer
 * @param[in] size Size [bytes] of the provided buffer
 * @param[in] preamble Indicate the preamble presence in the input bitstream
 * @param[in,out] cuc Pointer to the resulting CUC decoded fields
 * @param[out] consumed Total length [bytes] of the decoded bitstream, can be NULL if not needed
 * @return ect_status_t
 */
ect_status_t ectCcsdsCucDecode(
        const uint8_t* buffer,
        const size_t size,
        const ect_ccsds_preamble_t preamble,
        ect_ccsds_cuc_t* cuc,
        size_t* consumed);

/**
 * @brief Encode a CCSDS CDS time code into a caller-provided buffer.
 *
 * @details preamble selects whether the T-field is preceded by the explicit P-field. The P-field is
 * derived from cds->dayOctets and cds->subMsOctets. The T-field stores the day count, the
 * milliseconds of day and the optional submilliseconds as big-endian integers.
 *
 * size is the capacity of buffer in bytes. length, when non-NULL, receives the number of bytes
 * written. A buffer that is too small returns ECT_STATUS_OUT_OF_RANGE and is left untouched. The
 * whole structure is validated before anything is written.
 *
 * @param[in] cds Pointer to the input CDS decoded fields
 * @param[in] preamble Indicate if the preamble must be included in the output bitstream
 * @param[out] buffer Pointer to the output buffer
 * @param[in] size Size [bytes] of the provided buffer
 * @param[out] length Total length [bytes] of the resulting encoded bitstream, can be NULL if not
 * needed
 * @return ect_status_t
 */
ect_status_t ectCcsdsCdsEncode(
        const ect_ccsds_cds_t* cds,
        const ect_ccsds_preamble_t preamble,
        uint8_t* buffer,
        const size_t size,
        size_t* length);

/**
 * @brief Decode a CCSDS CDS time code from a buffer.
 *
 * @details With ECT_CCSDS_PREAMBLE_EXPLICIT the width fields are read from the P-field and written
 * to cds. With ECT_CCSDS_PREAMBLE_IMPLICIT, cds->dayOctets and cds->subMsOctets are inputs that
 * select the T-field layout and are preserved.
 *
 * Trailing bytes are allowed. consumed, when non-NULL, receives the number of bytes used. A
 * truncated T-field or a millisecond or submillisecond value outside its CCSDS range returns
 * ECT_STATUS_OUT_OF_RANGE. An extension octet or the Level 2 epoch returns
 * ECT_STATUS_UNSUPPORTED_FORMAT; a reserved P-field value or a P-field for a different time code
 * returns ECT_STATUS_INVALID_ARGUMENT. On failure cds is left untouched.
 *
 * @param[in] buffer Pointer to the input buffer
 * @param[in] size Size [bytes] of the provided buffer
 * @param[in] preamble Indicate the preamble presence in the input bitstream
 * @param[in,out] cds Pointer to the resulting CDS decoded fields
 * @param[out] consumed Total length [bytes] of the decoded bitstream, can be NULL if not needed
 * @return ect_status_t
 */
ect_status_t ectCcsdsCdsDecode(
        const uint8_t* buffer,
        const size_t size,
        const ect_ccsds_preamble_t preamble,
        ect_ccsds_cds_t* cds,
        size_t* consumed);

/**
 * @brief Encode a CCSDS CCS time code into a caller-provided buffer.
 *
 * @details preamble selects whether the T-field is preceded by the explicit P-field. The P-field is
 * derived from ccs->mode and ccs->fractionDigits. The T-field stores the year, calendar fields,
 * time fields and optional decimal fraction as BCD segments; the year and the day-of-year variation
 * use two octets each, while every other segment is one octet.
 *
 * size is the capacity of buffer in bytes. length, when non-NULL, receives the number of bytes
 * written. A buffer that is too small returns ECT_STATUS_OUT_OF_RANGE and is left untouched. The
 * whole structure is validated before anything is written.
 *
 * @param[in] ccs Pointer to the input CCS decoded fields
 * @param[in] preamble Indicate if the preamble must be included in the output bitstream
 * @param[out] buffer Pointer to the output buffer
 * @param[in] size Size [bytes] of the provided buffer
 * @param[out] length Total length [bytes] of the resulting encoded bitstream, can be NULL if not
 * needed
 * @return ect_status_t
 */
ect_status_t ectCcsdsCcsEncode(
        const ect_ccsds_ccs_t* ccs,
        const ect_ccsds_preamble_t preamble,
        uint8_t* buffer,
        const size_t size,
        size_t* length);

/**
 * @brief Decode a CCSDS CCS time code from a buffer.
 *
 * @details With ECT_CCSDS_PREAMBLE_EXPLICIT the calendar variation and fraction width are read from
 * the P-field and written to ccs. With ECT_CCSDS_PREAMBLE_IMPLICIT, ccs->mode and
 * ccs->fractionDigits are inputs that select the T-field layout and are preserved.
 *
 * Trailing bytes are allowed. consumed, when non-NULL, receives the number of bytes used. Truncated
 * input returns ECT_STATUS_OUT_OF_RANGE. A BCD digit greater than nine returns
 * ECT_STATUS_INVALID_ARGUMENT and an impossible calendar field returns ECT_STATUS_INVALID_CALENDAR.
 * An extension octet returns ECT_STATUS_UNSUPPORTED_FORMAT; a reserved P-field value or a P-field *
 * for a different time code returns ECT_STATUS_INVALID_ARGUMENT. On failure ccs is left untouched.
 *
 * @param[in] buffer Pointer to the input buffer
 * @param[in] size Size [bytes] of the provided buffer
 * @param[in] preamble Indicate the preamble presence in the input bitstream
 * @param[in,out] ccs Pointer to the resulting CCS decoded fields
 * @param[out] consumed Total length [bytes] of the decoded bitstream, can be NULL if not needed
 * @return ect_status_t
 */
ect_status_t ectCcsdsCcsDecode(
        const uint8_t* buffer,
        const size_t size,
        const ect_ccsds_preamble_t preamble,
        ect_ccsds_ccs_t* ccs,
        size_t* consumed);

/**
 * @brief Serialize a CCSDS ASCII time code into a caller-provided buffer.
 *
 * @details size is the capacity of buffer in bytes and must include room for the trailing NUL.
 * length, when non-NULL, receives the number of characters written without the NUL. A buffer that
 * is too small returns ECT_STATUS_OUT_OF_RANGE and is left untouched.
 *
 * The whole structure is validated before anything is written, including the field ranges, calendar
 * date, selected variation and fraction width. The leap second itself is not checked against the
 * leap-second table; that check happens when the structure is converted to an epoch.
 *
 * @param[in] ascii Pointer to the input CCSDS ASCII decoded fields
 * @param[out] buffer Pointer to the output buffer
 * @param[in] size Size [bytes] of the provided buffer
 * @param[out] length Total length [bytes] of the resulting encoded bitstream, can be NULL if not
 * needed
 * @return ect_status_t
 */
ect_status_t ectCcsdsAsciiFormat(
        const ect_ccsds_ascii_t* ascii,
        char* buffer,
        const size_t size,
        size_t* length);

/**
 * @brief Parse a complete CCSDS ASCII time code.
 *
 * @details Both full time code variations are accepted:
 *
 *     YYYY-MM-DDThh:mm:ss[.d...][Z]
 *     YYYY-DDDThh:mm:ss[.d...][Z]
 *
 * Fraction digits are optional and limited to 12; the Z terminator is optional. The calendar-only
 * and time-only subsets are rejected.
 *
 * Malformed text returns ECT_STATUS_INVALID_ARGUMENT. Text with a valid layout but an impossible
 * date or time field returns ECT_STATUS_INVALID_CALENDAR. A fraction with more than 12 digits
 * returns ECT_STATUS_OUT_OF_RANGE. Parsing does not consult the leap-second table; a leap second is
 * validated when the result is converted to an epoch.
 *
 * @param[in] text Pointer to the input buffer
 * @param[out] ascii Pointer to the resulting CCS decoded fields
 * @return ect_status_t
 */
ect_status_t ectCcsdsAsciiParse(const char* text, ect_ccsds_ascii_t* ascii);

#ifdef __cplusplus
}
#endif

#endif /* ECTIME_H_ */
