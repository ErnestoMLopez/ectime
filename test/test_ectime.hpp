#include <gtest/gtest.h>

#include "ectime/ectime.h"

class EctimeTest {
public:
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
