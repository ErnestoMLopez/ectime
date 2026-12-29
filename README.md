# ectime

[![CI](https://github.com/ErnestoMLopez/ectime/actions/workflows/ci.yml/badge.svg?branch=ci-github)](https://github.com/ErnestoMLopez/ectime/actions/workflows/ci.yml)
[![Coverage](https://img.shields.io/endpoint?url=https://ernestomlopez.github.io/ectime/coverage/badge.json)](https://ernestomlopez.github.io/ectime/coverage/)

`ectime` is a C library for precise time representation and conversion on embedded systems. 

It provides 1 ps resolution segmented integer representation of time without dynamic memory allocation. It supports atomic, GNSS and UT1 time scales, with calendar civil representation (no time zone support).

## Features

- 1 ps resolution epochs and signed durations.
- Supported time scales: TAI, TT, UTC, GPST, GST, BDT, GLOT and UT1.
- Gregorian calendar representation.
- Two-part Julian Date representation, compatible with the SOFA library.
- GNSS time representation, with rollover resolution for encoded GNSS epochs.
- Julian Date is the only time/date format that uses floating-point arithmetic.
- Leap-second table with optional platform lock hooks for concurrent usage.
- C99, no dynamic memory allocation, no time-zone or daylight-saving logic.

## Quick start

### Requirements

- C99 compiler and GNU Make to build the library.
- CMake 3.29 or later and Google Test to build and run the tests.
- gcovr for coverage reports.
- Doxygen to build the documentation.

### Build targets

| Command | Result |
|---|---|
| `make lib` | Builds the base static library at `build/lib` using the C toolchain. |
| `make test` | Builds and runs the full-feature test suite with sanitizers at `build/test`. |
| `make coverage` | Runs the full-feature test suite with coverage and generates an HTML report at `build/coverage`. |
| `make doc` | Generates the documentation at `doc`. |
| `make all` | Runs `lib`, `test`, `coverage` and `doc`. |
| `make clean` | Removes `build/` and `doc/`. |

### Using as a submodule

Build the library from the parent Makefile with its toolchain variables exported:

- `ARCH` selects the output directory to keep cross-compiled objects separated and defaults to `x86`.
- `CC`, `AR` and `CFLAGS` can be supplied by the caller. If they are not provided they default to gcc, ar and C99 and warnings flags, respectively.

Use `vendor/ectime/build/lib/$(ARCH)/libectime.a` and `vendor/ectime/include` when compiling and linking the parent application. The `test`, `coverage` and `doc` targets are standalone development targets and do not forward the parent toolchain to CMake.

### Feature flags

Optional modules are disabled by default. The base library includes all non-UT1 time scales, the leap-second table and MJD with picosecond conversions.

| Feature | Adds | Requires |
|---|---|---|
| `ECT_ENABLE_FEATURE_CALENDAR` | Gregorian calendar type and conversions | — |
| `ECT_ENABLE_FEATURE_JULIAN` | Julian Date type and conversions | — |
| `ECT_ENABLE_FEATURE_UT1` | UT1 conversions for the enabled calendar and/or Julian Date representation | Calendar or Julian Date |

Features are presence-only: define a flag to enable it and omit it to disable it. With CMake, use the matching cache options; the library publishes enabled definitions to consumers. With Make, pass the definitions in `CPPFLAGS`:

```sh
make lib CPPFLAGS="-DECT_ENABLE_FEATURE_CALENDAR"
gcc -std=c99 -DECT_ENABLE_FEATURE_CALENDAR \
    -Iinclude example.c build/lib/x86/libectime.a -o example
```

To create a UT1-only calendar configuration with CMake, set `-DECT_ENABLE_FEATURE_CALENDAR=ON -DECT_ENABLE_FEATURE_UT1=ON`. Enabling UT1 without calendar or Julian Date is a configuration error.

### Example

```c
#include <ectime/ectime.h>
#include <stdio.h>

int main(void)
{
    const ect_calendar_t utc = {
        .year = 2026, .month = 12, .day = 18,
        .hour = 12, .minute = 0, .second = 0, .psOfSecond = 0
    };
    ect_epoch_t epoch;
    ect_epoch_t later;
    ect_gnss_time_t gps;

    if (ectLeapInit(NULL) != ECT_STATUS_OK) {
        return 1;
    }

    if (ectEpochFromCalendar(&utc, ECT_SCALE_UTC, &epoch) != ECT_STATUS_OK) {
        return 1;
    }

    const ect_duration_t twoHours = ectDurationFromPs(2LL * (int64_t)ECT_PS_PER_HOUR);

    if (ectEpochAdd(&epoch, &twoHours, &later) != ECT_STATUS_OK) {
        return 1;
    }

    if (ectEpochToGnssTime(&later, ECT_SCALE_GPST, &gps) != ECT_STATUS_OK) {
        return 1;
    }

    printf("GPST week %u, elapsed ps %llu\n",
           gps.epoch, (unsigned long long)gps.psOfEpoch);
    return 0;
}
```

This example needs the calendar feature. Build the library with that feature enabled, then compile
the example with the same definition:

```sh
gcc -std=c99 -Iinclude example.c build/lib/x86/libectime.a -o example
```

## Core concepts

- **Epoch:** `ect_epoch_t` is _always_ an absolute instant in the TAI scale. `mjd` is the TAI Modified Julian Day and `psOfDay` is normalized to `[0, ECT_PS_PER_DAY)`. The time scale is supplied only when converting to or from an epoch.
- **Duration:** `ect_duration_t` is a signed interval with normalized fields `days` and `psOfDay`. Normalization uses a floor day count, so `-1 ps` is stored as `{-1, ECT_PS_PER_DAY - 1}`.
- **Calendar:** `ect_calendar_t` is a proleptic Gregorian date and time for years 1 through 9999. The caller supplies the time scale when converting.
- **Julian Date:** `ect_julian_date_t` is a two-part Julian Date using the SOFA convention (`jd1 = 2400000.5 + MJD`, `jd2` is the day fraction). It is the only time/date format that uses floating-point arithmetic. All other time and date representations use integers.
- **Error handling:** Every fallible function returns `ect_status_t`. Use output values only when the return value is `ECT_STATUS_OK`.
- **Normalization:** Library operations _always_ return normalized epochs and durations. Call `ectEpochNormalize` or `ectDurationNormalize` only after modifying fields directly.
- **Leap-second table initialization:** Call `ectLeapInit` once before using UTC, GLOT or leap-second table functions. Pass `NULL` in single-threaded applications, or lock hooks when multiple threads share the table.

## Conversion matrix

Rows are the time scale; columns are the representation. A marked cell is supported as both an input and an output representation.

| Time scale | MJD + ps | Calendar | Julian Date | GNSS time |
|---|---:|---:|---:|---:|
| TAI | ✓ | ✓ | ✓ | — |
| TT | ✓ | ✓ | ✓ | — |
| UTC | ✓ | ✓ | ✓ | — |
| GPST | ✓ | ✓ | ✓ | ✓ |
| GST | ✓ | ✓ | ✓ | ✓ |
| BDT | ✓ | ✓ | ✓ | ✓ |
| GLOT | ✓ | ✓ | ✓ | ✓ |
| UT1 | — | ✓* | ✓* | — |

- `✓`: supported by the scale-aware conversion functions.
- `✓*`: supported by the UT1-specific calendar or Julian Date functions, with a DUT1 offset (`UT1 - UTC`).
- `—`: not provided. Convert through a TAI epoch or another supported representation.
- GNSS time (`ect_gnss_time_t`) only represents GNSS scales. It does not represent TAI, TT, UTC or UT1.
- There is no public UT1 MJD conversion. The generic scale functions reject `ECT_SCALE_UT1` with `ECT_STATUS_UNSUPPORTED_SCALE`; use the UT1-specific functions.

All conversions use `ect_epoch_t` as the intermediate TAI value. Convert the source representation to a TAI epoch, then convert that epoch to the target representation.

| Representation | Convert to TAI epoch | Convert from TAI epoch |
|---|---|---|
| MJD + ps | `ectEpochFromMjd` | `ectEpochToMjd` |
| Calendar | `ectEpochFromCalendar` | `ectEpochToCalendar` |
| Julian Date | `ectEpochFromJulianDate` | `ectEpochToJulianDate` |
| GNSS time | `ectEpochFromGnssTime` | `ectEpochToGnssTime` |
| UT1 calendar | `ectEpochFromUt1Calendar` | `ectEpochToUt1Calendar` |
| UT1 Julian Date | `ectEpochFromUt1JulianDate` | `ectEpochToUt1JulianDate` |

For direct GNSS-to-GNSS conversion, use `ectGnssTimeToGnssTime`.

## Time scale notes

- **TT** is derived from TAI by a fixed offset of 32.184 s.
- **UTC and GLOT** include leap seconds. Their day length can be 86399 s, 86400 s or 86401 s and is derived from the leap-second table.
- **GPST, GST and BDT** use continuous weeks with no leap seconds. Dates before each scale origin are rejected.
- **GLOT** counts days from 1996-01-01, is 3 hours ahead of UTC, and includes leap seconds at 02:59:60 GLOT.
- **GNSS rollovers:** Use `ectGnssTimeFromEncodedWithRollovers` when the era is known, or `ectGnssTimeFromEncodedBounded` with a reference time when it is not.
- **UT1** requires an externally supplied `dUT1Ps` value. The library does not include an Earth-orientation model.

## Important limitations

- UTC conversion is supported from 1972-01-01 onward using the built-in leap-second table. Initialize the table first with `ectLeapInit`. The built-in table ends at 2017-01-01 and has 28 entries; the table capacity is 32 entries.
- Extend the leap-second table with `ectLeapAdd` when later leap seconds are needed. The table is global mutable state; install lock hooks with `ectLeapInit` before concurrent use.
- GNSS time functions reject dates before the selected scale origin. Encoded GNSS epochs are ambiguous and require rollover resolution.
- Julian Date uses a `double` fraction and has a resolution of about 10 ps per day. Use MJD with picoseconds when an exact round trip is required.
- Calendar conversions accept years 1 through 9999.
- The library has no time-zone, daylight-saving or calendar-system logic beyond the proleptic Gregorian calendar.

## Documentation

The generated documentation is the complete reference for function signatures, status codes, conversion rules and implementation notes. 

After generation using their respective commands, the documentation is available at `doc/html/index.html` and the coverage report is available at `build/coverage/coverage/index.html`. The generated documentation is also available through the project's CI Pages site.
