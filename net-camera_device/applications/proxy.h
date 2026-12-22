/*
 * Copyright (c) 2006-2020, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2020-11-29     wudding       the first version
 */
#ifndef APPLICATIONS_PROXY_H_
#define APPLICATIONS_PROXY_H_

void proxy_thread(void *param);
int send_event(const char *filename, int snap_time, int type);

#endif /* APPLICATIONS_PROXY_H_ */
