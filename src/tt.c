/**
 * @file tt.c
 * @brief Implementation of Terrestrial Time conversions.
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

#include "ectime/ectime.h"

#include "ectimeinternal.h"


/* =======================================================================
 * [MACROS]
 * =======================================================================
 */

/** TT-TAI offset [ps] = 32.184 s */
#define ECT_TT_TAI_PS (32ULL * ECT_PS_PER_SECOND + 184000000000ULL)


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

ect_status_t ectTtToTai(const int32_t ttMjd, const uint64_t ttPsOfDay, ect_epoch_t* tai)
{
    if (ttPsOfDay >= ECT_PS_PER_DAY) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    const ect_duration_t ttTaiOffset = ectDurationFromDayFraction(ECT_TT_TAI_PS);

    /* Construct a "fake" epoch (not TAI) representing the TT day start, and convert to TAI
     * using epoch arithmetic */
    ect_epoch_t tt = { .mjd = ttMjd, .psOfDay = ttPsOfDay };

    return ectEpochSubUnchecked(&tt, &ttTaiOffset, tai);
}

ect_status_t ectTaiToTt(const ect_epoch_t* tai, int32_t* ttMjd, uint64_t* ttPsOfDay)
{
    ect_status_t status;
    ect_epoch_t tt;

    const ect_duration_t ttTaiOffset = ectDurationFromDayFraction(ECT_TT_TAI_PS);

    status = ectEpochAddUnchecked(tai, &ttTaiOffset, &tt);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    *ttMjd     = tt.mjd;
    *ttPsOfDay = tt.psOfDay;

    return ECT_STATUS_OK;
}


/* =======================================================================
 * [PUBLIC INTERFACE FUNCTIONS DEFINITION]
 * =======================================================================
 */


#ifdef __cplusplus
}
#endif
