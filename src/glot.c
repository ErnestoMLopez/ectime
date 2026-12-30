/**
 * @file glot.c
 * @brief Implementation of GLONASS Time conversions.
 *
 * @author Ernesto M. López (ernesto.lopez@ing.unlp.edu.ar)
 * @date 2026-11-20
 * @ingroup ectime_time_scales
 */

#ifdef __cplusplus
extern "C" {
#endif

/* =======================================================================
 * [INCLUDES]
 * =======================================================================
 */

#include "ectime/ectimeconfig.h"  // IWYU pragma: keep Feature flag detection for linter

#ifdef ECT_ENABLE_FEATURE_GNSS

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
static inline void
ectGlotDayStartEpoch(const int32_t glotMjd, const uint32_t dat, ect_epoch_t* start)
{
    start->mjd     = glotMjd - 1;
    start->psOfDay = 21 * ECT_PS_PER_HOUR + (uint64_t)dat * (uint64_t)ECT_PS_PER_SECOND;
}

ect_status_t ectGlotToTai(
        const int32_t glotMjd,
        const uint64_t glotPsOfDay,
        const uint32_t dat,
        const uint32_t lod,
        ect_epoch_t* tai)
{
    ect_epoch_t start;

    if (glotMjd < ECT_GLOT_MJD0) {
        return ECT_STATUS_OUT_OF_RANGE;
    }
    if (glotPsOfDay >= (uint64_t)lod * ECT_PS_PER_SECOND) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    ectGlotDayStartEpoch(glotMjd, dat, &start);

    const ect_duration_t dayFraction = ectDurationFromLeapDayFraction(glotPsOfDay);

    return ectEpochAddUnchecked(&start, &dayFraction, tai);
}

ect_status_t ectTaiToGlot(
        const ect_epoch_t* tai,
        int32_t* glotMjd,
        uint64_t* glotPsOfDay,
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

    if (tai->mjd < ECT_GLOT_ORIGIN_MJD) {
        return ECT_STATUS_OUT_OF_RANGE;
    }
    if (tai->mjd == ECT_GLOT_ORIGIN_MJD && tai->psOfDay < ECT_GLOT_ORIGIN_PS) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    /* GLOT is ahead of UTC by three hours and of TAI by DAT seconds, so a GLOT day starts on the
     * preceding TAI day at 21:00 + DAT. Start one day ahead and step back if the instant is still
     * before that day's start. At the top of the MJD range the next day is unrepresentable; clamp
     * to INT32_MAX and let the day-length check below reject instants past the end of the last
     * representable GLOT day. */
    mjd = (tai->mjd == INT32_MAX) ? INT32_MAX : tai->mjd + 1;

    ectLeapLock();

    for (;; mjd--) {
        status = ectLeapGetDeltaAtomicTimeLocked(mjd - 1, &dayDat, &dayLod);
        if (status != ECT_STATUS_OK) {
            ectLeapUnlock();
            return status;
        }

        ectGlotDayStartEpoch(mjd, dayDat, &start);

        if (ectEpochCompUnchecked(tai, &start) >= 0) {
            break;
        }
    }

    ectLeapUnlock();

    /* Safety: the loop selects a GLOT day start at or before the TAI instant, so the difference is
     * always nonnegative, with 0 or 1 days (at the end of positive leap second days) and this diff
     * cannot overflow. */
    (void)ectEpochDiffUnchecked(tai, &start, &offset);

    totalPs = (int64_t)offset.psOfDay;
    if (offset.days == 1) {
        totalPs += (int64_t)ECT_PS_PER_DAY;
    }

    /* Safety: totalPs cannot be negative, but the upper bound remains because the clamped INT32_MAX
     * day (at the start of the function) can extend past the last representable GLOT day. */
    if (totalPs >= (int64_t)dayLod * (int64_t)ECT_PS_PER_SECOND) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    *glotMjd     = mjd;
    *glotPsOfDay = (uint64_t)totalPs;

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

#else
/* ISO C requires a non-empty translation unit. */
typedef int ect_glot_feature_disabled_t;
#endif
