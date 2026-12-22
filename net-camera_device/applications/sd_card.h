/*
 * Copyright (c) 2006-2020, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2020-11-29     wudding       the first version
 */
#ifndef APPLICATIONS_SD_CARD_H_
#define APPLICATIONS_SD_CARD_H_

void start_sd_associate_thread(void *param);
int format_sdcard(void);
int snap_now(char *filename, int *time);
int add_new_task(int time);
int query_task(int *time_list, int *num);
int del_task(int time);
int event_snap(char *filename, int *time);
int get_next_task(int time, int *next_time);

#endif /* APPLICATIONS_SD_CARD_H_ */
