#include <gtest/gtest.h>

#define EXPECT_DURATION_EQ(duration, exp_days, exp_psOfDay) \
    EXPECT_EQ((duration).days, (exp_days));                 \
    EXPECT_EQ((duration).psOfDay, (exp_psOfDay))

#define EXPECT_EPOCH_EQ(epoch, exp_mjd, exp_psOfDay) \
    EXPECT_EQ((epoch).mjd, (exp_mjd));               \
    EXPECT_EQ((epoch).psOfDay, (exp_psOfDay))

#define EXPECT_GNSS_EQ(gnss, exp_epoch, exp_psOfEpoch) \
    EXPECT_EQ((gnss).epoch, (exp_epoch));              \
    EXPECT_EQ((gnss).psOfEpoch, (exp_psOfEpoch))

class EctimeTest {
public:
};

template <typename T>
class EctimeParameterizedTest : public EctimeTest, public ::testing::TestWithParam<T> { };
