/**
 * @file ectime.c
 *
 * @brief Implementation of general ancillary interfaces.
 * @ingroup ectime_api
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

#ifdef ECT_ENABLE_FEATURE_CALENDAR

int ectIsLeapYear(const int32_t year)
{
    /* Drepper-Neri-Schneider implementation of the Gregorian leap year rule. */
    return (year & ((year % 100 == 0) ? 15 : 3)) == 0;
}

uint8_t ectDaysInMonth(const int32_t year, const uint8_t month)
{
    static const uint8_t nominalDaysInMonth[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    if (month < 1 || month > 12) {
        return 0;
    }

    return nominalDaysInMonth[month - 1] + ((month == 2) && ectIsLeapYear(year));
}

uint16_t ectDayOfYear(const int32_t year, const uint8_t month, const uint8_t day)
{
    static const uint16_t firstDayOfMonth[] = { 1,   32,  60,  91,  121, 152,
                                                182, 213, 244, 274, 305, 335 };

    if (month < 1 || month > 12) {
        return 0;
    }
    if (day < 1 || day > ectDaysInMonth(year, month)) {
        return 0;
    }

    uint16_t dayOfYear = firstDayOfMonth[month - 1] + day - 1;

    if (month > 2 && ectIsLeapYear(year)) {
        dayOfYear++;
    }

    return dayOfYear;
}

#endif

#ifdef __cplusplus
}
#endif
