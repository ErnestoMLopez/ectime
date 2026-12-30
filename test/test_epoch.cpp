#include <gtest/gtest.h>

#include "test_ectime.hpp"

#include "../src/ectimeinternal.h"
#include "ectime/ectime.h"

class EpochTest : public ::testing::Test {
    void SetUp(void) override
    {
        ectLeapReset();
    }
};

TEST_F(EpochTest, NullArguments)
{
    ect_epoch_t epoch, epoch2, result;
    ect_duration_t duration;
    int comparison;
    int32_t mjd;
    uint64_t ps_of_day;

    ASSERT_EQ(ectEpochValidate(NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochNormalize(NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochAdd(NULL, &duration, &result), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochAdd(&epoch, NULL, &result), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochAdd(&epoch, &duration, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochSub(NULL, &duration, &result), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochSub(&epoch, NULL, &result), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochSub(&epoch, &duration, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochDiff(NULL, &epoch2, &duration), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochDiff(&epoch, NULL, &duration), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochDiff(&epoch, &epoch2, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochComp(NULL, &epoch2, &comparison), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochComp(&epoch, NULL, &comparison), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochComp(&epoch, &epoch2, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TAI, 0, 0, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochToMjd(NULL, ECT_SCALE_TAI, &mjd, &ps_of_day), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TAI, NULL, &ps_of_day), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TAI, &mjd, NULL), ECT_STATUS_NULL_ARGUMENT);
}

TEST(EpochInternalTest, EpochValidateSuccess)
{
    ect_epoch_t epoch;

    epoch.mjd     = INT32_MIN;
    epoch.psOfDay = 0;
    ASSERT_EQ(ectEpochValidate(&epoch), ECT_STATUS_OK);

    epoch.mjd     = INT32_MAX;
    epoch.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochValidate(&epoch), ECT_STATUS_OK);
}

TEST(EpochInternalTest, EpochValidateOutOfRangeFailure)
{
    ect_epoch_t epoch;

    epoch.mjd     = INT32_MAX;
    epoch.psOfDay = ECT_PS_PER_DAY;
    EXPECT_EQ(ectEpochValidate(&epoch), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = INT32_MAX;
    epoch.psOfDay = UINT64_MAX;
    EXPECT_EQ(ectEpochValidate(&epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochNormalizeSuccess)
{
    ect_epoch_t epoch;

    epoch.mjd     = -2;
    epoch.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochNormalize(&epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(-2, ECT_PS_PER_DAY - 1));

    epoch.mjd     = 10;
    epoch.psOfDay = ECT_PS_PER_DAY + 5;
    ASSERT_EQ(ectEpochNormalize(&epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(11, 5));

    epoch.mjd     = -3;
    epoch.psOfDay = 3 * ECT_PS_PER_DAY + 9;
    ASSERT_EQ(ectEpochNormalize(&epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(0, 9));
}

TEST_F(EpochTest, EpochNormalizeOverflow)
{
    ect_epoch_t epoch;

    epoch.mjd     = INT32_MAX;
    epoch.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochNormalize(&epoch), ECT_STATUS_OVERFLOW);

    epoch.mjd     = INT32_MAX - 1;
    epoch.psOfDay = 2 * ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochNormalize(&epoch), ECT_STATUS_OVERFLOW);
}

TEST_F(EpochTest, EpochAddSuccess)
{
    ect_epoch_t epoch, result;
    ect_duration_t duration;

    epoch.mjd     = 1000;
    epoch.psOfDay = 5;

    // Positive duration
    duration.days    = 2;
    duration.psOfDay = 5;
    ASSERT_EQ(ectEpochAdd(&epoch, &duration, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Epoch(1002, 10));

    // Positive duration with carry
    duration.days    = 0;
    duration.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochAdd(&epoch, &duration, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Epoch(1001, 4));

    // Negative duration
    duration.days    = -1;
    duration.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochAdd(&epoch, &duration, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Epoch(1000, 4));

    // Negative duration with carry
    duration.days    = -1;
    duration.psOfDay = ECT_PS_PER_DAY - 10;
    ASSERT_EQ(ectEpochAdd(&epoch, &duration, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Epoch(999, ECT_PS_PER_DAY - 5));
}

TEST_F(EpochTest, EpochAddOverflow)
{
    ect_epoch_t epoch, result;
    ect_duration_t duration;

    epoch.mjd     = 1000;
    epoch.psOfDay = 5;

    // Minimum overflow
    epoch.mjd        = INT32_MAX;
    epoch.psOfDay    = ECT_PS_PER_DAY - 1;
    duration.days    = 0;
    duration.psOfDay = 1;
    ASSERT_EQ(ectEpochAdd(&epoch, &duration, &result), ECT_STATUS_OVERFLOW);

    epoch.mjd        = INT32_MIN;
    epoch.psOfDay    = 0;
    duration.days    = -1;
    duration.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochAdd(&epoch, &duration, &result), ECT_STATUS_OVERFLOW);

    // Maximum overflow
    epoch.mjd        = INT32_MAX;
    epoch.psOfDay    = ECT_PS_PER_DAY - 1;
    duration.days    = INT32_MAX;
    duration.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochAdd(&epoch, &duration, &result), ECT_STATUS_OVERFLOW);

    epoch.mjd        = INT32_MIN;
    epoch.psOfDay    = 0;
    duration.days    = INT32_MIN;
    duration.psOfDay = 0;
    ASSERT_EQ(ectEpochAdd(&epoch, &duration, &result), ECT_STATUS_OVERFLOW);
}

TEST_F(EpochTest, EpochAddUnnormalized)
{
    ect_epoch_t epoch, result;
    ect_duration_t duration;


    epoch.mjd        = 0;
    epoch.psOfDay    = ECT_PS_PER_DAY;
    duration.days    = 0;
    duration.psOfDay = 1;
    ASSERT_EQ(ectEpochAdd(&epoch, &duration, &result), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd        = 0;
    epoch.psOfDay    = 1;
    duration.days    = 0;
    duration.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochAdd(&epoch, &duration, &result), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochSubSuccess)
{
    ect_epoch_t epoch, result;
    ect_duration_t duration;

    epoch.mjd     = 1000;
    epoch.psOfDay = 5;

    // Positive duration
    duration.days    = 2;
    duration.psOfDay = 5;
    ASSERT_EQ(ectEpochSub(&epoch, &duration, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Epoch(998, 0));

    // Positive duration with carry
    duration.days    = 2;
    duration.psOfDay = 10;
    ASSERT_EQ(ectEpochSub(&epoch, &duration, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Epoch(997, ECT_PS_PER_DAY - 5));

    // Negative duration
    duration.days    = -1;
    duration.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochSub(&epoch, &duration, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Epoch(1000, 6));

    // Negative duration with carry
    duration.days    = -1;
    duration.psOfDay = 0;
    ASSERT_EQ(ectEpochSub(&epoch, &duration, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Epoch(1001, 5));
}

TEST_F(EpochTest, EpochSubOverflow)
{
    ect_epoch_t epoch, result;
    ect_duration_t duration;

    // Minimum overflow
    epoch.mjd        = INT32_MAX;
    epoch.psOfDay    = ECT_PS_PER_DAY - 1;
    duration.days    = -1;
    duration.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochSub(&epoch, &duration, &result), ECT_STATUS_OVERFLOW);

    epoch.mjd        = INT32_MIN;
    epoch.psOfDay    = 0;
    duration.days    = 0;
    duration.psOfDay = 1;
    ASSERT_EQ(ectEpochSub(&epoch, &duration, &result), ECT_STATUS_OVERFLOW);

    // Maximum overflow
    epoch.mjd        = INT32_MAX;
    epoch.psOfDay    = ECT_PS_PER_DAY - 1;
    duration.days    = INT32_MIN;
    duration.psOfDay = 0;
    ASSERT_EQ(ectEpochSub(&epoch, &duration, &result), ECT_STATUS_OVERFLOW);

    epoch.mjd        = INT32_MIN;
    epoch.psOfDay    = 0;
    duration.days    = INT32_MAX;
    duration.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochSub(&epoch, &duration, &result), ECT_STATUS_OVERFLOW);
}

TEST_F(EpochTest, EpochSubUnnormalized)
{
    ect_epoch_t epoch, result;
    ect_duration_t duration;

    epoch.mjd        = 0;
    epoch.psOfDay    = ECT_PS_PER_DAY;
    duration.days    = 0;
    duration.psOfDay = 1;
    ASSERT_EQ(ectEpochSub(&epoch, &duration, &result), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd        = 0;
    epoch.psOfDay    = 1;
    duration.days    = 0;
    duration.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochSub(&epoch, &duration, &result), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochDiffSuccess)
{
    ect_epoch_t epoch, other_epoch;
    ect_duration_t result;

    epoch.mjd           = 101;
    epoch.psOfDay       = 4;
    other_epoch.mjd     = 100;
    other_epoch.psOfDay = 5;
    ASSERT_EQ(ectEpochDiff(&epoch, &other_epoch, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(0, ECT_PS_PER_DAY - 1));

    ASSERT_EQ(ectEpochDiff(&other_epoch, &epoch, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(-1, 1));

    ASSERT_EQ(ectEpochDiff(&epoch, &epoch, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(0, 0));

    other_epoch.mjd     = 0;
    other_epoch.psOfDay = 0;
    ASSERT_EQ(ectEpochDiff(&epoch, &other_epoch, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(101, 4));
}

TEST_F(EpochTest, EpochDiffOverflow)
{
    ect_epoch_t epoch, other_epoch;
    ect_duration_t result;

    // Minimum overflow
    epoch.mjd           = INT32_MAX;
    epoch.psOfDay       = ECT_PS_PER_DAY - 1;
    other_epoch.mjd     = -1;
    other_epoch.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochDiff(&epoch, &other_epoch, &result), ECT_STATUS_OVERFLOW);

    epoch.mjd           = INT32_MIN;
    epoch.psOfDay       = 0;
    other_epoch.mjd     = 0;
    other_epoch.psOfDay = 1;
    ASSERT_EQ(ectEpochDiff(&epoch, &other_epoch, &result), ECT_STATUS_OVERFLOW);

    // Maximum overflow
    epoch.mjd           = INT32_MAX;
    epoch.psOfDay       = ECT_PS_PER_DAY - 1;
    other_epoch.mjd     = INT32_MIN;
    other_epoch.psOfDay = 0;
    ASSERT_EQ(ectEpochDiff(&epoch, &other_epoch, &result), ECT_STATUS_OVERFLOW);

    epoch.mjd           = INT32_MIN;
    epoch.psOfDay       = 0;
    other_epoch.mjd     = INT32_MAX;
    other_epoch.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochDiff(&epoch, &other_epoch, &result), ECT_STATUS_OVERFLOW);
}

TEST_F(EpochTest, EpochDiffUnnormalized)
{
    ect_epoch_t epoch, other_epoch;
    ect_duration_t result;

    epoch.mjd           = 0;
    epoch.psOfDay       = ECT_PS_PER_DAY;
    other_epoch.mjd     = 0;
    other_epoch.psOfDay = 1;
    ASSERT_EQ(ectEpochDiff(&epoch, &other_epoch, &result), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd           = 0;
    epoch.psOfDay       = 1;
    other_epoch.mjd     = 0;
    other_epoch.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochDiff(&epoch, &other_epoch, &result), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochCompSuccess)
{
    ect_epoch_t epoch, other_epoch;
    int comparison;

    epoch.mjd           = 100;
    epoch.psOfDay       = 5;
    other_epoch.mjd     = 100;
    other_epoch.psOfDay = 6;
    ASSERT_EQ(ectEpochComp(&epoch, &other_epoch, &comparison), ECT_STATUS_OK);
    EXPECT_EQ(comparison, -1);

    epoch.mjd           = 100;
    epoch.psOfDay       = 5;
    other_epoch.mjd     = 100;
    other_epoch.psOfDay = 5;
    ASSERT_EQ(ectEpochComp(&epoch, &other_epoch, &comparison), ECT_STATUS_OK);
    EXPECT_EQ(comparison, 0);

    epoch.mjd           = 100;
    epoch.psOfDay       = 5;
    other_epoch.mjd     = 101;
    other_epoch.psOfDay = 0;
    ASSERT_EQ(ectEpochComp(&epoch, &other_epoch, &comparison), ECT_STATUS_OK);
    EXPECT_EQ(comparison, -1);

    // Comparison of "positive" epochs
    epoch.mjd           = 2;
    epoch.psOfDay       = 5;
    other_epoch.mjd     = 1;
    other_epoch.psOfDay = 0;
    ASSERT_EQ(ectEpochComp(&epoch, &other_epoch, &comparison), ECT_STATUS_OK);
    EXPECT_EQ(comparison, 1);

    epoch.mjd           = 1;
    epoch.psOfDay       = ECT_PS_PER_DAY - 1;
    other_epoch.mjd     = 1;
    other_epoch.psOfDay = ECT_PS_PER_DAY - 2;
    ASSERT_EQ(ectEpochComp(&epoch, &other_epoch, &comparison), ECT_STATUS_OK);
    EXPECT_EQ(comparison, 1);

    // Comparison of "negative" epochs
    epoch.mjd           = -2;
    epoch.psOfDay       = 5;
    other_epoch.mjd     = -1;
    other_epoch.psOfDay = 0;
    ASSERT_EQ(ectEpochComp(&epoch, &other_epoch, &comparison), ECT_STATUS_OK);
    EXPECT_EQ(comparison, -1);

    epoch.mjd           = -1;
    epoch.psOfDay       = ECT_PS_PER_DAY - 1;
    other_epoch.mjd     = -1;
    other_epoch.psOfDay = ECT_PS_PER_DAY - 2;
    ASSERT_EQ(ectEpochComp(&epoch, &other_epoch, &comparison), ECT_STATUS_OK);
    EXPECT_EQ(comparison, 1);
}

TEST_F(EpochTest, EpochCompUnnormalized)
{
    ect_epoch_t epoch, other_epoch;
    int result;

    epoch.mjd           = 0;
    epoch.psOfDay       = ECT_PS_PER_DAY;
    other_epoch.mjd     = 0;
    other_epoch.psOfDay = 1;
    ASSERT_EQ(ectEpochComp(&epoch, &other_epoch, &result), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd           = 0;
    epoch.psOfDay       = 1;
    other_epoch.mjd     = 0;
    other_epoch.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochComp(&epoch, &other_epoch, &result), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochFromMjdTaiSuccess)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TAI, 100, ECT_PS_PER_DAY - 1, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(100, ECT_PS_PER_DAY - 1));

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TAI, -100, 123, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(-100, 123));

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TAI, INT32_MAX, ECT_PS_PER_DAY - 1, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(INT32_MAX, ECT_PS_PER_DAY - 1));

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TAI, INT32_MIN, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(INT32_MIN, 0));
}

TEST_F(EpochTest, EpochFromMjdTtSuccess)
{
    ect_epoch_t epoch;

    // Start of TT day
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TT, 61341, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61340, ECT_PS_PER_DAY - 32184000000000ULL));

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TT, 61342, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, ECT_PS_PER_DAY - 32184000000000ULL));

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TT, -1000, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(-1001, ECT_PS_PER_DAY - 32184000000000ULL));

    // Start of minimum representable TAI day
    ASSERT_EQ(
            ectEpochFromMjd(
                    ECT_SCALE_TT,
                    INT32_MIN,
                    32ULL * ECT_PS_PER_SECOND + 184000000000ULL,
                    &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(INT32_MIN, 0));

    // Middle of day
    ASSERT_EQ(
            ectEpochFromMjd(
                    ECT_SCALE_TT,
                    61341,
                    45365ULL * ECT_PS_PER_SECOND + 973012345678ULL,
                    &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 45333ULL * ECT_PS_PER_SECOND + 789012345678ULL));

    // End of TAI day
    ASSERT_EQ(
            ectEpochFromMjd(
                    ECT_SCALE_TT,
                    61342,
                    32ULL * ECT_PS_PER_SECOND + 183999999999ULL,
                    &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, ECT_PS_PER_DAY - 1));
}

TEST_F(EpochTest, EpochFromMjdUtcSuccess)
{
    ect_epoch_t epoch;

    // Start of first UTC day with a leap second
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_UTC, 41317, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(41317, 10ULL * ECT_PS_PER_SECOND));

    // End of the UTC day (last -leap- second) previous to the second day with a leap second
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_UTC, 41498, ECT_PS_PER_DAY, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(41499, 10ULL * ECT_PS_PER_SECOND));
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_UTC, 41498, ECT_PS_PER_DAY + ECT_PS_PER_SECOND - 1, &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(41499, 10ULL * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1));

    // Start of last UTC day with a leap second
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_UTC, 57754, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(57754, 37ULL * ECT_PS_PER_SECOND));

    // End of the UTC day (last -leap- second) previous to the last day with a leap second
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_UTC, 57753, ECT_PS_PER_DAY, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(57754, 36ULL * ECT_PS_PER_SECOND));
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_UTC, 57753, ECT_PS_PER_DAY + ECT_PS_PER_SECOND - 1, &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(57754, 36ULL * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1));

    // Middle of day
    ASSERT_EQ(
            ectEpochFromMjd(
                    ECT_SCALE_UTC,
                    61341,
                    45296ULL * ECT_PS_PER_SECOND + 789012345678ULL,
                    &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 45333ULL * ECT_PS_PER_SECOND + 789012345678ULL));
}

TEST_F(EpochTest, EpochFromMjdUtcSuccessAddPositiveLeapSecond)
{
    ect_epoch_t epoch;

    // We add a positive leap second entry and test the end of the UTC day previous to that day,
    // which is at 23:59:60
    ASSERT_EQ(ectLeapAdd(62000, 38), ECT_STATUS_OK);

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_UTC, 61999, ECT_PS_PER_DAY, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(62000, 37ULL * ECT_PS_PER_SECOND));

    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_UTC, 61999, ECT_PS_PER_DAY + ECT_PS_PER_SECOND - 1, &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(62000, 38ULL * ECT_PS_PER_SECOND - 1));

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_UTC, 62000, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(62000, 38ULL * ECT_PS_PER_SECOND));
}

TEST_F(EpochTest, EpochFromMjdUtcSuccessAddNegativeLeapSecond)
{
    ect_epoch_t epoch;

    // We add a negative leap second entry and test the end of the UTC day previous to that day,
    // which is at 23:59:58 (23:59:59 is omitted)
    ASSERT_EQ(ectLeapAdd(63000, 36), ECT_STATUS_OK);

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_UTC, 62999, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(62999, 37ULL * ECT_PS_PER_SECOND));

    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_UTC, 62999, ECT_PS_PER_DAY - ECT_PS_PER_SECOND - 1, &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(63000, 36ULL * ECT_PS_PER_SECOND - 1));

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_UTC, 63000, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(63000, 36ULL * ECT_PS_PER_SECOND));
}

TEST_F(EpochTest, EpochFromMjdGpstSuccess)
{
    ect_epoch_t epoch;

    // Start of GPST day
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GPST, 44244, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(44244, 19 * ECT_PS_PER_SECOND));

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GPST, 61341, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 19 * ECT_PS_PER_SECOND));

    // Middle of day
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_GPST, 61341, 45365 * ECT_PS_PER_SECOND, &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, (45365 + 19) * ECT_PS_PER_SECOND));

    // End of GPST day
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GPST, 61341, ECT_PS_PER_DAY - 1, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61342, 19 * ECT_PS_PER_SECOND - 1));
}

TEST_F(EpochTest, EpochFromMjdGstSuccess)
{
    ect_epoch_t epoch;

    // Start of GST day
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GST, 51412, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(51412, 19 * ECT_PS_PER_SECOND));

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GST, 61341, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 19 * ECT_PS_PER_SECOND));

    // Middle of day
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_GST, 61341, 45365 * ECT_PS_PER_SECOND, &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, (45365 + 19) * ECT_PS_PER_SECOND));

    // End of GST day
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GST, 61341, ECT_PS_PER_DAY - 1, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61342, 19 * ECT_PS_PER_SECOND - 1));
}

TEST_F(EpochTest, EpochFromMjdBdtSuccess)
{
    ect_epoch_t epoch;

    // Start of BDT day
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_BDT, 53736, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(53736, 33 * ECT_PS_PER_SECOND));

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_BDT, 61341, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 33 * ECT_PS_PER_SECOND));

    // Middle of day
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_BDT, 61341, 45365 * ECT_PS_PER_SECOND, &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, (45365 + 33) * ECT_PS_PER_SECOND));

    // End of BDT day
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_BDT, 61341, ECT_PS_PER_DAY - 1, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61342, 33 * ECT_PS_PER_SECOND - 1));
}

TEST_F(EpochTest, EpochFromMjdGlotSuccess)
{
    ect_epoch_t epoch;

    // Start of GLOT origin day
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GLOT, 50083, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50082, 21 * ECT_PS_PER_HOUR + 29 * ECT_PS_PER_SECOND));

    // Start of UTC day in GLOT origin
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GLOT, 50083, 3 * ECT_PS_PER_HOUR, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50083, 29 * ECT_PS_PER_SECOND));

    // End of GLOT origin day (with positive leap second)
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_GLOT, 50083, ECT_PS_PER_DAY + ECT_PS_PER_SECOND - 1, &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(
            epoch,
            Epoch(50083, 21 * ECT_PS_PER_HOUR + 29 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1));


    // End of GLOT day (second GLOT day = non leap second day)
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GLOT, 50084, ECT_PS_PER_DAY - 1, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50084, 21 * ECT_PS_PER_HOUR + 30 * ECT_PS_PER_SECOND - 1));

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GLOT, 61341, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61340, 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND));

    // Middle of day
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_GLOT, 50084, 45365 * ECT_PS_PER_SECOND, &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50084, (45365 + 30) * ECT_PS_PER_SECOND - 3 * ECT_PS_PER_HOUR));
}

TEST_F(EpochTest, EpochFromMjdGlotSuccessAddPositiveLeapSecond)
{
    ect_epoch_t epoch;

    // We add a positive leap second entry and test the end of that GLOT day which is at 23:59:60
    ASSERT_EQ(ectLeapAdd(62000, 38), ECT_STATUS_OK);

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GLOT, 62000, 3 * ECT_PS_PER_HOUR, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(62000, 37 * ECT_PS_PER_SECOND));

    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_GLOT, 62000, 3 * ECT_PS_PER_HOUR + ECT_PS_PER_SECOND, &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(62000, 38 * ECT_PS_PER_SECOND));

    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_GLOT, 62000, ECT_PS_PER_DAY + ECT_PS_PER_SECOND - 1, &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(62000, 21 * ECT_PS_PER_HOUR + 38 * ECT_PS_PER_SECOND - 1));
}

TEST_F(EpochTest, EpochFromMjdGlotSuccessAddNegativeLeapSecond)
{
    ect_epoch_t epoch;

    // We add a negative leap second entry and test the end of that GLOT day which is at 23:59:58
    ASSERT_EQ(ectLeapAdd(62000, 36), ECT_STATUS_OK);

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GLOT, 62000, 3 * ECT_PS_PER_HOUR, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(62000, 37 * ECT_PS_PER_SECOND));

    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_GLOT, 62000, 3 * ECT_PS_PER_HOUR - ECT_PS_PER_SECOND, &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(62000, 36 * ECT_PS_PER_SECOND));

    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_GLOT, 62000, ECT_PS_PER_DAY - ECT_PS_PER_SECOND - 1, &epoch),
            ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(62000, 21 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND - 1));
}

TEST_F(EpochTest, EpochFromMjdTtOverflow)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TT, INT32_MIN, 0, &epoch), ECT_STATUS_OVERFLOW);
    ASSERT_EQ(
            ectEpochFromMjd(
                    ECT_SCALE_TT,
                    INT32_MIN,
                    32ULL * ECT_PS_PER_SECOND + 183999999999ULL,
                    &epoch),
            ECT_STATUS_OVERFLOW);
}

TEST_F(EpochTest, EpochFromMjdUtcOverflow)
{
    ect_epoch_t epoch;

    ASSERT_EQ(
            ectEpochFromMjd(
                    ECT_SCALE_UTC,
                    INT32_MAX,
                    ECT_PS_PER_DAY - 37ULL * ECT_PS_PER_SECOND,
                    &epoch),
            ECT_STATUS_OVERFLOW);
}

TEST_F(EpochTest, EpochFromMjdGpstOverflow)
{
    ect_epoch_t epoch;

    ASSERT_EQ(
            ectEpochFromMjd(
                    ECT_SCALE_GPST,
                    INT32_MAX,
                    ECT_PS_PER_DAY - 19 * ECT_PS_PER_SECOND,
                    &epoch),
            ECT_STATUS_OVERFLOW);
}

TEST_F(EpochTest, EpochFromMjdGstOverflow)
{
    ect_epoch_t epoch;

    ASSERT_EQ(
            ectEpochFromMjd(
                    ECT_SCALE_GST,
                    INT32_MAX,
                    ECT_PS_PER_DAY - 19 * ECT_PS_PER_SECOND,
                    &epoch),
            ECT_STATUS_OVERFLOW);
}

TEST_F(EpochTest, EpochFromMjdBdtOverflow)
{
    ect_epoch_t epoch;

    ASSERT_EQ(
            ectEpochFromMjd(
                    ECT_SCALE_BDT,
                    INT32_MAX,
                    ECT_PS_PER_DAY - 33 * ECT_PS_PER_SECOND,
                    &epoch),
            ECT_STATUS_OVERFLOW);
}

TEST_F(EpochTest, EpochFromMjdTaiUnnormalized)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TAI, 100, ECT_PS_PER_DAY, &epoch), ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_TAI, 0, ECT_PS_PER_DAY + 1, &epoch),
            ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochFromMjdTtUnnormalized)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TT, 100, ECT_PS_PER_DAY, &epoch), ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TT, 0, UINT64_MAX, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochFromMjdUtcUnnormalized)
{
    ect_epoch_t epoch;

    // Normal day
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_UTC, 57754, ECT_PS_PER_DAY, &epoch),
            ECT_STATUS_OUT_OF_RANGE);

    // Positive leap second day
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_UTC, 57753, ECT_PS_PER_DAY + ECT_PS_PER_SECOND, &epoch),
            ECT_STATUS_OUT_OF_RANGE);

    // Negative leap second day
    ASSERT_EQ(ectLeapAdd(70000, 36), ECT_STATUS_OK);
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_UTC, 69999, ECT_PS_PER_DAY - ECT_PS_PER_SECOND, &epoch),
            ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochFromMjdGpstUnnormalized)
{
    ect_epoch_t epoch;

    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_GPST, 100, ECT_PS_PER_DAY, &epoch),
            ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GPST, 0, UINT64_MAX, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochFromMjdGstUnnormalized)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GST, 100, ECT_PS_PER_DAY, &epoch), ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GST, 0, UINT64_MAX, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochFromMjdBdtUnnormalized)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_BDT, 100, ECT_PS_PER_DAY, &epoch), ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_BDT, 0, UINT64_MAX, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochFromMjdGlotUnnormalized)
{
    ect_epoch_t epoch;

    // Normal day
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_GLOT, 57753, ECT_PS_PER_DAY, &epoch),
            ECT_STATUS_OUT_OF_RANGE);

    // Positive leap second day
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_GLOT, 57754, ECT_PS_PER_DAY + ECT_PS_PER_SECOND, &epoch),
            ECT_STATUS_OUT_OF_RANGE);

    // Negative leap second day
    ASSERT_EQ(ectLeapAdd(70000, 36), ECT_STATUS_OK);
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_GLOT, 70000, ECT_PS_PER_DAY - ECT_PS_PER_SECOND, &epoch),
            ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochFromMjdGpstBeforeOriginRejected)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GPST, 44244 - 1, 0, &epoch), ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_GPST, 44244 - 1, ECT_PS_PER_DAY - 1, &epoch),
            ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GPST, 0, 0, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochFromMjdGstBeforeOriginRejected)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GST, 51412 - 1, 0, &epoch), ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_GST, 51412 - 1, ECT_PS_PER_DAY - 1, &epoch),
            ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GST, 0, 0, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochFromMjdBdtBeforeOriginRejected)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_BDT, 53736 - 1, 0, &epoch), ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_BDT, 53736 - 1, ECT_PS_PER_DAY - 1, &epoch),
            ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_BDT, 0, 0, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochFromMjdGlotBeforeOriginRejected)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GLOT, 50083 - 1, 0, &epoch), ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_GLOT, 50083 - 1, ECT_PS_PER_DAY - 1, &epoch),
            ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_GLOT, 0, 0, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochFromMjdUtcBeforeFirstLeapSecondRejected)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_UTC, 41316, 0, &epoch), ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_UTC, 41316, ECT_PS_PER_DAY - 1, &epoch),
            ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_UTC, 0, 0, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochFromMjdUt1Rejected)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_UT1, 0, 0, &epoch), ECT_STATUS_UNSUPPORTED_SCALE);
}

TEST_F(EpochTest, EpochToMjdTaiSuccess)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    epoch.mjd     = 100;
    epoch.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TAI, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 100);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY - 1);

    epoch.mjd     = -100;
    epoch.psOfDay = 123;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TAI, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, -100);
    EXPECT_EQ(ps_of_day, 123);

    epoch.mjd     = INT32_MAX;
    epoch.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TAI, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, INT32_MAX);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY - 1);

    epoch.mjd     = INT32_MIN;
    epoch.psOfDay = 0;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TAI, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, INT32_MIN);
    EXPECT_EQ(ps_of_day, 0);
}

TEST_F(EpochTest, EpochToMjdTtSuccess)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    // Start of TT day
    epoch.mjd     = 61340;
    epoch.psOfDay = ECT_PS_PER_DAY - 32184000000000ULL;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61341);
    EXPECT_EQ(ps_of_day, 0);

    epoch.mjd     = 61341;
    epoch.psOfDay = ECT_PS_PER_DAY - 32184000000000ULL;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61342);
    EXPECT_EQ(ps_of_day, 0);

    epoch.mjd     = -1001;
    epoch.psOfDay = ECT_PS_PER_DAY - 32184000000000ULL;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, -1000);
    EXPECT_EQ(ps_of_day, 0);

    // Start of minimum representable TAI day
    epoch.mjd     = INT32_MIN;
    epoch.psOfDay = 0;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, INT32_MIN);
    EXPECT_EQ(ps_of_day, 32ULL * ECT_PS_PER_SECOND + 184000000000ULL);

    // Middle of day
    epoch.mjd     = 61341;
    epoch.psOfDay = 45333ULL * ECT_PS_PER_SECOND + 789012345678ULL;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61341);
    EXPECT_EQ(ps_of_day, 45365ULL * ECT_PS_PER_SECOND + 973012345678ULL);

    // End of TAI day
    epoch.mjd     = 61341;
    epoch.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61342);
    EXPECT_EQ(ps_of_day, 32ULL * ECT_PS_PER_SECOND + 183999999999ULL);
}

TEST_F(EpochTest, EpochToMjdUtcSuccess)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    // Start of first UTC day with a leap second
    epoch.mjd     = 41317;
    epoch.psOfDay = 10ULL * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 41317);
    EXPECT_EQ(ps_of_day, 0);

    // End of the UTC day (last -leap- second) previous to the second day with a leap second
    epoch.mjd     = 41499;
    epoch.psOfDay = 10ULL * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 41498);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY);

    epoch.mjd     = 41499;
    epoch.psOfDay = 10ULL * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 41498);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY + ECT_PS_PER_SECOND - 1);

    // Start of last UTC day with a leap second
    epoch.mjd     = 57754;
    epoch.psOfDay = 37ULL * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 57754);
    EXPECT_EQ(ps_of_day, 0);

    // End of the UTC day (last -leap- second) previous to the last day with a leap second
    epoch.mjd     = 57754;
    epoch.psOfDay = 36ULL * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 57753);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY);

    epoch.mjd     = 57754;
    epoch.psOfDay = 36ULL * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 57753);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY + ECT_PS_PER_SECOND - 1);

    // Middle of day
    epoch.mjd     = 61341;
    epoch.psOfDay = 45333ULL * ECT_PS_PER_SECOND + 789012345678ULL;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61341);
    EXPECT_EQ(ps_of_day, 45296ULL * ECT_PS_PER_SECOND + 789012345678ULL);
}

TEST_F(EpochTest, EpochToMjdUtcSuccessAddPositiveLeapSecond)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    // We add a positive leap second entry and test the end of the UTC day previous to that day,
    // which is at 23:59:60

    ASSERT_EQ(ectLeapAdd(62000, 38), ECT_STATUS_OK);

    epoch.mjd     = 62000;
    epoch.psOfDay = 37ULL * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61999);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY);

    epoch.mjd     = 62000;
    epoch.psOfDay = 38ULL * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61999);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY + ECT_PS_PER_SECOND - 1);

    epoch.mjd     = 62000;
    epoch.psOfDay = 38ULL * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 62000);
    EXPECT_EQ(ps_of_day, 0);
}

TEST_F(EpochTest, EpochToMjdUtcSuccessAddNegativeLeapSecond)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    // We add a negative leap second entry and test the end of the UTC day previous to that day,
    // which is at 23:59:58 (23:59:59 is omitted)
    ASSERT_EQ(ectLeapAdd(63000, 36), ECT_STATUS_OK);

    epoch.mjd     = 62999;
    epoch.psOfDay = 37ULL * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 62999);
    EXPECT_EQ(ps_of_day, 0);

    epoch.mjd     = 63000;
    epoch.psOfDay = 36ULL * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 62999);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY - ECT_PS_PER_SECOND - 1);

    epoch.mjd     = 63000;
    epoch.psOfDay = 36ULL * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 63000);
    EXPECT_EQ(ps_of_day, 0);
}

TEST_F(EpochTest, EpochToMjdGpstSuccess)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    // Start of GPST day
    epoch.mjd     = 61341;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GPST, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61341);
    EXPECT_EQ(ps_of_day, 0);

    /* End of GPST day */
    epoch.mjd     = 61341;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GPST, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61340);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY - 1);

    /* GPST origin */
    epoch.mjd     = 44244;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GPST, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 44244);
    EXPECT_EQ(ps_of_day, 0);

    // Middle of day
    epoch.mjd     = 61341;
    epoch.psOfDay = 45319 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GPST, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61341);
    EXPECT_EQ(ps_of_day, 45300 * ECT_PS_PER_SECOND);

    // End of TAI day
    epoch.mjd     = 61341;
    epoch.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GPST, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61341);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY - 1 - 19 * ECT_PS_PER_SECOND);
}

TEST_F(EpochTest, EpochToMjdGstSuccess)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    // Start of GST day
    epoch.mjd     = 61341;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GST, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61341);
    EXPECT_EQ(ps_of_day, 0);

    /* End of GST day */
    epoch.mjd     = 61341;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GST, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61340);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY - 1);

    /* GST origin */
    epoch.mjd     = 51412;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GST, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 51412);
    EXPECT_EQ(ps_of_day, 0);

    // Middle of day
    epoch.mjd     = 61341;
    epoch.psOfDay = 45319 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GST, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61341);
    EXPECT_EQ(ps_of_day, 45300 * ECT_PS_PER_SECOND);

    // End of TAI day
    epoch.mjd     = 61341;
    epoch.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GST, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61341);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY - 1 - 19 * ECT_PS_PER_SECOND);
}

TEST_F(EpochTest, EpochToMjdBdtSuccess)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    // Start of BDT day
    epoch.mjd     = 61341;
    epoch.psOfDay = 33 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_BDT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61341);
    EXPECT_EQ(ps_of_day, 0);

    /* End of BDT day */
    epoch.mjd     = 61341;
    epoch.psOfDay = 33 * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_BDT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61340);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY - 1);

    /* BDT origin */
    epoch.mjd     = 53736;
    epoch.psOfDay = 33 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_BDT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 53736);
    EXPECT_EQ(ps_of_day, 0);

    // Middle of day
    epoch.mjd     = 61341;
    epoch.psOfDay = 45333 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_BDT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61341);
    EXPECT_EQ(ps_of_day, 45300 * ECT_PS_PER_SECOND);

    // End of TAI day
    epoch.mjd     = 61341;
    epoch.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_BDT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61341);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY - 1 - 33 * ECT_PS_PER_SECOND);
}

TEST_F(EpochTest, EpochToMjdGlotSuccess)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    // Start of first GLOT day with a leap second
    epoch.mjd     = 50082;
    epoch.psOfDay = 21 * ECT_PS_PER_HOUR + 29 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 50083);
    EXPECT_EQ(ps_of_day, 0);

    // End of the first GLOT day with a leap second
    epoch.mjd     = 50083;
    epoch.psOfDay = 21 * ECT_PS_PER_HOUR + 29 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 50083);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY);

    epoch.mjd     = 50083;
    epoch.psOfDay = 21 * ECT_PS_PER_HOUR + 29 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 50083);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY + ECT_PS_PER_SECOND - 1);

    // Start of the second GLOT day, next to the leap second day
    epoch.mjd     = 50083;
    epoch.psOfDay = 21 * ECT_PS_PER_HOUR + 29 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 50084);
    EXPECT_EQ(ps_of_day, 0);

    // Start of last GLOT day with a leap second
    epoch.mjd     = 57753;
    epoch.psOfDay = 21 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 57754);
    EXPECT_EQ(ps_of_day, 0);

    // End of the last GLOT day with a leap second
    epoch.mjd     = 57754;
    epoch.psOfDay = 21 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 57754);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY);

    epoch.mjd     = 57754;
    epoch.psOfDay = 21 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 57754);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY + ECT_PS_PER_SECOND - 1);

    // Middle of day
    epoch.mjd     = 61341;
    epoch.psOfDay = 45333 * ECT_PS_PER_SECOND + 789012345678ULL;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 61341);
    EXPECT_EQ(ps_of_day, (45333 - 37) * ECT_PS_PER_SECOND + 789012345678ULL + 3 * ECT_PS_PER_HOUR);
}

TEST_F(EpochTest, EpochToMjdGlotSuccessAddPositiveLeapSecond)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    // We add a positive leap second entry and test the end of the UTC day previous to that day,
    // which is at 23:59:60

    ASSERT_EQ(ectLeapAdd(62000, 38), ECT_STATUS_OK);

    epoch.mjd     = 61999;
    epoch.psOfDay = 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 62000);
    EXPECT_EQ(ps_of_day, 0);

    epoch.mjd     = 62000;
    epoch.psOfDay = 37 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 62000);
    EXPECT_EQ(ps_of_day, 3 * ECT_PS_PER_HOUR);

    epoch.mjd     = 62000;
    epoch.psOfDay = 37 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 62000);
    EXPECT_EQ(ps_of_day, 3 * ECT_PS_PER_HOUR + ECT_PS_PER_SECOND - 1);

    epoch.mjd     = 62000;
    epoch.psOfDay = 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 62000);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY + ECT_PS_PER_SECOND - 1);
}

TEST_F(EpochTest, EpochToMjdGlotSuccessAddNegativeLeapSecond)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    // We add a negative leap second entry and test the end of the UTC day previous to that day,
    // which is at 23:59:58 (23:59:59 is omitted)
    ASSERT_EQ(ectLeapAdd(63000, 36), ECT_STATUS_OK);

    epoch.mjd     = 62999;
    epoch.psOfDay = 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 63000);
    EXPECT_EQ(ps_of_day, 0);

    epoch.mjd     = 63000;
    epoch.psOfDay = 36 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 63000);
    EXPECT_EQ(ps_of_day, 3 * ECT_PS_PER_HOUR - ECT_PS_PER_SECOND);

    epoch.mjd     = 63000;
    epoch.psOfDay = 37 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 63000);
    EXPECT_EQ(ps_of_day, 3 * ECT_PS_PER_HOUR);

    epoch.mjd     = 63000;
    epoch.psOfDay = 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND - ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 63000);
    EXPECT_EQ(ps_of_day, ECT_PS_PER_DAY - ECT_PS_PER_SECOND - 1);

    epoch.mjd     = 63000;
    epoch.psOfDay = 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND - ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(mjd, 63001);
    EXPECT_EQ(ps_of_day, 0);
}

TEST_F(EpochTest, EpochToMjdTtOverflow)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    epoch.mjd     = INT32_MAX;
    epoch.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TT, &mjd, &ps_of_day), ECT_STATUS_OVERFLOW);

    epoch.mjd     = INT32_MAX;
    epoch.psOfDay = ECT_PS_PER_DAY - 32ULL * ECT_PS_PER_SECOND - 183999999999ULL;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TT, &mjd, &ps_of_day), ECT_STATUS_OVERFLOW);
}

TEST_F(EpochTest, EpochToMjdTaiUnnormalized)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    epoch.mjd     = 100;
    epoch.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TAI, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 0;
    epoch.psOfDay = ECT_PS_PER_DAY + 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TAI, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochToMjdTtUnnormalized)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    epoch.mjd     = 100;
    epoch.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TT, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 0;
    epoch.psOfDay = UINT64_MAX;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_TT, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochToMjdUtcUnnormalized)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    epoch.mjd     = 57754;
    epoch.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochToMjdGpstUnnormalized)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    epoch.mjd     = 100;
    epoch.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GPST, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 0;
    epoch.psOfDay = UINT64_MAX;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GPST, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochToMjdGstUnnormalized)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    epoch.mjd     = 100;
    epoch.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GST, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 0;
    epoch.psOfDay = UINT64_MAX;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GST, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochToMjdBdtUnnormalized)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    epoch.mjd     = 100;
    epoch.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_BDT, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 0;
    epoch.psOfDay = UINT64_MAX;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_BDT, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochToMjdGlotUnnormalized)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    epoch.mjd     = 100;
    epoch.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 0;
    epoch.psOfDay = UINT64_MAX;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GLOT, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochToMjdUtcBeforeFirstLeapSecondRejected)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    epoch.mjd     = 41316;
    epoch.psOfDay = 0;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 41317;
    epoch.psOfDay = 10ULL * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 0;
    epoch.psOfDay = 0;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UTC, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochToMjdGpstBeforeOriginRejected)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    epoch.mjd     = 44244;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND - 1;

    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GPST, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 44244;
    epoch.psOfDay = 0;

    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GPST, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 0;
    epoch.psOfDay = 0;

    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GPST, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochToMjdGstBeforeOriginRejected)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    epoch.mjd     = 51412;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND - 1;

    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GST, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 51412;
    epoch.psOfDay = 0;

    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GST, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 0;
    epoch.psOfDay = 0;

    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_GST, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochToMjdBdtBeforeOriginRejected)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    epoch.mjd     = 53736;
    epoch.psOfDay = 29 * ECT_PS_PER_SECOND - 1;

    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_BDT, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 53736;
    epoch.psOfDay = 0;

    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_BDT, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 0;
    epoch.psOfDay = 0;

    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_BDT, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochToMjdGlotBeforeOriginRejected)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    epoch.mjd     = 50083;
    epoch.psOfDay = 33 * ECT_PS_PER_SECOND - 1;

    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_BDT, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 50083;
    epoch.psOfDay = 0;

    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_BDT, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 0;
    epoch.psOfDay = 0;

    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_BDT, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(EpochTest, EpochToMjdUt1Rejected)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    epoch.mjd     = 100;
    epoch.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UT1, &mjd, &ps_of_day), ECT_STATUS_UNSUPPORTED_SCALE);
}
