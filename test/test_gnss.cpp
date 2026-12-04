#include <gtest/gtest.h>

#include "test_ectime.hpp"

#include "../src/ectimeinternal.h"
#include "ectime/ectime.h"

class GnssTest : public EctimeTest, public testing::Test {
    void SetUp(void) override
    {
        ectLeapReset();
    }

protected:
    void test_time_origin(ect_time_scale_t scale, int32_t mjd, uint64_t ps_of_day)
    {
        ect_epoch_t epoch;
        ect_gnss_time_t gnss;

        // Forward
        gnss.scale     = scale;
        gnss.epoch     = 0;
        gnss.psOfEpoch = 0;

        ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
        EXPECT_EPOCH_EQ(epoch, mjd, ps_of_day);

        // Backward
        epoch.mjd     = mjd;
        epoch.psOfDay = ps_of_day;

        ASSERT_EQ(ectEpochToGnssTime(&epoch, scale, &gnss), ECT_STATUS_OK);
        EXPECT_GNSS_EQ(gnss, 0, 0);
    }

    void
    test_time_era_boundary(const ect_time_scale_t scale, uint32_t full_epoch, int32_t expected_era)
    {
        ect_epoch_t epoch;
        ect_gnss_time_t gnss;
        ect_gnss_rollover_t rollovers;

        gnss.scale     = scale;
        gnss.epoch     = full_epoch;
        gnss.psOfEpoch = 0;

        ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
        ASSERT_EQ(ectGnssRolloversFromReference(&epoch, &rollovers), ECT_STATUS_OK);

        switch (scale) {
        case ECT_SCALE_GPST:
            EXPECT_EQ(rollovers.gpst, expected_era);
            break;
        case ECT_SCALE_GST:
            EXPECT_EQ(rollovers.gst, expected_era);
            break;
        case ECT_SCALE_BDT:
            EXPECT_EQ(rollovers.bdt, expected_era);
            break;
        case ECT_SCALE_GLOT:
            EXPECT_EQ(rollovers.glot, expected_era);
            break;
        default:
            GTEST_FAIL();
            break;
        }
    }
};

TEST(GnssInternalTest, GnssValidateSuccess)
{
    ect_gnss_time_t gnss;

    ectLeapReset();

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;
    ASSERT_EQ(ectGnssValidate(&gnss), ECT_STATUS_OK);

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = 1024;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;
    ASSERT_EQ(ectGnssValidate(&gnss), ECT_STATUS_OK);

    gnss.scale     = ECT_SCALE_GST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;
    ASSERT_EQ(ectGnssValidate(&gnss), ECT_STATUS_OK);

    gnss.scale     = ECT_SCALE_GST;
    gnss.epoch     = 4096;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;
    ASSERT_EQ(ectGnssValidate(&gnss), ECT_STATUS_OK);

    gnss.scale     = ECT_SCALE_BDT;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;
    ASSERT_EQ(ectGnssValidate(&gnss), ECT_STATUS_OK);

    gnss.scale     = ECT_SCALE_BDT;
    gnss.epoch     = 8192;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;
    ASSERT_EQ(ectGnssValidate(&gnss), ECT_STATUS_OK);

    // GLOT first day has a leap second
    gnss.scale     = ECT_SCALE_GLOT;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_DAY + ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectGnssValidate(&gnss), ECT_STATUS_OK);

    gnss.scale     = ECT_SCALE_GLOT;
    gnss.epoch     = 1461;
    gnss.psOfEpoch = ECT_PS_PER_DAY - 1;
    ASSERT_EQ(ectGnssValidate(&gnss), ECT_STATUS_OK);
}

TEST(GnssInternalTest, GnssValidateOutOfRange)
{
    ect_gnss_time_t gnss;

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_WEEK;
    ASSERT_EQ(ectGnssValidate(&gnss), ECT_STATUS_OUT_OF_RANGE);

    gnss.scale     = ECT_SCALE_GST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_WEEK;
    ASSERT_EQ(ectGnssValidate(&gnss), ECT_STATUS_OUT_OF_RANGE);


    gnss.scale     = ECT_SCALE_BDT;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_WEEK;
    ASSERT_EQ(ectGnssValidate(&gnss), ECT_STATUS_OUT_OF_RANGE);

    // GLOT first day has a leap second
    gnss.scale     = ECT_SCALE_GLOT;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_DAY + ECT_PS_PER_SECOND;
    ASSERT_EQ(ectGnssValidate(&gnss), ECT_STATUS_OUT_OF_RANGE);

    gnss.scale     = ECT_SCALE_GLOT;
    gnss.epoch     = 2;
    gnss.psOfEpoch = ECT_PS_PER_DAY;
    ASSERT_EQ(ectGnssValidate(&gnss), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(GnssTest, NullArguments)
{
    ect_gnss_time_t gnss;
    ect_epoch_t epoch;
    ect_gnss_rollover_t rollovers;

    ASSERT_EQ(ectEpochFromGnssTime(NULL, &epoch), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochFromGnssTime(&gnss, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochToGnssTime(NULL, ECT_SCALE_GPST, &gnss), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GPST, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_GPST, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectGnssTimeToGnssTime(NULL, ECT_SCALE_GPST, &gnss), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GPST, 0, 0, NULL, &gnss),
            ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GPST, 0, 0, &rollovers, NULL),
            ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(NULL, 0, 0, &gnss), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&gnss, 0, 0, NULL), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectGnssRolloversFromReference(NULL, &rollovers), ECT_STATUS_NULL_ARGUMENT);
    ASSERT_EQ(ectGnssRolloversFromReference(&epoch, NULL), ECT_STATUS_NULL_ARGUMENT);
}

TEST_F(GnssTest, TimeScaleOrigin)
{
    test_time_origin(ECT_SCALE_GPST, 44244, 19 * ECT_PS_PER_SECOND);
    test_time_origin(ECT_SCALE_GST, 51412, 19 * ECT_PS_PER_SECOND);
    test_time_origin(ECT_SCALE_BDT, 53736, 33 * ECT_PS_PER_SECOND);
    test_time_origin(ECT_SCALE_GLOT, 50082, 75629 * ECT_PS_PER_SECOND);
}

TEST_F(GnssTest, TimeScaleEraBoundary)
{
    test_time_era_boundary(ECT_SCALE_GPST, 1024 - 1, 0);
    test_time_era_boundary(ECT_SCALE_GPST, 1024, 1);
    test_time_era_boundary(ECT_SCALE_GPST, 2048 - 1, 1);
    test_time_era_boundary(ECT_SCALE_GPST, 2048, 2);
    test_time_era_boundary(ECT_SCALE_GPST, 3072 - 1, 2);
    test_time_era_boundary(ECT_SCALE_GPST, 3072, 3);
    test_time_era_boundary(ECT_SCALE_GST, 4096 - 1, 0);
    test_time_era_boundary(ECT_SCALE_GST, 4096, 1);
    test_time_era_boundary(ECT_SCALE_GST, 8192 - 1, 1);
    test_time_era_boundary(ECT_SCALE_GST, 8192, 2);
    test_time_era_boundary(ECT_SCALE_BDT, 8192 - 1, 0);
    test_time_era_boundary(ECT_SCALE_BDT, 8192, 1);
    test_time_era_boundary(ECT_SCALE_GLOT, 1461 - 1, 1);
    test_time_era_boundary(ECT_SCALE_GLOT, 1461, 2);
}

TEST_F(GnssTest, EpochFromGnssTimeEndOfFirstWeekOrDay)
{
    ect_epoch_t epoch;
    ect_gnss_time_t gnss;

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 44244 + 7, 19 * ECT_PS_PER_SECOND - 1);

    gnss.scale     = ECT_SCALE_GST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 51412 + 7, 19 * ECT_PS_PER_SECOND - 1);

    gnss.scale     = ECT_SCALE_BDT;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 53736 + 7, 33 * ECT_PS_PER_SECOND - 1);

    // GLOT has a leap second just at the timescale origin, so the first day is 1 second longer than
    // the nominal day. We check that both instants are valid and correct
    gnss.scale     = ECT_SCALE_GLOT;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_DAY - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 50082 + 1, 75629 * ECT_PS_PER_SECOND - 1);

    gnss.scale     = ECT_SCALE_GLOT;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_DAY + ECT_PS_PER_SECOND - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 50082 + 1, (75629 + 1) * ECT_PS_PER_SECOND - 1);
}

TEST_F(GnssTest, EpochFromGnssTimeEndOfSecondWeekOrDay)
{
    ect_epoch_t epoch;
    ect_gnss_time_t gnss;

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = 1;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 44244 + 2 * 7, 19 * ECT_PS_PER_SECOND - 1);

    gnss.scale     = ECT_SCALE_GST;
    gnss.epoch     = 1;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 51412 + 2 * 7, 19 * ECT_PS_PER_SECOND - 1);

    gnss.scale     = ECT_SCALE_BDT;
    gnss.epoch     = 1;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 53736 + 2 * 7, 33 * ECT_PS_PER_SECOND - 1);

    // GLOT has a leap second just at the timescale origin, so the first day is 1 second longer. We
    // check that the instant at the second day is shiftedby 1 s
    gnss.scale     = ECT_SCALE_GLOT;
    gnss.epoch     = 1;
    gnss.psOfEpoch = ECT_PS_PER_DAY - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 50082 + 2, (75629 + 1) * ECT_PS_PER_SECOND - 1);
}

TEST_F(GnssTest, EpochFromGnssTimeEndOfFirstEra)
{
    ect_epoch_t epoch;
    ect_gnss_time_t gnss;

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = 1023;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 44244 + 1024 * 7, 19 * ECT_PS_PER_SECOND - 1);

    gnss.scale     = ECT_SCALE_GST;
    gnss.epoch     = 4095;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 51412 + 4096 * 7, 19 * ECT_PS_PER_SECOND - 1);

    gnss.scale     = ECT_SCALE_BDT;
    gnss.epoch     = 8191;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 53736 + 8192 * 7, 33 * ECT_PS_PER_SECOND - 1);

    // GLOT has 3 leap seconds from its origin to the first era end (2000/12/31)
    gnss.scale     = ECT_SCALE_GLOT;
    gnss.epoch     = 1460;
    gnss.psOfEpoch = ECT_PS_PER_DAY - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 50082 + 1461, (75629 + 3) * ECT_PS_PER_SECOND - 1);
}

TEST_F(GnssTest, EpochFromGnssTimeStartOfSecondEra)
{
    ect_epoch_t epoch;
    ect_gnss_time_t gnss;

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = 1024;
    gnss.psOfEpoch = 0;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 44244 + 1024 * 7, 19 * ECT_PS_PER_SECOND);

    gnss.scale     = ECT_SCALE_GST;
    gnss.epoch     = 4096;
    gnss.psOfEpoch = 0;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 51412 + 4096 * 7, 19 * ECT_PS_PER_SECOND);

    gnss.scale     = ECT_SCALE_BDT;
    gnss.epoch     = 8192;
    gnss.psOfEpoch = 0;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 53736 + 8192 * 7, 33 * ECT_PS_PER_SECOND);

    // GLOT has 3 leap seconds from its origin to the first era end (2000/12/31)
    gnss.scale     = ECT_SCALE_GLOT;
    gnss.epoch     = 1461;
    gnss.psOfEpoch = 0;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 50082 + 1461, (75629 + 3) * ECT_PS_PER_SECOND);
}

TEST_F(GnssTest, EpochFromGnssTimeWeekFractionsHandling)
{
    ect_epoch_t epoch;
    ect_gnss_time_t gnss;

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = 1 * ECT_PS_PER_DAY + 5;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 44244 + 1, 19 * ECT_PS_PER_SECOND + 5);

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = 2 * ECT_PS_PER_DAY + 5;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 44244 + 2, 19 * ECT_PS_PER_SECOND + 5);

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = 4 * ECT_PS_PER_DAY + 5;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 44244 + 4, 19 * ECT_PS_PER_SECOND + 5);

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = 6 * ECT_PS_PER_DAY + 5;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 44244 + 6, 19 * ECT_PS_PER_SECOND + 5);
}

TEST_F(GnssTest, EpochFromGnssTimeUnnormalized)
{
    ect_epoch_t epoch;
    ect_gnss_time_t gnss;

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_WEEK;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OUT_OF_RANGE);

    gnss.scale     = ECT_SCALE_GST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_WEEK;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OUT_OF_RANGE);

    gnss.scale     = ECT_SCALE_BDT;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_WEEK;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OUT_OF_RANGE);

    gnss.scale     = ECT_SCALE_GLOT;
    gnss.epoch     = 0;
    gnss.psOfEpoch = ECT_PS_PER_DAY + ECT_PS_PER_SECOND;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(GnssTest, EpochFromGnssTimeOverflow)
{
    ect_epoch_t epoch;
    ect_gnss_time_t gnss;

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = UINT32_MAX;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OVERFLOW);

    gnss.scale     = ECT_SCALE_GST;
    gnss.epoch     = UINT32_MAX;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OVERFLOW);

    gnss.scale     = ECT_SCALE_BDT;
    gnss.epoch     = UINT32_MAX;
    gnss.psOfEpoch = ECT_PS_PER_WEEK - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OVERFLOW);

    gnss.scale     = ECT_SCALE_GLOT;
    gnss.epoch     = UINT32_MAX;
    gnss.psOfEpoch = ECT_PS_PER_DAY - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OVERFLOW);
}

TEST_F(GnssTest, EpochFromGnssTimeUnsupportedScales)
{
    ect_epoch_t epoch;
    ect_gnss_time_t gnss = { ECT_SCALE_GPST, 0, 0 };

    gnss.scale = ECT_SCALE_TAI;
    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_UNSUPPORTED_SCALE);
    gnss.scale = ECT_SCALE_TT;
    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_UNSUPPORTED_SCALE);
    gnss.scale = ECT_SCALE_UTC;
    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_UNSUPPORTED_SCALE);
    gnss.scale = ECT_SCALE_UT1;
    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_UNSUPPORTED_SCALE);
}

TEST_F(GnssTest, EpochToGnssTimeEndOfFirstWeekOrDay)
{
    ect_epoch_t epoch;
    ect_gnss_time_t gnss;

    epoch.mjd     = 44244 + 7;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GPST, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, ECT_PS_PER_WEEK - 1);

    epoch.mjd     = 51412 + 7;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GST, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, ECT_PS_PER_WEEK - 1);

    epoch.mjd     = 53736 + 7;
    epoch.psOfDay = 33 * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_BDT, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, ECT_PS_PER_WEEK - 1);

    // GLOT has a leap second at its origin, so the LOD is 1 s more
    epoch.mjd     = 50082 + 1;
    epoch.psOfDay = (75600 + 30) * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GLOT, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, ECT_PS_PER_DAY + ECT_PS_PER_SECOND - 1);
}

TEST_F(GnssTest, EpochToGnssTimeStartOfSecondWeekOrDay)
{
    ect_epoch_t epoch;
    ect_gnss_time_t gnss;

    epoch.mjd     = 44244 + 7;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GPST, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1, 0);

    epoch.mjd     = 51412 + 7;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GST, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1, 0);

    epoch.mjd     = 53736 + 7;
    epoch.psOfDay = 33 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_BDT, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1, 0);

    // GLOT has a leap second at its origin, so the LOD is 1 s more
    epoch.mjd     = 50082 + 1;
    epoch.psOfDay = (75600 + 30) * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GLOT, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1, 0);
}

TEST_F(GnssTest, EpochToGnssTimeEndOfFirstEra)
{
    ect_epoch_t epoch;
    ect_gnss_time_t gnss;

    epoch.mjd     = 44244 + 1024 * 7;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GPST, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1023, ECT_PS_PER_WEEK - 1);

    epoch.mjd     = 51412 + 4096 * 7;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GST, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4095, ECT_PS_PER_WEEK - 1);

    epoch.mjd     = 53736 + 8192 * 7;
    epoch.psOfDay = 33 * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_BDT, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8191, ECT_PS_PER_WEEK - 1);

    // GLOT has a 3 leap seconds since its origin to the end of the first era
    epoch.mjd     = 50082 + 1461;
    epoch.psOfDay = (75600 + 32) * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GLOT, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1460, ECT_PS_PER_DAY - 1);
}

TEST_F(GnssTest, EpochToGnssTimeStartOfSecondEra)
{
    ect_epoch_t epoch;
    ect_gnss_time_t gnss;

    epoch.mjd     = 44244 + 1024 * 7;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GPST, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, 0);

    epoch.mjd     = 51412 + 4096 * 7;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GST, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, 0);

    epoch.mjd     = 53736 + 8192 * 7;
    epoch.psOfDay = 33 * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_BDT, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 0);

    // GLOT has a 3 leap seconds since its origin to the end of the first era
    epoch.mjd     = 50082 + 1461;
    epoch.psOfDay = (75600 + 32) * ECT_PS_PER_SECOND;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GLOT, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1461, 0);
}

TEST_F(GnssTest, EpochToGnssTimeBeforeTimeScaleOrigin)
{
    ect_epoch_t epoch;
    ect_gnss_time_t gnss;

    epoch.mjd     = 44244;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GPST, &gnss), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 51412;
    epoch.psOfDay = 19 * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GST, &gnss), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 53736;
    epoch.psOfDay = 33 * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_BDT, &gnss), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 50082;
    epoch.psOfDay = (75600 + 29) * ECT_PS_PER_SECOND - 1;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GLOT, &gnss), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(GnssTest, EpochToGnssTimeUnnormalized)
{
    ect_epoch_t epoch;
    ect_gnss_time_t gnss;

    epoch.mjd     = 44244;
    epoch.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GPST, &gnss), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 51412;
    epoch.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GST, &gnss), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 53736;
    epoch.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_BDT, &gnss), ECT_STATUS_OUT_OF_RANGE);

    epoch.mjd     = 50082;
    epoch.psOfDay = ECT_PS_PER_DAY;
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GLOT, &gnss), ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(GnssTest, EpochToGnssTimeUnsupportedScales)
{
    ect_epoch_t epoch = { 0, 0 };
    ect_gnss_time_t gnss;

    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_TAI, &gnss), ECT_STATUS_UNSUPPORTED_SCALE);
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_TT, &gnss), ECT_STATUS_UNSUPPORTED_SCALE);
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_UTC, &gnss), ECT_STATUS_UNSUPPORTED_SCALE);
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_UT1, &gnss), ECT_STATUS_UNSUPPORTED_SCALE);
}

TEST_F(GnssTest, GnssTimeToGnssTimeNewerScalesAreRejected)
{
    ect_gnss_time_t gnss, target;

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = 0;

    ASSERT_NE(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_GLOT, &target), ECT_STATUS_OK);
    ASSERT_NE(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_GST, &target), ECT_STATUS_OK);
    ASSERT_NE(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_BDT, &target), ECT_STATUS_OK);

    gnss.scale     = ECT_SCALE_GLOT;
    gnss.epoch     = 0;
    gnss.psOfEpoch = 0;

    ASSERT_NE(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_GST, &target), ECT_STATUS_OK);
    ASSERT_NE(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_BDT, &target), ECT_STATUS_OK);

    gnss.scale     = ECT_SCALE_GST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = 0;

    ASSERT_NE(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_BDT, &target), ECT_STATUS_OK);
}

TEST_F(GnssTest, GnssTimeToGnssTimeGlonassOrigin)
{
    ect_gnss_time_t gnss, target;

    gnss.scale     = ECT_SCALE_GLOT;
    gnss.epoch     = 0;
    gnss.psOfEpoch = 0;

    /* GLONASS time origin is 1995/12/31 21:00:00 UTC, which is Sunday, i.e. a week start. At that
     * day DAT = 29 s. GPST is always 19 s behind TAI. Thus the time of week is 21 h + DAT - GPS_TAI
     */
    ASSERT_EQ(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_GPST, &target), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(target, 834, (75600 + 29 - 19) * ECT_PS_PER_SECOND);

    gnss.scale     = ECT_SCALE_GLOT;
    gnss.epoch     = 1461;
    gnss.psOfEpoch = 0;

    /* By the end of the first era (4-year interval) 3 leap seconds were added, so DAT = 32 s. That
     * day is Friday, so we add 5 days to the time of week. */
    ASSERT_EQ(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_GPST, &target), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(target, 1042, 5 * ECT_PS_PER_DAY + (75600 + 32 - 19) * ECT_PS_PER_SECOND);
}

TEST_F(GnssTest, GnssTimeToGnssTimeGalileoOriginMatchesGps)
{
    ect_gnss_time_t gnss, target;

    gnss.scale     = ECT_SCALE_GST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = 0;

    /* Galileo time origin is 1999/08/21 23:59:47 UTC, which coincides with the first rollover of
     * the GPS time. They share the same 19 s offset to TAI, so they are clock aligned. */
    ASSERT_EQ(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_GPST, &target), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(target, 1024, 0);

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = 1024;
    gnss.psOfEpoch = 0;

    ASSERT_EQ(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_GST, &target), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(target, 0, 0);

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = 2048;
    gnss.psOfEpoch = 0;

    ASSERT_EQ(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_GST, &target), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(target, 1024, 0);
}

TEST_F(GnssTest, GnssTimeToGnssTimeBeiDouOrigin)
{
    ect_gnss_time_t gnss, target;

    gnss.scale     = ECT_SCALE_BDT;
    gnss.epoch     = 0;
    gnss.psOfEpoch = 0;

    /* BeiDou time origin is 2006/01/01 00:00:00 UTC. Its offset to TAI is 33 s, so its clock is
     * constantly 14 s behind GPS. */
    ASSERT_EQ(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_GPST, &target), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(target, 1356, (33 - 19) * ECT_PS_PER_SECOND);

    gnss.scale     = ECT_SCALE_BDT;
    gnss.epoch     = 1234;
    gnss.psOfEpoch = 5678;

    ASSERT_EQ(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_GPST, &target), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(target, 1356 + 1234, (33 - 19) * ECT_PS_PER_SECOND + 5678);
}

TEST_F(GnssTest, GnssTimeToGnssTimeSameScale)
{
    ect_gnss_time_t gnss, target;

    gnss.scale     = ECT_SCALE_GPST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = 0;

    ASSERT_EQ(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_GPST, &target), ECT_STATUS_OK);
    EXPECT_EQ(target.scale, ECT_SCALE_GPST);
    EXPECT_GNSS_EQ(target, 0, 0);

    gnss.scale     = ECT_SCALE_GST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = 0;

    ASSERT_EQ(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_GST, &target), ECT_STATUS_OK);
    EXPECT_EQ(target.scale, ECT_SCALE_GST);
    EXPECT_GNSS_EQ(target, 0, 0);

    gnss.scale     = ECT_SCALE_BDT;
    gnss.epoch     = 0;
    gnss.psOfEpoch = 0;

    ASSERT_EQ(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_BDT, &target), ECT_STATUS_OK);
    EXPECT_EQ(target.scale, ECT_SCALE_BDT);
    EXPECT_GNSS_EQ(target, 0, 0);

    gnss.scale     = ECT_SCALE_GLOT;
    gnss.epoch     = 1;
    gnss.psOfEpoch = 0;

    ASSERT_EQ(ectGnssTimeToGnssTime(&gnss, ECT_SCALE_GLOT, &target), ECT_STATUS_OK);
    EXPECT_EQ(target.scale, ECT_SCALE_GLOT);
    EXPECT_GNSS_EQ(target, 1, 0);
}

TEST_F(GnssTest, GnssTimeFromEncodedWithRolloversGps)
{
    ect_gnss_time_t gnss;
    ect_gnss_rollover_t rollovers;

    rollovers.gpst = 0;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GPST, 0, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GPST, 555, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 555, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GPST, 1023, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1023, 0);

    rollovers.gpst = 1;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GPST, 0, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GPST, 555, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024 + 555, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GPST, 1023, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024 + 1023, 0);

    rollovers.gpst = 2;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GPST, 0, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2 * 1024, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GPST, 555, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2 * 1024 + 555, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GPST, 1023, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2 * 1024 + 1023, 0);
}

TEST_F(GnssTest, GnssTimeFromEncodedWithRolloversGalileo)
{
    ect_gnss_time_t gnss;
    ect_gnss_rollover_t rollovers;

    rollovers.gst = 0;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GST, 0, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GST, 555, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 555, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GST, 4095, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4095, 0);

    rollovers.gst = 1;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GST, 0, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GST, 555, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096 + 555, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GST, 4095, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096 + 4095, 0);

    rollovers.gst = 2;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GST, 0, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2 * 4096, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GST, 555, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2 * 4096 + 555, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GST, 4095, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2 * 4096 + 4095, 0);
}

TEST_F(GnssTest, GnssTimeFromEncodedWithRolloversBeiDou)
{
    ect_gnss_time_t gnss;
    ect_gnss_rollover_t rollovers;

    rollovers.bdt = 0;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_BDT, 0, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_BDT, 555, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 555, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_BDT, 8191, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8191, 0);

    rollovers.bdt = 1;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_BDT, 0, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_BDT, 555, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192 + 555, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_BDT, 8191, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192 + 8191, 0);

    rollovers.bdt = 2;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_BDT, 0, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2 * 8192, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_BDT, 555, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2 * 8192 + 555, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_BDT, 8191, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2 * 8192 + 8191, 0);
}

TEST_F(GnssTest, GnssTimeFromEncodedWithRolloversGlonass)
{
    ect_gnss_time_t gnss;
    ect_gnss_rollover_t rollovers;

    /* GLONASS rollover field is the N4 interval, so it starts at 1. The encodedEpoch is the NT/NA
     * day in the 4-year interval, so it starts at 1 and can reach 1461. However, the full epoch
     * stored in the gnss struct is the continuous count of days since its start, so it will not
     * coincide with the NT/NA day. */
    rollovers.glot = 1;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GLOT, 1, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GLOT, 555, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 555 - 1, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GLOT, 1461, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1461 - 1, 0);

    rollovers.glot = 2;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GLOT, 1, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1461, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GLOT, 555, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1461 + 555 - 1, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GLOT, 1461, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1461 + 1461 - 1, 0);

    rollovers.glot = 3;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GLOT, 1, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2 * 1461, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GLOT, 555, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2 * 1461 + 555 - 1, 0);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GLOT, 1461, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2 * 1461 + 1461 - 1, 0);
}

TEST_F(GnssTest, GnssTimeFromEncodedWithRolloversCurrent)
{
    ect_gnss_time_t gnss;
    ect_gnss_rollover_t rollovers;

    /* Test epoch: 2026/12/01 12:00:00 UTC */
    rollovers.gpst = 2;
    rollovers.gst  = 0;
    rollovers.bdt  = 0;
    rollovers.glot = 8;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GPST,
                    399,
                    2 * ECT_PS_PER_DAY + 12 * ECT_PS_PER_HOUR + 18 * ECT_PS_PER_SECOND,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2447, 2 * ECT_PS_PER_DAY + 12 * ECT_PS_PER_HOUR + 18 * ECT_PS_PER_SECOND);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GST,
                    1423,
                    2 * ECT_PS_PER_DAY + 12 * ECT_PS_PER_HOUR + 18 * ECT_PS_PER_SECOND,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1423, 2 * ECT_PS_PER_DAY + 12 * ECT_PS_PER_HOUR + 18 * ECT_PS_PER_SECOND);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_BDT,
                    1091,
                    2 * ECT_PS_PER_DAY + 12 * ECT_PS_PER_HOUR + 4 * ECT_PS_PER_SECOND,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1091, 2 * ECT_PS_PER_DAY + 12 * ECT_PS_PER_HOUR + 4 * ECT_PS_PER_SECOND);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GLOT,
                    1066,
                    (12 + 3) * ECT_PS_PER_HOUR,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11292, (12 + 3) * ECT_PS_PER_HOUR);
}

TEST_F(GnssTest, GnssTimeFromEncodedWithRolloversGlonassAtPositiveLeapSecond)
{
    ect_epoch_t epoch;
    ect_gnss_time_t gnss;
    ect_gnss_rollover_t rollovers;

    /* Test case: Adding a positive leap second on 2027/01/01 00:00:00 UTC. */
    ASSERT_EQ(ectLeapAdd(61406, 38), ECT_STATUS_OK);

    rollovers.gpst = 2;
    rollovers.gst  = 0;
    rollovers.bdt  = 0;
    rollovers.glot = 8;

    /* Test the instant at which the negative leap second occur */
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GLOT,
                    1097,
                    3 * ECT_PS_PER_HOUR,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11323, 3 * ECT_PS_PER_HOUR);

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 61406, 37 * ECT_PS_PER_SECOND);

    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GLOT, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11323, 3 * ECT_PS_PER_HOUR);

    /* Now test the instant one second later. As the input is elapsed psOfEpoch, the positive leap
     * second should not produce any shift here */
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GLOT,
                    1097,
                    3 * ECT_PS_PER_HOUR + ECT_PS_PER_SECOND,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11323, 3 * ECT_PS_PER_HOUR + ECT_PS_PER_SECOND);

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 61406, 38 * ECT_PS_PER_SECOND);

    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GLOT, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11323, 3 * ECT_PS_PER_HOUR + ECT_PS_PER_SECOND);

    /* Finally test the instant one second before the end of the GLONASS day. This would be the last
     * accepted elapsed time. */
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GLOT,
                    1097,
                    24 * ECT_PS_PER_HOUR + ECT_PS_PER_SECOND - 1,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11323, 24 * ECT_PS_PER_HOUR + ECT_PS_PER_SECOND - 1);

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(
            epoch,
            61406,
            37 * ECT_PS_PER_SECOND + 21 * ECT_PS_PER_HOUR + ECT_PS_PER_SECOND - 1);

    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GLOT, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11323, 24 * ECT_PS_PER_HOUR + ECT_PS_PER_SECOND - 1);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GLOT,
                    1097,
                    24 * ECT_PS_PER_HOUR + ECT_PS_PER_SECOND,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OUT_OF_RANGE);

    /* Now test the instant at the start of the next GLONASS day. */
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GLOT, 1098, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11324, 0);

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(
            epoch,
            61406,
            37 * ECT_PS_PER_SECOND + 21 * ECT_PS_PER_HOUR + ECT_PS_PER_SECOND);

    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GLOT, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11324, 0);
}

TEST_F(GnssTest, GnssTimeFromEncodedWithRolloversGlonassAtNegativeLeapSecond)
{
    ect_epoch_t epoch;
    ect_gnss_time_t gnss;
    ect_gnss_rollover_t rollovers;

    /* Test case: Adding a negative leap second on 2027/01/01 00:00:00 UTC. */
    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);

    rollovers.gpst = 2;
    rollovers.gst  = 0;
    rollovers.bdt  = 0;
    rollovers.glot = 8;

    /* Test the instant at which the negative leap second occur */
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GLOT,
                    1097,
                    3 * ECT_PS_PER_HOUR - ECT_PS_PER_SECOND,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11323, 3 * ECT_PS_PER_HOUR - ECT_PS_PER_SECOND);

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 61406, 36 * ECT_PS_PER_SECOND);

    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GLOT, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11323, 3 * ECT_PS_PER_HOUR - ECT_PS_PER_SECOND);

    /* Now test the instant one second later. As the input is elapsed psOfEpoch, the negative leap
     * second should not produce any shift here */
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GLOT,
                    1097,
                    3 * ECT_PS_PER_HOUR,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11323, 3 * ECT_PS_PER_HOUR);

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 61406, 37 * ECT_PS_PER_SECOND);

    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GLOT, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11323, 3 * ECT_PS_PER_HOUR);

    /* Finally test the instant one second before the end of the GLONASS day. This would be the last
     * accepted elapsed time, because the negative leap second shortened the LOD. */
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GLOT,
                    1097,
                    24 * ECT_PS_PER_HOUR - ECT_PS_PER_SECOND - 1,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11323, 24 * ECT_PS_PER_HOUR - ECT_PS_PER_SECOND - 1);

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(
            epoch,
            61406,
            37 * ECT_PS_PER_SECOND + 21 * ECT_PS_PER_HOUR - ECT_PS_PER_SECOND - 1);

    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GLOT, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11323, 24 * ECT_PS_PER_HOUR - ECT_PS_PER_SECOND - 1);

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GLOT,
                    1097,
                    24 * ECT_PS_PER_HOUR - ECT_PS_PER_SECOND,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OUT_OF_RANGE);

    /* Now test the instant at the start of the next GLONASS day. */
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GLOT, 1098, 0, &rollovers, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11324, 0);

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(
            epoch,
            61406,
            37 * ECT_PS_PER_SECOND + 21 * ECT_PS_PER_HOUR - ECT_PS_PER_SECOND);

    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_GLOT, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 11324, 0);
}

TEST_F(GnssTest, GnssTimeFromEncodedWithRolloversOutOfRangePsOfEpoch)
{
    ect_gnss_time_t gnss;
    ect_gnss_rollover_t rollovers;

    rollovers.gpst = 0;
    rollovers.gst  = 0;
    rollovers.bdt  = 0;
    rollovers.glot = 1;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GPST,
                    0,
                    ECT_PS_PER_WEEK,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GST,
                    0,
                    ECT_PS_PER_WEEK,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_BDT,
                    0,
                    ECT_PS_PER_WEEK,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OUT_OF_RANGE);

    /* Day zero GLONASS has a positive leap second */
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GLOT,
                    1,
                    ECT_PS_PER_DAY,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OK);
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GLOT,
                    1,
                    ECT_PS_PER_DAY + ECT_PS_PER_SECOND,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OUT_OF_RANGE);

    /* Test case: Adding a negative leap second on 2027/01/01 00:00:00 UTC. */
    ASSERT_EQ(ectLeapAdd(61406, 36), ECT_STATUS_OK);
    rollovers.glot = 8;
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GLOT,
                    1097,
                    ECT_PS_PER_DAY - ECT_PS_PER_SECOND - 1,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OK);
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(
                    ECT_SCALE_GLOT,
                    1097,
                    ECT_PS_PER_DAY - ECT_PS_PER_SECOND,
                    &rollovers,
                    &gnss),
            ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(GnssTest, GnssTimeFromEncodedWithRolloversOutOfRangeEncodedEpochs)
{
    ect_gnss_time_t gnss;
    ect_gnss_rollover_t rollovers;

    rollovers.gpst = 2;
    rollovers.gst  = 0;
    rollovers.bdt  = 0;
    rollovers.glot = 8;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GPST, 1024, 0, &rollovers, &gnss),
            ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GST, 4096, 0, &rollovers, &gnss),
            ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_BDT, 8192, 0, &rollovers, &gnss),
            ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GLOT, 0, 0, &rollovers, &gnss),
            ECT_STATUS_OUT_OF_RANGE);
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GLOT, 1462, 0, &rollovers, &gnss),
            ECT_STATUS_OUT_OF_RANGE);
}

TEST_F(GnssTest, GnssTimeFromEncodedWithRolloversInvalidRollover)
{
    ect_gnss_time_t gnss;
    ect_gnss_rollover_t rollovers;

    rollovers.glot = 0;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_GLOT, 1, 0, &rollovers, &gnss),
            ECT_STATUS_INVALID_ARGUMENT);
}

TEST_F(GnssTest, GnssTimeFromEncodedWithRolloversInvalidTimeScales)
{
    ect_gnss_time_t gnss;
    ect_gnss_rollover_t rollovers;

    rollovers.gpst = 2;
    rollovers.gst  = 0;
    rollovers.bdt  = 0;
    rollovers.glot = 8;

    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_TAI, 0, 0, &rollovers, &gnss),
            ECT_STATUS_UNSUPPORTED_SCALE);
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_TT, 4096, 0, &rollovers, &gnss),
            ECT_STATUS_UNSUPPORTED_SCALE);
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_UTC, 8192, 0, &rollovers, &gnss),
            ECT_STATUS_UNSUPPORTED_SCALE);
    ASSERT_EQ(
            ectGnssTimeFromEncodedWithRollovers(ECT_SCALE_UT1, 0, 0, &rollovers, &gnss),
            ECT_STATUS_UNSUPPORTED_SCALE);
}

TEST_F(GnssTest, GnssTimeFromEncodedBoundedGpsReferenceStartOfEpoch)
{
    ect_gnss_time_t reference;
    ect_gnss_time_t gnss;

    reference.scale     = ECT_SCALE_GPST;
    reference.psOfEpoch = 0;

    /* Reference: Starting epoch */
    reference.epoch = 0;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, ECT_PS_PER_WEEK - 1);

    /* Reference near start of era */
    reference.epoch = 10;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, ECT_PS_PER_WEEK - 1);

    /* Reference near end of era */
    reference.epoch = 1014;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 1014, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, ECT_PS_PER_WEEK - 1);

    /* Reference at start of era */
    reference.epoch = 1024;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 1014, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, ECT_PS_PER_WEEK - 1);

    /* Reference near start of era */
    reference.epoch = 1034;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 1014, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, ECT_PS_PER_WEEK - 1);

    /* Reference near end of era */
    reference.epoch = 2038;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2058, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2048, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2038, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2058, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2048, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2038, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2058, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2048, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 1014, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2038, ECT_PS_PER_WEEK - 1);

    /* Reference at start of era */
    reference.epoch = 2048;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2058, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2048, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2038, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2058, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2048, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2038, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2058, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2048, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 1014, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2038, ECT_PS_PER_WEEK - 1);
}

TEST_F(GnssTest, GnssTimeFromEncodedBoundedGpsReferenceEndOfEpoch)
{
    ect_gnss_time_t reference;
    ect_gnss_time_t gnss;

    /* It doesn't matter if the reference is near the end of epoch. Only its unambiguous full epoch
     * is needed to resolve the input encoded epoch. */
    reference.scale     = ECT_SCALE_GPST;
    reference.psOfEpoch = ECT_PS_PER_WEEK - 1;

    /* Reference: Starting epoch */
    reference.epoch = 0;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, ECT_PS_PER_WEEK - 1);

    /* Reference near start of era */
    reference.epoch = 10;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, ECT_PS_PER_WEEK - 1);

    /* Reference near end of era */
    reference.epoch = 1014;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 1014, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, ECT_PS_PER_WEEK - 1);

    /* Reference at start of era */
    reference.epoch = 1024;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 1014, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, ECT_PS_PER_WEEK - 1);

    /* Reference near start of era */
    reference.epoch = 1034;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1034, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1024, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 1014, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 1014, ECT_PS_PER_WEEK - 1);

    /* Reference near end of era */
    reference.epoch = 2038;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2058, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2048, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2038, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2058, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2048, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2038, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2058, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2048, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 1014, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2038, ECT_PS_PER_WEEK - 1);

    /* Reference at start of era */
    reference.epoch = 2048;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2058, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2048, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2038, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2058, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2048, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 1014, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2038, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2058, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2048, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 1014, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 2038, ECT_PS_PER_WEEK - 1);
}

TEST_F(GnssTest, GnssTimeFromEncodedBoundedGalileoReferenceStartOfEpoch)
{
    ect_gnss_time_t reference;
    ect_gnss_time_t gnss;

    reference.scale     = ECT_SCALE_GST;
    reference.psOfEpoch = 0;

    /* Reference: Starting epoch */
    reference.epoch = 0;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, ECT_PS_PER_WEEK - 1);

    /* Reference near start of era */
    reference.epoch = 10;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, ECT_PS_PER_WEEK - 1);

    /* Reference near end of era */
    reference.epoch = 4086;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 4086, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, ECT_PS_PER_WEEK - 1);

    /* Reference at start of era */
    reference.epoch = 4096;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 4086, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, ECT_PS_PER_WEEK - 1);

    /* Reference near start of era */
    reference.epoch = 4106;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 4086, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, ECT_PS_PER_WEEK - 1);

    /* Reference near end of era */
    reference.epoch = 8182;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 4086, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, ECT_PS_PER_WEEK - 1);

    /* Reference at start of era */
    reference.epoch = 8192;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 4086, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, ECT_PS_PER_WEEK - 1);
}

TEST_F(GnssTest, GnssTimeFromEncodedBoundedGalileoReferenceEndOfEpoch)
{
    ect_gnss_time_t reference;
    ect_gnss_time_t gnss;

    /* It doesn't matter if the reference is near the end of epoch. Only its unambiguous full epoch
     * is needed to resolve the input encoded epoch. */
    reference.scale     = ECT_SCALE_GST;
    reference.psOfEpoch = ECT_PS_PER_WEEK - 1;

    /* Reference: Starting epoch */
    reference.epoch = 0;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, ECT_PS_PER_WEEK - 1);

    /* Reference near start of era */
    reference.epoch = 10;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, ECT_PS_PER_WEEK - 1);

    /* Reference near end of era */
    reference.epoch = 4086;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 4086, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, ECT_PS_PER_WEEK - 1);

    /* Reference at start of era */
    reference.epoch = 4096;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 4086, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, ECT_PS_PER_WEEK - 1);

    /* Reference near start of era */
    reference.epoch = 4106;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4106, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4096, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 4086, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 4086, ECT_PS_PER_WEEK - 1);

    /* Reference near end of era */
    reference.epoch = 8182;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 4086, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, ECT_PS_PER_WEEK - 1);

    /* Reference at start of era */
    reference.epoch = 8192;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 4086, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 4086, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, ECT_PS_PER_WEEK - 1);
}

TEST_F(GnssTest, GnssTimeFromEncodedBoundedBeiDouReferenceStartOfEpoch)
{
    ect_gnss_time_t reference;
    ect_gnss_time_t gnss;

    reference.scale     = ECT_SCALE_BDT;
    reference.psOfEpoch = 0;

    /* Reference: Starting epoch */
    reference.epoch = 0;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, ECT_PS_PER_WEEK - 1);

    /* Reference near start of era */
    reference.epoch = 10;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, ECT_PS_PER_WEEK - 1);

    /* Reference near end of era */
    reference.epoch = 8182;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 8182, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, ECT_PS_PER_WEEK - 1);

    /* Reference at start of era */
    reference.epoch = 8192;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 8182, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, ECT_PS_PER_WEEK - 1);

    /* Reference near start of era */
    reference.epoch = 8202;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 8182, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, ECT_PS_PER_WEEK - 1);

    /* Reference near end of era */
    reference.epoch = 16374;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16394, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16384, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16374, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16394, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16384, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16374, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16394, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16384, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 8182, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16374, ECT_PS_PER_WEEK - 1);

    /* Reference at start of era */
    reference.epoch = 16384;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16394, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16384, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16374, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16394, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16384, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16374, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16394, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16384, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 8182, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16374, ECT_PS_PER_WEEK - 1);
}

TEST_F(GnssTest, GnssTimeFromEncodedBoundedBeiDouReferenceEndOfEpoch)
{
    ect_gnss_time_t reference;
    ect_gnss_time_t gnss;

    /* It doesn't matter if the reference is near the end of epoch. Only its unambiguous full epoch
     * is needed to resolve the input encoded epoch. */
    reference.scale     = ECT_SCALE_BDT;
    reference.psOfEpoch = ECT_PS_PER_WEEK - 1;

    /* Reference: Starting epoch */
    reference.epoch = 0;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 0, ECT_PS_PER_WEEK - 1);

    /* Reference near start of era */
    reference.epoch = 10;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 10, ECT_PS_PER_WEEK - 1);

    /* Reference near end of era */
    reference.epoch = 8182;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 8182, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, ECT_PS_PER_WEEK - 1);

    /* Reference at start of era */
    reference.epoch = 8192;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 8182, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, ECT_PS_PER_WEEK - 1);

    /* Reference near start of era */
    reference.epoch = 8202;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8202, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8192, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 8182, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 8182, ECT_PS_PER_WEEK - 1);

    /* Reference near end of era */
    reference.epoch = 16374;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16394, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16384, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16374, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16394, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16384, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16374, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16394, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16384, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 8182, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16374, ECT_PS_PER_WEEK - 1);

    /* Reference at start of era */
    reference.epoch = 16384;
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16394, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16384, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 0, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16374, 0);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 10, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16394, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 0, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16384, 1);
    ASSERT_EQ(ectGnssTimeFromEncodedBounded(&reference, 8182, 1, &gnss), ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16374, 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 10, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16394, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 0, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16384, ECT_PS_PER_WEEK - 1);
    ASSERT_EQ(
            ectGnssTimeFromEncodedBounded(&reference, 8182, ECT_PS_PER_WEEK - 1, &gnss),
            ECT_STATUS_OK);
    EXPECT_GNSS_EQ(gnss, 16374, ECT_PS_PER_WEEK - 1);
}

TEST_F(GnssTest, GnssRolloversFromReferenceCurrent)
{
    ect_epoch_t reference;
    ect_gnss_rollover_t rollovers;

    /* Current rollovers (at 2026/12/01) */
    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TAI, 61341, 0, &reference), ECT_STATUS_OK);

    ASSERT_EQ(ectGnssRolloversFromReference(&reference, &rollovers), ECT_STATUS_OK);
    EXPECT_EQ(rollovers.gpst, 2);
    EXPECT_EQ(rollovers.gst, 0);
    EXPECT_EQ(rollovers.bdt, 0);
    EXPECT_EQ(rollovers.glot, 8);
}

TEST_F(GnssTest, GnssRolloversFromReferenceGalileoOrigin)
{
    ect_epoch_t reference;
    ect_gnss_rollover_t rollovers;

    /* Rollovers at Galileo time origin */
    ect_gnss_time_t gnss;
    gnss.scale     = ECT_SCALE_GST;
    gnss.epoch     = 0;
    gnss.psOfEpoch = 0;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &reference), ECT_STATUS_OK);

    ASSERT_EQ(ectGnssRolloversFromReference(&reference, &rollovers), ECT_STATUS_OK);
    EXPECT_EQ(rollovers.gpst, 1);
    EXPECT_EQ(rollovers.gst, 0);
    EXPECT_EQ(rollovers.bdt, 0);
    EXPECT_EQ(rollovers.glot, 1);

    /* One instant before that there should be no GPS rollover */
    ect_duration_t duration = ectDurationFromPs(1);
    ASSERT_EQ(ectEpochSub(&reference, &duration, &reference), ECT_STATUS_OK);

    ASSERT_EQ(ectGnssRolloversFromReference(&reference, &rollovers), ECT_STATUS_OK);
    EXPECT_EQ(rollovers.gpst, 0);
    EXPECT_EQ(rollovers.gst, 0);
    EXPECT_EQ(rollovers.bdt, 0);
    EXPECT_EQ(rollovers.glot, 1);
}

TEST_F(GnssTest, GnssRolloversFromReferenceTooOldClampsRollovers)
{
    ect_epoch_t reference;
    ect_gnss_rollover_t rollovers;

    ASSERT_EQ(ectEpochFromMjd(ECT_SCALE_TAI, 40000, 0, &reference), ECT_STATUS_OK);

    ASSERT_EQ(ectGnssRolloversFromReference(&reference, &rollovers), ECT_STATUS_OK);
    EXPECT_EQ(rollovers.gpst, 0);
    EXPECT_EQ(rollovers.gst, 0);
    EXPECT_EQ(rollovers.bdt, 0);
    EXPECT_EQ(rollovers.glot, 1);
}
