/* SPDX-License-Identifier: MIT */
#ifndef TS_RESULT_H
#define TS_RESULT_H

typedef enum {
    TS_OK = 0,
    TS_ERR_ARGUMENT = -1,
    TS_ERR_BUSY = -2,
    TS_ERR_CAPACITY = -3,
    TS_ERR_IO = -4,
    TS_ERR_PROTOCOL = -5,
    TS_ERR_TIMEOUT = -6,
    TS_ERR_REJECTED = -7,
    TS_ERR_NOT_READY = -8,
    TS_ERR_SUPPLY = -9,
    TS_ERR_UNSUPPORTED = -10
} ts_result_t;

#endif
