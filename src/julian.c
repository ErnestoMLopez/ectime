/**
 * @file julian.c
 * @brief Implementation of two-parts Julian Date conversions.
 *
 * @author Ernesto M. López (ernesto.lopez@ing.unlp.edu.ar)
 * @date 2026-11-20
 * @ingroup ectime_julian
 */

#ifdef __cplusplus
extern "C" {
#endif

/* =======================================================================
 * [INCLUDES]
 * =======================================================================
 */

#include "ectime/ectimeconfig.h"  // IWYU pragma: keep Feature flag detection for linter

#ifdef ECT_ENABLE_FEATURE_JULIAN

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

static ect_status_t ectJulianSet(
        const int32_t mjd,
        const uint64_t psOfDay,
        const uint64_t dayLengthPs,
        ect_julian_date_t* jd)
{
    if (psOfDay >= dayLengthPs) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    jd->jd1 = ECT_JD_MJD_OFFSET + (double)mjd;
    jd->jd2 = (double)psOfDay / (double)dayLengthPs;

    return ECT_STATUS_OK;
}

static ect_status_t ectJulianSplit(const ect_julian_date_t* jd, int32_t* mjd, double* dayFraction)
{
    /* Check the sum so that any split carrying the same date is treated alike. The one-day margin
     * leaves room for a fraction that carries into the previous or following day. */
    const double total = jd->jd1 + jd->jd2;
    if (!(total >= (double)INT32_MIN + ECT_JD_MJD_OFFSET - 1.0
          && total <= (double)INT32_MAX + ECT_JD_MJD_OFFSET + 1.0)) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    const double dayPart   = jd->jd1 - ECT_JD_MJD_OFFSET;
    const double extraPart = jd->jd2;
    int64_t day            = (int64_t)dayPart;
    int64_t extraDays      = (int64_t)extraPart;

    if ((double)day > dayPart) {
        day--;
    }
    if ((double)extraDays > extraPart) {
        extraDays--;
    }


    double fraction = dayPart - (double)day;
    fraction += extraPart - (double)extraDays;
    day += extraDays;

    /* Safety: after the implicit floor operation on both day parts of the julian date, each split
     * fraction lies in [0, 1), so their sum is always nonnegative. */
    while (fraction >= 1.0) {
        fraction -= 1.0;
        day++;
    }

    if (day < (int64_t)INT32_MIN || day > (int64_t)INT32_MAX) {
        return ECT_STATUS_OVERFLOW;
    }

    *mjd         = (int32_t)day;
    *dayFraction = fraction;

    return ECT_STATUS_OK;
}

static uint64_t ectJulianDayFractionToPs(const double dayFraction, const uint64_t dayLengthPs)
{
    const double scaled = dayFraction * (double)dayLengthPs;
    const uint64_t ps   = (uint64_t)(scaled + 0.5);

    if (ps >= dayLengthPs) {
        return dayLengthPs - 1;
    }

    return ps;
}

ect_status_t ectJulianToMjd(const ect_julian_date_t* jd, int32_t* mjd, uint64_t* psOfDay)
{
    int32_t day;
    double dayFraction;
    ect_status_t status;

    status = ectJulianSplit(jd, &day, &dayFraction);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    *mjd     = day;
    *psOfDay = ectJulianDayFractionToPs(dayFraction, ECT_PS_PER_DAY);

    return ECT_STATUS_OK;
}

ect_status_t ectJulianFromMjd(int32_t mjd, uint64_t psOfDay, ect_julian_date_t* jd)
{
    return ectJulianSet(mjd, psOfDay, ECT_PS_PER_DAY, jd);
}


/* =======================================================================
 * [PUBLIC INTERFACE FUNCTIONS DEFINITION]
 * =======================================================================
 */

ect_status_t ectEpochFromJulianDate(
        const ect_julian_date_t* jd,
        const ect_time_scale_t scale,
        ect_epoch_t* epoch)
{
    double dayFraction;
    uint32_t dat;
    uint32_t lod;
    int32_t mjd;
    uint64_t psOfDay;
    ect_status_t status;

    if (jd == NULL || epoch == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectJulianSplit(jd, &mjd, &dayFraction);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    switch (scale) {
    case ECT_SCALE_TAI:
        psOfDay = ectJulianDayFractionToPs(dayFraction, ECT_PS_PER_DAY);
        return ectEpochFromMjd(ECT_SCALE_TAI, mjd, psOfDay, epoch);
    case ECT_SCALE_TT:
        psOfDay = ectJulianDayFractionToPs(dayFraction, ECT_PS_PER_DAY);
        return ectTtToTai(mjd, psOfDay, epoch);
    case ECT_SCALE_UTC:
        status = ectLeapGetDeltaAtomicTime(mjd, &dat, &lod);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        psOfDay = ectJulianDayFractionToPs(dayFraction, (uint64_t)lod * ECT_PS_PER_SECOND);
        return ectUtcToTai(mjd, psOfDay, dat, lod, epoch);
#ifdef ECT_ENABLE_FEATURE_GNSS
    case ECT_SCALE_GPST:
    case ECT_SCALE_GST:
    case ECT_SCALE_BDT:
        psOfDay = ectJulianDayFractionToPs(dayFraction, ECT_PS_PER_DAY);
        return ectGnssToTai(mjd, psOfDay, scale, epoch);
    case ECT_SCALE_GLOT:
        status = ectLeapGetDeltaAtomicTime(mjd - 1, &dat, &lod);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        psOfDay = ectJulianDayFractionToPs(dayFraction, (uint64_t)lod * ECT_PS_PER_SECOND);
        return ectGlotToTai(mjd, psOfDay, dat, lod, epoch);
#endif
    default:
        return ECT_STATUS_UNSUPPORTED_SCALE;
    }
}

ect_status_t
ectEpochToJulianDate(const ect_epoch_t* epoch, const ect_time_scale_t scale, ect_julian_date_t* jd)
{
    uint32_t lod;
    int32_t mjd;
    uint64_t psOfDay;
    ect_status_t status;

    if (jd == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectEpochValidate(epoch);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    switch (scale) {
    case ECT_SCALE_TAI:
        return ectJulianSet(epoch->mjd, epoch->psOfDay, ECT_PS_PER_DAY, jd);
    case ECT_SCALE_TT:
        status = ectTaiToTt(epoch, &mjd, &psOfDay);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        return ectJulianSet(mjd, psOfDay, ECT_PS_PER_DAY, jd);
    case ECT_SCALE_UTC:
        status = ectTaiToUtc(epoch, &mjd, &psOfDay, 0, &lod);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        return ectJulianSet(mjd, psOfDay, (uint64_t)lod * ECT_PS_PER_SECOND, jd);
#ifdef ECT_ENABLE_FEATURE_GNSS
    case ECT_SCALE_GPST:
    case ECT_SCALE_GST:
    case ECT_SCALE_BDT:
        status = ectTaiToGnss(epoch, scale, &mjd, &psOfDay);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        return ectJulianSet(mjd, psOfDay, ECT_PS_PER_DAY, jd);
    case ECT_SCALE_GLOT:
        status = ectTaiToGlot(epoch, &mjd, &psOfDay, 0, &lod);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        return ectJulianSet(mjd, psOfDay, (uint64_t)lod * ECT_PS_PER_SECOND, jd);
#endif
    default:
        return ECT_STATUS_UNSUPPORTED_SCALE;
    }
}

#ifdef __cplusplus
}
#endif

#else
/* ISO C requires a non-empty translation unit. */
typedef int ect_julian_feature_disabled_t;
#endif
