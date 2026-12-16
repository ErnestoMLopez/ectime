#include <gtest/gtest.h>

#include "test_ectime.hpp"

#include "../src/ectimeinternal.h"
#include "ectime/ectime.h"

class Ut1Test : public ::testing::Test {
    void SetUp(void) override
    {
        ectLeapReset();
    }
};

TEST_F(Ut1Test, NullArguments)
{
    ect_epoch_t epoch;
    ect_calendar_t calendar;
    ect_julian_date_t jd;

    EXPECT_EQ(ectEpochFromUt1Calendar(NULL, 123, &epoch), ECT_STATUS_NULL_ARGUMENT);
    EXPECT_EQ(ectEpochFromUt1Calendar(&calendar, 123, NULL), ECT_STATUS_NULL_ARGUMENT);
    EXPECT_EQ(ectEpochToUt1Calendar(NULL, 123, &calendar), ECT_STATUS_NULL_ARGUMENT);
    EXPECT_EQ(ectEpochToUt1Calendar(&epoch, 123, NULL), ECT_STATUS_NULL_ARGUMENT);
    EXPECT_EQ(ectEpochFromUt1JulianDate(NULL, 123, &epoch), ECT_STATUS_NULL_ARGUMENT);
    EXPECT_EQ(ectEpochFromUt1JulianDate(&jd, 123, NULL), ECT_STATUS_NULL_ARGUMENT);
    EXPECT_EQ(ectEpochToUt1JulianDate(NULL, 123, &jd), ECT_STATUS_NULL_ARGUMENT);
    EXPECT_EQ(ectEpochToUt1JulianDate(&epoch, 123, NULL), ECT_STATUS_NULL_ARGUMENT);
}

TEST_F(Ut1Test, EpochFromUt1CalendarInvalidFields)
{
    ect_epoch_t epoch;

    // Invalid months
    Calendar calendar = Calendar(2026, 0, 1, 0, 0, 0, 0);
    EXPECT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar.set(2026, 13, 1, 0, 0, 0, 0);
    EXPECT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_INVALID_CALENDAR);

    // Invalid days
    calendar.set(2026, 1, 0, 0, 0, 0, 0);
    EXPECT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar.set(2023, 2, 29, 0, 0, 0, 0);
    EXPECT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar.set(2026, 1, 32, 0, 0, 0, 0);
    EXPECT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_INVALID_CALENDAR);

    // Invalid hour
    calendar.set(2026, 1, 1, 24, 0, 0, 0);
    EXPECT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_INVALID_CALENDAR);

    // Invalid minute
    calendar.set(2026, 1, 1, 0, 60, 0, 0);
    EXPECT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_INVALID_CALENDAR);

    // Invalid second
    calendar.set(2026, 1, 1, 0, 0, 61, 0);
    EXPECT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_INVALID_CALENDAR);

    // Invalid psOfSecond
    calendar.set(2026, 1, 1, 0, 0, 0, ECT_PS_PER_SECOND);
    EXPECT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_INVALID_CALENDAR);
}

TEST_F(Ut1Test, EpochFromUt1CalendarOutOfRangeYears)
{
    ect_epoch_t epoch;

    Calendar calendar = Calendar(INT32_MIN, 1, 1, 0, 0, 0, 0);
    EXPECT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OUT_OF_RANGE);

    calendar.set(ECT_MIN_CALENDAR_YEAR - 1, 1, 1, 0, 0, 0, 0);
    EXPECT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OUT_OF_RANGE);

    calendar.set(ECT_MAX_CALENDAR_YEAR + 1, 1, 1, 0, 0, 0, 0);
    EXPECT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OUT_OF_RANGE);

    calendar.set(INT32_MAX, 12, 31, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    EXPECT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(Ut1Test, EpochFromUt1CalendarSuccessYearRangeBoundaries)
{
    ect_epoch_t epoch;

    /* We do not test the minimum bound of the [1, 9999] calendar range because for UTC/UT1 the year
     * range is restricted to the leap seconds history */
    Calendar calendar = Calendar(9999, 12, 31, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(ECT_MAX_CALENDAR_MJD + 1, 37 * ECT_PS_PER_SECOND - 1));
}

TEST_F(Ut1Test, EpochFromUt1CalendarSuccessNominalDay)
{
    ect_epoch_t epoch;

    Calendar calendar = Calendar(2026, 10, 28, 12, 34, 56, 789012345678ULL);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 45333 * ECT_PS_PER_SECOND + 789012345678ULL));

    calendar = Calendar(2027, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 37 * ECT_PS_PER_SECOND));
}

TEST_F(Ut1Test, EpochFromUt1CalendarInvalidNominalDay)
{
    ect_epoch_t epoch;

    Calendar calendar = Calendar(2026, 10, 28, 23, 59, 60, 0);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_INVALID_CALENDAR);

    calendar = Calendar(2027, 1, 1, 23, 59, 60, 0);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_INVALID_CALENDAR);
}

TEST_F(Ut1Test, EpochFromUt1CalendarSuccessPositiveLeapSecond)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectLeapAdd(61406, 38), ECT_STATUS_OK);

    Calendar calendar = Calendar(2026, 12, 31, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61405, 37 * ECT_PS_PER_SECOND));

    calendar = Calendar(2026, 12, 31, 23, 59, 59, 0);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 36 * ECT_PS_PER_SECOND));

    calendar = Calendar(2026, 12, 31, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 37 * ECT_PS_PER_SECOND - 1));

    /* On the "other" side of the leap second, the DUT1 is already at the new value. However, due to
     * a representation problem of the leap second itself, in the instant of change, the DUT1 offset
     * cannot be 0 (otherwise the leap second would cause a jump in the TAI epoch), so we check
     * using the minimum distance to the leap second, i.e. a single picosecond offset. */
    calendar = Calendar(2027, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 1, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 37 * ECT_PS_PER_SECOND - 1));

    calendar = Calendar(2027, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, -1, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 37 * ECT_PS_PER_SECOND + 1));
}

TEST_F(Ut1Test, EpochFromUt1CalendarInvalidPositiveLeapSecond)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectLeapAdd(61406, 38), ECT_STATUS_OK);

    /* UT1 handles the leap second as part of the DUT1 offset, so it rejects instants past
     * 23:59:59.999 */
    Calendar calendar = Calendar(2026, 12, 31, 23, 59, 59, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OK);

    calendar = Calendar(2026, 12, 31, 23, 59, 60, 0);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_INVALID_CALENDAR);
}

TEST_F(Ut1Test, EpochFromUt1CalendarSuccessNegativeLeapSecond)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);

    Calendar calendar = Calendar(2026, 12, 31, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61405, 37 * ECT_PS_PER_SECOND));

    calendar = Calendar(2026, 12, 31, 23, 59, 58, 0);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 35 * ECT_PS_PER_SECOND));

    calendar = Calendar(2026, 12, 31, 23, 59, 58, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 35 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1));

    calendar = Calendar(2027, 1, 1, 0, 0, 0, 0);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 36 * ECT_PS_PER_SECOND));
}

TEST_F(Ut1Test, EpochFromUt1CalendarInvalidNegativeLeapSecond)
{
    ect_epoch_t epoch;

    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);


    Calendar calendar = Calendar(2026, 12, 31, 23, 59, 58, ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OK);

    calendar = Calendar(2026, 12, 31, 23, 59, 59, 0);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(Ut1Test, EpochFromUt1CalendarOutOfRange)
{
    ect_epoch_t epoch;

    Calendar calendar = Calendar(1971, 12, 31, 23, 59, 59, 0);
    ASSERT_EQ(ectEpochFromUt1Calendar(&calendar, 0, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(Ut1Test, EpochToUt1CalendarSuccessYearRangeBoundaries)
{
    ect_calendar_t calendar;

    /* We do not test the minimum bound of the [1, 9999] calendar range because for UTC/UT1 the year
     * range is restricted to the leap seconds history */
    Epoch epoch = Epoch(ECT_MAX_CALENDAR_MJD + 1, 37 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToUt1Calendar(&epoch, 0, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(9999, 12, 31, 23, 59, 59, ECT_PS_PER_SECOND - 1));
}

TEST_F(Ut1Test, EpochToUt1CalendarOutOfRangeYears)
{
    ect_calendar_t calendar;

    Epoch epoch = Epoch(INT32_MIN, 0);
    ASSERT_EQ(ectEpochToUt1Calendar(&epoch, 0, &calendar), ECT_STATUS_OUT_OF_RANGE);

    epoch = Epoch(ECT_MIN_CALENDAR_MJD - 1, ECT_PS_PER_DAY - 1);
    ASSERT_EQ(ectEpochToUt1Calendar(&epoch, 0, &calendar), ECT_STATUS_OUT_OF_RANGE);

    epoch = Epoch(ECT_MAX_CALENDAR_MJD + 1, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1Calendar(&epoch, 0, &calendar), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(Ut1Test, EpochToUt1CalendarSuccessNominalDay)
{
    ect_calendar_t calendar;

    Epoch epoch = Epoch(61341, 45333 * ECT_PS_PER_SECOND + 789012345678ULL);
    ASSERT_EQ(ectEpochToUt1Calendar(&epoch, 0, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 10, 28, 12, 34, 56, 789012345678ULL));

    epoch = Epoch(61406, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1Calendar(&epoch, 0, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 0, 0, 0, 0));
}

TEST_F(Ut1Test, EpochToUt1CalendarSuccessPositiveLeapSecond)
{
    ect_calendar_t calendar;

    ASSERT_EQ(ectLeapAdd(61406, 38), ECT_STATUS_OK);

    Epoch epoch = Epoch(61405, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1Calendar(&epoch, 0, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 12, 31, 0, 0, 0, 0));

    /* In UT1 the leap second is not present in the calendar, which is always nominal, but on the
     * DUT1 offset. */
    epoch = Epoch(61406, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1Calendar(&epoch, 0, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 0, 0, 0, 0));

    epoch = Epoch(61406, 37 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToUt1Calendar(&epoch, 0, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 0, 0, 0, ECT_PS_PER_SECOND - 1));

    /* After the leap second, if we want to get consistent UT1 calendar, we need to adjust the DUT1
     * offset to reflect the new relation between UTC and UT1. */
    epoch = Epoch(61406, 38 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1Calendar(&epoch, ECT_PS_PER_SECOND, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 0, 0, 1, 0));
}

TEST_F(Ut1Test, EpochToUt1CalendarSuccessNegativeLeapSecond)
{
    ect_calendar_t calendar;

    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);

    Epoch epoch = Epoch(61405, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1Calendar(&epoch, 0, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 12, 31, 0, 0, 0, 0));

    epoch = Epoch(61406, 35 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1Calendar(&epoch, 0, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 12, 31, 23, 59, 58, 0));

    epoch = Epoch(61406, 35 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToUt1Calendar(&epoch, 0, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2026, 12, 31, 23, 59, 58, ECT_PS_PER_SECOND - 1));

    epoch = Epoch(61406, 36 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1Calendar(&epoch, 0, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 0, 0, 0, 0));

    epoch = Epoch(61406, 36 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToUt1Calendar(&epoch, 0, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 0, 0, 0, ECT_PS_PER_SECOND - 1));

    epoch = Epoch(61406, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1Calendar(&epoch, 0, &calendar), ECT_STATUS_OK);
    EXPECT_EQ(calendar, Calendar(2027, 1, 1, 0, 0, 1, 0));
}

TEST_F(Ut1Test, EpochFromUt1JulianDateSuccessNominalDay)
{
    ect_epoch_t epoch;

    JulianDate jd = JulianDate(2400000.5, 61341.5);
    ASSERT_EQ(ectEpochFromUt1JulianDate(&jd, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 12 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND));

    jd = JulianDate(2400000.5, 61341.0);
    ASSERT_EQ(ectEpochFromUt1JulianDate(&jd, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 37 * ECT_PS_PER_SECOND));
}


TEST_F(Ut1Test, EpochFromUt1JulianDateSuccessPositiveLeapSecond)
{
    ect_epoch_t epoch;
    const double tol = ECT_PS_PER_SECOND / 1000.0;

    ASSERT_EQ(ectLeapAdd(61406, 38), ECT_STATUS_OK);

    JulianDate jd = JulianDate(2400000.5, 61405.0);
    ASSERT_EQ(ectEpochFromUt1JulianDate(&jd, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61405, 37 * ECT_PS_PER_SECOND));

    /* At the start of the leap second we need to adjust the DUT1 offset to get consistent results
     * ond the TAI epoch. Also, we cannot expect equality due to loss of precision at division. */
    jd = JulianDate(2461405.5, 86398.0 / 86400.0);
    ASSERT_EQ(ectEpochFromUt1JulianDate(&jd, -ECT_PS_PER_SECOND, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch.mjd, 61406);
    EXPECT_NEAR(epoch.psOfDay, 36 * ECT_PS_PER_SECOND, tol);

    jd = JulianDate(2461405.5, 86398.999999 / 86400.0);
    ASSERT_EQ(ectEpochFromUt1JulianDate(&jd, -ECT_PS_PER_SECOND, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch.mjd, 61406);
    EXPECT_NEAR(epoch.psOfDay, 37 * ECT_PS_PER_SECOND - 1, tol);

    jd = JulianDate(2461405.5, 86399.999999 / 86400.0);
    ASSERT_EQ(ectEpochFromUt1JulianDate(&jd, -ECT_PS_PER_SECOND, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch.mjd, 61406);
    EXPECT_NEAR(epoch.psOfDay, 38 * ECT_PS_PER_SECOND - 1, tol);

    /* On the "other" side of the leap second, the DUT1 is already at the new value. */
    jd = JulianDate(2461405.5, 1.0);
    ASSERT_EQ(ectEpochFromUt1JulianDate(&jd, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 38 * ECT_PS_PER_SECOND));
}

TEST_F(Ut1Test, EpochFromUt1JulianDateSuccessNegativeLeapSecond)
{
    ect_epoch_t epoch;
    const double tol = ECT_PS_PER_SECOND / 1000.0;

    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);

    JulianDate jd = JulianDate(2400000.5, 61405.0);
    ASSERT_EQ(ectEpochFromUt1JulianDate(&jd, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61405, 37 * ECT_PS_PER_SECOND));

    jd = JulianDate(2461405.5, 86398.0 / 86400.0);
    ASSERT_EQ(ectEpochFromUt1JulianDate(&jd, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch.mjd, 61406);
    EXPECT_NEAR(epoch.psOfDay, 35 * ECT_PS_PER_SECOND, tol);

    jd = JulianDate(2461405.5, 86398.999999 / 86400.0);
    ASSERT_EQ(ectEpochFromUt1JulianDate(&jd, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch.mjd, 61406);
    EXPECT_NEAR(epoch.psOfDay, 35 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND - 1, tol);

    jd = JulianDate(2461405.5, 1.0);
    ASSERT_EQ(ectEpochFromUt1JulianDate(&jd, 0, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 36 * ECT_PS_PER_SECOND));
}

TEST_F(Ut1Test, EpochToUt1JulianDateSuccessNominalDay)
{
    ect_julian_date_t jd;

    Epoch epoch = Epoch(61341, 12 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1JulianDate(&epoch, 0, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461341.5, 0.5));

    epoch = Epoch(61341, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1JulianDate(&epoch, 0, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461341.5, 0.0));
}

TEST_F(Ut1Test, EpochToUt1JulianDateSuccessPositiveLeapSecond)
{
    ect_julian_date_t jd;
    const double tol = ECT_PS_PER_SECOND / 1000.0;

    ASSERT_EQ(ectLeapAdd(61406, 38), ECT_STATUS_OK);

    Epoch epoch = Epoch(61405, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1JulianDate(&epoch, 0, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461405.5, 0.0));

    /* At the start of the leap second we need to adjust the DUT1 offset to get consistent results
     * on the TAI epoch. Also, we cannot expect equality due to loss of precision at division. */
    epoch = Epoch(61406, 36 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1JulianDate(&epoch, -ECT_PS_PER_SECOND, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_NEAR(jd, JulianDate(2461405.5, 86398.0 / 86400.0), tol);

    epoch = Epoch(61406, 37 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToUt1JulianDate(&epoch, -ECT_PS_PER_SECOND, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_NEAR(jd, JulianDate(2461405.5, 86398.999999 / 86400.0), tol);

    epoch = Epoch(61406, 38 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToUt1JulianDate(&epoch, -ECT_PS_PER_SECOND, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_NEAR(jd, JulianDate(2461405.5, 86399.999999 / 86400.0), tol);

    /* On the "other" side of the leap second, the DUT1 is already at the new value. */
    epoch = Epoch(61406, 38 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1JulianDate(&epoch, 0, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461406.5, 0.0));
}

TEST_F(Ut1Test, EpochToUt1JulianDateSuccessNegativeLeapSecond)
{
    ect_julian_date_t jd;
    const double tol = ECT_PS_PER_SECOND / 1000.0;

    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);

    Epoch epoch = Epoch(61405, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1JulianDate(&epoch, 0, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461405.5, 0.0));

    epoch = Epoch(61406, 35 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1JulianDate(&epoch, 0, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_NEAR(jd, JulianDate(2461405.5, 86398.0 / 86400.0), tol);

    epoch = Epoch(61406, 36 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToUt1JulianDate(&epoch, 0, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_NEAR(jd, JulianDate(2461405.5, 86398.999999 / 86400.0), tol);

    epoch = Epoch(61406, 36 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToUt1JulianDate(&epoch, 0, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461406.5, 0.0));
}
