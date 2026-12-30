#include <gtest/gtest.h>

#include "test_ectime.hpp"

#include "../src/ectimeinternal.h"
#include "ectime/ectime.h"

class CalendarTest : public ::testing::Test {
    void SetUp(void) override
    {
        ectLeapReset();
    }
};

class ParameterizedByContinuousTimeScale : public ::testing::TestWithParam<ect_time_scale_t> {
    void SetUp(void) override
    {
        ectLeapReset();
    }
};

TEST(CalendarInternalTest, ValidateSuccessAtBoundariesAndLeapSeconds)
{
    Calendar calendar = Calendar(1, 1, 1, 0, 0, 0, 0);

    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_OK);

    calendar.set(9999, 12, 31, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_OK);

    calendar.set(2024, 2, 29, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_OK);

    calendar.set(2016, 12, 31, 23, 59, 60, 0);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_OK);
}

TEST(CalendarInternalTest, ValidateInvalidFields)
{
    // Invalid months
    Calendar calendar = Calendar(2026, 0, 1, 0, 0, 0, 0);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_INVALID_CALENDAR);

    calendar.set(2026, 13, 1, 0, 0, 0, 0);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_INVALID_CALENDAR);

    // Invalid days
    calendar.set(2026, 1, 0, 0, 0, 0, 0);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_INVALID_CALENDAR);

    calendar.set(2023, 2, 29, 0, 0, 0, 0);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_INVALID_CALENDAR);

    calendar.set(2026, 1, 32, 0, 0, 0, 0);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_INVALID_CALENDAR);

    // Invalid hour
    calendar.set(2026, 1, 1, 24, 0, 0, 0);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_INVALID_CALENDAR);

    // Invalid minute
    calendar.set(2026, 1, 1, 0, 60, 0, 0);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_INVALID_CALENDAR);

    // Invalid second
    calendar.set(2026, 1, 1, 0, 0, 61, 0);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_INVALID_CALENDAR);

    // Invalid psOfSecond
    calendar.set(2026, 1, 1, 0, 0, 0, ECT_PS_PER_SECOND);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_INVALID_CALENDAR);
}

TEST(CalendarInternalTest, ValidateOutOfRangeYear)
{
    Calendar calendar = Calendar(INT32_MIN, 1, 1, 0, 0, 0, 0);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_OUT_OF_RANGE);

    calendar.set(ECT_MIN_CALENDAR_YEAR - 1, 1, 1, 0, 0, 0, 0);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_OUT_OF_RANGE);

    calendar.set(ECT_MIN_CALENDAR_YEAR, 1, 1, 0, 0, 0, 0);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_OK);

    calendar.set(ECT_MAX_CALENDAR_YEAR, 12, 31, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_OK);

    calendar.set(ECT_MAX_CALENDAR_YEAR + 1, 1, 1, 0, 0, 0, 0);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_OUT_OF_RANGE);

    calendar.set(INT32_MAX, 12, 31, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    EXPECT_EQ(ectCalendarValidate(&calendar), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(CalendarTest, NullArguments)
{
    ect_epoch_t epoch;
    ect_calendar_t calendar;

    EXPECT_EQ(ectCalendarValidate(NULL), ECT_STATUS_NULL_ARGUMENT);
    EXPECT_EQ(ectEpochToCalendar(NULL, ECT_SCALE_TAI, &calendar), ECT_STATUS_NULL_ARGUMENT);
    EXPECT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TAI, NULL), ECT_STATUS_NULL_ARGUMENT);
    EXPECT_EQ(ectEpochFromCalendar(NULL, ECT_SCALE_TAI, &epoch), ECT_STATUS_NULL_ARGUMENT);
    EXPECT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, NULL), ECT_STATUS_NULL_ARGUMENT);
}

TEST_F(CalendarTest, EpochFromCalendarInvalidFields)
{
    ect_epoch_t epoch;

    // Invalid months
    Calendar calendar = Calendar(2026, 0, 1, 0, 0, 0, 0);
    EXPECT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar.set(2026, 13, 1, 0, 0, 0, 0);
    EXPECT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_INVALID_CALENDAR);

    // Invalid days
    calendar.set(2026, 1, 0, 0, 0, 0, 0);
    EXPECT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar.set(2023, 2, 29, 0, 0, 0, 0);
    EXPECT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar.set(2026, 1, 32, 0, 0, 0, 0);
    EXPECT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_INVALID_CALENDAR);

    // Invalid hour
    calendar.set(2026, 1, 1, 24, 0, 0, 0);
    EXPECT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_INVALID_CALENDAR);

    // Invalid minute
    calendar.set(2026, 1, 1, 0, 60, 0, 0);
    EXPECT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_INVALID_CALENDAR);

    // Invalid second
    calendar.set(2026, 1, 1, 0, 0, 61, 0);
    EXPECT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_INVALID_CALENDAR);

    // Invalid psOfSecond
    calendar.set(2026, 1, 1, 0, 0, 0, ECT_PS_PER_SECOND);
    EXPECT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_INVALID_CALENDAR);
}

TEST_F(CalendarTest, EpochFromCalendarOutOfRangeYears)
{
    ect_epoch_t epoch;

    Calendar calendar = Calendar(INT32_MIN, 1, 1, 0, 0, 0, 0);
    EXPECT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_OUT_OF_RANGE);

    calendar.set(ECT_MIN_CALENDAR_YEAR - 1, 1, 1, 0, 0, 0, 0);
    EXPECT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_OUT_OF_RANGE);

    calendar.set(ECT_MAX_CALENDAR_YEAR + 1, 1, 1, 0, 0, 0, 0);
    EXPECT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_OUT_OF_RANGE);

    calendar.set(INT32_MAX, 12, 31, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    EXPECT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(CalendarTest, EpochFromCalendarSuccessYearRangeBoundaries)
{
    ect_epoch_t epoch;

    Calendar calendar = Calendar(1, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(ECT_MIN_CALENDAR_MJD, 0));

    calendar = Calendar(9999, 12, 31, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(ECT_MAX_CALENDAR_MJD, ECT_PS_PER_DAY - 1));
}

TEST_F(CalendarTest, EpochFromCalendarTaiStartOfDaySuccess)
{
    ect_epoch_t epoch;

    Calendar calendar = Calendar(1858, 11, 17, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(0, 0));

    calendar = Calendar(1970, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(40587, 0));

    calendar = Calendar(1996, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50083, 0));

    calendar = Calendar(2000, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(51544, 0));

    calendar = Calendar(2024, 2, 29, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(60369, 0));

    calendar = Calendar(2026, 10, 28, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 0));
}

TEST_F(CalendarTest, EpochFromCalendarTtSuccess)
{
    ect_epoch_t epoch;

    Calendar calendar = Calendar(2026, 10, 28, 12, 36, 5, 973012345678ULL);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 45333789012345678ULL));

    calendar = Calendar(2026, 10, 28, 0, 0, 32, 184000000000ULL);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 0));

    calendar = Calendar(2026, 10, 28, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_TT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61340, ECT_PS_PER_DAY - 32 * ECT_PS_PER_SECOND - 184000000000ULL));
}

TEST_F(CalendarTest, EpochFromCalendarUtcSuccessNominalDay)
{
    ect_epoch_t epoch;

    Calendar calendar = Calendar(2026, 10, 28, 12, 34, 56, 789012345678ULL);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 45333 * ECT_PS_PER_SECOND + 789012345678ULL));

    calendar = Calendar(2027, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 37 * ECT_PS_PER_SECOND));

    calendar = Calendar(2026, 10, 28, 23, 58, 59, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 86376 * ECT_PS_PER_SECOND));

    calendar = Calendar(2026, 10, 28, 23, 59, 58, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61342, 35 * ECT_PS_PER_SECOND));

    calendar = Calendar(2026, 10, 28, 23, 59, 59, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61342, 36 * ECT_PS_PER_SECOND));
}

TEST_F(CalendarTest, EpochFromCalendarUtcInvalidNominalDay)
{
    ect_epoch_t epoch;

    Calendar calendar = Calendar(2026, 10, 28, 23, 59, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar = Calendar(2026, 10, 28, 23, 58, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar = Calendar(2026, 10, 28, 12, 59, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar = Calendar(2027, 1, 1, 23, 59, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar = Calendar(1971, 12, 31, 23, 59, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_INVALID_CALENDAR);
}

TEST_F(CalendarTest, EpochFromCalendarUtcSuccessPositiveLeapSecond)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectLeapAdd(61406, 38), ECT_STATUS_OK);

    Calendar calendar = Calendar(2026, 12, 31, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61405, 37 * ECT_PS_PER_SECOND));

    calendar = Calendar(2026, 12, 31, 23, 59, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 37 * ECT_PS_PER_SECOND));

    calendar = Calendar(2026, 12, 31, 23, 59, 60, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 37 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1));

    calendar = Calendar(2027, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 38 * ECT_PS_PER_SECOND));
}

TEST_F(CalendarTest, EpochFromCalendarUtcInvalidPositiveLeapSecond)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectLeapAdd(61406, 38), ECT_STATUS_OK);

    Calendar calendar = Calendar(2026, 12, 31, 23, 59, 60, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);

    calendar = Calendar(2026, 12, 31, 23, 59, 61, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_INVALID_CALENDAR);
}

TEST_F(CalendarTest, EpochFromCalendarUtcSuccessNegativeLeapSecond)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);

    Calendar calendar = Calendar(2026, 12, 31, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61405, 37 * ECT_PS_PER_SECOND));

    calendar = Calendar(2026, 12, 31, 23, 59, 58, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 35 * ECT_PS_PER_SECOND));

    calendar = Calendar(2026, 12, 31, 23, 59, 58, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 35 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1));

    calendar = Calendar(2027, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 36 * ECT_PS_PER_SECOND));
}

TEST_F(CalendarTest, EpochFromCalendarUtcInvalidNegativeLeapSecond)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);


    Calendar calendar = Calendar(2026, 12, 31, 23, 59, 58, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);

    calendar = Calendar(2026, 12, 31, 23, 59, 59, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_INVALID_CALENDAR);
}

TEST_F(CalendarTest, EpochFromCalendarUtcOutOfRange)
{
    ect_epoch_t epoch;

    Calendar calendar = Calendar(1971, 12, 31, 23, 59, 59, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(CalendarTest, EpochFromCalendarOutOfRangeGnssTimeScales)
{
    ect_epoch_t epoch;

    Calendar calendar = Calendar(1980, 1, 5, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GPST, &epoch), ECT_STATUS_OUT_OF_RANGE);

    calendar = Calendar(1999, 8, 21, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GST, &epoch), ECT_STATUS_OUT_OF_RANGE);

    calendar = Calendar(2005, 12, 31, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_BDT, &epoch), ECT_STATUS_OUT_OF_RANGE);

    calendar = Calendar(1995, 12, 31, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_P(ParameterizedByContinuousTimeScale, EpochFromCalendarRejectLeapSecond)
{
    ect_epoch_t epoch;
    ect_time_scale_t scale = GetParam();

    Calendar calendar = Calendar(2026, 10, 28, 23, 59, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, scale, &epoch), ECT_STATUS_INVALID_CALENDAR);
}

TEST_F(CalendarTest, EpochFromCalendarGnssTimeScalesOrigin)
{
    ect_epoch_t epoch;

    // GNSS calendars represent the elapsed time since its timescale origin in a civil date form, so
    // its origin is the start of day, even if it is 19 or 33 seconds after TAI midnight, or even
    // worse, 3 hours before UTC midnight for the GLONASS case.

    Calendar calendar = Calendar(1980, 1, 6, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GPST, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(44244, 19 * ECT_PS_PER_SECOND));

    calendar = Calendar(1999, 8, 22, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GST, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(51412, 19 * ECT_PS_PER_SECOND));

    calendar = Calendar(2006, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_BDT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(53736, 33 * ECT_PS_PER_SECOND));

    calendar = Calendar(1996, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50082, 21 * ECT_PS_PER_HOUR + 29 * ECT_PS_PER_SECOND));
}

TEST_F(CalendarTest, EpochFromCalendarGlotSuccessNominalDay)
{
    ect_epoch_t epoch;

    Calendar calendar = Calendar(1996, 1, 2, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50083, 21 * ECT_PS_PER_HOUR + 30 * ECT_PS_PER_SECOND));

    calendar = Calendar(1996, 1, 2, 3, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50084, 30 * ECT_PS_PER_SECOND));

    calendar = Calendar(2026, 10, 28, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61340, 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND));

    calendar = Calendar(2026, 10, 28, 23, 59, 59, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 21 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND));
}

TEST_F(CalendarTest, EpochFromCalendarGlotInvalidNominalDay)
{
    ect_epoch_t epoch;

    Calendar calendar = Calendar(1996, 1, 2, 2, 59, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar = Calendar(1996, 1, 2, 2, 58, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar = Calendar(1996, 1, 2, 23, 59, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar = Calendar(2027, 1, 1, 2, 59, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar = Calendar(2027, 1, 1, 23, 59, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar = Calendar(1995, 12, 31, 2, 59, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(CalendarTest, EpochFromCalendarGlotSuccessPositiveLeapSecond)
{
    ect_epoch_t epoch;

    Calendar calendar = Calendar(1996, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50082, 21 * ECT_PS_PER_HOUR + 29 * ECT_PS_PER_SECOND));

    calendar = Calendar(1996, 1, 1, 2, 59, 59, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50083, 28 * ECT_PS_PER_SECOND));

    calendar = Calendar(1996, 1, 1, 2, 59, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50083, 29 * ECT_PS_PER_SECOND));

    calendar = Calendar(1996, 1, 1, 2, 59, 60, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50083, 30 * ECT_PS_PER_SECOND - 1));

    calendar = Calendar(1996, 1, 1, 3, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50083, 30 * ECT_PS_PER_SECOND));

    calendar = Calendar(1996, 1, 1, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50083, 21 * ECT_PS_PER_HOUR + 30 * ECT_PS_PER_SECOND - 1));

    calendar = Calendar(1996, 1, 2, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50083, 21 * ECT_PS_PER_HOUR + 30 * ECT_PS_PER_SECOND));


    ASSERT_EQ(ectLeapAdd(61406, 38), ECT_STATUS_OK);

    calendar = Calendar(2027, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61405, 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND));

    calendar = Calendar(2027, 1, 1, 2, 59, 59, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 36 * ECT_PS_PER_SECOND));

    calendar = Calendar(2027, 1, 1, 2, 59, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 37 * ECT_PS_PER_SECOND));

    calendar = Calendar(2027, 1, 1, 2, 59, 60, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 38 * ECT_PS_PER_SECOND - 1));

    calendar = Calendar(2027, 1, 1, 3, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 38 * ECT_PS_PER_SECOND));

    calendar = Calendar(2027, 1, 1, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 21 * ECT_PS_PER_HOUR + 38 * ECT_PS_PER_SECOND - 1));

    calendar = Calendar(2027, 1, 2, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 21 * ECT_PS_PER_HOUR + 38 * ECT_PS_PER_SECOND));
}

TEST_F(CalendarTest, EpochFromCalendarGlotInvalidPositiveLeapSecond)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectLeapAdd(61406, 38), ECT_STATUS_OK);

    Calendar calendar = Calendar(2027, 1, 1, 2, 59, 60, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);

    calendar = Calendar(2027, 1, 1, 2, 59, 61, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar = Calendar(2027, 1, 1, 23, 59, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_INVALID_CALENDAR);
}

TEST_F(CalendarTest, EpochFromCalendarGlotNegativePositiveLeapSecond)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);

    Calendar calendar = Calendar(2027, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61405, 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND));

    calendar = Calendar(2027, 1, 1, 2, 59, 58, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 35 * ECT_PS_PER_SECOND));

    calendar = Calendar(2027, 1, 1, 2, 59, 58, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 36 * ECT_PS_PER_SECOND - 1));

    calendar = Calendar(2027, 1, 1, 3, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 36 * ECT_PS_PER_SECOND));

    calendar = Calendar(2027, 1, 1, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 21 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND - 1));

    calendar = Calendar(2027, 1, 2, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 21 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND));
}

TEST_F(CalendarTest, EpochFromCalendarGlotInvalidNegativeLeapSecond)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);

    Calendar calendar = Calendar(2027, 1, 1, 2, 59, 58, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);

    calendar = Calendar(2027, 1, 1, 2, 59, 59, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar = Calendar(2027, 1, 1, 2, 59, 59, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar = Calendar(2027, 1, 1, 2, 59, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar = Calendar(2027, 1, 1, 2, 59, 60, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar = Calendar(2027, 1, 1, 23, 59, 59, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);

    calendar = Calendar(2027, 1, 1, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
}

TEST_F(CalendarTest, EpochFromCalendarUt1Unsupported)
{
    ect_epoch_t epoch;

    Calendar calendar = Calendar(1980, 1, 6, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UT1, &epoch), ECT_STATUS_UNSUPPORTED_SCALE);
}


TEST_F(CalendarTest, EpochToCalendarSuccessYearRangeBoundaries)
{
    ect_calendar_t calendar;

    Epoch epoch = Epoch(ECT_MIN_CALENDAR_MJD, 0);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TAI, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(1, 1, 1, 0, 0, 0, 0));

    epoch = Epoch(ECT_MAX_CALENDAR_MJD, ECT_PS_PER_DAY - 1);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TAI, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(9999, 12, 31, 23, 59, 59, ECT_PS_PER_SECOND - 1));
}

TEST_F(CalendarTest, EpochToCalendarOutOfRangeYears)
{
    ect_epoch_t epoch;
    ect_calendar_t calendar;

    ASSERT_EQ(
            ectEpochFromMjd(ECT_SCALE_TAI, ECT_MIN_CALENDAR_MJD - 1, ECT_PS_PER_DAY - 1, &epoch),
            ECT_STATUS_OK);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TAI, &calendar), ECT_STATUS_OUT_OF_RANGE);

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TAI, ECT_MAX_CALENDAR_MJD + 1, 0, &epoch), ECT_STATUS_OK);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TAI, &calendar), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(CalendarTest, EpochToCalendarTaiStartOfDaySuccess)
{
    ect_calendar_t calendar;

    Epoch epoch = Epoch(0, 0);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TAI, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(1858, 11, 17, 0, 0, 0, 0));

    epoch = Epoch(40587, 0);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TAI, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(1970, 1, 1, 0, 0, 0, 0));

    epoch = Epoch(50083, 0);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TAI, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(1996, 1, 1, 0, 0, 0, 0));

    epoch = Epoch(51544, 0);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TAI, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2000, 1, 1, 0, 0, 0, 0));

    epoch = Epoch(60369, 0);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TAI, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2024, 2, 29, 0, 0, 0, 0));

    epoch = Epoch(61341, 0);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TAI, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 10, 28, 0, 0, 0, 0));
}

TEST_F(CalendarTest, EpochToCalendarTtSuccess)
{
    ect_calendar_t calendar;

    Epoch epoch = Epoch(61341, 45333789012345678ULL);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 10, 28, 12, 36, 5, 973012345678ULL));

    epoch = Epoch(61341, 0);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 10, 28, 0, 0, 32, 184000000000ULL));

    epoch = Epoch(61340, ECT_PS_PER_DAY - 32 * ECT_PS_PER_SECOND - 184000000000ULL);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 10, 28, 0, 0, 0, 0));
}

TEST_F(CalendarTest, EpochToCalendarTtOverflow)
{
    ect_calendar_t calendar;

    Epoch epoch = Epoch(INT32_MAX, ECT_PS_PER_DAY - 1);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TT, &calendar), ECT_STATUS_OVERFLOW);
}

TEST_F(CalendarTest, EpochToCalendarUtcSuccessNominalDay)
{
    ect_calendar_t calendar;

    Epoch epoch = Epoch(61341, 45333 * ECT_PS_PER_SECOND + 789012345678ULL);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_UTC, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 10, 28, 12, 34, 56, 789012345678ULL));

    epoch = Epoch(61406, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_UTC, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 0, 0, 0, 0));
}

TEST_F(CalendarTest, EpochToCalendarUtcSuccessPositiveLeapSecond)
{
    ect_calendar_t calendar;


    ASSERT_EQ(ectLeapAdd(61406, 38), ECT_STATUS_OK);

    Epoch epoch = Epoch(61405, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_UTC, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 12, 31, 0, 0, 0, 0));

    epoch = Epoch(61406, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_UTC, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 12, 31, 23, 59, 60, 0));

    epoch = Epoch(61406, 37 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_UTC, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 12, 31, 23, 59, 60, ECT_PS_PER_SECOND - 1));

    epoch = Epoch(61406, 38 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_UTC, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 0, 0, 0, 0));
}

TEST_F(CalendarTest, EpochToCalendarUtcSuccessNegativeLeapSecond)
{
    ect_calendar_t calendar;


    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);

    Epoch epoch = Epoch(61405, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_UTC, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 12, 31, 0, 0, 0, 0));

    epoch = Epoch(61406, 35 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_UTC, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 12, 31, 23, 59, 58, 0));

    epoch = Epoch(61406, 35 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_UTC, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 12, 31, 23, 59, 58, ECT_PS_PER_SECOND - 1));

    epoch = Epoch(61406, 36 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_UTC, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 0, 0, 0, 0));
}

TEST_F(CalendarTest, EpochToCalendarUtcOutOfRange)
{
    ect_calendar_t calendar;

    Epoch epoch = Epoch(0, 0);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_UTC, &calendar), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(CalendarTest, EpochToCalendarUtcLeapSecondOutsideCalendarRange)
{
    ect_calendar_t calendar;

    ASSERT_EQ(ectLeapAdd(ECT_MAX_CALENDAR_MJD + 2, 38), ECT_STATUS_OK);

    Epoch epoch = Epoch(ECT_MAX_CALENDAR_MJD + 2, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_UTC, &calendar), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(CalendarTest, EpochToCalendarGnssTimeScalesOrigin)
{
    ect_calendar_t calendar;

    Epoch epoch = Epoch(44244, 19 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GPST, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(1980, 1, 6, 0, 0, 0, 0));

    epoch = Epoch(51412, 19 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GST, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(1999, 8, 22, 0, 0, 0, 0));

    epoch = Epoch(53736, 33 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_BDT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2006, 1, 1, 0, 0, 0, 0));

    epoch = Epoch(50082, 21 * ECT_PS_PER_HOUR + 29 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(1996, 1, 1, 0, 0, 0, 0));
}

TEST_F(CalendarTest, EpochToCalendarOutOfRangeGnssTimeScales)
{
    ect_calendar_t calendar;

    Epoch epoch = Epoch(44244, 19 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GPST, &calendar), ECT_STATUS_OUT_OF_RANGE);

    epoch = Epoch(51412, 19 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GST, &calendar), ECT_STATUS_OUT_OF_RANGE);

    epoch = Epoch(53736, 33 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_BDT, &calendar), ECT_STATUS_OUT_OF_RANGE);

    epoch = Epoch(50082, 21 * ECT_PS_PER_HOUR + 29 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(CalendarTest, EpochToCalendarGlotSuccessNominalDay)
{
    ect_calendar_t calendar;

    Epoch epoch = Epoch(50083, 21 * ECT_PS_PER_HOUR + 30 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(1996, 1, 2, 0, 0, 0, 0));

    epoch = Epoch(50084, 30 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(1996, 1, 2, 3, 0, 0, 0));

    epoch = Epoch(61340, 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 10, 28, 0, 0, 0, 0));

    epoch = Epoch(61341, 21 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 10, 28, 23, 59, 59, 0));
}

TEST_F(CalendarTest, EpochToCalendarGlotSuccessPositiveLeapSecond)
{
    ect_calendar_t calendar;

    Epoch epoch = Epoch(50082, 21 * ECT_PS_PER_HOUR + 29 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(1996, 1, 1, 0, 0, 0, 0));

    epoch = Epoch(50083, 28 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(1996, 1, 1, 2, 59, 59, 0));

    epoch = Epoch(50083, 29 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(1996, 1, 1, 2, 59, 60, 0));

    epoch = Epoch(50083, 30 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(1996, 1, 1, 2, 59, 60, ECT_PS_PER_SECOND - 1));

    epoch = Epoch(50083, 30 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(1996, 1, 1, 3, 0, 0, 0));

    epoch = Epoch(50083, 21 * ECT_PS_PER_HOUR + 30 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(1996, 1, 1, 23, 59, 59, ECT_PS_PER_SECOND - 1));

    epoch = Epoch(50083, 21 * ECT_PS_PER_HOUR + 30 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(1996, 1, 2, 0, 0, 0, 0));


    ASSERT_EQ(ectLeapAdd(61406, 38), ECT_STATUS_OK);

    epoch = Epoch(61405, 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 0, 0, 0, 0));

    epoch = Epoch(61406, 36 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 2, 59, 59, 0));

    epoch = Epoch(61406, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 2, 59, 60, 0));

    epoch = Epoch(61406, 38 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 2, 59, 60, ECT_PS_PER_SECOND - 1));

    epoch = Epoch(61406, 38 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 3, 0, 0, 0));

    epoch = Epoch(61406, 21 * ECT_PS_PER_HOUR + 38 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 23, 59, 59, ECT_PS_PER_SECOND - 1));

    epoch = Epoch(61406, 21 * ECT_PS_PER_HOUR + 38 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 2, 0, 0, 0, 0));
}

TEST_F(CalendarTest, EpochToCalendarGlotSuccessNegativeLeapSecond)
{
    ect_calendar_t calendar;

    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);

    Epoch epoch = Epoch(61405, 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 0, 0, 0, 0));

    epoch = Epoch(61406, 35 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 2, 59, 58, 0));

    epoch = Epoch(61406, 36 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 2, 59, 58, ECT_PS_PER_SECOND - 1));

    epoch = Epoch(61406, 36 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 3, 0, 0, 0));

    epoch = Epoch(61406, 21 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 23, 59, 59, ECT_PS_PER_SECOND - 1));

    epoch = Epoch(61406, 21 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 2, 0, 0, 0, 0));
}

TEST_F(CalendarTest, EpochToCalendarGlotLeapSecondOutsideCalendarRange)
{
    ect_calendar_t calendar;

    ASSERT_EQ(ectLeapAdd(ECT_MAX_CALENDAR_MJD + 1, 38), ECT_STATUS_OK);

    Epoch epoch = Epoch(ECT_MAX_CALENDAR_MJD + 1, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GLOT, &calendar), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(CalendarTest, EpochToCalendarLeapSecondsDoNotAppearInContinuousTimeScales)
{
    ect_epoch_t epoch;
    ect_calendar_t result;

    /* Last positive leap second entry -> DAT=37 at UTC 00:00:00 */

    /* Test case: start of the leap second */
    Calendar calendar = Calendar(2016, 12, 31, 23, 59, 60, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(57754, 36 * ECT_PS_PER_SECOND));

    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GPST, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Calendar(2017, 1, 1, 0, 0, 17, 0));
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TAI, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Calendar(2017, 1, 1, 0, 0, 36, 0));

    /* Test case: end of the leap second */
    calendar = Calendar(2017, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromCalendar(&calendar, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(57754, 37 * ECT_PS_PER_SECOND));

    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_GPST, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Calendar(2017, 1, 1, 0, 0, 18, 0));
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_TAI, &result), ECT_STATUS_OK);
    EXPECT_EQ(result, Calendar(2017, 1, 1, 0, 0, 37, 0));
}

TEST_F(CalendarTest, EpochToCalendarUt1Unsupported)
{
    ect_calendar_t calendar;

    Epoch epoch = Epoch(44244, 19 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToCalendar(&epoch, ECT_SCALE_UT1, &calendar), ECT_STATUS_UNSUPPORTED_SCALE);
}

INSTANTIATE_TEST_SUITE_P(
        CalendarTest,
        ParameterizedByContinuousTimeScale,
        ::testing::ValuesIn(
                std::vector<ect_time_scale_t> { ECT_SCALE_TAI,
                                                ECT_SCALE_TT,
                                                ECT_SCALE_GPST,
                                                ECT_SCALE_GST,
                                                ECT_SCALE_BDT }));
