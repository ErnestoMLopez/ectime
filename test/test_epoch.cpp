#include <gtest/gtest.h>

#include "../src/ectimeinternal.h"
#include "ectime/ectime.h"

class EpochTest : public testing::Test {
protected:
    void test_expect_duration(ect_duration_t& duration, int32_t days, uint64_t ps_of_day)
    {
        EXPECT_EQ(duration.days, days);
        EXPECT_EQ(duration.psOfDay, ps_of_day);
    }

    void test_expect_epoch(ect_epoch_t& epoch, int32_t mjd, uint64_t ps_of_day)
    {
        EXPECT_EQ(epoch.mjd, mjd);
        EXPECT_EQ(epoch.psOfDay, ps_of_day);
    }
};

TEST_F(EpochTest, NullArguments)
{
    ect_epoch_t epoch, epoch2, result;
    ect_duration_t duration;
    int comparison;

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
