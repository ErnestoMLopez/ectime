#include <gtest/gtest.h>
#include <iomanip>

#include "ectime/ectime.h"

#define EXPECT_DURATION_EQ(duration, exp_days, exp_psOfDay) \
    EXPECT_EQ((duration).days, (exp_days));                 \
    EXPECT_EQ((duration).psOfDay, (exp_psOfDay))

#define EXPECT_EPOCH_EQ(epoch, exp_mjd, exp_psOfDay) \
    EXPECT_EQ((epoch).mjd, (exp_mjd));               \
    EXPECT_EQ((epoch).psOfDay, (exp_psOfDay))

#define EXPECT_GNSS_EQ(gnss, exp_epoch, exp_psOfEpoch) \
    EXPECT_EQ((gnss).epoch, (exp_epoch));              \
    EXPECT_EQ((gnss).psOfEpoch, (exp_psOfEpoch))


// Classes derived from the C library structs for easy construction and comparison in tests

class Epoch : public ect_epoch_t {
public:
    Epoch(int32_t mjd, uint64_t ps_of_day)
        : ect_epoch_t { mjd, ps_of_day }
    {
    }

    void set(int32_t mjd, uint64_t ps_of_day)
    {
        this->mjd     = mjd;
        this->psOfDay = ps_of_day;
    }
};

class Duration : public ect_duration_t {
public:
    Duration(int32_t days, uint64_t ps_of_day)
        : ect_duration_t { days, ps_of_day }
    {
    }

    void set(int32_t days, uint64_t ps_of_day)
    {
        this->days    = days;
        this->psOfDay = ps_of_day;
    }
};

class Calendar : public ect_calendar_t {
public:
    Calendar(
            int32_t year,
            uint8_t month,
            uint8_t day,
            uint8_t hour,
            uint8_t minute,
            uint8_t second,
            uint64_t ps_of_second)
        : ect_calendar_t { year, month, day, hour, minute, second, ps_of_second }
    {
    }

    void set(
            int32_t year,
            uint8_t month,
            uint8_t day,
            uint8_t hour,
            uint8_t minute,
            uint8_t second,
            uint64_t ps_of_second)
    {
        this->year       = year;
        this->month      = month;
        this->day        = day;
        this->hour       = hour;
        this->minute     = minute;
        this->second     = second;
        this->psOfSecond = ps_of_second;
    }
};

class JulianDate : public ect_julian_date_t {
public:
    JulianDate(double jd1, double jd2)
        : ect_julian_date_t { jd1, jd2 }
    {
    }

    void set(double jd1, double jd2)
    {
        this->jd1 = jd1;
        this->jd2 = jd2;
    }
};

class GnssTime : public ect_gnss_time_t {
public:
    GnssTime(ect_time_scale_t scale, uint32_t epoch, uint64_t ps_of_epoch)
        : ect_gnss_time_t { scale, epoch, ps_of_epoch }
    {
    }

    void set(ect_time_scale_t scale, uint32_t epoch, uint64_t ps_of_epoch)
    {
        this->scale     = scale;
        this->epoch     = epoch;
        this->psOfEpoch = ps_of_epoch;
    }
};

class CcsdsCuc : public ect_ccsds_cuc_t {
public:
    CcsdsCuc(uint8_t coarse_octets, uint8_t fine_octets, uint64_t coarse, uint64_t fine)
        : ect_ccsds_cuc_t { coarse_octets, fine_octets, coarse, fine }
    {
    }

    void set(uint8_t coarse_octets, uint8_t fine_octets, uint64_t coarse, uint64_t fine)
    {
        this->coarseOctets = coarse_octets;
        this->fineOctets   = fine_octets;
        this->coarse       = coarse;
        this->fine         = fine;
    }
};

class CcsdsCds : public ect_ccsds_cds_t {
public:
    CcsdsCds(
            uint8_t day_octets,
            uint8_t sub_ms_octets,
            uint32_t day,
            uint32_t ms_of_day,
            uint32_t sub_ms)
        : ect_ccsds_cds_t { day_octets, sub_ms_octets, day, ms_of_day, sub_ms }
    {
    }

    void set(
            uint8_t day_octets,
            uint8_t sub_ms_octets,
            uint32_t day,
            uint32_t ms_of_day,
            uint32_t sub_ms)
    {
        this->dayOctets   = day_octets;
        this->subMsOctets = sub_ms_octets;
        this->day         = day;
        this->msOfDay     = ms_of_day;
        this->subMs       = sub_ms;
    }
};

class CcsdsCcs : public ect_ccsds_ccs_t {
public:
    CcsdsCcs(
            uint8_t mode,
            uint8_t fraction_digits,
            uint16_t year,
            uint8_t month,
            uint16_t day,
            uint8_t hour,
            uint8_t minute,
            uint8_t second,
            uint64_t fraction)
        : ect_ccsds_ccs_t {
            mode, fraction_digits, year, month, day, hour, minute, second, fraction
        }
    {
    }

    void set(
            uint8_t mode,
            uint8_t fraction_digits,
            uint16_t year,
            uint8_t month,
            uint16_t day,
            uint8_t hour,
            uint8_t minute,
            uint8_t second,
            uint64_t fraction)
    {
        this->mode           = mode;
        this->fractionDigits = fraction_digits;
        this->year           = year;
        this->month          = month;
        this->day            = day;
        this->hour           = hour;
        this->minute         = minute;
        this->second         = second;
        this->fraction       = fraction;
    }
};

class CcsdsAscii : public ect_ccsds_ascii_t {
public:
    CcsdsAscii(
            uint8_t mode,
            uint8_t fraction_digits,
            uint8_t terminator,
            uint16_t year,
            uint8_t month,
            uint16_t day,
            uint8_t hour,
            uint8_t minute,
            uint8_t second,
            uint64_t fraction)
        : ect_ccsds_ascii_t { mode, fraction_digits, terminator, year,    month, day,
                              hour, minute,          second,     fraction }
    {
    }

    void set(
            uint8_t mode,
            uint8_t fraction_digits,
            uint8_t terminator,
            uint16_t year,
            uint8_t month,
            uint16_t day,
            uint8_t hour,
            uint8_t minute,
            uint8_t second,
            uint64_t fraction)
    {
        this->mode           = mode;
        this->fractionDigits = fraction_digits;
        this->terminator     = terminator;
        this->year           = year;
        this->month          = month;
        this->day            = day;
        this->hour           = hour;
        this->minute         = minute;
        this->second         = second;
        this->fraction       = fraction;
    }
};

// Formatting for C enums in case of failed tests

inline std::ostream& operator<<(std::ostream& os, ect_status_t status)
{
    switch (status) {
    case ECT_STATUS_OK:
        return os << "ECT_STATUS_OK";
    case ECT_STATUS_NULL_ARGUMENT:
        return os << "ECT_STATUS_NULL_ARGUMENT";
    case ECT_STATUS_INVALID_ARGUMENT:
        return os << "ECT_STATUS_INVALID_ARGUMENT";
    case ECT_STATUS_INVALID_CALENDAR:
        return os << "ECT_STATUS_INVALID_CALENDAR";
    case ECT_STATUS_OUT_OF_RANGE:
        return os << "ECT_STATUS_OUT_OF_RANGE";
    case ECT_STATUS_OVERFLOW:
        return os << "ECT_STATUS_OVERFLOW";
    case ECT_STATUS_UNSUPPORTED_SCALE:
        return os << "ECT_STATUS_UNSUPPORTED_SCALE";
    default:
        return os << "ect_status_t(" << static_cast<int>(status) << ")";
    }
}

inline std::ostream& operator<<(std::ostream& os, ect_time_scale_t scale)
{
    switch (scale) {
    case ECT_SCALE_TAI:
        return os << "ECT_SCALE_TAI";
    case ECT_SCALE_TT:
        return os << "ECT_SCALE_TT";
    case ECT_SCALE_UTC:
        return os << "ECT_SCALE_UTC";
    case ECT_SCALE_GPST:
        return os << "ECT_SCALE_GPST";
    case ECT_SCALE_GST:
        return os << "ECT_SCALE_GST";
    case ECT_SCALE_BDT:
        return os << "ECT_SCALE_BDT";
    case ECT_SCALE_GLOT:
        return os << "ECT_SCALE_GLOT";
    case ECT_SCALE_UT1:
        return os << "ECT_SCALE_UT1";
    default:
        return os << "ect_time_scale_t(" << static_cast<int>(scale) << ")";
    }
}

// Formatting for C structs in case of failed tests. We need the

inline std::ostream& operator<<(std::ostream& os, const ect_epoch_t& epoch)
{
    return os << "\n{\n"
              << "  mjd     = " << epoch.mjd << "\n"
              << "  psOfDay = " << epoch.psOfDay << "\n"
              << "}";
}

inline std::ostream& operator<<(std::ostream& os, const ect_duration_t& duration)
{
    return os << "\n{\n"
              << "  days    = " << duration.days << "\n"
              << "  psOfDay = " << duration.psOfDay << "\n"
              << "}";
}

inline std::ostream& operator<<(std::ostream& os, const ect_calendar_t& calendar)
{
    return os << "\n{\n"
              << "  year       = " << calendar.year << "\n"
              << "  month      = " << (uint32_t)calendar.month << "\n"
              << "  day        = " << (uint32_t)calendar.day << "\n"
              << "  hour       = " << (uint32_t)calendar.hour << "\n"
              << "  minute     = " << (uint32_t)calendar.minute << "\n"
              << "  second     = " << (uint32_t)calendar.second << "\n"
              << "  psOfSecond = " << calendar.psOfSecond << "\n"
              << "}";
}

inline std::ostream& operator<<(std::ostream& os, const ect_julian_date_t& jd)
{
    return os << "\n{\n"
              << std::setw(2) << "  jd1 = " << jd.jd1 << "\n"
              << std::setw(9) << "  jd2 = " << jd.jd2 << "\n"
              << "}";
}

inline std::ostream& operator<<(std::ostream& os, const ect_gnss_time_t& gnss)
{
    return os << "\n{\n"
              << "  scale     = " << gnss.scale << "\n"
              << "  epoch     = " << gnss.epoch << "\n"
              << "  psOfEpoch = " << gnss.psOfEpoch << "\n"
              << "}";
}

inline std::ostream& operator<<(std::ostream& os, const ect_ccsds_cuc_t& cuc)
{
    return os << "\n{\n"
              << "  coarseOctets = " << (uint32_t)cuc.coarseOctets << "\n"
              << "  fineOctets   = " << (uint32_t)cuc.fineOctets << "\n"
              << "  coarse       = " << cuc.coarse << "\n"
              << "  fine         = " << cuc.fine << "\n"
              << "}";
}

inline std::ostream& operator<<(std::ostream& os, const ect_ccsds_cds_t& cds)
{
    return os << "\n{\n"
              << "  dayOctets   = " << (uint32_t)cds.dayOctets << "\n"
              << "  subMsOctets = " << (uint32_t)cds.subMsOctets << "\n"
              << "  day         = " << cds.day << "\n"
              << "  msOfDay     = " << cds.msOfDay << "\n"
              << "  subMs       = " << cds.subMs << "\n"
              << "}";
}

inline std::ostream& operator<<(std::ostream& os, const ect_ccsds_ccs_t& ccs)
{
    return os << "\n{\n"
              << "  mode           = " << (uint32_t)ccs.mode << "\n"
              << "  fractionDigits = " << (uint32_t)ccs.fractionDigits << "\n"
              << "  year           = " << ccs.year << "\n"
              << "  month          = " << (uint32_t)ccs.month << "\n"
              << "  day            = " << ccs.day << "\n"
              << "  hour           = " << (uint32_t)ccs.hour << "\n"
              << "  minute         = " << (uint32_t)ccs.minute << "\n"
              << "  second         = " << (uint32_t)ccs.second << "\n"
              << "  fraction       = " << ccs.fraction << "\n"
              << "}";
}

inline std::ostream& operator<<(std::ostream& os, const ect_ccsds_ascii_t& ascii)
{
    return os << "\n{\n"
              << "  mode           = " << (uint32_t)ascii.mode << "\n"
              << "  fractionDigits = " << (uint32_t)ascii.fractionDigits << "\n"
              << "  terminator     = " << (uint32_t)ascii.terminator << "\n"
              << "  year           = " << ascii.year << "\n"
              << "  month          = " << (uint32_t)ascii.month << "\n"
              << "  day            = " << ascii.day << "\n"
              << "  hour           = " << (uint32_t)ascii.hour << "\n"
              << "  minute         = " << (uint32_t)ascii.minute << "\n"
              << "  second         = " << (uint32_t)ascii.second << "\n"
              << "  fraction       = " << ascii.fraction << "\n"
              << "}";
}

// Operator overloading to allow the use of gtest assert and expect macros directly over the C
// structs

inline bool operator==(const ect_epoch_t& a, const ect_epoch_t& b)
{
    return a.mjd == b.mjd && a.psOfDay == b.psOfDay;
}

inline bool operator!=(const ect_epoch_t& a, const ect_epoch_t& b)
{
    return !(a == b);
}

inline bool operator==(const ect_duration_t& a, const ect_duration_t& b)
{
    return a.days == b.days && a.psOfDay == b.psOfDay;
}

inline bool operator!=(const ect_duration_t& a, const ect_duration_t& b)
{
    return !(a == b);
}

inline bool operator==(const ect_calendar_t& a, const ect_calendar_t& b)
{
    return a.year == b.year && a.month == b.month && a.day == b.day && a.hour == b.hour
            && a.minute == b.minute && a.second == b.second && a.psOfSecond == b.psOfSecond;
}

inline bool operator!=(const ect_calendar_t& a, const ect_calendar_t& b)
{
    return !(a == b);
}

inline bool operator==(const ect_gnss_time_t& a, const ect_gnss_time_t& b)
{
    return a.scale == b.scale && a.epoch == b.epoch && a.psOfEpoch == b.psOfEpoch;
}

inline bool operator!=(const ect_gnss_time_t& a, const ect_gnss_time_t& b)
{
    return !(a == b);
}

inline bool operator==(const ect_ccsds_cuc_t& a, const ect_ccsds_cuc_t& b)
{
    return a.coarseOctets == b.coarseOctets && a.fineOctets == b.fineOctets && a.coarse == b.coarse
            && a.fine == b.fine;
}

inline bool operator!=(const ect_ccsds_cuc_t& a, const ect_ccsds_cuc_t& b)
{
    return !(a == b);
}

inline bool operator==(const ect_ccsds_cds_t& a, const ect_ccsds_cds_t& b)
{
    return a.dayOctets == b.dayOctets && a.subMsOctets == b.subMsOctets && a.day == b.day
            && a.msOfDay == b.msOfDay && a.subMs == b.subMs;
}

inline bool operator!=(const ect_ccsds_cds_t& a, const ect_ccsds_cds_t& b)
{
    return !(a == b);
}

inline bool operator==(const ect_ccsds_ccs_t& a, const ect_ccsds_ccs_t& b)
{
    return a.mode == b.mode && a.fractionDigits == b.fractionDigits && a.year == b.year
            && a.month == b.month && a.day == b.day && a.hour == b.hour && a.minute == b.minute
            && a.second == b.second && a.fraction == b.fraction;
}

inline bool operator!=(const ect_ccsds_ccs_t& a, const ect_ccsds_ccs_t& b)
{
    return !(a == b);
}

inline bool operator==(const ect_ccsds_ascii_t& a, const ect_ccsds_ascii_t& b)
{
    return a.mode == b.mode && a.fractionDigits == b.fractionDigits && a.terminator == b.terminator
            && a.year == b.year && a.month == b.month && a.day == b.day && a.hour == b.hour
            && a.minute == b.minute && a.second == b.second && a.fraction == b.fraction;
}

inline bool operator!=(const ect_ccsds_ascii_t& a, const ect_ccsds_ascii_t& b)
{
    return !(a == b);
}

namespace test_helpers {

// Helper functions and gtest-mirrored macros for Julian Date comparison (which are structs with
// floating point values and cannot be compared with a == operator)

using ::testing::internal::FloatingPoint;

inline ::testing::AssertionResult AssertEqJulianDate( // NOLINT
        const char* lhs_expr,
        const char* rhs_expr,
        const JulianDate& lhs,
        const JulianDate& rhs)
{
    const FloatingPoint<double> lhs_jd1(lhs.jd1), rhs_jd1(rhs.jd1);
    const FloatingPoint<double> lhs_jd2(lhs.jd2), rhs_jd2(rhs.jd2);

    if (lhs_jd1.AlmostEquals(rhs_jd1) && lhs_jd2.AlmostEquals(rhs_jd2)) {
        return testing::AssertionSuccess();
    }

    return testing::AssertionFailure() << "Expected equality of these values:\n"
                                       << "  " << lhs_expr << "\n    Which is: " << lhs << "\n"
                                       << "  " << rhs_expr << "\n    Which is: " << rhs;
}

inline ::testing::AssertionResult AssertNearJulianDate( // NOLINT
        const char* lhs_expr,
        const char* rhs_expr,
        const char* abs_error_expr,
        const JulianDate& lhs,
        const JulianDate& rhs,
        double abs_error)
{
    const FloatingPoint<double> lhs_jd1(lhs.jd1), rhs_jd1(rhs.jd1);

    if (lhs_jd1.AlmostEquals(rhs_jd1) && std::abs(lhs.jd2 - rhs.jd2) <= abs_error) {
        return testing::AssertionSuccess();
    }

    (void)abs_error_expr;
    return testing::AssertionFailure() << "The difference between " << lhs_expr << " and "
                                       << rhs_expr << " exceeds " << abs_error << ", where\n"
                                       << lhs_expr << " evaluates to " << lhs << ", and\n"
                                       << rhs_expr << " evaluates to " << rhs;
}

}

#define EXPECT_JULIANDATE_EQ(val1, val2) \
    EXPECT_PRED_FORMAT2(::test_helpers::AssertEqJulianDate, val1, val2)

#define ASSERT_JULIANDATE_EQ(val1, val2) \
    ASSERT_PRED_FORMAT2(::test_helpers::AssertEqJulianDate, val1, val2)

#define EXPECT_JULIANDATE_NEAR(val1, val2, abs_error) \
    EXPECT_PRED_FORMAT3(::test_helpers::AssertNearJulianDate, val1, val2, abs_error)

#define ASSERT_JULIANDATE_NEAR(val1, val2, abs_error) \
    ASSERT_PRED_FORMAT3(::test_helpers::AssertNearJulianDate, val1, val2, abs_error)
