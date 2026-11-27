/**
 * @file gnss.c
 * @brief Implementation of GNSS time scales conversions.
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

/** TAI MJD of GPST week zero, 1980-01-06. */
#define ECT_GPST_ORIGIN_MJD 44244

/** TAI MJD of GST week zero, 1999-08-22. */
#define ECT_GST_ORIGIN_MJD 51412

/** TAI MJD of BDT week zero, 2006-01-01. */
#define ECT_BDT_ORIGIN_MJD 53736

/** TAI MJD of GLOT day zero, 1995-12-31. */
#define ECT_GLOT_ORIGIN_MJD 50082

/** GLOT MJD of GLOT day zero, 1996-01-01. */
#define ECT_GLOT_MJD0 50083

/** TAI time of day at GPST week zero. GPST = TAI - 19 s. */
#define ECT_GPST_ORIGIN_PS (19ULL * ECT_PS_PER_SECOND)

/** TAI time of day at GST week zero. GST = TAI - 19 s. */
#define ECT_GST_ORIGIN_PS (19ULL * ECT_PS_PER_SECOND)

/** TAI time of day at BDT week zero. BDT = TAI - 33 s. */
#define ECT_BDT_ORIGIN_PS (33ULL * ECT_PS_PER_SECOND)

/** TAI time of day at GLOT day zero, 21:00:29 TAI. */
#define ECT_GLOT_ORIGIN_PS (75629ULL * ECT_PS_PER_SECOND)

/** GPS week rollover modulus. */
#define ECT_GPST_WEEK_MODULUS 1024

/** Galileo week rollover modulus. */
#define ECT_GST_WEEK_MODULUS 4096

/** BeiDou week rollover modulus. */
#define ECT_BDT_WEEK_MODULUS 8192

/** Number of days in one GLONASS four-year cycle. */
#define ECT_GLOT_DAYS_PER_CYCLE 1461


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
 * @brief Return the TAI instant of the origin of a GNSS time scale.
 *
 * The origin is week zero for GPST, GST and BDT. For GLOT it is day zero, 1996-01-01 00:00:00 GLOT,
 * which is 1995-12-31 21:00:00 UTC and 1995-12-31 21:00:29 TAI.
 *
 * GLOT days have variable length because of leap seconds, so this origin is not a fixed-duration
 * base for GLOT epoch arithmetic. Use ectGlotToTai() and ectTaiToGlot() for GLOT conversions.
 */
static ect_status_t ectGnssTimeOriginEpoch(const ect_time_scale_t scale, ect_epoch_t* origin)
{
    switch (scale) {
    case ECT_SCALE_GPST:
        origin->mjd     = ECT_GPST_ORIGIN_MJD;
        origin->psOfDay = ECT_GPST_ORIGIN_PS;
        return ECT_STATUS_OK;
    case ECT_SCALE_GST:
        origin->mjd     = ECT_GST_ORIGIN_MJD;
        origin->psOfDay = ECT_GST_ORIGIN_PS;
        return ECT_STATUS_OK;
    case ECT_SCALE_BDT:
        origin->mjd     = ECT_BDT_ORIGIN_MJD;
        origin->psOfDay = ECT_BDT_ORIGIN_PS;
        return ECT_STATUS_OK;
    case ECT_SCALE_GLOT:
        origin->mjd     = ECT_GLOT_ORIGIN_MJD;
        origin->psOfDay = ECT_GLOT_ORIGIN_PS;
        return ECT_STATUS_OK;
    default:
        return ECT_STATUS_UNSUPPORTED_SCALE;
    }
}

/**
 * @brief Convert a full GLONASS day since 1996-01-01 to GLOT MJD.
 */
static ect_status_t ectGlotDayToMjd(const uint32_t glotDay, int32_t* glotMjd)
{
    if (glotDay > (uint32_t)(INT32_MAX - ECT_GLOT_MJD0)) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    *glotMjd = ECT_GLOT_MJD0 + (int32_t)glotDay;
    return ECT_STATUS_OK;
}

/**
 * @brief Convert GLOT MJD to a full GLONASS day since 1996-01-01.
 */
static ect_status_t ectGlotMjdToDay(const int32_t glotMjd, uint32_t* glotDay)
{
    if (glotMjd < ECT_GLOT_MJD0) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    *glotDay = (uint32_t)(glotMjd - ECT_GLOT_MJD0);
    return ECT_STATUS_OK;
}

/**
 * @brief Resolve a modulo week number to a full week.
 */
static ect_status_t ectGnssResolveWeek(
        const uint32_t encodedEpoch,
        const uint32_t rollovers,
        const uint32_t modulus,
        uint32_t* fullEpoch)
{
    if (encodedEpoch >= modulus) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    const int64_t resolved = (int64_t)encodedEpoch + (int64_t)rollovers * (int64_t)modulus;
    if (resolved > (int64_t)INT32_MAX) {
        return ECT_STATUS_OVERFLOW;
    }

    *fullEpoch = (uint32_t)resolved;

    return ECT_STATUS_OK;
}

/**
 * @brief Resolve GLONASS N4/NA to a full day since 1996-01-01.
 */
static ect_status_t ectGnssResolveGlot(const uint32_t na, const uint32_t n4, uint32_t* fullEpoch)
{
    if (na < 1 || na > ECT_GLOT_DAYS_PER_CYCLE) {
        return ECT_STATUS_OUT_OF_RANGE;
    }
    if (n4 < 1) {
        return ECT_STATUS_INVALID_ARGUMENT;
    }

    const int64_t resolved = (int64_t)(n4 - 1) * ECT_GLOT_DAYS_PER_CYCLE + (int64_t)(na - 1);
    if (resolved > (int64_t)INT32_MAX) {
        return ECT_STATUS_OVERFLOW;
    }

    *fullEpoch = (uint32_t)resolved;

    return ECT_STATUS_OK;
}

/**
 * @brief Resolve an encoded GNSS epoch to the nearest full epoch.
 *
 * The result is the full week or GLOT day congruent with encodedEpoch that is closest to
 * referenceEpoch. Exact half-modulus ties select the later full epoch. The reference residue uses a
 * constant modulus for each scale, so the compiler can turn the division into a mask or a constant
 * multiply.
 */
static ect_status_t ectGnssResolveEpochToNearest(
        const ect_time_scale_t scale,
        const uint32_t encodedEpoch,
        const uint32_t referenceEpoch,
        uint32_t* fullEpoch)
{
    uint32_t modulus;
    uint32_t base;
    uint32_t referenceResidue;

    switch (scale) {
    case ECT_SCALE_GPST:
        modulus          = ECT_GPST_WEEK_MODULUS;
        base             = encodedEpoch;
        referenceResidue = referenceEpoch & (ECT_GPST_WEEK_MODULUS - 1U);
        break;
    case ECT_SCALE_GST:
        modulus          = ECT_GST_WEEK_MODULUS;
        base             = encodedEpoch;
        referenceResidue = referenceEpoch & (ECT_GST_WEEK_MODULUS - 1U);
        break;
    case ECT_SCALE_BDT:
        modulus          = ECT_BDT_WEEK_MODULUS;
        base             = encodedEpoch;
        referenceResidue = referenceEpoch & (ECT_BDT_WEEK_MODULUS - 1U);
        break;
    case ECT_SCALE_GLOT:
        if (encodedEpoch < 1 || encodedEpoch > ECT_GLOT_DAYS_PER_CYCLE) {
            return ECT_STATUS_OUT_OF_RANGE;
        }
        modulus          = ECT_GLOT_DAYS_PER_CYCLE;
        base             = encodedEpoch - 1;
        referenceResidue = referenceEpoch % (uint32_t)ECT_GLOT_DAYS_PER_CYCLE;
        break;
    default:
        return ECT_STATUS_UNSUPPORTED_SCALE;
    }

    if (base >= modulus) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    int32_t delta = (int32_t)base - (int32_t)referenceResidue;
    if (2 * delta > (int32_t)modulus) {
        delta -= (int32_t)modulus;
    } else if (2 * delta <= -(int32_t)modulus) {
        delta += (int32_t)modulus;
    }

    const int64_t resolvedEpoch = (int64_t)referenceEpoch + (int64_t)delta;

    if (resolvedEpoch < 0) {
        return ECT_STATUS_OUT_OF_RANGE;
    }
    if (resolvedEpoch > (int64_t)INT32_MAX) {
        return ECT_STATUS_OVERFLOW;
    }

    *fullEpoch = (uint32_t)resolvedEpoch;

    return ECT_STATUS_OK;
}

static uint32_t ectGnssResolveRollovers(
        const ect_epoch_t* reference,
        const ect_time_scale_t scale,
        const uint32_t modulus)
{
    ect_gnss_time_t gnss;
    ect_status_t status;

    /* If the conversion fails it means that the reference epoch is before the timescale origin, so
     * we clamp to the first era, so we set it according to the scale, as the GLOT N4 cycle count
     * start at 1. */
    uint32_t rollovers = scale == ECT_SCALE_GLOT ? 1 : 0;

    status = ectEpochToGnssTime(reference, scale, &gnss);
    if (status != ECT_STATUS_OK) {
        return rollovers;
    }

    rollovers += gnss.epoch / modulus;

    return rollovers;
}

ect_status_t ectGnssValidate(const ect_gnss_time_t* gnss)
{
    ect_epoch_t tai;
    int32_t glotMjd;
    uint32_t dat;
    uint32_t lod;
    ect_status_t status;

    if (gnss == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    switch (gnss->scale) {
    case ECT_SCALE_GPST:
    case ECT_SCALE_GST:
    case ECT_SCALE_BDT:
        if (gnss->psOfEpoch >= ECT_PS_PER_WEEK) {
            return ECT_STATUS_OUT_OF_RANGE;
        }
        return ECT_STATUS_OK;
    case ECT_SCALE_GLOT:
        status = ectGlotDayToMjd(gnss->epoch, &glotMjd);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        status = ectLeapGetDeltaAtomicTime(glotMjd - 1, &dat, &lod);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        return ectGlotToTai(glotMjd, gnss->psOfEpoch, dat, lod, &tai);
    default:
        return ECT_STATUS_UNSUPPORTED_SCALE;
    }
}

ect_status_t ectTaiToGnss(
        const ect_epoch_t* tai,
        const ect_time_scale_t scale,
        int32_t* gnssMjd,
        uint64_t* gnssPsOfDay)
{
    ect_duration_t offset;
    ect_epoch_t origin;
    ect_status_t status;

    if (ectIsLeapSecondsScale(scale)) {
        return ECT_STATUS_UNSUPPORTED_SCALE;
    }

    status = ectGnssTimeOriginEpoch(scale, &origin);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    status = ectEpochDiffUnchecked(tai, &origin, &offset);
    if (status != ECT_STATUS_OK) {
        return status;
    }
    if (offset.days < 0) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    if (offset.days > INT32_MAX - origin.mjd) {
        return ECT_STATUS_OVERFLOW;
    }

    *gnssMjd     = origin.mjd + offset.days;
    *gnssPsOfDay = offset.psOfDay;

    return ECT_STATUS_OK;
}

ect_status_t ectGnssToTai(
        const int32_t gnssMjd,
        const uint64_t gnssPsOfDay,
        const ect_time_scale_t scale,
        ect_epoch_t* tai)
{
    ect_duration_t offset;
    ect_epoch_t origin;
    ect_status_t status;

    status = ectGnssTimeOriginEpoch(scale, &origin);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    if (ectIsLeapSecondsScale(scale)) {
        return ECT_STATUS_UNSUPPORTED_SCALE;
    }

    if (gnssPsOfDay >= ECT_PS_PER_DAY) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    if (gnssMjd < origin.mjd) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    offset.days    = gnssMjd - origin.mjd;
    offset.psOfDay = gnssPsOfDay;

    return ectEpochAddUnchecked(&origin, &offset, tai);
}


/* =======================================================================
 * [PUBLIC INTERFACE FUNCTIONS DEFINITION]
 * =======================================================================
 */

ect_status_t ectEpochFromGnssTime(const ect_gnss_time_t* gnss, ect_epoch_t* epoch)
{
    ect_epoch_t origin;
    ect_status_t status;

    if (gnss == NULL || epoch == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    /* Treat GLOT separately, as it needs to perform leap seconds lookup, using the UTC day, which
     * is always one less than the GLOT day (due to the 3 hours offset). */
    if (gnss->scale == ECT_SCALE_GLOT) {
        int32_t glotMjd;
        uint32_t dat;
        uint32_t lod;

        status = ectGlotDayToMjd(gnss->epoch, &glotMjd);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        status = ectLeapGetDeltaAtomicTime(glotMjd - 1, &dat, &lod);
        if (status != ECT_STATUS_OK) {
            return status;
        }

        return ectGlotToTai(glotMjd, gnss->psOfEpoch, dat, lod, epoch);
    }

    status = ectGnssValidate(gnss);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    status = ectGnssTimeOriginEpoch(gnss->scale, &origin);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    const uint32_t weeks = gnss->epoch;
    const uint32_t days  = weeks * 7U;
    if (weeks > (uint32_t)INT32_MAX / 7U) {
        return ECT_STATUS_OVERFLOW;
    }

    ect_duration_t offset = ectDurationFromWeekFraction(gnss->psOfEpoch);

    if (days > (uint32_t)INT32_MAX - (uint32_t)offset.days) {
        return ECT_STATUS_OVERFLOW;
    }

    offset.days += (int32_t)days;

    return ectEpochAddUnchecked(&origin, &offset, epoch);
}

ect_status_t
ectEpochToGnssTime(const ect_epoch_t* epoch, ect_time_scale_t scale, ect_gnss_time_t* gnss)
{
    ect_duration_t offset;
    ect_epoch_t origin;
    ect_status_t status;

    if (epoch == NULL || gnss == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectEpochValidate(epoch);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    /* Treat GLOT separately, as it needs to perform leap seconds lookup. That lookup is inside the
     * conversion internal function itself. */
    if (scale == ECT_SCALE_GLOT) {
        uint32_t glotDay;
        int32_t glotMjd;
        uint64_t glotPsOfDay;

        status = ectTaiToGlot(epoch, &glotMjd, &glotPsOfDay, NULL, NULL);
        if (status != ECT_STATUS_OK) {
            return status;
        }

        status = ectGlotMjdToDay(glotMjd, &glotDay);
        if (status != ECT_STATUS_OK) {
            return status;
        }

        gnss->scale     = ECT_SCALE_GLOT;
        gnss->epoch     = glotDay;
        gnss->psOfEpoch = glotPsOfDay;

        return ECT_STATUS_OK;
    }

    status = ectGnssTimeOriginEpoch(scale, &origin);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    if (ectEpochCompUnchecked(epoch, &origin) < 0) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    status = ectEpochDiffUnchecked(epoch, &origin, &offset);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    gnss->scale     = scale;
    gnss->epoch     = (uint32_t)(offset.days / 7);
    gnss->psOfEpoch = (uint64_t)(uint32_t)(offset.days % 7) * ECT_PS_PER_DAY + offset.psOfDay;

    return ECT_STATUS_OK;
}

ect_status_t ectGnssTimeToGnssTime(
        const ect_gnss_time_t* source,
        ect_time_scale_t target,
        ect_gnss_time_t* result)
{
    ect_epoch_t epoch;
    ect_status_t status;

    if (source == NULL || result == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    if (source->scale == target) {
        status = ectGnssValidate(source);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        *result = *source;
        return ECT_STATUS_OK;
    }

    status = ectEpochFromGnssTime(source, &epoch);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    return ectEpochToGnssTime(&epoch, target, result);
}

ect_status_t ectGnssTimeFromEncodedWithRollovers(
        const ect_time_scale_t scale,
        const uint32_t encodedEpoch,
        const uint64_t psOfEpoch,
        const ect_gnss_rollover_t* rollover,
        ect_gnss_time_t* gnss)
{
    ect_gnss_time_t candidate;
    uint32_t fullEpoch;
    ect_status_t status;

    if (rollover == NULL || gnss == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    switch (scale) {
    case ECT_SCALE_GPST:
        status = ectGnssResolveWeek(
                encodedEpoch,
                rollover->gpst,
                ECT_GPST_WEEK_MODULUS,
                &fullEpoch);
        break;
    case ECT_SCALE_GST:
        status = ectGnssResolveWeek(encodedEpoch, rollover->gst, ECT_GST_WEEK_MODULUS, &fullEpoch);
        break;
    case ECT_SCALE_BDT:
        status = ectGnssResolveWeek(encodedEpoch, rollover->bdt, ECT_BDT_WEEK_MODULUS, &fullEpoch);
        break;
    case ECT_SCALE_GLOT:
        status = ectGnssResolveGlot(encodedEpoch, rollover->glot, &fullEpoch);
        break;
    default:
        return ECT_STATUS_UNSUPPORTED_SCALE;
    }
    if (status != ECT_STATUS_OK) {
        return status;
    }

    candidate.scale     = scale;
    candidate.epoch     = fullEpoch;
    candidate.psOfEpoch = psOfEpoch;

    status = ectGnssValidate(&candidate);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    *gnss = candidate;

    return ECT_STATUS_OK;
}

ect_status_t ectGnssTimeFromEncodedBounded(
        const ect_gnss_time_t* reference,
        const uint32_t encodedEpoch,
        const uint64_t psOfEpoch,
        ect_gnss_time_t* gnss)
{
    ect_gnss_time_t candidate;
    uint32_t fullEpoch;
    ect_status_t status;

    if (reference == NULL || gnss == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectGnssResolveEpochToNearest(
            reference->scale,
            encodedEpoch,
            reference->epoch,
            &fullEpoch);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    candidate.scale     = reference->scale;
    candidate.epoch     = fullEpoch;
    candidate.psOfEpoch = psOfEpoch;

    status = ectGnssValidate(&candidate);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    *gnss = candidate;

    return ECT_STATUS_OK;
}

ect_status_t ectGnssRolloversFromReference(
        const ect_epoch_t* reference,
        ect_gnss_rollover_t* rollovers)
{
    ect_status_t status;

    if (rollovers == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectEpochValidate(reference);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    rollovers->gpst = ectGnssResolveRollovers(reference, ECT_SCALE_GPST, ECT_GPST_WEEK_MODULUS);
    rollovers->gst  = ectGnssResolveRollovers(reference, ECT_SCALE_GST, ECT_GST_WEEK_MODULUS);
    rollovers->bdt  = ectGnssResolveRollovers(reference, ECT_SCALE_BDT, ECT_BDT_WEEK_MODULUS);
    rollovers->glot = ectGnssResolveRollovers(reference, ECT_SCALE_GLOT, ECT_GLOT_DAYS_PER_CYCLE);

    return ECT_STATUS_OK;
}

#ifdef __cplusplus
}
#endif
