/**
 * @file calendar.c
 * @brief Implementation of Proleptic Gregorian calendar conversions.
 *
 * @details Conversions are based on the integer civil-date algorithms by Howard Hinnant, modified
 * to support a reduced year range, enabling algorithm optimizations to avoid 64-bits arithmetics.
 *
 * @author Ernesto M. López (ernesto.lopez@ing.unlp.edu.ar)
 * @date 2026-12-10
 * @ingroup ectime_calendar
 */

#ifdef __cplusplus
extern "C" {
#endif

/* =======================================================================
 * [INCLUDES]
 * =======================================================================
 */

#include "ectime/ectimeconfig.h"  // IWYU pragma: keep Feature flag detection for linter

#ifdef ECT_ENABLE_FEATURE_CALENDAR

#include "ectime/ectime.h"

#include "ectimeinternal.h"


/* =======================================================================
 * [MACROS]
 * =======================================================================
 */

/** MJD of the Unix epoch, 1970-01-01. */
#define ECT_MJD_UNIX_EPOCH 40587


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
 * @brief Convert a proleptic Gregorian date to days since 1970-01-01.
 *
 * Based on the integer civil-date algorithm by Howard Hinnant. The reduced year range supported
 * keeps all intermediates in int32_t and makes shiftedYear non-negative.
 */
static int32_t ectDaysFromCivil(const int32_t year, const int32_t month, const int32_t day)
{
    int32_t dayOfYear;

    const int32_t shiftedYear = (month <= 2) ? year - 1 : year;
    const int32_t era         = shiftedYear / 400;
    const int32_t yearOfEra   = shiftedYear - era * 400;

    if (month > 2) {
        dayOfYear = (153 * (month - 3) + 2) / 5 + day - 1;
    } else {
        dayOfYear = (153 * (month + 9) + 2) / 5 + day - 1;
    }

    const int32_t dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;

    return era * 146097 + dayOfEra - 719468;
}

/**
 * @brief Convert days since 1970-01-01 to a proleptic Gregorian date.
 *
 * days must fall within the supported calendar range. Hinnant's shifted count is then non-negative,
 * so all intermediates fit in int32_t and the negative era branch is unnecessary.
 */
static void ectCivilFromDays(const int32_t days, int32_t* year, int32_t* month, int32_t* day)
{
    const int32_t shiftedDays = days + 719468;
    const int32_t era         = shiftedDays / 146097;

    const int32_t dayOfEra  = shiftedDays - era * 146097;
    const int32_t yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524 - dayOfEra / 146096)
            / 365;
    const int32_t baseYear    = yearOfEra + era * 400;
    const int32_t dayOfYear   = dayOfEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100);
    const int32_t monthIndex  = (5 * dayOfYear + 2) / 153;
    const int32_t dayOfMonth  = dayOfYear - (153 * monthIndex + 2) / 5 + 1;
    const int32_t monthOfYear = monthIndex + ((monthIndex < 10) ? 3 : -9);
    const int32_t civilYear   = baseYear + ((monthOfYear <= 2) ? 1 : 0);

    *year  = civilYear;
    *month = monthOfYear;
    *day   = dayOfMonth;
}

ect_status_t ectCalendarValidate(const ect_calendar_t* calendar)
{
    if (calendar == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    if (calendar->year < ECT_MIN_CALENDAR_YEAR || calendar->year > ECT_MAX_CALENDAR_YEAR) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    if (calendar->month < 1 || calendar->month > 12) {
        return ECT_STATUS_INVALID_CALENDAR;
    }

    const uint32_t daysInMonth = ectDaysInMonth(calendar->year, (uint32_t)calendar->month);

    if (calendar->day < 1 || (uint32_t)calendar->day > daysInMonth) {
        return ECT_STATUS_INVALID_CALENDAR;
    }

    if (calendar->hour > 23 || calendar->minute > 59 || calendar->second > 60) {
        return ECT_STATUS_INVALID_CALENDAR;
    }

    if (calendar->psOfSecond >= ECT_PS_PER_SECOND) {
        return ECT_STATUS_INVALID_CALENDAR;
    }

    return ECT_STATUS_OK;
}

static void
ectCalendarToMjdUnchecked(const ect_calendar_t* calendar, int32_t* mjd, uint64_t* psOfDay)
{
    uint64_t secondsOfDay;

    const int32_t daysSinceUnixEpoch
            = ectDaysFromCivil(calendar->year, calendar->month, calendar->day);

    secondsOfDay = (uint64_t)calendar->hour * 3600ULL;
    secondsOfDay += (uint64_t)calendar->minute * 60ULL;
    secondsOfDay += (uint64_t)calendar->second;

    *mjd     = daysSinceUnixEpoch + ECT_MJD_UNIX_EPOCH;
    *psOfDay = secondsOfDay * ECT_PS_PER_SECOND + calendar->psOfSecond;
}

ect_status_t ectCalendarToMjd(const ect_calendar_t* calendar, int32_t* mjd, uint64_t* psOfDay)
{
    if (calendar->second > 59) {
        return ECT_STATUS_INVALID_CALENDAR;
    }

    ectCalendarToMjdUnchecked(calendar, mjd, psOfDay);

    return ECT_STATUS_OK;
}

ect_status_t ectCalendarFromMjd(const int32_t mjd, const uint64_t psOfDay, ect_calendar_t* calendar)
{
    int32_t year;
    int32_t month;
    int32_t day;

    if (mjd < ECT_MIN_CALENDAR_MJD || mjd > ECT_MAX_CALENDAR_MJD) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    ectCivilFromDays(mjd - ECT_MJD_UNIX_EPOCH, &year, &month, &day);

    const uint32_t secondsOfDay = psOfDay / ECT_PS_PER_SECOND;
    const uint64_t psOfSecond   = psOfDay % ECT_PS_PER_SECOND;

    calendar->year       = year;
    calendar->month      = (uint8_t)month;
    calendar->day        = (uint8_t)day;
    calendar->hour       = (uint8_t)(secondsOfDay / 3600);
    calendar->minute     = (uint8_t)((secondsOfDay / 60) % 60);
    calendar->second     = (uint8_t)(secondsOfDay % 60);
    calendar->psOfSecond = psOfSecond;

    return ECT_STATUS_OK;
}

static ect_status_t ectCalendarToUtcMjd(
        const ect_calendar_t* calendar,
        int32_t* utcMjd,
        uint64_t* utcPsOfDay,
        uint32_t* dat,
        uint32_t* lod)
{
    ect_status_t status;
    int32_t day;
    uint64_t psOfDay;

    if (calendar->second == 60) {
        if (calendar->hour != 23 || calendar->minute != 59) {
            return ECT_STATUS_INVALID_CALENDAR;
        }

        ect_calendar_t dateOnly = *calendar;
        dateOnly.second         = 0;

        /* Safety: the calendar was validated before this private function was called, and dateOnly
         * has second = 0, so we don't need to check for failures here. */
        ectCalendarToMjdUnchecked(&dateOnly, &day, &psOfDay);

        /* Safety: a failed leap lookup sets *lod to ECT_SECONDS_PER_DAY, so the day-length test
         * below also rejects the failure path without inspecting the unset dat value. */
        (void)ectLeapGetDeltaAtomicTime(day, dat, lod);
        if (*lod <= ECT_SECONDS_PER_DAY) {
            return ECT_STATUS_INVALID_CALENDAR;
        }

        *utcMjd     = day;
        *utcPsOfDay = ECT_PS_PER_DAY + calendar->psOfSecond;

        return ECT_STATUS_OK;
    }

    /* Safety: the calendar was validated before this private function was called, so we don't need
     * to check for failures here. */
    ectCalendarToMjdUnchecked(calendar, &day, &psOfDay);

    status = ectLeapGetDeltaAtomicTime(day, dat, lod);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    if (calendar->hour == 23 && calendar->minute == 59 && calendar->second == 59
        && *lod < ECT_SECONDS_PER_DAY) {
        return ECT_STATUS_INVALID_CALENDAR;
    }

    *utcMjd     = day;
    *utcPsOfDay = psOfDay;

    return ECT_STATUS_OK;
}

static ect_status_t
ectCalendarFromUtcMjd(const int32_t utcMjd, const uint64_t utcPsOfDay, ect_calendar_t* calendar)
{
    ect_status_t status;

    if (utcPsOfDay < ECT_PS_PER_DAY) {
        return ectCalendarFromMjd(utcMjd, utcPsOfDay, calendar);
    }

    status = ectCalendarFromMjd(utcMjd, 0, calendar);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    calendar->hour   = 23;
    calendar->minute = 59;
    calendar->second = 60;

    /* Safety: this private function is only called with utcPsOfDay as output from ectTaiToUtc(),
     * which keeps it strictly below one second, so no range check is needed. */
    calendar->psOfSecond = utcPsOfDay - ECT_PS_PER_DAY;

    return ECT_STATUS_OK;
}

#ifdef ECT_ENABLE_FEATURE_GNSS
static ect_status_t ectCalendarToGlotMjd(
        const ect_calendar_t* calendar,
        int32_t* glotMjd,
        uint64_t* glotPsOfDay,
        uint32_t* dat,
        uint32_t* lod)
{
    ect_calendar_t dateOnly;
    int32_t mjd;
    uint64_t psOfDay;
    ect_status_t status;

    if (calendar->second == 60) {
        if (calendar->hour != 2 || calendar->minute != 59) {
            return ECT_STATUS_INVALID_CALENDAR;
        }

        dateOnly        = *calendar;
        dateOnly.second = 0;

        /* Safety: the calendar was validated before this private function was called, and dateOnly
         * has second = 0, so we don't need to check for failures here. */
        ectCalendarToMjdUnchecked(&dateOnly, &mjd, &psOfDay);
        if (mjd < ECT_GLOT_MJD0) {
            return ECT_STATUS_OUT_OF_RANGE;
        }

        /* Safety: a failed leap lookup sets *lod to ECT_SECONDS_PER_DAY, so the day-length test
         * below also rejects the failure path without inspecting the unset dat value. */
        (void)ectLeapGetDeltaAtomicTime(mjd - 1, dat, lod);
        if (*lod <= ECT_SECONDS_PER_DAY) {
            return ECT_STATUS_INVALID_CALENDAR;
        }

        *glotMjd     = mjd;
        *glotPsOfDay = ECT_GLOT_POSITIVE_LEAP_PS + calendar->psOfSecond;

        return ECT_STATUS_OK;
    }

    /* Safety: the calendar was validated before this private function was called, so we don't need
     * to check for failures here. */
    ectCalendarToMjdUnchecked(calendar, &mjd, &psOfDay);
    if (mjd < ECT_GLOT_MJD0) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    status = ectLeapGetDeltaAtomicTime(mjd - 1, dat, lod);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    if (*lod > ECT_SECONDS_PER_DAY) {
        if (psOfDay >= ECT_GLOT_POSITIVE_LEAP_PS) {
            psOfDay += ECT_PS_PER_SECOND;
        }
    } else if (*lod < ECT_SECONDS_PER_DAY) {
        if (psOfDay >= ECT_GLOT_NEGATIVE_LEAP_PS && psOfDay < ECT_GLOT_POSITIVE_LEAP_PS) {
            return ECT_STATUS_INVALID_CALENDAR;
        }
        if (psOfDay >= ECT_GLOT_POSITIVE_LEAP_PS) {
            psOfDay -= ECT_PS_PER_SECOND;
        }
    }

    *glotMjd     = mjd;
    *glotPsOfDay = psOfDay;

    return ECT_STATUS_OK;
}

static ect_status_t ectCalendarFromGlotMjd(
        const int32_t glotMjd,
        const uint64_t glotPsOfDay,
        const uint32_t lod,
        ect_calendar_t* calendar)
{
    uint64_t civilPs;
    ect_status_t status;

    /* Safety: this private function is only called with output from ectTaiToGlot(), which already
     * guarantees glotMjd >= ECT_GLOT_MJD0 and glotPsOfDay < lod * ECT_PS_PER_SECOND. */

    if (lod > ECT_SECONDS_PER_DAY) {
        if (glotPsOfDay >= ECT_GLOT_POSITIVE_LEAP_PS
            && glotPsOfDay < ECT_GLOT_POSITIVE_LEAP_PS + ECT_PS_PER_SECOND) {
            status = ectCalendarFromMjd(glotMjd, 0, calendar);
            if (status != ECT_STATUS_OK) {
                return status;
            }
            calendar->hour       = 2;
            calendar->minute     = 59;
            calendar->second     = 60;
            calendar->psOfSecond = glotPsOfDay - ECT_GLOT_POSITIVE_LEAP_PS;
            return ECT_STATUS_OK;
        }
        if (glotPsOfDay >= ECT_GLOT_POSITIVE_LEAP_PS + ECT_PS_PER_SECOND) {
            civilPs = glotPsOfDay - ECT_PS_PER_SECOND;
        } else {
            civilPs = glotPsOfDay;
        }
    } else if (lod < ECT_SECONDS_PER_DAY) {
        /*
         * A negative leap omits 02:59:59 GLOT, so from 03:00:00 onward the
         * civil time is one second ahead of the elapsed GLOT time.
         */
        if (glotPsOfDay >= ECT_GLOT_NEGATIVE_LEAP_PS) {
            civilPs = glotPsOfDay + ECT_PS_PER_SECOND;
        } else {
            civilPs = glotPsOfDay;
        }
    } else {
        civilPs = glotPsOfDay;
    }

    return ectCalendarFromMjd(glotMjd, civilPs, calendar);
}
#endif


/* =======================================================================
 * [PUBLIC INTERFACE FUNCTIONS DEFINITION]
 * =======================================================================
 */

ect_status_t
ectEpochToCalendar(const ect_epoch_t* epoch, const ect_time_scale_t scale, ect_calendar_t* calendar)
{
    int32_t mjd;
    uint64_t psOfDay;
#ifdef ECT_ENABLE_FEATURE_GNSS
    uint32_t lod;
#endif
    ect_status_t status;

    if (calendar == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectEpochValidate(epoch);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    switch (scale) {
    case ECT_SCALE_TAI:
        return ectCalendarFromMjd(epoch->mjd, epoch->psOfDay, calendar);
    case ECT_SCALE_TT:
        status = ectTaiToTt(epoch, &mjd, &psOfDay);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        return ectCalendarFromMjd(mjd, psOfDay, calendar);
    case ECT_SCALE_UTC:
        status = ectTaiToUtc(epoch, &mjd, &psOfDay, NULL, NULL);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        return ectCalendarFromUtcMjd(mjd, psOfDay, calendar);
#ifdef ECT_ENABLE_FEATURE_GNSS
    case ECT_SCALE_GPST:
    case ECT_SCALE_GST:
    case ECT_SCALE_BDT:
        status = ectTaiToGnss(epoch, scale, &mjd, &psOfDay);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        return ectCalendarFromMjd(mjd, psOfDay, calendar);
    case ECT_SCALE_GLOT:
        status = ectTaiToGlot(epoch, &mjd, &psOfDay, NULL, &lod);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        return ectCalendarFromGlotMjd(mjd, psOfDay, lod, calendar);
#endif
    default:
        return ECT_STATUS_UNSUPPORTED_SCALE;
    }
}

ect_status_t ectEpochFromCalendar(
        const ect_calendar_t* calendar,
        const ect_time_scale_t scale,
        ect_epoch_t* epoch)
{
    uint32_t dat;
    uint32_t lod;
    int32_t mjd;
    uint64_t psOfDay;
    ect_status_t status;

    if (epoch == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    status = ectCalendarValidate(calendar);
    if (status != ECT_STATUS_OK) {
        return status;
    }

    switch (scale) {
    case ECT_SCALE_TAI:
        status = ectCalendarToMjd(calendar, &mjd, &psOfDay);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        return ectEpochFromMjd(ECT_SCALE_TAI, mjd, psOfDay, epoch);
    case ECT_SCALE_TT:
        status = ectCalendarToMjd(calendar, &mjd, &psOfDay);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        return ectTtToTai(mjd, psOfDay, epoch);
    case ECT_SCALE_UTC:
        status = ectCalendarToUtcMjd(calendar, &mjd, &psOfDay, &dat, &lod);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        return ectUtcToTai(mjd, psOfDay, dat, lod, epoch);
#ifdef ECT_ENABLE_FEATURE_GNSS
    case ECT_SCALE_GPST:
    case ECT_SCALE_GST:
    case ECT_SCALE_BDT:
        status = ectCalendarToMjd(calendar, &mjd, &psOfDay);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        return ectGnssToTai(mjd, psOfDay, scale, epoch);
    case ECT_SCALE_GLOT:
        status = ectCalendarToGlotMjd(calendar, &mjd, &psOfDay, &dat, &lod);
        if (status != ECT_STATUS_OK) {
            return status;
        }
        return ectGlotToTai(mjd, psOfDay, dat, lod, epoch);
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
typedef int ect_calendar_feature_disabled_t;
#endif
