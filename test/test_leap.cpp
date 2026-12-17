#include <gtest/gtest.h>

#include "test_ectime.hpp"

#include "ectime/ectime.h"


class LeapTest : public ::testing::Test {
    void SetUp() override
    {
        ectLeapReset();

        test_reset_spy(test_lock_spy);
        test_reset_hooks(test_lock_ops);
    }

    void TearDown() override
    {
    }

protected:
    typedef struct test_lock_spy {
        int32_t locks;
        int32_t unlocks;
        int32_t depth;
        int32_t max_depth;
    } test_lock_spy_t;

    typedef struct test_leap_entry {
        int32_t mjd;
        uint32_t dat;
    } test_leap_entry_t;

    ect_leap_lock_ops_t test_lock_ops;
    test_lock_spy_t test_lock_spy;

    static constexpr test_leap_entry_t gTestDefaultLeapEntries[] = {
        { 41317, 10 }, { 41499, 11 }, { 41683, 12 }, { 42048, 13 }, { 42413, 14 }, { 42778, 15 },
        { 43144, 16 }, { 43509, 17 }, { 43874, 18 }, { 44239, 19 }, { 44786, 20 }, { 45151, 21 },
        { 45516, 22 }, { 46247, 23 }, { 47161, 24 }, { 47892, 25 }, { 48257, 26 }, { 48804, 27 },
        { 49169, 28 }, { 49534, 29 }, { 50083, 30 }, { 50630, 31 }, { 51179, 32 }, { 53736, 33 },
        { 54832, 34 }, { 56109, 35 }, { 57204, 36 }, { 57754, 37 },
    };

    static constexpr size_t gTestLeapEntriesCount
            = (sizeof(gTestDefaultLeapEntries) / sizeof(gTestDefaultLeapEntries[0]));


    static constexpr test_leap_entry_t gTestLastDefaultLeapEntry
            = gTestDefaultLeapEntries[gTestLeapEntriesCount - 1];

    static void test_spy_lock(void* user)
    {
        test_lock_spy_t* spy = (test_lock_spy_t*)user;

        spy->locks++;
        spy->depth++;
        if (spy->depth > spy->max_depth) {
            spy->max_depth = spy->depth;
        }
    }

    static void test_spy_unlock(void* user)
    {
        test_lock_spy_t* spy = (test_lock_spy_t*)user;

        spy->unlocks++;
        spy->depth--;
    }

    void test_reset_spy(test_lock_spy_t& spy)
    {
        spy.locks     = 0;
        spy.unlocks   = 0;
        spy.depth     = 0;
        spy.max_depth = 0;
    }

    void test_reset_hooks(ect_leap_lock_ops_t& lock_ops)
    {
        lock_ops.lock   = test_spy_lock;
        lock_ops.unlock = test_spy_unlock;
        lock_ops.user   = &test_lock_spy;
    }

    void test_expect_spy(test_lock_spy_t& spy, const int32_t uses)
    {
        int32_t expected_max_depth = uses == 0 ? 0 : 1;

        EXPECT_EQ(spy.locks, uses);
        EXPECT_EQ(spy.unlocks, uses);
        EXPECT_EQ(spy.depth, 0);
        EXPECT_EQ(spy.max_depth, expected_max_depth);
    }
};

TEST_F(LeapTest, LeapDefaultTable)
{
    size_t index;
    uint32_t dat;

    for (index = 0; index < gTestLeapEntriesCount; index++) {
        const uint32_t utc_mjd = gTestDefaultLeapEntries[index].mjd;
        const uint32_t exp_dat = gTestDefaultLeapEntries[index].dat;

        ASSERT_EQ(ectLeapGetDeltaAtomicTime(utc_mjd, &dat, NULL), ECT_STATUS_OK);
        EXPECT_EQ(dat, exp_dat);
    }
}

TEST_F(LeapTest, LeapGetDeltaAtomicTimeSuccess)
{
    uint32_t dat;
    uint32_t lod;

    // "Current" date (after last default entry)
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(61341, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 37);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);

    // Last leap second day (previous day to the last entry day)
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(57753, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 36);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY + 1);

    ASSERT_EQ(ectLeapGetDeltaAtomicTime(57754, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 37);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);
}

TEST_F(LeapTest, LeapGetDeltaAtomicTimeOutOfRange)
{
    uint32_t dat;
    uint32_t lod;

    ASSERT_EQ(ectLeapGetDeltaAtomicTime(0, &dat, NULL), ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(41316, &dat, NULL), ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(41316, &dat, &lod), ECT_STATUS_OUT_OF_RANGE);

    // Length of day should always be returned
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);
}


TEST_F(LeapTest, NullArguments)
{
    uint32_t lod;

    ASSERT_EQ(ectLeapGetDeltaAtomicTime(41317, NULL, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(41317, NULL, &lod), ECT_STATUS_NULL_ARGUMENT);
}

TEST_F(LeapTest, LeapAddSuccessPositiveLeap)
{
    uint32_t dat;
    uint32_t lod;

    ASSERT_EQ(ectLeapGetDeltaAtomicTime(61405, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 37);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(61406, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 37);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);

    ASSERT_EQ(ectLeapAdd(61406, 38), ECT_STATUS_OK);

    // Validation via lookup
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(61405, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 37);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY + 1);
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(61406, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 38);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);

    ASSERT_EQ(ectLeapGetDeltaAtomicTime(62000, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 38);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(62001, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 38);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);

    ASSERT_EQ(ectLeapAdd(62001, 39), ECT_STATUS_OK);

    // Validation via lookup
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(62000, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 38);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY + 1);
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(62001, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 39);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);
}

TEST_F(LeapTest, LeapAddSuccessNegativeLeap)
{
    uint32_t dat;
    uint32_t lod;

    ASSERT_EQ(ectLeapGetDeltaAtomicTime(61405, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 37);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(61406, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 37);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);

    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);

    // Validation via lookup
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(61405, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 37);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY - 1);
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(61406, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 36);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);

    ASSERT_EQ(ectLeapGetDeltaAtomicTime(62000, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 36);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(62001, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 36);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);

    ASSERT_EQ(ectLeapAdd(62001, 35), ECT_STATUS_OK);

    // Validation via lookup
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(62000, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 36);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY - 1);
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(62001, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 35);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);
}

TEST_F(LeapTest, LeapAddEntryTooOld)
{
    uint32_t dat;
    uint32_t lod;

    // Try to add a leap second entry with the same date that the last entry
    int32_t leap_utc_mjd = gTestLastDefaultLeapEntry.mjd;
    uint32_t leap_dat    = gTestLastDefaultLeapEntry.dat - 1;

    ASSERT_EQ(ectLeapAdd(leap_utc_mjd, leap_dat), ECT_STATUS_INVALID_ARGUMENT);

    // Verify by lookup
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(leap_utc_mjd - 1, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, gTestLastDefaultLeapEntry.dat - 1);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY + 1);
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(leap_utc_mjd, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, gTestLastDefaultLeapEntry.dat);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(leap_utc_mjd + 1, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, gTestLastDefaultLeapEntry.dat);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);

    // Try to add a leap second entry with a date before the last entry
    leap_utc_mjd = gTestLastDefaultLeapEntry.mjd - 123;
    leap_dat     = gTestLastDefaultLeapEntry.dat - 1;

    ASSERT_EQ(ectLeapAdd(leap_utc_mjd, leap_dat), ECT_STATUS_INVALID_ARGUMENT);
}

TEST_F(LeapTest, LeapAddDatStepTooBig)
{
    // Try to add a leap second entry with a +2 s dat step
    int32_t leap_utc_mjd = gTestLastDefaultLeapEntry.mjd + 1;
    uint32_t leap_dat    = gTestLastDefaultLeapEntry.dat + 2;

    ASSERT_EQ(ectLeapAdd(leap_utc_mjd, leap_dat), ECT_STATUS_INVALID_ARGUMENT);

    // Try to add a leap second entry with a +2 s dat step
    leap_utc_mjd = gTestLastDefaultLeapEntry.mjd + 1;
    leap_dat     = gTestLastDefaultLeapEntry.dat - 2;

    ASSERT_EQ(ectLeapAdd(leap_utc_mjd, leap_dat), ECT_STATUS_INVALID_ARGUMENT);

    // Try to add a leap second entry with a +2 s dat step
    leap_utc_mjd = gTestLastDefaultLeapEntry.mjd + 1;
    leap_dat     = gTestLastDefaultLeapEntry.dat;

    ASSERT_EQ(ectLeapAdd(leap_utc_mjd, leap_dat), ECT_STATUS_INVALID_ARGUMENT);
}

TEST_F(LeapTest, LeapAddSuccessUntilTableFilled)
{
    ect_status_t status;
    size_t index;

    for (index = 0; index < ECT_LEAP_MAX_ENTRIES - gTestLeapEntriesCount; index++) {
        const int32_t utc_mjd = gTestLastDefaultLeapEntry.mjd + 1 + (int32_t)index;
        const uint32_t dat    = gTestLastDefaultLeapEntry.dat + 1 + (uint32_t)index;

        status = ectLeapAdd(utc_mjd, dat);

        ASSERT_EQ(status, ECT_STATUS_OK) << "Failure with index: " << index << "\n";
    }

    // One more entry doesn't fit in the table
    const int32_t utc_mjd = gTestLastDefaultLeapEntry.mjd + 1 + (int32_t)index;
    const uint32_t dat    = gTestLastDefaultLeapEntry.dat + 1 + (uint32_t)index;

    status = ectLeapAdd(utc_mjd, dat);

    ASSERT_EQ(status, ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(LeapTest, LeapInitSuccessWithHooks)
{
    ASSERT_EQ(ectLeapInit(&test_lock_ops), ECT_STATUS_OK);

    EXPECT_EQ(this->test_lock_spy.locks, 1);
    EXPECT_EQ(this->test_lock_spy.unlocks, 1);
    EXPECT_EQ(this->test_lock_spy.depth, 0);
    EXPECT_EQ(this->test_lock_spy.max_depth, 1);
}

TEST_F(LeapTest, LeapInitSingleNullHook)
{
    uint32_t dat;

    // Init to install spy hooks. Then we clear the spy to reset statistics.
    ASSERT_EQ(ectLeapInit(&this->test_lock_ops), ECT_STATUS_OK);

    test_reset_spy(this->test_lock_spy);

    // Now we simulate manually trying to change the active hooks, but with one NULL pointer
    this->test_lock_ops.lock = NULL;

    ASSERT_EQ(ectLeapInit(&this->test_lock_ops), ECT_STATUS_INVALID_ARGUMENT);

    test_expect_spy(this->test_lock_spy, 0);

    // Any other operation should use the installed hooks
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(61406, &dat, NULL), ECT_STATUS_OK);

    test_expect_spy(this->test_lock_spy, 1);

    // Same procedure but with the other hook: Reset to valid hooks, install, reset spy, try partial
    // hooks install
    test_reset_hooks(this->test_lock_ops);

    ASSERT_EQ(ectLeapInit(&this->test_lock_ops), ECT_STATUS_OK);

    test_reset_spy(this->test_lock_spy);

    // Now we simulate manually trying to change the active hooks, but with one NULL pointer
    this->test_lock_ops.unlock = NULL;

    ASSERT_EQ(ectLeapInit(&this->test_lock_ops), ECT_STATUS_INVALID_ARGUMENT);

    test_expect_spy(this->test_lock_spy, 0);

    // Any other operation should use the installed hooks
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(61406, &dat, NULL), ECT_STATUS_OK);

    test_expect_spy(this->test_lock_spy, 1);
}

TEST_F(LeapTest, LeapInitNullHooks)
{
    uint32_t dat;

    // Init to install spy hooks. Then we clear the spy to reset statistics.
    ASSERT_EQ(ectLeapInit(&this->test_lock_ops), ECT_STATUS_OK);

    test_reset_spy(this->test_lock_spy);

    // Now we simulate manually trying to change the active hooks but setting both to NULL, which
    // means not using synchronization
    this->test_lock_ops.lock   = NULL;
    this->test_lock_ops.unlock = NULL;

    ASSERT_EQ(ectLeapInit(&this->test_lock_ops), ECT_STATUS_OK);

    // We have no hooks to update the spy, so the statistics should show no lock usage
    test_expect_spy(this->test_lock_spy, 0);

    ASSERT_EQ(ectLeapGetDeltaAtomicTime(61406, &dat, NULL), ECT_STATUS_OK);

    test_expect_spy(this->test_lock_spy, 0);
}

TEST_F(LeapTest, LeapInitNullLockOps)
{
    // Passing NULL is valid, and means no synchronization
    ASSERT_EQ(ectLeapInit(NULL), ECT_STATUS_OK);

    test_expect_spy(this->test_lock_spy, 0);
}

TEST_F(LeapTest, Ut1ConversionUsesSingleLockPeriod)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectLeapInit(&this->test_lock_ops), ECT_STATUS_OK);
    test_reset_spy(this->test_lock_spy);

    Calendar calendar = Calendar(2026, 10, 28, 23, 59, 59, 0);
    ASSERT_EQ(
            ectEpochFromUt1Calendar(&calendar, -(int64_t)ECT_PS_PER_SECOND, &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61342, 37 * ECT_PS_PER_SECOND));
    test_expect_spy(this->test_lock_spy, 1);
}

TEST_F(LeapTest, LeapInitAndReset)
{
    uint32_t dat;
    uint32_t lod;

    // Init to install spy hooks. Add a leap second entry. Then we clear the spy to reset
    // statistics.
    ASSERT_EQ(ectLeapInit(&this->test_lock_ops), ECT_STATUS_OK);

    const int32_t leap_utc_mjd = gTestLastDefaultLeapEntry.mjd + 1;
    const uint32_t leap_dat    = gTestLastDefaultLeapEntry.dat + 1;

    ASSERT_EQ(ectLeapAdd(leap_utc_mjd, leap_dat), ECT_STATUS_OK);

    ASSERT_EQ(ectLeapGetDeltaAtomicTime(leap_utc_mjd - 1, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 37);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY + 1);
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(leap_utc_mjd, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 38);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);

    test_reset_spy(this->test_lock_spy);

    // Reset and verify that the added leap second is gone
    ectLeapReset();

    test_expect_spy(this->test_lock_spy, 1);

    ASSERT_EQ(ectLeapGetDeltaAtomicTime(leap_utc_mjd - 1, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 37);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);
    ASSERT_EQ(ectLeapGetDeltaAtomicTime(leap_utc_mjd, &dat, &lod), ECT_STATUS_OK);
    EXPECT_EQ(dat, 37);
    EXPECT_EQ(lod, ECT_SECONDS_PER_DAY);

    test_expect_spy(this->test_lock_spy, 3);
}
