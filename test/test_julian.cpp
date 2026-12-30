#include <gtest/gtest.h>

#include "test_ectime.hpp"

#include "../src/ectimeinternal.h"
#include "ectime/ectime.h"

class JulianTest : public ::testing::Test {
    void SetUp(void) override
    {
        ectLeapReset();
    }
};

class ParameterizedByGnssContinuousTimeScale : public ::testing::TestWithParam<ect_time_scale_t> {
    void SetUp(void) override
    {
        ectLeapReset();
    }
};

TEST(JulianInternalTest, JulianFromMjdOutOfRangePsOfDay)
{
    ect_julian_date_t jd;

    ASSERT_EQ(ectJulianFromMjd(61341, ECT_PS_PER_DAY, &jd), ECT_STATUS_OUT_OF_RANGE);
}

TEST(JulianInternalTest, JulianToMjdOutOfRange)
{
    ect_julian_date_t jd = JulianDate((double)INT32_MAX + 2400002.5, 0.0);
    int32_t mjd;
    uint64_t ps_of_day;

    ASSERT_EQ(ectJulianToMjd(&jd, &mjd, &ps_of_day), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(JulianTest, NullArguments)
{
    ect_julian_date_t jd;
    ect_epoch_t epoch;

    ASSERT_EQ(ectEpochFromJulianDate(NULL, ECT_SCALE_TAI, &epoch), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochToJulianDate(NULL, ECT_SCALE_TAI, &jd), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TAI, NULL), ECT_STATUS_NULL_ARGUMENT);
}

TEST_F(JulianTest, EpochFromJulianOutOfRangeEpoch)
{
    ect_epoch_t epoch;

    JulianDate jd = JulianDate((double)INT32_MAX + 2400002.5, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OUT_OF_RANGE);

    jd = JulianDate((double)INT32_MAX, 2400002.5);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OUT_OF_RANGE);

    jd = JulianDate((double)INT32_MIN + 2399998.5, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OUT_OF_RANGE);

    jd = JulianDate((double)INT32_MIN, 2399998.5);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(JulianTest, EpochFromJulianTaiSuccess)
{
    ect_epoch_t epoch;

    /* Expressing in JD1=MJD format */
    JulianDate jd = JulianDate(2400000.5, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(0, 0));

    jd = JulianDate(2400000.5, 0.5);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(0, 12 * ECT_PS_PER_HOUR));

    jd = JulianDate(2400000.5, 61341.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 0));

    /* Expressing in JD1=J2000 format */
    jd = JulianDate(2451545.0, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(51544, 12 * ECT_PS_PER_HOUR));

    jd = JulianDate(2451545.0, 0.5);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(51545, 0));

    jd = JulianDate(2451545.0, 0.25);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(51544, 18 * ECT_PS_PER_HOUR));

    jd = JulianDate(2451545.0, -0.25);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(51544, 6 * ECT_PS_PER_HOUR));

    /* Expressing in MJD+fraction format */
    jd = JulianDate(2461341.5, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 0));

    jd = JulianDate(2461341.5, 0.25);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 6 * ECT_PS_PER_HOUR));

    /* Expressing in arbitrary two-part format */
    jd = JulianDate(2461340.0, 1.75);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 6 * ECT_PS_PER_HOUR));

    jd = JulianDate(2451545.0, -1421.25);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50123, 6 * ECT_PS_PER_HOUR));
}

TEST_F(JulianTest, EpochFromJulianTtSuccess)
{
    ect_epoch_t epoch;

    JulianDate jd = JulianDate(2400000.5, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(-1, ECT_PS_PER_DAY - 32184000000000ULL));

    jd = JulianDate(2400000.5, 32.184 / 86400.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(0, 0));

    jd = JulianDate(2451545.0, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(51544, 12 * ECT_PS_PER_HOUR - 32184000000000ULL));

    jd = JulianDate(2400000.5, 0.5);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(0, 12 * ECT_PS_PER_HOUR - 32184000000000ULL));

    jd = JulianDate(2400000.5, 61341.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61340, ECT_PS_PER_DAY - 32184000000000ULL));

    /* Expressing in JD1=J2000 format */
    jd = JulianDate(2451545.0, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(51544, 12 * ECT_PS_PER_HOUR - 32184000000000ULL));

    jd = JulianDate(2451545.0, 0.5);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(51544, ECT_PS_PER_DAY - 32184000000000ULL));
}

TEST_F(JulianTest, EpochFromJulianUtcSuccess)
{
    ect_epoch_t epoch;

    /* Expressing in JD1=MJD format */
    JulianDate jd = JulianDate(2400000.5, 61341.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 37 * ECT_PS_PER_SECOND));

    jd = JulianDate(2400000.5, 61341.5);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 12 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND));

    /* Expressing in JD1=J2000 format */
    jd = JulianDate(2451545.0, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(51544, 12 * ECT_PS_PER_HOUR + 32 * ECT_PS_PER_SECOND));

    jd = JulianDate(2451545.0, 0.5);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(51545, 32 * ECT_PS_PER_SECOND));

    jd = JulianDate(2451545.0, 0.25);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(51544, 18 * ECT_PS_PER_HOUR + 32 * ECT_PS_PER_SECOND));

    jd = JulianDate(2451545.0, -0.25);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(51544, 6 * ECT_PS_PER_HOUR + 32 * ECT_PS_PER_SECOND));

    /* Expressing in MJD+fraction format */
    jd = JulianDate(2461341.5, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 37 * ECT_PS_PER_SECOND));

    jd = JulianDate(2461341.5, 0.25);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 6 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND));

    /* Expressing in arbitrary two-part format */
    jd = JulianDate(2461340.0, 1.75);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 6 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND));

    jd = JulianDate(2451545.0, -1421.25);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50123, 6 * ECT_PS_PER_HOUR + 30 * ECT_PS_PER_SECOND));
}

TEST_F(JulianTest, EpochFromJulianUtcSuccessPositiveLeapSecond)
{
    ect_epoch_t epoch;

    /* Test case: positive leap second at 2016-12-31 23:59:60 UTC */
    JulianDate jd = JulianDate(2457753.5, 43200.0 / 86401.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(57753, 12 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND));

    jd = JulianDate(2457753.5, 86400.0 / 86401.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(57754, 36 * ECT_PS_PER_SECOND));

    jd = JulianDate(2457753.5, 86400.5 / 86401.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(57754, 36 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND / 2));

    jd = JulianDate(2457754.5, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(57754, 37 * ECT_PS_PER_SECOND));
}

TEST_F(JulianTest, EpochFromJulianUtcSuccessNegativeLeapSecond)
{
    ect_epoch_t epoch;
    double tol = (double)ECT_PS_PER_SECOND / 1000;

    /* Test case: negative leap second at 2026-12-31 23:59:58 UTC */
    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);

    /* Middle of the previous day, same DAT as before. Here we do not check epoch equality due to
     * loss of precision in the LOD division for the fraction of day part. */
    JulianDate jd = JulianDate(2457753.5, 43200.0 / 86399.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch.mjd, 57753);
    EXPECT_NEAR(epoch.psOfDay, 12 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND, tol);

    jd = JulianDate(2457753.5, 86398.0 / 86399.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch.mjd, 57754);
    EXPECT_NEAR(epoch.psOfDay, 36 * ECT_PS_PER_SECOND, tol);

    jd = JulianDate(2457753.5, 86398.5 / 86399.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch.mjd, 57754);
    EXPECT_NEAR(epoch.psOfDay, 36 * ECT_PS_PER_SECOND + (double)ECT_PS_PER_SECOND / 2, tol);

    jd = JulianDate(2457754.5, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch.mjd, 57754);
    EXPECT_NEAR(epoch.psOfDay, 37 * ECT_PS_PER_SECOND, tol);
}

TEST_F(JulianTest, EpochFromJulianGnssTimeScalesOrigin)
{
    ect_epoch_t epoch;

    JulianDate jd = JulianDate(2400000.5, 44244.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GPST, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(44244, 19 * ECT_PS_PER_SECOND));

    jd = JulianDate(2400000.5, 51412.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GST, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(51412, 19 * ECT_PS_PER_SECOND));

    jd = JulianDate(2400000.5, 53736.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_BDT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(53736, 33 * ECT_PS_PER_SECOND));

    jd = JulianDate(2400000.5, 50083.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(50082, 21 * ECT_PS_PER_HOUR + 29 * ECT_PS_PER_SECOND));
}

TEST_P(ParameterizedByGnssContinuousTimeScale, EpochFromJulianGpstGstBdtSuccess)
{
    ect_time_scale_t scale = GetParam();
    ect_epoch_t epoch;
    uint64_t tai_offset_ps;

    switch (scale) {
    case ECT_SCALE_GPST:
    case ECT_SCALE_GST:
        tai_offset_ps = 19 * ECT_PS_PER_SECOND;
        break;
    case ECT_SCALE_BDT:
        tai_offset_ps = 33 * ECT_PS_PER_SECOND;
        break;
    default:
        GTEST_FAIL();
    }

    /* Start of GNSS day */
    JulianDate jd = JulianDate(2461341.5, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, scale, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, tai_offset_ps));

    /* Middle of GNSS day */
    jd = JulianDate(2461341.5, 43200.0 / 86400.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, scale, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 12 * ECT_PS_PER_HOUR + tai_offset_ps));

    /* Last second of GNSS day: TAI is already on the next day */
    jd = JulianDate(2461341.5, 86399.0 / 86400.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, scale, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61342, tai_offset_ps - ECT_PS_PER_SECOND));
}

TEST_F(JulianTest, EpochFromJulianGlotSuccess)
{
    ect_epoch_t epoch;

    JulianDate jd = JulianDate(2461341.5, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61340, 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND));

    jd = JulianDate(2461341.5, 0.5);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 9 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND));

    jd = JulianDate(2461341.5, 86399.0 / 86400.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61341, 21 * ECT_PS_PER_HOUR + (37 - 1) * ECT_PS_PER_SECOND));
}

TEST_F(JulianTest, EpochFromJulianGlotSuccessPositiveLeapSecond)
{
    ect_epoch_t epoch;

    /* Test case: positive leap second at 2016-12-31 23:59:60 UTC */
    JulianDate jd = JulianDate(2457754.5, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(57753, 21 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND));

    jd = JulianDate(2457754.5, 10800.0 / 86401.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(57754, 36 * ECT_PS_PER_SECOND));

    jd = JulianDate(2457754.5, 10801.0 / 86401.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(57754, 37 * ECT_PS_PER_SECOND));

    jd = JulianDate(2457754.5, 86400.0 / 86401.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(57754, 21 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND));

    jd = JulianDate(2457755.5, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(57754, 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND));
}

TEST_F(JulianTest, EpochFromJulianGlotSuccessNegativeLeapSecond)
{
    ect_epoch_t epoch;

    /* Test case: negative leap second at 2026-12-31 23:59:58 UTC */
    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);

    JulianDate jd = JulianDate(2461406.5, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61405, 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND));

    jd = JulianDate(2461406.5, 10799.0 / 86399.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 36 * ECT_PS_PER_SECOND));

    jd = JulianDate(2461406.5, 10800.0 / 86399.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 37 * ECT_PS_PER_SECOND));

    jd = JulianDate(2461406.5, 86398.0 / 86399.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 21 * ECT_PS_PER_HOUR + 35 * ECT_PS_PER_SECOND));

    jd = JulianDate(2461407.5, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(61406, 21 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND));
}

TEST_F(JulianTest, EpochFromJulianUtcOutOfRange)
{
    ect_epoch_t epoch;

    JulianDate jd = JulianDate(2400000.5, 41316.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OUT_OF_RANGE);

    jd = JulianDate(2441316.5, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OUT_OF_RANGE);

    jd = JulianDate(2441316.5, 0.999999);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OUT_OF_RANGE);

    jd = JulianDate(2441316.5, 1.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UTC, &epoch), ECT_STATUS_OK);
}

TEST_F(JulianTest, EpochFromJulianGnssTimeScalesOutOfRange)
{
    ect_epoch_t epoch;

    JulianDate jd = JulianDate(2400000.5, 44243.999999);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GPST, &epoch), ECT_STATUS_OUT_OF_RANGE);

    jd = JulianDate(2400000.5, 51411.999999);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GST, &epoch), ECT_STATUS_OUT_OF_RANGE);

    jd = JulianDate(2400000.5, 53735.999999);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_BDT, &epoch), ECT_STATUS_OUT_OF_RANGE);

    jd = JulianDate(2400000.5, 50082.999999);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(JulianTest, EpochFromJulianUt1Unsupported)
{
    ect_epoch_t epoch;

    JulianDate jd = JulianDate(2400000.5, 44243.999999);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_UT1, &epoch), ECT_STATUS_UNSUPPORTED_SCALE);
}

TEST_F(JulianTest, EpochToJulianOutOfRangeEpoch)
{
    ect_julian_date_t jd;

    Epoch epoch = Epoch(0, ECT_PS_PER_DAY);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TAI, &jd), ECT_STATUS_OUT_OF_RANGE);

    epoch = Epoch(0, UINT64_MAX);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TAI, &jd), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(JulianTest, EpochFromJulianTaiNegativeFractionalDayPart)
{
    ect_epoch_t epoch;

    JulianDate jd = JulianDate(2400000.0, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OK);
    EXPECT_EQ(epoch, Epoch(-1, 12 * ECT_PS_PER_HOUR));
}

TEST_F(JulianTest, EpochFromJulianDayOverflow)
{
    ect_epoch_t epoch;

    JulianDate jd = JulianDate((double)INT32_MIN + ECT_JD_MJD_OFFSET - 1.0, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OVERFLOW);

    jd = JulianDate((double)INT32_MAX + ECT_JD_MJD_OFFSET + 1.0, 0.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_TAI, &epoch), ECT_STATUS_OVERFLOW);
}

TEST_F(JulianTest, EpochFromJulianGlotBeforeLeapTable)
{
    ect_epoch_t epoch;

    JulianDate jd = JulianDate(2400000.5, 41317.0);
    ASSERT_EQ(ectEpochFromJulianDate(&jd, ECT_SCALE_GLOT, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(JulianTest, EpochToJulianTaiSuccess)
{
    ect_julian_date_t jd;

    /* Expressing in JD1=MJD format */
    Epoch epoch = Epoch(0, 0);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TAI, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2400000.5, 0.0));

    epoch = Epoch(0, 12 * ECT_PS_PER_HOUR);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TAI, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2400000.5, 0.5));

    epoch = Epoch(61341, 0);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TAI, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461341.5, 0.0));

    /* Expressing in JD1=J2000 format */
    epoch = Epoch(51544, 12 * ECT_PS_PER_HOUR);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TAI, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2451544.5, 0.5));

    epoch = Epoch(51545, 0);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TAI, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2451545.5, 0.0));

    epoch = Epoch(51544, 6 * ECT_PS_PER_HOUR);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TAI, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2451544.5, 0.25));

    epoch = Epoch(51544, 18 * ECT_PS_PER_HOUR);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TAI, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2451544.5, 0.75));

    /* Expressing in MJD+fraction format */
    epoch = Epoch(61341, 0);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TAI, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461341.5, 0.0));

    epoch = Epoch(61341, 6 * ECT_PS_PER_HOUR);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TAI, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461341.5, 0.25));
}

TEST_F(JulianTest, EpochToJulianTtSuccess)
{
    ect_julian_date_t jd;

    Epoch epoch = Epoch(-1, ECT_PS_PER_DAY - 32184000000000ULL);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2400000.5, 0.0));

    epoch = Epoch(0, 0);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2400000.5, 32.184 / 86400.0));

    epoch = Epoch(51544, 12 * ECT_PS_PER_HOUR - 32184000000000ULL);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2451544.5, 0.5));

    epoch = Epoch(0, 12 * ECT_PS_PER_HOUR - 32184000000000ULL);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2400000.5, 0.5));

    epoch = Epoch(61340, ECT_PS_PER_DAY - 32184000000000ULL);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461341.5, 0.0));

    epoch = Epoch(51544, ECT_PS_PER_DAY - 32184000000000ULL);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2451545.5, 0.0));
}

TEST_F(JulianTest, EpochToJulianUtcSuccess)
{
    ect_julian_date_t jd;

    Epoch epoch = Epoch(61341, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461341.5, 0.0));

    epoch = Epoch(61341, 12 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461341.5, 0.5));

    epoch = Epoch(51544, 12 * ECT_PS_PER_HOUR + 32 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2451544.5, 0.5));

    epoch = Epoch(51545, 32 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2451545.5, 0.0));

    epoch = Epoch(51544, 18 * ECT_PS_PER_HOUR + 32 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2451544.5, 0.75));

    epoch = Epoch(51544, 6 * ECT_PS_PER_HOUR + 32 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2451544.5, 0.25));

    epoch = Epoch(61341, 6 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461341.5, 0.25));
}

TEST_F(JulianTest, EpochToJulianUtcSuccessPositiveLeapSecond)
{
    ect_julian_date_t jd;


    /* Test case: positive leap second at 2016-12-31 23:59:60 UTC */
    Epoch epoch = Epoch(57753, 12 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2457753.5, 43200.0 / 86401.0));

    epoch = Epoch(57754, 36 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2457753.5, 86400.0 / 86401.0));

    epoch = Epoch(57754, 36 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND / 2);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2457753.5, 86400.5 / 86401.0));

    epoch = Epoch(57754, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2457754.5, 0.0));
}

TEST_F(JulianTest, EpochToJulianUtcSuccessNegativeLeapSecond)
{
    ect_julian_date_t jd;

    double tol = (double)ECT_PS_PER_SECOND / 1000;

    /* Test case: negative leap second at 2026-12-31 23:59:58 UTC */
    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);

    /* Middle of the previous day, same DAT as before. Here we do not check epoch equality due to
     * loss of precision in the LOD division for the fraction of day part. */
    Epoch epoch = Epoch(57753, 12 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_NEAR(jd, JulianDate(2457753.5, 43200.0 / 86399.0), tol);

    epoch = Epoch(57754, 36 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_NEAR(jd, JulianDate(2457753.5, 86398.0 / 86399.0), tol);

    epoch = Epoch(57754, 36 * ECT_PS_PER_SECOND + ECT_PS_PER_SECOND / 2);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_NEAR(jd, JulianDate(2457753.5, 86398.5 / 86399.0), tol);

    epoch = Epoch(57754, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_NEAR(jd, JulianDate(2457754.5, 0.0), tol);
}

TEST_F(JulianTest, EpochToJulianGnssTimeScalesOrigin)
{
    ect_julian_date_t jd;

    Epoch epoch = Epoch(44244, 19 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GPST, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2444244.5, 0.0));

    epoch = Epoch(51412, 19 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GST, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2451412.5, 0.0));

    epoch = Epoch(53736, 33 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_BDT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2453736.5, 0.0));

    epoch = Epoch(50082, 21 * ECT_PS_PER_HOUR + 29 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GLOT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2450083.5, 0.0));
}

TEST_P(ParameterizedByGnssContinuousTimeScale, EpochToJulianGpstGstBdtSuccess)
{
    ect_time_scale_t scale = GetParam();
    ect_julian_date_t jd;
    uint64_t tai_offset_ps;

    switch (scale) {
    case ECT_SCALE_GPST:
    case ECT_SCALE_GST:
        tai_offset_ps = 19 * ECT_PS_PER_SECOND;
        break;
    case ECT_SCALE_BDT:
        tai_offset_ps = 33 * ECT_PS_PER_SECOND;
        break;
    default:
        GTEST_FAIL();
    }

    /* Start of GNSS day */
    Epoch epoch = Epoch(61341, tai_offset_ps);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, scale, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461341.5, 0.0));

    /* Middle of GNSS day */
    epoch = Epoch(61341, 12 * ECT_PS_PER_HOUR + tai_offset_ps);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, scale, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461341.5, 43200.0 / 86400.0));

    /* Last second of GNSS day: TAI is already on the next day */
    epoch = Epoch(61342, tai_offset_ps - ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, scale, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461341.5, 86399.0 / 86400.0));
}

TEST_F(JulianTest, EpochToJulianGlotSuccess)
{
    ect_julian_date_t jd;

    Epoch epoch = Epoch(61340, 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GLOT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461341.5, 0.0));

    epoch = Epoch(61341, 9 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GLOT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461341.5, 0.5));

    epoch = Epoch(61341, 21 * ECT_PS_PER_HOUR + (37 - 1) * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GLOT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461341.5, 86399.0 / 86400.0));
}

TEST_F(JulianTest, EpochToJulianGlotSuccessPositiveLeapSecond)
{
    ect_julian_date_t jd;

    /* Test case: positive leap second at 2016-12-31 23:59:60 UTC */
    Epoch epoch = Epoch(57753, 21 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GLOT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2457754.5, 0.0));

    epoch = Epoch(57754, 36 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GLOT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2457754.5, 10800.0 / 86401.0));

    epoch = Epoch(57754, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GLOT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2457754.5, 10801.0 / 86401.0));

    epoch = Epoch(57754, 21 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GLOT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2457754.5, 86400.0 / 86401.0));

    epoch = Epoch(57754, 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GLOT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2457755.5, 0.0));
}

TEST_F(JulianTest, EpochToJulianGlotSuccessNegativeLeapSecond)
{
    ect_julian_date_t jd;

    /* Test case: negative leap second at 2026-12-31 23:59:58 UTC */
    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);

    Epoch epoch = Epoch(61405, 21 * ECT_PS_PER_HOUR + 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GLOT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461406.5, 0.0));

    epoch = Epoch(61406, 36 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GLOT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461406.5, 10799.0 / 86399.0));

    epoch = Epoch(61406, 37 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GLOT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461406.5, 10800.0 / 86399.0));

    epoch = Epoch(61406, 21 * ECT_PS_PER_HOUR + 35 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GLOT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461406.5, 86398.0 / 86399.0));

    epoch = Epoch(61406, 21 * ECT_PS_PER_HOUR + 36 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GLOT, &jd), ECT_STATUS_OK);
    EXPECT_JULIANDATE_EQ(jd, JulianDate(2461407.5, 0.0));
}

TEST_F(JulianTest, EpochToJulianUtcOutOfRange)
{
    ect_julian_date_t jd;

    Epoch epoch = Epoch(41317, 0);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OUT_OF_RANGE);

    epoch = Epoch(41317, 10 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OUT_OF_RANGE);

    epoch = Epoch(41317, 10 * ECT_PS_PER_SECOND);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UTC, &jd), ECT_STATUS_OK);
}

TEST_F(JulianTest, EpochToJulianGnssTimeScalesOutOfRange)
{
    ect_julian_date_t jd;

    Epoch epoch = Epoch(44244, 19 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GPST, &jd), ECT_STATUS_OUT_OF_RANGE);

    epoch = Epoch(51412, 19 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GST, &jd), ECT_STATUS_OUT_OF_RANGE);

    epoch = Epoch(53736, 33 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_BDT, &jd), ECT_STATUS_OUT_OF_RANGE);

    epoch = Epoch(50082, 21 * ECT_PS_PER_HOUR + 29 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_GLOT, &jd), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(JulianTest, EpochToJulianUt1Unsupported)
{
    ect_julian_date_t jd;

    Epoch epoch = Epoch(44244, 19 * ECT_PS_PER_SECOND - 1);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_UT1, &jd), ECT_STATUS_UNSUPPORTED_SCALE);
}

TEST_F(JulianTest, EpochToJulianTtOverflow)
{
    ect_julian_date_t jd;

    Epoch epoch = Epoch(INT32_MAX, ECT_PS_PER_DAY - 1);
    ASSERT_EQ(ectEpochToJulianDate(&epoch, ECT_SCALE_TT, &jd), ECT_STATUS_OVERFLOW);
}

INSTANTIATE_TEST_SUITE_P(
        CalendarTest,
        ParameterizedByGnssContinuousTimeScale,
        ::testing::ValuesIn(
                std::vector<ect_time_scale_t> { ECT_SCALE_GPST, ECT_SCALE_GST, ECT_SCALE_BDT }));
