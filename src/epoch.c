/**
 * @file epoch.c
 * @brief Implementation of epoch data type constructors and arithmetic.
 *
 * @author Ernesto M. López (ernesto.lopez@ing.unlp.edu.ar)
 * @date 2026-11-20
 * @ingroup ectime_epoch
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

static ect_status_t ectEpochFromParts(const int32_t mjd, const uint64_t psOfDay, ect_epoch_t* epoch)
{
    if (psOfDay >= ECT_PS_PER_DAY) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    epoch->mjd     = mjd;
    epoch->psOfDay = psOfDay;

    return ECT_STATUS_OK;
}

ect_status_t ectEpochValidate(const ect_epoch_t* epoch)
{
    if (epoch == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    if (epoch->psOfDay >= ECT_PS_PER_DAY) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    return ECT_STATUS_OK;
}

ect_status_t
ectEpochAddUnchecked(const ect_epoch_t* epoch, const ect_duration_t* duration, ect_epoch_t* result)
{
    int64_t days     = (int64_t)epoch->mjd + (int64_t)duration->days;
    uint64_t psOfDay = epoch->psOfDay + duration->psOfDay;

    if (psOfDay >= ECT_PS_PER_DAY) {
        psOfDay -= ECT_PS_PER_DAY;
        days++;
    }

    if (days < (int64_t)INT32_MIN || days > (int64_t)INT32_MAX) {
        return ECT_STATUS_OVERFLOW;
    }

    result->mjd     = (int32_t)days;
    result->psOfDay = psOfDay;

    return ECT_STATUS_OK;
}

ect_status_t
ectEpochSubUnchecked(const ect_epoch_t* epoch, const ect_duration_t* duration, ect_epoch_t* result)
{
    int64_t days    = (int64_t)epoch->mjd - (int64_t)duration->days;
    int64_t psOfDay = (int64_t)epoch->psOfDay - (int64_t)duration->psOfDay;

    if (psOfDay < 0) {
        psOfDay += (int64_t)ECT_PS_PER_DAY;
        days--;
    }

    if (days < (int64_t)INT32_MIN || days > (int64_t)INT32_MAX) {
        return ECT_STATUS_OVERFLOW;
    }

    result->mjd     = (int32_t)days;
    result->psOfDay = (uint64_t)psOfDay;

    return ECT_STATUS_OK;
}

ect_status_t
ectEpochDiffUnchecked(const ect_epoch_t* later, const ect_epoch_t* earlier, ect_duration_t* result)
{
    int64_t days    = (int64_t)later->mjd - (int64_t)earlier->mjd;
    int64_t psOfDay = (int64_t)later->psOfDay - (int64_t)earlier->psOfDay;

    if (psOfDay < 0) {
        psOfDay += (int64_t)ECT_PS_PER_DAY;
        days--;
    }

    if (days < (int64_t)INT32_MIN || days > (int64_t)INT32_MAX) {
        return ECT_STATUS_OVERFLOW;
    }

    result->days    = (int32_t)days;
    result->psOfDay = (uint64_t)psOfDay;

    return ECT_STATUS_OK;
}

int ectEpochCompUnchecked(const ect_epoch_t* a, const ect_epoch_t* b)
{
    if (a->mjd < b->mjd) {
        return -1;
    } else if (a->mjd > b->mjd) {
        return 1;
    } else if (a->psOfDay < b->psOfDay) {
        return -1;
    } else if (a->psOfDay > b->psOfDay) {
        return 1;
    }

    return 0;
}


/* =======================================================================
 * [PUBLIC INTERFACE FUNCTIONS DEFINITION]
 * =======================================================================
 */

ect_status_t ectEpochNormalize(ect_epoch_t* epoch)
{
    if (epoch == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    if (epoch->psOfDay < ECT_PS_PER_DAY) {
        return ECT_STATUS_OK;
    }

    const uint64_t dayCarry     = epoch->psOfDay / ECT_PS_PER_DAY;
    const int64_t normalizedMjd = (int64_t)epoch->mjd + (int64_t)dayCarry;

    if (normalizedMjd < (int64_t)INT32_MIN || normalizedMjd > (int64_t)INT32_MAX) {
        return ECT_STATUS_OVERFLOW;
    }

    epoch->mjd = (int32_t)normalizedMjd;
    epoch->psOfDay %= ECT_PS_PER_DAY;

    return ECT_STATUS_OK;
}

ect_status_t
ectEpochAdd(const ect_epoch_t* epoch, const ect_duration_t* duration, ect_epoch_t* result)
{
    ect_status_t status;

    if (result == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectEpochValidate(epoch);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    status = ectDurationValidate(duration);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    return ectEpochAddUnchecked(epoch, duration, result);
}

ect_status_t
ectEpochSub(const ect_epoch_t* epoch, const ect_duration_t* duration, ect_epoch_t* result)
{
    ect_status_t status;

    if (result == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectEpochValidate(epoch);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    status = ectDurationValidate(duration);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    return ectEpochSubUnchecked(epoch, duration, result);
}

ect_status_t
ectEpochDiff(const ect_epoch_t* later, const ect_epoch_t* earlier, ect_duration_t* result)
{
    ect_status_t status;

    if (result == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectEpochValidate(later);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    status = ectEpochValidate(earlier);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    return ectEpochDiffUnchecked(later, earlier, result);
}

ect_status_t ectEpochComp(const ect_epoch_t* a, const ect_epoch_t* b, int* result)
{
    ect_status_t status;

    if (result == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectEpochValidate(a);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    status = ectEpochValidate(b);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    *result = ectEpochCompUnchecked(a, b);

    return ECT_STATUS_OK;
}

ect_status_t ectEpochFromMjd(
        const ect_time_scale_t scale,
        const int32_t mjd,
        const uint64_t psOfDay,
        ect_epoch_t* epoch)
{
    ect_status_t status;
    uint32_t dat;
    uint32_t lod;

    if (epoch == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    switch (scale) {
    case ECT_SCALE_TAI:
        return ectEpochFromParts(mjd, psOfDay, epoch);
    case ECT_SCALE_TT:
        return ectTtToTai(mjd, psOfDay, epoch);
    case ECT_SCALE_UTC:
        status = ectLeapGetDeltaAtomicTime(mjd, &dat, &lod);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        return ectUtcToTai(mjd, psOfDay, dat, lod, epoch);
#ifdef ECT_ENABLE_FEATURE_GNSS
    case ECT_SCALE_GPST:
    case ECT_SCALE_GST:
    case ECT_SCALE_BDT:
        return ectGnssToTai(mjd, psOfDay, scale, epoch);
    case ECT_SCALE_GLOT:
        status = ectLeapGetDeltaAtomicTime(mjd - 1, &dat, &lod);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        return ectGlotToTai(mjd, psOfDay, dat, lod, epoch);
#endif
    default:
        return ECT_STATUS_UNSUPPORTED_SCALE;
    }
}

ect_status_t
ectEpochToMjd(const ect_epoch_t* epoch, ect_time_scale_t scale, int32_t* mjd, uint64_t* psOfDay)
{
    ect_status_t status;

    if (mjd == NULL || psOfDay == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectEpochValidate(epoch);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    switch (scale) {
    case ECT_SCALE_TAI:
        *mjd     = epoch->mjd;
        *psOfDay = epoch->psOfDay;
        return ECT_STATUS_OK;
    case ECT_SCALE_TT:
        return ectTaiToTt(epoch, mjd, psOfDay);
    case ECT_SCALE_UTC:
        return ectTaiToUtc(epoch, mjd, psOfDay, NULL, NULL);
#ifdef ECT_ENABLE_FEATURE_GNSS
    case ECT_SCALE_GPST:
    case ECT_SCALE_GST:
    case ECT_SCALE_BDT:
        return ectTaiToGnss(epoch, scale, mjd, psOfDay);
    case ECT_SCALE_GLOT:
        return ectTaiToGlot(epoch, mjd, psOfDay, NULL, NULL);
#endif
    default:
        return ECT_STATUS_UNSUPPORTED_SCALE;
    }
}

#ifdef __cplusplus
}
#endif
