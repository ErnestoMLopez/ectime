/**
 * \file ecetime.h
 *
 * \brief Public interface for the ectime library.
 */

#ifndef ECTIME_H_
#define ECTIME_H_

/* =======================================================================
 * [INCLUDES]
 * =======================================================================
 */

#include <stdint.h>


/* =======================================================================
 * [MACROS]
 * =======================================================================
 */


/* =======================================================================
 * [TYPEDEF]
 * =======================================================================
 */

typedef struct ect_epoch {
    int32_t mjd;          /**< Modified Julian Day */
    uint64_t picoseconds; /**< Picoseconds since midnight */
} ect_epoch_t;


/* =======================================================================
 * [EXTERNAL DATA DECLARATION]
 * =======================================================================
 */

/* Ideally, this section should never be used on a public interface */

/* =======================================================================
 * [PUBLIC INTERFACE PROTOTYPES]
 * =======================================================================
 */

ect_epoch_t ectEpochFromMjd(int32_t mjd, uint64_t psOfDay);


#endif /* ECTIME_H_ */
