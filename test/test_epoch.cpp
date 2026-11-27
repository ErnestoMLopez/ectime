#include <gtest/gtest.h>

#include "test_ectime.hpp"

#include "../src/ectimeinternal.h"
#include "ectime/ectime.h"

class EpochTest : public EctimeTest, public testing::Test { };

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

    epoch.mjd     = 10;
    epoch.psOfDay = ECT_PS_PER_DAY + 5;
    ASSERT_EQ(ectEpochNormalize(&epoch), ECT_STATUS_OK);
    test_expect_epoch(epoch, 11, 5);

    epoch.mjd     = -3;
    epoch.psOfDay = 3 * ECT_PS_PER_DAY + 9;
    ASSERT_EQ(ectEpochNormalize(&epoch), ECT_STATUS_OK);
    test_expect_epoch(epoch, 0, 9);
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
    test_expect_epoch(result, 1002, 10);

    // Positive duration with carry
    duration.days    = 0;
    duration.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochAdd(&epoch, &duration, &result), ECT_STATUS_OK);
    test_expect_epoch(result, 1001, 4);

    // Negative duration
    duration.days    = -1;
    duration.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochAdd(&epoch, &duration, &result), ECT_STATUS_OK);
    test_expect_epoch(result, 1000, 4);

    // Negative duration with carry
    duration.days    = -1;
    duration.psOfDay = ECT_PS_PER_DAY - 10;
    ASSERT_EQ(ectEpochAdd(&epoch, &duration, &result), ECT_STATUS_OK);
    test_expect_epoch(result, 999, ECT_PS_PER_DAY - 5);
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
    test_expect_epoch(result, 998, 0);

    // Positive duration with carry
    duration.days    = 2;
    duration.psOfDay = 10;
    ASSERT_EQ(ectEpochSub(&epoch, &duration, &result), ECT_STATUS_OK);
    test_expect_epoch(result, 997, ECT_PS_PER_DAY - 5);

    // Negative duration
    duration.days    = -1;
    duration.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochSub(&epoch, &duration, &result), ECT_STATUS_OK);
    test_expect_epoch(result, 1000, 6);

    // Negative duration with carry
    duration.days    = -1;
    duration.psOfDay = 0;
    ASSERT_EQ(ectEpochSub(&epoch, &duration, &result), ECT_STATUS_OK);
    test_expect_epoch(result, 1001, 5);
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
    test_expect_duration(result, 0, ECT_PS_PER_DAY - 1);

    ASSERT_EQ(ectEpochDiff(&other_epoch, &epoch, &result), ECT_STATUS_OK);
    test_expect_duration(result, -1, 1);

    ASSERT_EQ(ectEpochDiff(&epoch, &epoch, &result), ECT_STATUS_OK);
    test_expect_duration(result, 0, 0);

    other_epoch.mjd     = 0;
    other_epoch.psOfDay = 0;
    ASSERT_EQ(ectEpochDiff(&epoch, &other_epoch, &result), ECT_STATUS_OK);
    test_expect_duration(result, 101, 4);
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
    test_expect_epoch(epoch, 100, ECT_PS_PER_DAY - 1);

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TAI, -100, 123, &epoch), ECT_STATUS_OK);
    test_expect_epoch(epoch, -100, 123);

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TAI, INT32_MAX, ECT_PS_PER_DAY - 1, &epoch), ECT_STATUS_OK);
    test_expect_epoch(epoch, INT32_MAX, ECT_PS_PER_DAY - 1);

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TAI, INT32_MIN, 0, &epoch), ECT_STATUS_OK);
    test_expect_epoch(epoch, INT32_MIN, 0);
}

TEST_F(EpochTest, EpochFromMjdTtSuccess)
{
    ect_epoch_t epoch;

    // Start of TT day
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TT, 61341, 0, &epoch), ECT_STATUS_OK);
    test_expect_epoch(epoch, 61340, ECT_PS_PER_DAY - 32184000000000ULL);

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TT, 61342, 0, &epoch), ECT_STATUS_OK);
    test_expect_epoch(epoch, 61341, ECT_PS_PER_DAY - 32184000000000ULL);

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TT, -1000, 0, &epoch), ECT_STATUS_OK);
    test_expect_epoch(epoch, -1001, ECT_PS_PER_DAY - 32184000000000ULL);

    // Start of minimum representable TAI day
    ASSERT_EQ(
            ectEpochFromMjd(
                    ECT_SCALE_TT,
                    INT32_MIN,
                    32ULL * ECT_PS_PER_SECOND + 184000000000ULL,
                    &epoch),
            ECT_STATUS_OK);
    test_expect_epoch(epoch, INT32_MIN, 0);

    // Middle of day
    ASSERT_EQ(
            ectEpochFromMjd(
                    ECT_SCALE_TT,
                    61341,
                    45365ULL * ECT_PS_PER_SECOND + 973012345678ULL,
                    &epoch),
            ECT_STATUS_OK);
    test_expect_epoch(epoch, 61341, 45333ULL * ECT_PS_PER_SECOND + 789012345678ULL);

    // End of TAI day
    ASSERT_EQ(
            ectEpochFromMjd(
                    ECT_SCALE_TT,
                    61342,
                    32ULL * ECT_PS_PER_SECOND + 183999999999ULL,
                    &epoch),
            ECT_STATUS_OK);
    test_expect_epoch(epoch, 61341, ECT_PS_PER_DAY - 1);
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

TEST_F(EpochTest, EpochToMjdUt1Rejected)
{
    ect_epoch_t epoch;
    int32_t mjd;
    uint64_t ps_of_day;

    epoch.mjd     = 100;
    epoch.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectEpochToMjd(&epoch, ECT_SCALE_UT1, &mjd, &ps_of_day), ECT_STATUS_UNSUPPORTED_SCALE);
}
