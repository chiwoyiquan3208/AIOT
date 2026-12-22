/*
 * Copyright (c) 2006-2020, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2020-11-29     wudding       the first version
 */
#ifndef APPLICATIONS_COMMON_H_
#define APPLICATIONS_COMMON_H_

#define MAX_TASK        1000

enum {
    CMD_REBOOT = 0,
    CMD_FORMAT,
    CMD_SNAP,
    CMD_NEW_TASK,
    CMD_QUERY_TASK,
    CMD_DEL_TASK,
    CMD_EVENT_SNAP,
    CMD_GET_NEXT_TASK,
};

#endif /* APPLICATIONS_COMMON_H_ */
