/**
 * \file ectime.c
 *
 * \brief Implementation of general ancillary interfaces.
 */

#ifdef __cplusplus
extern "C" {
#endif

/* =======================================================================
 * [INCLUDES]
 * =======================================================================
 */

#include "ectime/ectime.h"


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


/* =======================================================================
 * [PUBLIC INTERFACE FUNCTIONS DEFINITION]
 * =======================================================================
 */

int ectIsLeapSecondsScale(const ect_time_scale_t scale)
{
    switch (scale) {
    case ECT_SCALE_UTC:
    case ECT_SCALE_GLOT:
        return 1;
    case ECT_SCALE_TAI:
    case ECT_SCALE_TT:
    case ECT_SCALE_GPST:
    case ECT_SCALE_GST:
    case ECT_SCALE_BDT:
    case ECT_SCALE_UT1:
    default:
        return 0;
    }
}

int ectIsLeapYear(const int32_t year)
{
    /* Drepper-Neri-Schneider implementation of the Gregorian leap year rule. */
    return (year & ((year % 100 == 0) ? 15 : 3)) == 0;
}

uint32_t ectDaysInMonth(const int32_t year, const uint32_t month)
{
    static const unsigned char nominalDaysInMonth[] = { 31, 28, 31, 30, 31, 30,
                                                        31, 31, 30, 31, 30, 31 };

    if (month < 1 || month > 12) {
        return 0;
    }

    return nominalDaysInMonth[month - 1] + ((month == 2) && ectIsLeapYear(year));
}

#ifdef __cplusplus
}
#endif
