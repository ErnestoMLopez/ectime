/**
 * @file leap.c
 * @brief Implementation of leap seconds table lookup handling.
 *
 * @author Ernesto M. López (ernesto.lopez@ing.unlp.edu.ar)
 * @date 2026-11-20
 * @ingroup ectime_leap
 */

#ifdef __cplusplus
extern "C" {
#endif

/* =======================================================================
 * [INCLUDES]
 * =======================================================================
 */

#include <stddef.h>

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

/**
 * @brief A leap second table entry, containing a +-1s step of Delta Atomic Time
 */
typedef struct ect_leap_second {
    int32_t mjd;   ///< UTC MJD at which the new value takes effect (at 00:00:00.0 UTC)
    uint32_t dat;  ///< Delta Atomic Time (TAI - UTC) from that instant onward
} ect_leap_second_t;


/* =======================================================================
 * [FUNCTION  PROTOTYPES]
 * =======================================================================
 */


/* =======================================================================
 * [INTERNAL DATA DEFINITION]
 * =======================================================================
 */

/**
 * @brief Default leap second table, built from IERS published leap seconds, 1972-01-01 through
 * 2017-01-01.
 */
static const ect_leap_second_t gEctDefaultLeapSeconds[] = {
    { 41317, 10 }, { 41499, 11 }, { 41683, 12 }, { 42048, 13 }, { 42413, 14 }, { 42778, 15 },
    { 43144, 16 }, { 43509, 17 }, { 43874, 18 }, { 44239, 19 }, { 44786, 20 }, { 45151, 21 },
    { 45516, 22 }, { 46247, 23 }, { 47161, 24 }, { 47892, 25 }, { 48257, 26 }, { 48804, 27 },
    { 49169, 28 }, { 49534, 29 }, { 50083, 30 }, { 50630, 31 }, { 51179, 32 }, { 53736, 33 },
    { 54832, 34 }, { 56109, 35 }, { 57204, 36 }, { 57754, 37 }
};

/**
 * @brief Entries count of the default leap seconds table
 */
static const size_t gEctDefaultLeapSecondsCount = sizeof(gEctDefaultLeapSeconds)
        / sizeof(gEctDefaultLeapSeconds[0]);

/**
 * @brief State of the leap seconds lookup table.
 *
 * It is init with the default table, and can be expanded or resetted to default.
 */
static struct {
    ect_leap_second_t entries[ECT_LEAP_MAX_ENTRIES];  ///< Ordered table entries
    size_t count;                                     ///< Number of active entries
} gLeapSecondsTable;

/**
 * @brief Lock/unlock hooks installed by the user.
 */
ect_leap_lock_ops_t gEctLeapLockOps = { 0, 0, 0 };


/* =======================================================================
 * [EXTERNAL DATA DEFINITION]
 * =======================================================================
 */


/* =======================================================================
 * [PRIVATE FUNCTIONS DEFINITION]
 * =======================================================================
 */

/**
 * @brief Find the last entry whose MJD is not later than utcMjd.
 *
 * The caller must hold the leap-table lock when hooks are installed.
 */
static ect_status_t ectLeapFindIndex(int32_t utcMjd, size_t* index)
{
    size_t low;
    size_t high;
    size_t middle;

    if (gLeapSecondsTable.count == 0 || utcMjd < gLeapSecondsTable.entries[0].mjd) {
        return ECT_STATUS_OUT_OF_RANGE;
    }

    /* Fast lookup for modern dates, past last leap second entry */
    if (utcMjd >= gLeapSecondsTable.entries[gLeapSecondsTable.count - 1].mjd) {
        *index = gLeapSecondsTable.count - 1;
        return ECT_STATUS_OK;
    }

    /* For dates in table range we do a binary search */
    low  = 0;
    high = gLeapSecondsTable.count - 1;
    while (low < high) {
        middle = low + (high - low + 1) / 2;
        if (gLeapSecondsTable.entries[middle].mjd <= utcMjd) {
            low = middle;
        } else {
            high = middle - 1;
        }
    }

    *index = low;

    return ECT_STATUS_OK;
}

ect_status_t ectLeapGetDeltaAtomicTimeLocked(const int32_t utcMjd, uint32_t* dat, uint32_t* lod)
{
    ect_status_t status;
    size_t index;

    status = ectLeapFindIndex(utcMjd, &index);
    if (status != ECT_STATUS_OK) {
        if (lod != NULL) {
            *lod = ECT_SECONDS_PER_DAY;
        }
        return status;
    }

    *dat = gLeapSecondsTable.entries[index].dat;
    if (lod != NULL) {
        /* Safety: if a next entry exists, the table's strictly increasing int32 entries guarantee
         * utcMjd < INT32_MAX, so utcMjd + 1 cannot overflow. */
        index++;
        if (index < gLeapSecondsTable.count && gLeapSecondsTable.entries[index].mjd == utcMjd + 1) {
            *lod = ECT_SECONDS_PER_DAY + gLeapSecondsTable.entries[index].dat - *dat;
        } else {
            *lod = ECT_SECONDS_PER_DAY;
        }
    }

    return ECT_STATUS_OK;
}


/* =======================================================================
 * [PUBLIC INTERFACE FUNCTIONS DEFINITION]
 * =======================================================================
 */

ect_status_t ectLeapInit(const ect_leap_lock_ops_t* lockOps)
{
    if (lockOps != NULL) {
        if ((lockOps->lock == NULL && lockOps->unlock != NULL)
            || (lockOps->lock != NULL && lockOps->unlock == NULL)) {
            return ECT_STATUS_INVALID_ARGUMENT;
        }
        gEctLeapLockOps = *lockOps;
    } else {
        gEctLeapLockOps.lock   = NULL;
        gEctLeapLockOps.unlock = NULL;
        gEctLeapLockOps.user   = NULL;
    }

    ectLeapReset();

    return ECT_STATUS_OK;
}

void ectLeapReset(void)
{
    size_t index;

    ectLeapLock();

    for (index = 0; index < gEctDefaultLeapSecondsCount; index++) {
        gLeapSecondsTable.entries[index] = gEctDefaultLeapSeconds[index];
    }
    gLeapSecondsTable.count = gEctDefaultLeapSecondsCount;

    ectLeapUnlock();
}

ect_status_t ectLeapAdd(const int32_t mjd, const uint32_t dat)
{
    ectLeapLock();

    const ect_leap_second_t* last = &gLeapSecondsTable.entries[gLeapSecondsTable.count - 1];

    if (gLeapSecondsTable.count >= ECT_LEAP_MAX_ENTRIES) {
        ectLeapUnlock();
        return ECT_STATUS_OUT_OF_RANGE;
    }

    if (mjd <= last->mjd) {
        ectLeapUnlock();
        return ECT_STATUS_INVALID_ARGUMENT;
    }

    const int32_t step = (int32_t)dat - (int32_t)last->dat;

    if (step != 1 && step != -1) {
        ectLeapUnlock();
        return ECT_STATUS_INVALID_ARGUMENT;
    }

    gLeapSecondsTable.entries[gLeapSecondsTable.count].mjd = mjd;
    gLeapSecondsTable.entries[gLeapSecondsTable.count].dat = dat;
    gLeapSecondsTable.count++;

    ectLeapUnlock();

    return ECT_STATUS_OK;
}

ect_status_t ectLeapGetDeltaAtomicTime(const int32_t utcMjd, uint32_t* dat, uint32_t* lod)
{
    ect_status_t status;

    if (dat == NULL) {
        return ECT_STATUS_NULL_ARGUMENT;
    }

    ectLeapLock();

    status = ectLeapGetDeltaAtomicTimeLocked(utcMjd, dat, lod);

    ectLeapUnlock();

    return status;
}

#ifdef __cplusplus
}
#endif
