/**
 * @file duration.c
 * @brief Implementation of duration data type constructors and arithmetic.
 *
 * @author Ernesto M. López (ernesto.lopez@ing.unlp.edu.ar)
 * @date 2026-11-20
 * @ingroup ectime_duration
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
 * @brief Floor division for a positive divisor.
 */
static inline int64_t floorDiv(const int64_t value, const int64_t divisor)
{
    int64_t quotient  = value / divisor;
    int64_t remainder = value % divisor;

    if (remainder < 0) {
        quotient--;
    }

    return quotient;
}

/**
 * @brief Floor modulo for a positive divisor.
 */
static inline int64_t floorMod(const int64_t value, const int64_t divisor)
{
    int64_t remainder = value % divisor;

    if (remainder < 0) {
        remainder += divisor;
    }

    return remainder;
}

ect_status_t ectDurationValidate(const ect_duration_t* duration)
{
    if (duration == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    if (duration->psOfDay >= ECT_PS_PER_DAY) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    return ECT_STATUS_OK;
}

ect_status_t
ectDurationAddUnchecked(const ect_duration_t* a, const ect_duration_t* b, ect_duration_t* result)
{
    int64_t days     = (int64_t)a->days + (int64_t)b->days;
    uint64_t psOfDay = a->psOfDay + b->psOfDay;

    if (psOfDay >= ECT_PS_PER_DAY) {
        psOfDay -= ECT_PS_PER_DAY;
        days++;
    }

    if (days < (int64_t)INT32_MIN || days > (int64_t)INT32_MAX) {
        return ECT_STATUS_OVERFLOW;
    }

    result->days    = (int32_t)days;
    result->psOfDay = psOfDay;

    return ECT_STATUS_OK;
}

ect_status_t
ectDurationSubUnchecked(const ect_duration_t* a, const ect_duration_t* b, ect_duration_t* result)
{
    int64_t days    = (int64_t)a->days - (int64_t)b->days;
    int64_t psOfDay = (int64_t)a->psOfDay - (int64_t)b->psOfDay;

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

int ectDurationCompUnchecked(const ect_duration_t* a, const ect_duration_t* b)
{
    if (a->days < b->days) {
        return -1;
    } else if (a->days > b->days) {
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

ect_duration_t ectDurationFromPs(const int64_t ps)
{
    int64_t dayCarry = ps / (int64_t)ECT_PS_PER_DAY;
    int64_t psOfDay  = ps % (int64_t)ECT_PS_PER_DAY;

    if (psOfDay < 0) {
        dayCarry--;
        psOfDay += (int64_t)ECT_PS_PER_DAY;
    }

    const ect_duration_t result = { .days = (int32_t)dayCarry, .psOfDay = (uint64_t)psOfDay };

    return result;
}

ect_status_t
ectDurationFromParts(const int32_t days, const int64_t psOfDay, ect_duration_t* duration)
{
    if (duration == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    const int64_t dayCarry       = floorDiv(psOfDay, (int64_t)ECT_PS_PER_DAY);
    const int64_t normalizedDays = (int64_t)days + dayCarry;

    if (normalizedDays < (int64_t)INT32_MIN || normalizedDays > (int64_t)INT32_MAX) {
        return ECT_STATUS_OVERFLOW;
    }

    const uint64_t normalizedPs = (uint64_t)floorMod(psOfDay, (int64_t)ECT_PS_PER_DAY);

    duration->days    = (int32_t)normalizedDays;
    duration->psOfDay = normalizedPs;

    return ECT_STATUS_OK;
}

ect_status_t ectDurationToParts(const ect_duration_t* duration, int32_t* days, uint64_t* psOfDay)
{
    if (days == NULL || psOfDay == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    ect_status_t status = ectDurationValidate(duration);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    *days    = duration->days;
    *psOfDay = duration->psOfDay;

    return ECT_STATUS_OK;
}

ect_status_t ectDurationToSeconds(const ect_duration_t* duration, double* seconds)
{
    ect_status_t status;

    if (seconds == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectDurationValidate(duration);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    /*
     * Split the picosecond field before converting it. psOfDay can exceed 2^53 and would lose its
     * low bits if it were converted as a single value, which matters for durations just below a day
     * boundary. The final sum is still a double and is rounded to its mantissa.
     */
    const uint64_t wholeSeconds = duration->psOfDay / ECT_PS_PER_SECOND;
    const uint64_t subSecondPs  = duration->psOfDay % ECT_PS_PER_SECOND;

    *seconds = (double)duration->days * ECT_SECONDS_PER_DAY + (double)wholeSeconds
            + (double)subSecondPs / ECT_PS_PER_SECOND;

    return ECT_STATUS_OK;
}

ect_status_t ectDurationNormalize(ect_duration_t* duration)
{
    if (duration == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    if (duration->psOfDay < ECT_PS_PER_DAY) {
        return ECT_STATUS_OK;
    }

    const uint64_t dayCarry      = duration->psOfDay / ECT_PS_PER_DAY;
    const int64_t normalizedDays = (int64_t)duration->days + (int64_t)dayCarry;

    if (normalizedDays < (int64_t)INT32_MIN || normalizedDays > (int64_t)INT32_MAX) {
        return ECT_STATUS_OVERFLOW;
    }

    duration->days = (int32_t)normalizedDays;
    duration->psOfDay %= ECT_PS_PER_DAY;

    return ECT_STATUS_OK;
}

ect_status_t
ectDurationAdd(const ect_duration_t* a, const ect_duration_t* b, ect_duration_t* result)
{
    ect_status_t status;

    if (result == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectDurationValidate(a);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    status = ectDurationValidate(b);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    return ectDurationAddUnchecked(a, b, result);
}

ect_status_t
ectDurationSub(const ect_duration_t* a, const ect_duration_t* b, ect_duration_t* result)
{
    ect_status_t status;

    if (result == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectDurationValidate(a);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    status = ectDurationValidate(b);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    return ectDurationSubUnchecked(a, b, result);
}

ect_status_t ectDurationNeg(const ect_duration_t* duration, ect_duration_t* result)
{
    int32_t days;
    uint64_t psOfDay;
    ect_status_t status;

    if (result == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectDurationValidate(duration);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    if (duration->psOfDay == 0) {
        if (duration->days == INT32_MIN) {
            return ECT_STATUS_OVERFLOW;
        }
        days    = -duration->days;
        psOfDay = 0;
    } else {
        /* Negating a fractional day borrows one day; -1 - days never overflows. */
        days    = -1 - duration->days;
        psOfDay = ECT_PS_PER_DAY - duration->psOfDay;
    }

    result->days    = days;
    result->psOfDay = psOfDay;

    return ECT_STATUS_OK;
}

ect_status_t ectDurationComp(const ect_duration_t* a, const ect_duration_t* b, int* result)
{
    ect_status_t status;

    if (result == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectDurationValidate(a);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    status = ectDurationValidate(b);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    *result = ectDurationCompUnchecked(a, b);

    return ECT_STATUS_OK;
}

#ifdef __cplusplus
}
#endif
