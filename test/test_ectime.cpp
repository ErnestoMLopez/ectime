#include <gtest/gtest.h>

#include "ectime/ectime.h"

class EctimeGeneralTest : public testing::Test {
protected:
    int test_is_leap_year(const int32_t year)
    {
        return (year % 4 == 0) && ((year % 100 != 0) || (year % 400 == 0));
    }

    uint32_t test_days_in_month(int32_t year, uint32_t month)
    {
        if (month == 2)
            return 28 + test_is_leap_year(year);
        if (month == 4 || month == 6 || month == 9 || month == 11)
            return 30;
        return 31;
    }

    uint32_t test_day_of_year(int32_t year, uint32_t month, uint32_t day)
    {
        uint32_t doy = day;
        uint32_t index;

        if (month < 1 || month > 12 || day < 1 || day > test_days_in_month(year, month)) {
            return 0;
        }

        for (index = 1; index < month; index++) {
            doy += test_days_in_month(year, index);
        }

        return doy;
    }
};

TEST_F(EctimeGeneralTest, IsLeapYearMatchesReference)
{
    int i;

    for (i = 1600; i <= 2400; i += 1) {
        EXPECT_EQ(ectIsLeapYear(i), test_is_leap_year(i));
    }

    for (i = -2400; i <= -1600; i += 1) {
        EXPECT_EQ(ectIsLeapYear(i), test_is_leap_year(i));
    }

    EXPECT_EQ(ectIsLeapYear(INT32_MIN), test_is_leap_year(INT32_MIN));
    EXPECT_EQ(ectIsLeapYear(INT32_MAX), test_is_leap_year(INT32_MAX));
}

TEST_F(EctimeGeneralTest, IsLeapYearTestValues)
{
    EXPECT_EQ(ectIsLeapYear(0), 1);
    EXPECT_EQ(ectIsLeapYear(1), 0);
    EXPECT_EQ(ectIsLeapYear(4), 1);
    EXPECT_EQ(ectIsLeapYear(100), 0);
    EXPECT_EQ(ectIsLeapYear(400), 1);
    EXPECT_EQ(ectIsLeapYear(1900), 0);
    EXPECT_EQ(ectIsLeapYear(2000), 1);
    EXPECT_EQ(ectIsLeapYear(2023), 0);
    EXPECT_EQ(ectIsLeapYear(2024), 1);
    EXPECT_EQ(ectIsLeapYear(-1), 0);
    EXPECT_EQ(ectIsLeapYear(-4), 1);
    EXPECT_EQ(ectIsLeapYear(-100), 0);
    EXPECT_EQ(ectIsLeapYear(-400), 1);
    EXPECT_EQ(ectIsLeapYear(-2000), 1);
}

TEST_F(EctimeGeneralTest, IsLeapSecondsScale)
{
    EXPECT_EQ(ectIsLeapSecondsScale(ECT_SCALE_TAI), 0);
    EXPECT_EQ(ectIsLeapSecondsScale(ECT_SCALE_TT), 0);
    EXPECT_EQ(ectIsLeapSecondsScale(ECT_SCALE_UTC), 1);
    EXPECT_EQ(ectIsLeapSecondsScale(ECT_SCALE_GPST), 0);
    EXPECT_EQ(ectIsLeapSecondsScale(ECT_SCALE_GST), 0);
    EXPECT_EQ(ectIsLeapSecondsScale(ECT_SCALE_BDT), 0);
    EXPECT_EQ(ectIsLeapSecondsScale(ECT_SCALE_GLOT), 1);
    EXPECT_EQ(ectIsLeapSecondsScale(ECT_SCALE_UT1), 0);
    EXPECT_EQ(ectIsLeapSecondsScale((ect_time_scale_t)100), 0);
    EXPECT_EQ(ectIsLeapSecondsScale((ect_time_scale_t)-1), 0);
}

TEST_F(EctimeGeneralTest, IsLeapSecondsScaleInvalidArgument)
{
    EXPECT_EQ(ectIsLeapSecondsScale((ect_time_scale_t)100), 0);
    EXPECT_EQ(ectIsLeapSecondsScale((ect_time_scale_t)-1), 0);
}

TEST_F(EctimeGeneralTest, DaysInMonthMatchesReference)
{
    int i, j;

    for (i = 1600; i <= 2400; i += 5) {
        for (j = 1; j <= 12; j += 1) {
            EXPECT_EQ(ectDaysInMonth(i, j), test_days_in_month(i, j));
        }
    }

    for (i = -2400; i <= -1600; i += 5) {
        for (j = 1; j <= 12; j += 1) {
            EXPECT_EQ(ectDaysInMonth(i, j), test_days_in_month(i, j));
        }
    }
}

TEST_F(EctimeGeneralTest, DaysInMonthTestValues)
{
    EXPECT_EQ(ectDaysInMonth(2024, 2), 29);
    EXPECT_EQ(ectDaysInMonth(2023, 2), 28);
    EXPECT_EQ(ectDaysInMonth(1900, 2), 28);
    EXPECT_EQ(ectDaysInMonth(2000, 2), 29);
    EXPECT_EQ(ectDaysInMonth(2026, 4), 30);
    EXPECT_EQ(ectDaysInMonth(2026, 12), 31);
    EXPECT_EQ(ectDaysInMonth(-1, 2), 28);
    EXPECT_EQ(ectDaysInMonth(-4, 2), 29);
    EXPECT_EQ(ectDaysInMonth(-100, 2), 28);
    EXPECT_EQ(ectDaysInMonth(-400, 2), 29);
    EXPECT_EQ(ectDaysInMonth(-2000, 2), 29);
}

TEST_F(EctimeGeneralTest, DaysInMonthInvalidArguments)
{
    EXPECT_EQ(ectDaysInMonth(1900, 0), 0);
    EXPECT_EQ(ectDaysInMonth(1900, 13), 0);
    EXPECT_EQ(ectDaysInMonth(2023, 0), 0);
    EXPECT_EQ(ectDaysInMonth(2023, 13), 0);
    EXPECT_EQ(ectDaysInMonth(2026, 0), 0);
    EXPECT_EQ(ectDaysInMonth(2026, 13), 0);
}

TEST_F(EctimeGeneralTest, DayOfYearMatchesReference)
{
    uint32_t year, month, day;

    for (year = 1980; year <= 2030; year++) {
        for (month = 1; month <= 12; month++) {
            for (day = 1; day <= test_days_in_month((int32_t)year, month); day++) {
                EXPECT_EQ(ectDayOfYear(year, month, day), test_day_of_year(year, month, day));
            }
        }
    }
}

TEST_F(EctimeGeneralTest, DayOfYearTestValues)
{
    EXPECT_EQ(ectDayOfYear(2023, 2, 28), 59);
    EXPECT_EQ(ectDayOfYear(2023, 3, 1), 60);
    EXPECT_EQ(ectDayOfYear(2023, 12, 31), 365);
    EXPECT_EQ(ectDayOfYear(2024, 2, 29), 60);
    EXPECT_EQ(ectDayOfYear(2024, 3, 1), 61);
    EXPECT_EQ(ectDayOfYear(2024, 12, 31), 366);
    EXPECT_EQ(ectDayOfYear(1900, 3, 1), 60);
    EXPECT_EQ(ectDayOfYear(2000, 3, 1), 61);
    EXPECT_EQ(ectDayOfYear(-1, 12, 31), 365);
    EXPECT_EQ(ectDayOfYear(-4, 12, 31), 366);
}

TEST_F(EctimeGeneralTest, DayOfYearInvalidArguments)
{
    EXPECT_EQ(ectDayOfYear(1900, 11, 31), 0);
    EXPECT_EQ(ectDayOfYear(2023, 0, 1), 0);
    EXPECT_EQ(ectDayOfYear(2023, 13, 1), 0);
    EXPECT_EQ(ectDayOfYear(2023, 1, 0), 0);
    EXPECT_EQ(ectDayOfYear(2023, 2, 29), 0);
    EXPECT_EQ(ectDayOfYear(2024, 2, 30), 0);
    EXPECT_EQ(ectDayOfYear(2023, 4, 31), 0);
}

/* Assertion failures cause the program so call abort. Calling abort skips
 * calling the functions registered with `atexit`, one of which is the GCOV
 * function that stores code coverage into disk. Hence, failed assertions
 * appear to be uncovered.
 *
 * This snippet catches the signal SIGABRT and manually dumps the coverage
 * information into disk. The compilation guard disables the snippet compilation
 * when GCOV_ENABLED is not defined. This is done to avoid undefined references
 * for non code coverage builds.
 * */
#if defined(GCOV_ENABLED)
extern "C" {
extern void __gcov_dump(void);


#include <signal.h>
static void coverage_flush_handler(int sig)
{
    __gcov_dump();
    signal(sig, SIG_DFL);
    raise(sig);
}

__attribute__((constructor)) static void install_coverage_handler(void)
{
    signal(SIGABRT, coverage_flush_handler);
}
}
#endif
