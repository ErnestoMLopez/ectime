/**
 * @file ut1.c
 * @brief Implementation of Universal Time conversions.
 *
 * @details This module provides similar interfaces to those available in the epoch, calendar and
 * julian modules, but it exists with a separate API due to the requierement of knowledge of the
 * DUT1 offset between UT1 and UTC.
 *
 * @author Ernesto M. López (ernesto.lopez@ing.unlp.edu.ar)
 * @date 2026-11-20
 * @ingroup ectime_ut1
 */

#ifdef __cplusplus
extern "C" {
#endif

/* =======================================================================
 * [INCLUDES]
 * =======================================================================
 */

#include "ectime/ectimeconfig.h"  // IWYU pragma: keep Feature flag detection for linter

#ifdef ECT_ENABLE_FEATURE_UT1

#include "ectime/ectime.h"

#include "ectimeinternal.h"


/* =======================================================================
 * [MACROS]
 * =======================================================================
 */


/* =======================================================================
 * [TYPEDEF]
 * =======================================================================
 */


/* =======================================================================
 * [FUNCTION  PROTOTYPES]
 * =======================================================================
 */


/* =======================================================================
 * [INTERNAL DATA DEFINITION]
 * =======================================================================
 */


/* =======================================================================
 * [EXTERNAL DATA DEFINITION]
 * =======================================================================
 */


/* =======================================================================
 * [PRIVATE FUNCTIONS DEFINITION]
 * =======================================================================
 */

ect_status_t
ectTaiToUt1(const ect_epoch_t* tai, const int64_t dut1Ps, int32_t* ut1Mjd, uint64_t* ut1PsOfDay)
{
    ect_status_t status;
    int32_t utcMjd;
    uint64_t utcPsOfDay;

    status = ectTaiToUtc(tai, &utcMjd, &utcPsOfDay, 0, 0);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    /* Construct a fictitious epoch (not TAI) representing the UTC day start, and convert to UT1
     * using epoch arithmetic */
    ect_epoch_t utc = { .mjd = (int32_t)utcMjd, .psOfDay = 0 };
    ect_epoch_t ut1;

    const ect_duration_t dayFraction = ectDurationFromLeapDayFraction(utcPsOfDay);

    /* Safety: utc.mjd comes from ectTaiToUtc() and dayFraction.days is 0 or 1. A positive leap day
     * cannot end at INT32_MAX without a table entry at INT32_MAX + 1, so the addition cannot not
     * overflow. */
    (void)ectEpochAddUnchecked(&utc, &dayFraction, &utc);

    const ect_duration_t dut1Offset = ectDurationFromPs(dut1Ps);

    status = ectEpochAddUnchecked(&utc, &dut1Offset, &ut1);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    *ut1Mjd     = ut1.mjd;
    *ut1PsOfDay = ut1.psOfDay;

    return ECT_STATUS_OK;
}

ect_status_t
ectUt1ToTai(const int32_t ut1Mjd, const uint64_t ut1PsOfDay, int64_t dut1Ps, ect_epoch_t* tai)
{
    ect_status_t status;
    ect_epoch_t ut1;
    ect_epoch_t utc;
    uint32_t dat;
    uint32_t lod;

    ut1.mjd     = ut1Mjd;
    ut1.psOfDay = ut1PsOfDay;

    status = ectEpochValidate(&ut1);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    const ect_duration_t dut1Offset = ectDurationFromPs(dut1Ps);

    status = ectEpochSubUnchecked(&ut1, &dut1Offset, &utc);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    ectLeapLock();

    /* A UTC day with a positive leap second is one second longer than a UT1 day, so a UTC candidate
     * in the first second after midnight may belong to the previous day's leap second. IERS dUT1 is
     * negative on the pre-leap side and non-negative on the post-leap side, which selects the
     * branch. Keep both lookups in one lock period so the table cannot change between them. */
    if (dut1Ps < 0 && utc.mjd > INT32_MIN && utc.psOfDay < ECT_PS_PER_SECOND) {
        status = ectLeapGetDeltaAtomicTimeLocked(utc.mjd - 1, &dat, &lod);
        if (status == ECT_STATUS_OK && lod > ECT_SECONDS_PER_DAY) {
            utc.mjd--;
            utc.psOfDay += ECT_PS_PER_DAY;

            ectLeapUnlock();
            return ectUtcToTai(utc.mjd, utc.psOfDay, dat, lod, tai);
        }
    }

    status = ectLeapGetDeltaAtomicTimeLocked(utc.mjd, &dat, &lod);

    ectLeapUnlock();

    if (status != ECT_STATUS_OK) {
        return status;
    }

    return ectUtcToTai(utc.mjd, utc.psOfDay, dat, lod, tai);
}


/* =======================================================================
 * [PUBLIC INTERFACE FUNCTIONS DEFINITION]
 * =======================================================================
 */

#ifdef ECT_ENABLE_FEATURE_CALENDAR
ect_status_t
ectEpochFromUt1Calendar(const ect_calendar_t* calendar, const int64_t dut1Ps, ect_epoch_t* epoch)
{
    ect_status_t status;
    int32_t mjd;
    uint64_t psOfDay;

    if (epoch == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectCalendarValidate(calendar);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    status = ectCalendarToMjd(calendar, &mjd, &psOfDay);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    return ectUt1ToTai(mjd, psOfDay, dut1Ps, epoch);
}

ect_status_t
ectEpochToUt1Calendar(const ect_epoch_t* epoch, const int64_t dut1Ps, ect_calendar_t* calendar)
{
    ect_status_t status;
    int32_t ut1Mjd;
    uint64_t ut1PsOfDay;

    if (calendar == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectEpochValidate(epoch);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    status = ectTaiToUt1(epoch, dut1Ps, &ut1Mjd, &ut1PsOfDay);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    return ectCalendarFromMjd(ut1Mjd, ut1PsOfDay, calendar);
}
#endif

#ifdef ECT_ENABLE_FEATURE_JULIAN
ect_status_t
ectEpochFromUt1JulianDate(const ect_julian_date_t* jd, const int64_t dut1Ps, ect_epoch_t* epoch)
{
    ect_status_t status;
    int32_t ut1Mjd;
    uint64_t ut1PsOfDay;

    if (jd == NULL || epoch == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectJulianToMjd(jd, &ut1Mjd, &ut1PsOfDay);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    return ectUt1ToTai(ut1Mjd, ut1PsOfDay, dut1Ps, epoch);
}

ect_status_t
ectEpochToUt1JulianDate(const ect_epoch_t* epoch, const int64_t dut1Ps, ect_julian_date_t* jd)
{
    ect_status_t status;
    int32_t ut1Mjd;
    uint64_t ut1PsOfDay;

    if (jd == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectEpochValidate(epoch);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    status = ectTaiToUt1(epoch, dut1Ps, &ut1Mjd, &ut1PsOfDay);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    return ectJulianFromMjd(ut1Mjd, ut1PsOfDay, jd);
}
#endif

#ifdef __cplusplus
}
#endif

#else
/* ISO C requires a non-empty translation unit. */
typedef int ect_ut1_feature_disabled_t;
#endif
