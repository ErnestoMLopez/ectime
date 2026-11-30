#include <gtest/gtest.h>

#include "test_ectime.hpp"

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

        gnss.scale     = scale;
        gnss.epoch     = 0;
        gnss.psOfEpoch = 0;

        ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
        EXPECT_EPOCH_EQ(epoch, mjd, ps_of_day);
    }
};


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

TEST_F(GnssTest, TimeOrigin)
{
    test_time_origin(ECT_SCALE_GPST, 44244, 19 * ECT_PS_PER_SECOND);
    test_time_origin(ECT_SCALE_GST, 51412, 19 * ECT_PS_PER_SECOND);
    test_time_origin(ECT_SCALE_BDT, 53736, 33 * ECT_PS_PER_SECOND);
    test_time_origin(ECT_SCALE_GLOT, 50082, 75629 * ECT_PS_PER_SECOND);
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
    gnss.epoch     = 1490;
    gnss.psOfEpoch = ECT_PS_PER_DAY - 1;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 50082 + 1491, (75629 + 3) * ECT_PS_PER_SECOND - 1);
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
    gnss.epoch     = 1491;
    gnss.psOfEpoch = 0;

    ASSERT_EQ(ectEpochFromGnssTime(&gnss, &epoch), ECT_STATUS_OK);
    EXPECT_EPOCH_EQ(epoch, 50082 + 1491, (75629 + 3) * ECT_PS_PER_SECOND);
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

TEST_F(GnssTest, EpochToGnssTimeUnsupportedScales)
{
    ect_epoch_t epoch = { 0, 0 };
    ect_gnss_time_t gnss;

    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_TAI, &gnss), ECT_STATUS_UNSUPPORTED_SCALE);
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_TT, &gnss), ECT_STATUS_UNSUPPORTED_SCALE);
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_UTC, &gnss), ECT_STATUS_UNSUPPORTED_SCALE);
    ASSERT_EQ(ectEpochToGnssTime(&epoch, ECT_SCALE_UT1, &gnss), ECT_STATUS_UNSUPPORTED_SCALE);
}
