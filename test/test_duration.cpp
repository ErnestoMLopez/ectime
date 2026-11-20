#include <gtest/gtest.h>
#include <stddef.h>

#include "ectime/ectime.h"

#include "../src/ectimeinternal.h"

class DurationTest : public testing::Test {
protected:
    void test_expect_duration(ect_duration_t& duration, int32_t days, uint64_t ps_of_day)
    {
        EXPECT_EQ(duration.days, days);
        EXPECT_EQ(duration.psOfDay, ps_of_day);
    }
};

TEST_F(DurationTest, NullArguments)
{
    ect_duration_t duration, duration2, result;
    double seconds;
    int32_t days;
    uint64_t ps_of_day;

    ASSERT_EQ(ectDurationValidate(NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationToSeconds(NULL, &seconds), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationToSeconds(&duration, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationFromParts(0, 0, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationToParts(NULL, &days, &ps_of_day), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationToParts(&duration, NULL, &ps_of_day), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationToParts(&duration, &days, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationAdd(NULL, &duration2, &result), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationAdd(&duration, NULL, &result), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationAdd(&duration, &duration2, NULL), ECT_STATUS_NULL_ARGUMENT);
}

TEST(DurationInternalTest, DurationValidateMinMaxSuccess)
{
    ect_duration_t duration;

    duration.days    = INT32_MIN;
    duration.psOfDay = 0;
    EXPECT_EQ(ectDurationValidate(&duration), ECT_STATUS_OK);

    duration.days    = INT32_MAX;
    duration.psOfDay = ECT_PS_PER_DAY - 1;
    EXPECT_EQ(ectDurationValidate(&duration), ECT_STATUS_OK);
}

TEST(DurationInternalTest, DurationValidateOutOfRangeFailure)
{
    ect_duration_t duration;

    duration.days    = INT32_MAX;
    duration.psOfDay = ECT_PS_PER_DAY;
    EXPECT_EQ(ectDurationValidate(&duration), ECT_STATUS_OUT_OF_RANGE);

    duration.days    = INT32_MAX;
    duration.psOfDay = UINT64_MAX;
    EXPECT_EQ(ectDurationValidate(&duration), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(DurationTest, DurationFromPs)
{
    ect_duration_t duration;

    duration = ectDurationFromPs(0);
    test_expect_duration(duration, 0, 0);

    duration = ectDurationFromPs(1);
    test_expect_duration(duration, 0, 1);

    duration = ectDurationFromPs(-1);
    test_expect_duration(duration, -1, ECT_PS_PER_DAY - 1);

    duration = ectDurationFromPs((int64_t)ECT_PS_PER_DAY - 1);
    test_expect_duration(duration, 0, ECT_PS_PER_DAY - 1);

    duration = ectDurationFromPs((int64_t)ECT_PS_PER_DAY);
    test_expect_duration(duration, 1, 0);

    duration = ectDurationFromPs(-(int64_t)ECT_PS_PER_DAY);
    test_expect_duration(duration, -1, 0);

    duration = ectDurationFromPs(-(int64_t)ECT_PS_PER_DAY - 1);
    test_expect_duration(duration, -2, ECT_PS_PER_DAY - 1);

    duration = ectDurationFromPs(3 * (int64_t)ECT_PS_PER_DAY + 7);
    test_expect_duration(duration, 3, 7);
}

TEST_F(DurationTest, DurationFromPartsSuccess)
{
    ect_duration_t duration;

    ASSERT_EQ(ectDurationFromParts(0, -1, &duration), ECT_STATUS_OK);
    test_expect_duration(duration, -1, ECT_PS_PER_DAY - 1);

    ASSERT_EQ(ectDurationFromParts(-1, -1, &duration), ECT_STATUS_OK);
    test_expect_duration(duration, -2, ECT_PS_PER_DAY - 1);

    ASSERT_EQ(ectDurationFromParts(0, ECT_PS_PER_DAY + 5, &duration), ECT_STATUS_OK);
    test_expect_duration(duration, 1, 5);

    ASSERT_EQ(ectDurationFromParts(INT32_MIN, ECT_PS_PER_DAY + 5, &duration), ECT_STATUS_OK);
    test_expect_duration(duration, INT32_MIN + 1, 5);

    ASSERT_EQ(ectDurationFromParts(0, -ECT_PS_PER_DAY - 5, &duration), ECT_STATUS_OK);
    test_expect_duration(duration, -2, ECT_PS_PER_DAY - 5);
}

TEST_F(DurationTest, DurationFromPartsOverflow)
{
    ect_duration_t duration;

    ASSERT_EQ(ectDurationFromParts(INT32_MAX, ECT_PS_PER_DAY, &duration), ECT_STATUS_OVERFLOW);
    ASSERT_EQ(ectDurationFromParts(INT32_MIN, -ECT_PS_PER_DAY, &duration), ECT_STATUS_OVERFLOW);
    ASSERT_EQ(
            ectDurationFromParts(INT32_MAX - 1, 2 * ECT_PS_PER_DAY, &duration),
            ECT_STATUS_OVERFLOW);
    ASSERT_EQ(
            ectDurationFromParts(INT32_MIN + 1, -2 * ECT_PS_PER_DAY, &duration),
            ECT_STATUS_OVERFLOW);
}

TEST_F(DurationTest, DurationToPartsSuccess)
{
    ect_duration_t duration;
    int32_t days;
    uint64_t ps_of_day;

    duration.days    = 2;
    duration.psOfDay = 3;
    ASSERT_EQ(ectDurationToParts(&duration, &days, &ps_of_day), ECT_STATUS_OK);
    test_expect_duration(duration, 2, 3);

    duration.days    = -1;
    duration.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationToParts(&duration, &days, &ps_of_day), ECT_STATUS_OK);
    test_expect_duration(duration, -1, ECT_PS_PER_DAY - 1);
}

TEST_F(DurationTest, DurationToPartsUnnormalized)
{
    ect_duration_t duration;
    int32_t days;
    uint64_t ps_of_day;

    duration.days    = 0;
    duration.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectDurationToParts(&duration, &days, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);

    duration.days    = 0;
    duration.psOfDay = 2 * ECT_PS_PER_DAY;
    ASSERT_EQ(ectDurationToParts(&duration, &days, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(DurationTest, DurationToSecondsSuccessWholeSeconds)
{
    ect_duration_t duration;
    double seconds;

    duration.days    = 0;
    duration.psOfDay = 0;
    ASSERT_EQ(ectDurationToSeconds(&duration, &seconds), ECT_STATUS_OK);
    EXPECT_DOUBLE_EQ(seconds, 0);

    duration.days    = 2;
    duration.psOfDay = 0;
    ASSERT_EQ(ectDurationToSeconds(&duration, &seconds), ECT_STATUS_OK);
    EXPECT_DOUBLE_EQ(seconds, 2 * ECT_SECONDS_PER_DAY);

    duration.days    = 0;
    duration.psOfDay = ECT_PS_PER_SECOND;
    ASSERT_EQ(ectDurationToSeconds(&duration, &seconds), ECT_STATUS_OK);
    EXPECT_DOUBLE_EQ(seconds, 1);

    duration.days    = INT32_MAX;
    duration.psOfDay = 0;
    ASSERT_EQ(ectDurationToSeconds(&duration, &seconds), ECT_STATUS_OK);
    EXPECT_DOUBLE_EQ(seconds, 185542587100800.0);

    duration.days    = INT32_MIN;
    duration.psOfDay = 0;
    ASSERT_EQ(ectDurationToSeconds(&duration, &seconds), ECT_STATUS_OK);
    EXPECT_DOUBLE_EQ(seconds, -185542587187200.0);
}

TEST_F(DurationTest, DurationToSecondsSuccessSubSecond)
{
    ect_duration_t duration;
    double seconds;

    duration.days    = 0;
    duration.psOfDay = 1;
    ASSERT_EQ(ectDurationToSeconds(&duration, &seconds), ECT_STATUS_OK);
    EXPECT_DOUBLE_EQ(seconds, 1e-12);

    duration.days    = 0;
    duration.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationToSeconds(&duration, &seconds), ECT_STATUS_OK);
    EXPECT_NEAR(seconds, ECT_SECONDS_PER_DAY, 1e-9);

    duration.days    = -1;
    duration.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationToSeconds(&duration, &seconds), ECT_STATUS_OK);
    EXPECT_NEAR(seconds, -1e-12, 1e-15);

    duration.days    = -2;
    duration.psOfDay = 5;
    ASSERT_EQ(ectDurationToSeconds(&duration, &seconds), ECT_STATUS_OK);
    EXPECT_NEAR(seconds, -2 * ECT_SECONDS_PER_DAY, 1e-9);
}

TEST_F(DurationTest, DurationToSecondsUnnormalized)
{
    ect_duration_t duration;
    double seconds;

    duration.days    = 0;
    duration.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectDurationToSeconds(&duration, &seconds), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(DurationTest, DurationNormalizeSuccess)
{
    ect_duration_t duration;

    duration.days    = 0;
    duration.psOfDay = ECT_PS_PER_DAY + 5;
    ASSERT_EQ(ectDurationNormalize(&duration), ECT_STATUS_OK);
    test_expect_duration(duration, 1, 5);

    duration.days    = -3;
    duration.psOfDay = 3 * ECT_PS_PER_DAY + 9;
    ASSERT_EQ(ectDurationNormalize(&duration), ECT_STATUS_OK);
    test_expect_duration(duration, 0, 9);
}

TEST_F(DurationTest, DurationNormalizeOverflow)
{
    ect_duration_t duration;

    duration.days    = INT32_MAX;
    duration.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectDurationNormalize(&duration), ECT_STATUS_OVERFLOW);

    duration.days    = INT32_MAX;
    duration.psOfDay = 2 * ECT_PS_PER_DAY;
    ASSERT_EQ(ectDurationNormalize(&duration), ECT_STATUS_OVERFLOW);
}
