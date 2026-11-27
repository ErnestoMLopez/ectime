/**
 * @file utc.c
 * @brief Implementation of Universal Coordinated Time conversions.
 *
 * @author Ernesto M. López (ernesto.lopez@ing.unlp.edu.ar)
 * @date 2026-11-20
 */

#ifdef __cplusplus
extern "C" {
#endif

/* =======================================================================
 * [INCLUDES]
 * =======================================================================
 */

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

/**
 * @brief Return the TAI instant at 00:00:00 UTC on a given UTC date.
 */
static inline void ectUtcDayStartEpoch(const int32_t utcMjd, const uint32_t dat, ect_epoch_t* start)
{
    start->mjd     = utcMjd;
    start->psOfDay = (uint64_t)dat * (uint64_t)ECT_PS_PER_SECOND;
}

ect_status_t ectUtcToTai(
        const int32_t utcMjd,
        const uint64_t utcPsOfDay,
        const uint32_t dat,
        const uint32_t lod,
        ect_epoch_t* tai)
{
    ect_epoch_t start;

    if (utcPsOfDay >= (uint64_t)lod * ECT_PS_PER_SECOND) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    ectUtcDayStartEpoch(utcMjd, dat, &start);

    const ect_duration_t dayFraction = ectDurationFromLeapDayFraction(utcPsOfDay);

    return ectEpochAddUnchecked(&start, &dayFraction, tai);
}

ect_status_t ectTaiToUtc(
        const ect_epoch_t* tai,
        int32_t* utcMjd,
        uint64_t* utcPsOfDay,
        uint32_t* dat,
        uint32_t* lod)
{
    ect_duration_t offset;
    ect_epoch_t start;
    uint32_t dayDat;
    uint32_t dayLod;
    int32_t mjd;
    int64_t totalPs;
    ect_status_t status;

    /* TAI and UTC differ by less than one day, so the UTC day is either the TAI day or the previous
     * one. Start at TAI day and step back while the instant precedes that day's UTC midnight. */
    ectLeapLock();

    mjd = tai->mjd;
    for (;;) {
        status = ectLeapGetDeltaAtomicTimeLocked(mjd, &dayDat, &dayLod);
        if (status != ECT_STATUS_OK) {
            ectLeapUnlock();
            return status;
        }

        ectUtcDayStartEpoch(mjd, dayDat, &start);

        if (ectEpochCompUnchecked(tai, &start) >= 0) {
            break;
        }

        if (mjd == INT32_MIN) {
            ectLeapUnlock();
            return ECT_STATUS_OUT_OF_RANGE;
        }

        mjd--;
    }

    ectLeapUnlock();

    status = ectEpochDiffUnchecked(tai, &start, &offset);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    /*
     * ectEpochDiff normalizes to 86400 s days, so the final second on a positive leap second day
     * comes back as one nominal day plus a small fraction.
     */
    totalPs = (int64_t)offset.psOfDay;
    if (offset.days == 1) {
        totalPs += (int64_t)ECT_PS_PER_DAY;
    } else if (offset.days != 0) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    if (totalPs < 0 || totalPs >= (int64_t)dayLod * (int64_t)ECT_PS_PER_SECOND) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    *utcMjd     = mjd;
    *utcPsOfDay = (uint64_t)totalPs;

    if (dat != NULL) {
        *dat = dayDat;
    }
    if (lod != NULL) {
        *lod = dayLod;
    }

    return ECT_STATUS_OK;
}


/* =======================================================================
 * [PUBLIC INTERFACE FUNCTIONS DEFINITION]
 * =======================================================================
 */


#ifdef __cplusplus
}
#endif
