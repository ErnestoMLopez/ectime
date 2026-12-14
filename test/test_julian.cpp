#include <gtest/gtest.h>

#include "test_ectime.hpp"

#include "ectime/ectime.h"

class JulianTest : public ::testing::Test {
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
