#include <gtest/gtest.h>
#include <stddef.h>

#include "test_ectime.hpp"

#include "../src/ectimeinternal.h"
#include "ectime/ectime.h"


class DurationTest : public testing::Test { };

TEST_F(DurationTest, NullArguments)
{
    ect_duration_t duration, duration2, result;
    int comparison;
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
    ASSERT_EQ(ectDurationNormalize(NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationAdd(NULL, &duration2, &result), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationAdd(&duration, NULL, &result), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationAdd(&duration, &duration2, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationSub(NULL, &duration2, &result), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationSub(&duration, NULL, &result), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationSub(&duration, &duration2, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationNeg(NULL, &result), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationNeg(&duration, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationComp(NULL, &duration2, &comparison), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationComp(&duration, NULL, &comparison), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectDurationComp(&duration, &duration2, NULL), ECT_STATUS_NULL_ARGUMENT);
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
    EXPECT_EQ(duration, Duration(0, 0));

    duration = ectDurationFromPs(1);
    EXPECT_EQ(duration, Duration(0, 1));

    duration = ectDurationFromPs(-1);
    EXPECT_EQ(duration, Duration(-1, ECT_PS_PER_DAY - 1));

    duration = ectDurationFromPs((int64_t)ECT_PS_PER_DAY - 1);
    EXPECT_EQ(duration, Duration(0, ECT_PS_PER_DAY - 1));

    duration = ectDurationFromPs((int64_t)ECT_PS_PER_DAY);
    EXPECT_EQ(duration, Duration(1, 0));

    duration = ectDurationFromPs(-(int64_t)ECT_PS_PER_DAY);
    EXPECT_EQ(duration, Duration(-1, 0));

    duration = ectDurationFromPs(-(int64_t)ECT_PS_PER_DAY - 1);
    EXPECT_EQ(duration, Duration(-2, ECT_PS_PER_DAY - 1));

    duration = ectDurationFromPs(3 * (int64_t)ECT_PS_PER_DAY + 7);
    EXPECT_EQ(duration, Duration(3, 7));
}

TEST_F(DurationTest, DurationFromPartsSuccess)
{
    ect_duration_t duration;

    ASSERT_EQ(ectDurationFromParts(0, -1, &duration), ECT_STATUS_OK);
    EXPECT_EQ(duration, Duration(-1, ECT_PS_PER_DAY - 1));

    ASSERT_EQ(ectDurationFromParts(-1, -1, &duration), ECT_STATUS_OK);
    EXPECT_EQ(duration, Duration(-2, ECT_PS_PER_DAY - 1));

    ASSERT_EQ(ectDurationFromParts(0, ECT_PS_PER_DAY + 5, &duration), ECT_STATUS_OK);
    EXPECT_EQ(duration, Duration(1, 5));

    ASSERT_EQ(ectDurationFromParts(INT32_MIN, ECT_PS_PER_DAY + 5, &duration), ECT_STATUS_OK);
    EXPECT_EQ(duration, Duration(INT32_MIN + 1, 5));

    ASSERT_EQ(ectDurationFromParts(0, -ECT_PS_PER_DAY - 5, &duration), ECT_STATUS_OK);
    EXPECT_EQ(duration, Duration(-2, ECT_PS_PER_DAY - 5));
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
    EXPECT_EQ(duration, Duration(2, 3));

    duration.days    = -1;
    duration.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationToParts(&duration, &days, &ps_of_day), ECT_STATUS_OK);
    EXPECT_EQ(duration, Duration(-1, ECT_PS_PER_DAY - 1));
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

    duration.days    = -2;
    duration.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationNormalize(&duration), ECT_STATUS_OK);
    EXPECT_EQ(duration, Duration(-2, ECT_PS_PER_DAY - 1));

    duration.days    = 0;
    duration.psOfDay = ECT_PS_PER_DAY + 5;
    ASSERT_EQ(ectDurationNormalize(&duration), ECT_STATUS_OK);
    EXPECT_EQ(duration, Duration(1, 5));

    duration.days    = -3;
    duration.psOfDay = 3 * ECT_PS_PER_DAY + 9;
    ASSERT_EQ(ectDurationNormalize(&duration), ECT_STATUS_OK);
    EXPECT_EQ(duration, Duration(0, 9));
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

TEST_F(DurationTest, DurationAddSuccess)
{
    ect_duration_t a, b, result;

    // Positive day carry
    a.days    = 0;
    a.psOfDay = ECT_PS_PER_DAY - 1;
    b.days    = 0;
    b.psOfDay = 1;
    ASSERT_EQ(ectDurationAdd(&a, &b, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(1, 0));

    // Negative durations: -1ps + -1ps = -2ps
    a.days    = -1;
    a.psOfDay = ECT_PS_PER_DAY - 1;
    b.days    = -1;
    b.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationAdd(&a, &b, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(-1, ECT_PS_PER_DAY - 2));

    // Negative durations with negative day carry: (-1day-1ps) + (-2days-2ps) = -3days-3ps
    a.days    = -2;
    a.psOfDay = ECT_PS_PER_DAY - 1;
    b.days    = -3;
    b.psOfDay = ECT_PS_PER_DAY - 2;
    ASSERT_EQ(ectDurationAdd(&a, &b, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(-4, ECT_PS_PER_DAY - 3));

    // Durations cancels: (-1day-1ps) + (1day+1ps) = 0
    a.days    = -2;
    a.psOfDay = ECT_PS_PER_DAY - 1;
    b.days    = 1;
    b.psOfDay = 1;
    ASSERT_EQ(ectDurationAdd(&a, &b, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(0, 0));

    // Different signs but no carrying
    a.days    = 1;
    a.psOfDay = 0;
    b.days    = -1;
    b.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationAdd(&a, &b, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(0, ECT_PS_PER_DAY - 1));

    a.days    = -2;
    a.psOfDay = 5;
    b.days    = 0;
    b.psOfDay = 10;
    ASSERT_EQ(ectDurationAdd(&a, &b, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(-2, 15));
}

TEST_F(DurationTest, DurationAddOverflow)
{
    ect_duration_t a, b, result;

    // Minimum overflow
    a.days    = INT32_MAX;
    a.psOfDay = ECT_PS_PER_DAY - 1;
    b.days    = 0;
    b.psOfDay = 1;
    ASSERT_EQ(ectDurationAdd(&a, &b, &result), ECT_STATUS_OVERFLOW);

    a.days    = INT32_MIN;
    a.psOfDay = 0;
    b.days    = -1;
    b.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationAdd(&a, &b, &result), ECT_STATUS_OVERFLOW);

    // Maximum overflow
    a.days    = INT32_MAX;
    a.psOfDay = ECT_PS_PER_DAY - 1;
    b.days    = INT32_MAX;
    b.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationAdd(&a, &b, &result), ECT_STATUS_OVERFLOW);

    a.days    = INT32_MIN;
    a.psOfDay = 0;
    b.days    = INT32_MIN;
    b.psOfDay = 0;
    ASSERT_EQ(ectDurationAdd(&a, &b, &result), ECT_STATUS_OVERFLOW);
}

TEST_F(DurationTest, DurationAddUnnormalized)
{
    ect_duration_t a, b, result;

    a.days    = 0;
    a.psOfDay = ECT_PS_PER_DAY;
    b.days    = 0;
    b.psOfDay = 1;
    ASSERT_EQ(ectDurationAdd(&a, &b, &result), ECT_STATUS_OUT_OF_RANGE);

    a.days    = 0;
    a.psOfDay = 1;
    b.days    = 0;
    b.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectDurationAdd(&a, &b, &result), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(DurationTest, DurationSubSuccess)
{
    ect_duration_t a, b, result;

    // Zero - positive
    a.days    = 0;
    a.psOfDay = 0;
    b.days    = 0;
    b.psOfDay = 1;
    ASSERT_EQ(ectDurationSub(&a, &b, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(-1, ECT_PS_PER_DAY - 1));

    // Zero - negative
    a.days    = 0;
    a.psOfDay = 0;
    b.days    = -1;
    b.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationSub(&a, &b, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(0, 1));

    // Negative - positive without carry: (-1ps) - (-1ps) = -2ps
    a.days    = -1;
    a.psOfDay = ECT_PS_PER_DAY - 1;
    b.days    = 0;
    b.psOfDay = 1;
    ASSERT_EQ(ectDurationSub(&a, &b, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(-1, ECT_PS_PER_DAY - 2));

    // Negative - positive with carry: (-2days) - 1ps = -2days-1ps
    a.days    = -2;
    a.psOfDay = 0;
    b.days    = 0;
    b.psOfDay = 1;
    ASSERT_EQ(ectDurationSub(&a, &b, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(-3, ECT_PS_PER_DAY - 1));

    // Negative - negative with carry: (-2ps) - (-1ps) = -1ps
    a.days    = -1;
    a.psOfDay = ECT_PS_PER_DAY - 2;
    b.days    = -1;
    b.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationSub(&a, &b, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(-1, ECT_PS_PER_DAY - 1));

    // Negative - positive = whole negative day: -1ps - (1day-1ps) = -1day
    a.days    = -1;
    a.psOfDay = ECT_PS_PER_DAY - 1;
    b.days    = 0;
    b.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationSub(&a, &b, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(-1, 0));

    // Durations cancels
    a.days    = -1;
    a.psOfDay = 0;
    b.days    = -1;
    b.psOfDay = 0;
    ASSERT_EQ(ectDurationSub(&a, &b, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(0, 0));

    a.days    = -1;
    a.psOfDay = ECT_PS_PER_DAY - 1;
    b.days    = -1;
    b.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationSub(&a, &b, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(0, 0));
}

TEST_F(DurationTest, DurationSubOverflow)
{
    ect_duration_t a, b, result;

    // Minimum overflow
    a.days    = INT32_MAX;
    a.psOfDay = ECT_PS_PER_DAY - 1;
    b.days    = -1;
    b.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationSub(&a, &b, &result), ECT_STATUS_OVERFLOW);

    a.days    = INT32_MIN;
    a.psOfDay = 0;
    b.days    = 0;
    b.psOfDay = 1;
    ASSERT_EQ(ectDurationSub(&a, &b, &result), ECT_STATUS_OVERFLOW);

    // Maximum overflow
    a.days    = INT32_MAX;
    a.psOfDay = ECT_PS_PER_DAY - 1;
    b.days    = INT32_MIN;
    b.psOfDay = 0;
    ASSERT_EQ(ectDurationSub(&a, &b, &result), ECT_STATUS_OVERFLOW);

    a.days    = INT32_MIN;
    a.psOfDay = 0;
    b.days    = INT32_MAX;
    b.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationSub(&a, &b, &result), ECT_STATUS_OVERFLOW);
}

TEST_F(DurationTest, DurationSubUnnormalized)
{
    ect_duration_t a, b, result;

    a.days    = 0;
    a.psOfDay = ECT_PS_PER_DAY;
    b.days    = 0;
    b.psOfDay = 1;
    ASSERT_EQ(ectDurationSub(&a, &b, &result), ECT_STATUS_OUT_OF_RANGE);

    a.days    = 0;
    a.psOfDay = 1;
    b.days    = 0;
    b.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectDurationSub(&a, &b, &result), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(DurationTest, DurationNegSuccess)
{
    ect_duration_t a, result;

    a.days    = -1;
    a.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationNeg(&a, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(0, 1));

    a.days    = 0;
    a.psOfDay = 1;
    ASSERT_EQ(ectDurationNeg(&a, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(-1, ECT_PS_PER_DAY - 1));

    a.days    = -2;
    a.psOfDay = 5;
    ASSERT_EQ(ectDurationNeg(&a, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(1, ECT_PS_PER_DAY - 5));

    a.days    = 2;
    a.psOfDay = 5;
    ASSERT_EQ(ectDurationNeg(&a, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(-3, ECT_PS_PER_DAY - 5));

    a.days    = INT32_MIN;
    a.psOfDay = 5;
    ASSERT_EQ(ectDurationNeg(&a, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(INT32_MAX, ECT_PS_PER_DAY - 5));

    a.days    = INT32_MAX;
    a.psOfDay = 5;
    ASSERT_EQ(ectDurationNeg(&a, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(INT32_MIN, ECT_PS_PER_DAY - 5));

    a.days    = 5;
    a.psOfDay = 0;
    ASSERT_EQ(ectDurationNeg(&a, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(-5, 0));

    a.days    = 0;
    a.psOfDay = 0;
    ASSERT_EQ(ectDurationNeg(&a, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Duration(0, 0));
}

TEST_F(DurationTest, DurationNegOverflow)
{
    ect_duration_t a, result;

    // Negation can only overflow with negative input
    a.days    = INT32_MIN;
    a.psOfDay = 0;
    ASSERT_EQ(ectDurationNeg(&a, &result), ECT_STATUS_OVERFLOW);
}

TEST_F(DurationTest, DurationNegUnnormalized)
{
    ect_duration_t a, result;

    a.days    = 0;
    a.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectDurationNeg(&a, &result), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(DurationTest, DurationCompSuccess)
{
    ect_duration_t a, b;
    int comparison;

    // Comparison orders negative, zero and positive durations.
    b.days    = 0;
    b.psOfDay = 0;

    ASSERT_EQ(ectDurationComp(&b, &b, &comparison), ECT_STATUS_OK);
    EXPECT_EQ(comparison, 0);

    a.days    = -1;
    a.psOfDay = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectDurationComp(&a, &b, &comparison), ECT_STATUS_OK);
    EXPECT_EQ(comparison, -1);

    a.days    = 1;
    a.psOfDay = 0;
    ASSERT_EQ(ectDurationComp(&a, &b, &comparison), ECT_STATUS_OK);
    EXPECT_EQ(comparison, 1);

    // Comparison of positive durations
    a.days    = 2;
    a.psOfDay = 5;
    b.days    = 1;
    b.psOfDay = 0;
    ASSERT_EQ(ectDurationComp(&a, &b, &comparison), ECT_STATUS_OK);
    EXPECT_EQ(comparison, 1);

    a.days    = 1;
    a.psOfDay = 5;
    b.days    = 1;
    b.psOfDay = 6;
    ASSERT_EQ(ectDurationComp(&a, &b, &comparison), ECT_STATUS_OK);
    EXPECT_EQ(comparison, -1);

    a.days    = 1;
    a.psOfDay = ECT_PS_PER_DAY - 1;
    b.days    = 1;
    b.psOfDay = ECT_PS_PER_DAY - 2;
    ASSERT_EQ(ectDurationComp(&a, &b, &comparison), ECT_STATUS_OK);
    EXPECT_EQ(comparison, 1);

    // Comparison of negative durations
    a.days    = -2;
    a.psOfDay = 5;
    b.days    = -1;
    b.psOfDay = 0;
    ASSERT_EQ(ectDurationComp(&a, &b, &comparison), ECT_STATUS_OK);
    EXPECT_EQ(comparison, -1);

    a.days    = -1;
    a.psOfDay = ECT_PS_PER_DAY - 1;
    b.days    = -1;
    b.psOfDay = ECT_PS_PER_DAY - 2;
    ASSERT_EQ(ectDurationComp(&a, &b, &comparison), ECT_STATUS_OK);
    EXPECT_EQ(comparison, 1);
}

TEST_F(DurationTest, DurationCompUnnormalized)
{
    ect_duration_t a, b;
    int comparison;

    a.days    = 0;
    a.psOfDay = ECT_PS_PER_DAY;
    b.days    = 0;
    b.psOfDay = 1;
    ASSERT_EQ(ectDurationComp(&a, &b, &comparison), ECT_STATUS_OUT_OF_RANGE);

    a.days    = 0;
    a.psOfDay = 1;
    b.days    = 0;
    b.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectDurationComp(&a, &b, &comparison), ECT_STATUS_OUT_OF_RANGE);
}
