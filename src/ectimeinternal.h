/**
 * @file ectimeinternal.h
 * @brief Private interface between modules of the library.
 *
 * @author Ernesto M. López (ernesto.lopez@ing.unlp.edu.ar)
 * @date 2026-11-18
 */

#ifndef ECTIMEINTERNAL_H_
#define ECTIMEINTERNAL_H_

#ifdef __cplusplus
extern "C" {
#endif

/* =======================================================================
 * [INCLUDES]
 * =======================================================================
 */

#include <stddef.h>
#include <stdint.h>

#include "ectime/ectime.h"


/* =======================================================================
 * [MACROS]
 * =======================================================================
 */

/** Offset from Modified Julian Date to Julian Date. */
#define ECT_JD_MJD_OFFSET 2400000.5

/** GLOT MJD of GLOT day zero, 1996-01-01. */
#define ECT_GLOT_MJD0 50083

/** TAI MJD of GPST week zero, 1980-01-06. */
#define ECT_GPST_ORIGIN_MJD 44244

/** TAI MJD of GST week zero, 1999-08-22. */
#define ECT_GST_ORIGIN_MJD 51412

/** TAI MJD of BDT week zero, 2006-01-01. */
#define ECT_BDT_ORIGIN_MJD 53736

/** TAI MJD of GLOT day zero, 1995-12-31. */
#define ECT_GLOT_ORIGIN_MJD 50082

/** TAI time of day at GPST week zero. GPST = TAI - 19 s. */
#define ECT_GPST_ORIGIN_PS (19ULL * ECT_PS_PER_SECOND)

/** TAI time of day at GST week zero. GST = TAI - 19 s. */
#define ECT_GST_ORIGIN_PS (19ULL * ECT_PS_PER_SECOND)

/** TAI time of day at BDT week zero. BDT = TAI - 33 s. */
#define ECT_BDT_ORIGIN_PS (33ULL * ECT_PS_PER_SECOND)

/** TAI time of day at GLOT day zero, 21:00:29 TAI. */
#define ECT_GLOT_ORIGIN_PS (75629ULL * ECT_PS_PER_SECOND)

/** Picoseconds from GLOT midnight to 02:59:60 GLOT. */
#define ECT_GLOT_POSITIVE_LEAP_PS (10800ULL * ECT_PS_PER_SECOND)

/** Picoseconds from GLOT midnight to 02:59:59 GLOT, skipped on a negative leap. */
#define ECT_GLOT_NEGATIVE_LEAP_PS (ECT_GLOT_POSITIVE_LEAP_PS - ECT_PS_PER_SECOND)

/** First year accepted by the civil-date conversion. */
#define ECT_MIN_CALENDAR_YEAR 1

/** Last year accepted by the civil-date conversion. */
#define ECT_MAX_CALENDAR_YEAR 9999

/** MJD of the first supported calendar day, 0001-01-01. */
#define ECT_MIN_CALENDAR_MJD (-678575)

/** MJD of the last supported calendar day, 9999-12-31. */
#define ECT_MAX_CALENDAR_MJD 2973483


/* =======================================================================
 * [TYPEDEF]
 * =======================================================================
 */


/* =======================================================================
 * [INTERNAL DATA DECLARATION]
 * =======================================================================
 */

extern ect_leap_lock_ops_t gEctLeapLockOps;


/* =======================================================================
 * [PRIVATE INTERFACE PROTOTYPES]
 * =======================================================================
 */

/**
 * @brief Look up Delta Atomic Time while the caller holds the leap-table lock.
 */
ect_status_t ectLeapGetDeltaAtomicTimeLocked(const int32_t utcMjd, uint32_t* dat, uint32_t* lod);

/**
 * @brief Validate a normalized duration.
 */
ect_status_t ectDurationValidate(const ect_duration_t* duration);

/**
 * @brief Add two durations without validating the inputs.
 *
 * Both inputs must be normalized. Only the representable range of the result is checked.
 */
ect_status_t
ectDurationAddUnchecked(const ect_duration_t* a, const ect_duration_t* b, ect_duration_t* result);

/**
 * @brief Subtract b from a without validating the inputs.
 *
 * Both inputs must be normalized. Only the representable range of the result is checked.
 */
ect_status_t
ectDurationSubUnchecked(const ect_duration_t* a, const ect_duration_t* b, ect_duration_t* result);

/**
 * @brief Compare two durations without validating the inputs.
 *
 * Both inputs must be normalized. Only the representable range of the result is checked.
 */
int ectDurationCompUnchecked(const ect_duration_t* a, const ect_duration_t* b);

/**
 * @brief Validate a normalized TAI epoch.
 *
 * psOfDay must be lower than ECT_PS_PER_DAY.
 */
ect_status_t ectEpochValidate(const ect_epoch_t* epoch);

/**
 * @brief Add a normalized duration to a normalized epoch without validation.
 *
 * Only the representable range of the result is checked.
 */
ect_status_t
ectEpochAddUnchecked(const ect_epoch_t* epoch, const ect_duration_t* duration, ect_epoch_t* result);

/**
 * @brief Subtract a normalized duration from a normalized epoch without validation.
 *
 * Only the representable range of the result is checked.
 */
ect_status_t
ectEpochSubUnchecked(const ect_epoch_t* epoch, const ect_duration_t* duration, ect_epoch_t* result);

/**
 * @brief Compute later - earlier without validating the inputs.
 *
 * Both epochs must be normalized. Only the representable range of the result is checked.
 */
ect_status_t
ectEpochDiffUnchecked(const ect_epoch_t* later, const ect_epoch_t* earlier, ect_duration_t* result);

/**
 * @brief Compare two epochs without validating the inputs.
 *
 * Both epochs must be normalized. Only the representable range of the result is checked.
 */
int ectEpochCompUnchecked(const ect_epoch_t* a, const ect_epoch_t* b);

/**
 * @brief Validate calendar fields.
 *
 * second == 60 is accepted because the struct is also used for UTC leap seconds; callers that
 * cannot represent a leap second reject it separately. Years outside [ECT_MIN_CALENDAR_YEAR,
 * ECT_MAX_CALENDAR_YEAR] are rejected as out of range.
 */
ect_status_t ectCalendarValidate(const ect_calendar_t* calendar);

/**
 * @brief Convert calendar fields to an MJD day and picoseconds of day.
 *
 * This is the scale-independent primitive behind the TAI and TT conversion paths. The year must be
 * in [ECT_MIN_CALENDAR_YEAR, ECT_MAX_CALENDAR_YEAR], second must be in [0, 59], and the other
 * fields must already have been validated. The leap-second aware conversions are handled by the UTC
 * and GLOT modules.
 */
ect_status_t ectCalendarToMjd(const ect_calendar_t* calendar, int32_t* mjd, uint64_t* psOfDay);

/**
 * @brief Convert an MJD day and picoseconds of day to calendar fields.
 *
 * psOfDay must be lower than ECT_PS_PER_DAY. mjd must be in [ECT_MIN_CALENDAR_MJD,
 * ECT_MAX_CALENDAR_MJD].
 */
ect_status_t
ectCalendarFromMjd(const int32_t mjd, const uint64_t psOfDay, ect_calendar_t* calendar);

/**
 * @brief Convert an MJD day and picoseconds of day to a two-part Julian Date.
 *
 * psOfDay must be lower than ECT_PS_PER_DAY.
 */
ect_status_t ectJulianFromMjd(const int32_t mjd, const uint64_t psOfDay, ect_julian_date_t* jd);

/**
 * @brief Convert a two-part Julian Date to an MJD day and picoseconds of day.
 *
 * The fraction is rounded to the nearest picosecond in an 86400-second day.
 */
ect_status_t ectJulianToMjd(const ect_julian_date_t* jd, int32_t* mjd, uint64_t* psOfDay);

/**
 * @brief Validate an unambiguous GNSS time.
 *
 * Checks the scale, the non-negative full epoch, the time-of-week or GLOT time-of-day range, and
 * the leap-second length of GLOT days.
 */
ect_status_t ectGnssValidate(const ect_gnss_time_t* gnss);

/**
 * @brief Convert an absolute TAI epoch to GNSS civil MJD plus picoseconds.
 *
 * GPST, GST and BDT are supported. The result is a continuous 86400-second civil day counted from
 * the selected scale origin. GLOT is rejected because its days can contain a leap second; use
 * ectTaiToGlot() instead.
 */
ect_status_t ectTaiToGnss(
        const ect_epoch_t* tai,
        ect_time_scale_t scale,
        int32_t* gnssMjd,
        uint64_t* gnssPsOfDay);

/**
 * @brief Convert GNSS civil MJD plus picoseconds to an absolute TAI epoch.
 *
 * GPST, GST and BDT are supported. psOfDay must be lower than ECT_PS_PER_DAY, and mjd must not be
 * before the selected scale origin. GLOT is rejected because its days can contain a leap second;
 * use ectGlotToTai() instead.
 */
ect_status_t ectGnssToTai(
        const int32_t gnssMjd,
        const uint64_t gnssPsOfDay,
        const ect_time_scale_t scale,
        ect_epoch_t* tai);

/**
 * @brief Convert an unambiguous GNSS time to GNSS civil MJD plus picoseconds.
 *
 * GPST, GST and BDT week counts are converted to continuous 86400-second civil days. GLOT day
 * numbers map directly to GLOT MJD; on a positive GLOT leap day psOfDay can reach into the
 * additional second, mirroring the UTC MJD range.
 */
ect_status_t ectGnssToMjd(const ect_gnss_time_t* gnss, int32_t* mjd, uint64_t* psOfDay);

/**
 * @brief Convert GNSS civil MJD plus picoseconds to an unambiguous GNSS time.
 *
 * scale selects the GNSS representation. For GLOT, psOfDay may address the additional second of a
 * positive leap day. The result is validated with ectGnssValidate().
 */
ect_status_t ectGnssFromMjd(
        const ect_time_scale_t scale,
        const int32_t mjd,
        const uint64_t psOfDay,
        ect_gnss_time_t* gnss);

/**
 * @brief Validate a CCSDS CUC time code.
 *
 * The coarse and fine width selectors and the stored values are checked. CUC counts continuous TAI
 * seconds from 1958-01-01; whether the represented instant fits the epoch range is checked during
 * conversion.
 */
ect_status_t ectCcsdsCucValidate(const ect_ccsds_cuc_t* cuc);

/**
 * @brief Validate a CCSDS CDS time code.
 *
 * The width selectors, the day mask, and the millisecond and sub-millisecond ranges are checked.
 * The leap-second table is not consulted; whether a day contains the encoded leap second is checked
 * during conversion.
 */
ect_status_t ectCcsdsCdsValidate(const ect_ccsds_cds_t* cds);

/**
 * @brief Validate a CCSDS CCS time code.
 *
 * The day-of-year selector, the even decimal fraction width and value, and the calendar fields are
 * checked. A second of 60 is accepted only at 23:59; whether the date contains that leap second is
 * checked during conversion.
 */
ect_status_t ectCcsdsCcsValidate(const ect_ccsds_ccs_t* ccs);

/**
 * @brief Validate a CCSDS ASCII time code.
 *
 * The terminator selector, the decimal fraction width and value, and the calendar fields are
 * checked. A second of 60 is accepted only at 23:59; whether the date contains that leap second is
 * checked during conversion.
 */
ect_status_t ectCcsdsAsciiValidate(const ect_ccsds_ascii_t* ascii);

/**
 * @brief Convert an absolute TAI epoch to TT MJD plus picoseconds of day.
 */
ect_status_t ectTaiToTt(const ect_epoch_t* tai, int32_t* ttMjd, uint64_t* ttPsOfDay);

/**
 * @brief Convert TT MJD plus picoseconds of day to an absolute TAI epoch.
 */
ect_status_t ectTtToTai(const int32_t ttMjd, const uint64_t ttPsOfDay, ect_epoch_t* tai);

/**
 * @brief Convert UTC MJD plus picoseconds of day to an absolute TAI epoch.
 *
 * dat is TAI - UTC and lod is the length of the UTC day in seconds, both obtained from
 * ectLeapGetDeltaAtomicTime(utcMjd, ...). The caller is responsible for that lookup. On a positive
 * leap day, utcPsOfDay may be in [ECT_PS_PER_DAY, ECT_PS_PER_DAY + ECT_PS_PER_SECOND). On a
 * negative leap day the valid range ends one second early.
 */
ect_status_t ectUtcToTai(
        const int32_t utcMjd,
        const uint64_t utcPsOfDay,
        const uint32_t dat,
        const uint32_t lod,
        ect_epoch_t* tai);

/**
 * @brief Convert an absolute TAI epoch to UTC MJD plus picoseconds of day.
 *
 * On a positive leap day, utcPsOfDay is returned in [ECT_PS_PER_DAY, ECT_PS_PER_DAY +
 * ECT_PS_PER_SECOND). On success, when dat is non-NULL it receives TAI - UTC for the returned UTC
 * day. When lod is non-NULL it receives the length of the returned UTC day in seconds.
 */
ect_status_t ectTaiToUtc(
        const ect_epoch_t* tai,
        int32_t* utcMjd,
        uint64_t* utcPsOfDay,
        uint32_t* dat,
        uint32_t* lod);

/**
 * @brief Convert UT1 MJD plus picoseconds of day to absolute TAI.
 *
 * dut1Ps is UT1 - UTC in picoseconds. dUT1 is subtracted to form a UTC candidate and the candidate
 * is converted to TAI through the UTC path. The sign of dut1Ps selects the pre- or post-leap branch
 * at a positive leap second.
 */
ect_status_t
ectUt1ToTai(const int32_t ut1Mjd, const uint64_t ut1PsOfDay, int64_t dut1Ps, ect_epoch_t* tai);

/**
 * @brief Convert an absolute TAI epoch to UT1 MJD plus picoseconds of day.
 *
 * dut1Ps is UT1 - UTC in picoseconds. The TAI instant is converted to UTC first and dUT1 is then
 * added to that representation.
 */
ect_status_t
ectTaiToUt1(const ect_epoch_t* tai, int64_t dut1Ps, int32_t* ut1Mjd, uint64_t* ut1PsOfDay);

/**
 * @brief Convert GLOT MJD plus picoseconds of day to an absolute TAI epoch.
 *
 * dat is TAI - UTC on the preceding UTC day and lod is the length of the GLOT day in seconds, both
 * obtained from ectLeapGetDeltaAtomicTime(glotMjd - 1, ...). The caller is responsible for that
 * lookup.
 */
ect_status_t ectGlotToTai(
        const int32_t glotMjd,
        const uint64_t glotPsOfDay,
        const uint32_t dat,
        const uint32_t lod,
        ect_epoch_t* tai);

/**
 * @brief Convert an absolute TAI epoch to GLOT MJD plus picoseconds of day.
 *
 * On success, when dat is non-NULL it receives TAI - UTC on the preceding UTC day. When lod is
 * non-NULL it receives the length of the returned GLOT day in seconds.
 */
ect_status_t ectTaiToGlot(
        const ect_epoch_t* tai,
        int32_t* glotMjd,
        uint64_t* glotPsOfDay,
        uint32_t* dat,
        uint32_t* lod);


/* =======================================================================
 * [PRIVATE FUNCTIONS DEFINITION]
 * =======================================================================
 */

/**
 * @brief Acquire the leap-second table lock when hooks are installed.
 */
static inline void ectLeapLock(void)
{
    if (gEctLeapLockOps.lock != NULL) {
        gEctLeapLockOps.lock(gEctLeapLockOps.user);
    }
}

/**
 * @brief Release the leap-second table lock when hooks are installed.
 */
static inline void ectLeapUnlock(void)
{
    if (gEctLeapLockOps.unlock != NULL) {
        gEctLeapLockOps.unlock(gEctLeapLockOps.user);
    }
}

/**
 * @brief Construct a normalized duration from a validated day fraction.
 *
 * @details This is an efficient constructor (no division needed) for internal use in cases where ps
 * is known to be lower than ECT_PS_PER_DAY.
 */
static inline ect_duration_t ectDurationFromDayFraction(const uint64_t ps)
{
    ect_duration_t result = { 0, ps };

    return result;
}

/**
 * @brief Construct a normalized duration from a validated leap-day fraction.
 *
 * @details This is an efficient constructor (no division needed) for internal use in cases where ps
 * is known to be lower than ECT_PS_PER_DAY+ECT_PS_PER_SECOND.
 */
static inline ect_duration_t ectDurationFromLeapDayFraction(const uint64_t ps)
{
    ect_duration_t result;

    if (ps >= ECT_PS_PER_DAY) {
        result.days    = 1;
        result.psOfDay = ps - ECT_PS_PER_DAY;
    } else {
        result.days    = 0;
        result.psOfDay = ps;
    }

    return result;
}

/**
 * @brief Construct a normalized duration from a validated week fraction.
 *
 * @details This is an efficient constructor (no division needed) for internal use in cases where ps
 * is known to be lower than ECT_PS_PER_WEEK.
 */
static inline ect_duration_t ectDurationFromWeekFraction(const uint64_t ps)
{
    ect_duration_t result;

    result.days    = 0;
    result.psOfDay = ps;

    if (result.psOfDay >= 4 * ECT_PS_PER_DAY) {
        result.psOfDay -= 4 * ECT_PS_PER_DAY;
        result.days += 4;
    }
    if (result.psOfDay >= 2 * ECT_PS_PER_DAY) {
        result.psOfDay -= 2 * ECT_PS_PER_DAY;
        result.days += 2;
    }
    if (result.psOfDay >= ECT_PS_PER_DAY) {
        result.psOfDay -= ECT_PS_PER_DAY;
        result.days++;
    }

    return result;
}

#ifdef __cplusplus
}
#endif

#endif /* ECTIMEINTERNAL_H_ */
