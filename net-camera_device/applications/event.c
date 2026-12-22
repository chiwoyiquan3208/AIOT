/*
 * Copyright (c) 2006-2020, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2020-12-09     wudding       the first version
 */

#include <rtdevice.h>
#include "sd_card.h"
#include "proxy.h"

static int sem_wait_timeout = 1;
static int inited = 0;

#define EVENT_PIC_NAME  "/sdcard/1.jpg"

struct EVcmd {
    int wakeup_why;
    rt_mutex_t mtx;
    rt_sem_t sem;
};

struct EVcmd ev_cmd;
int btn;

void event_thread(void *param)
{
    int last_tasktime = -1;
    int snap;
    int ret;
    int snap_time;
    ev_cmd.mtx = rt_mutex_create("evt_mtx", RT_IPC_FLAG_PRIO);
    ev_cmd.sem = rt_sem_create("evt_sem", 0, RT_IPC_FLAG_PRIO);
    inited = 1;
    while(1) {
        snap = 0;
        ev_cmd.wakeup_why = -1;
        ret = rt_sem_take(ev_cmd.sem, sem_wait_timeout);
        rt_mutex_take(ev_cmd.mtx, RT_WAITING_FOREVER);

        rt_kprintf("task wakeup, ret = %d\n", ret);
        if(ret != RT_EOK) {
            //超时唤醒，需要截图
            if(last_tasktime >= 0) {
                snap = 1;
                ev_cmd.wakeup_why = 2;
            }
        }
        else if(ev_cmd.wakeup_why == 1){
            //非超时唤醒，按键
            snap = 1;
        }
        rt_kprintf("snap = %d\n", snap);
        if(snap == 1) {
            event_snap(EVENT_PIC_NAME, &snap_time);
            send_event(EVENT_PIC_NAME, snap_time, ev_cmd.wakeup_why);
        }

        rt_mutex_release(ev_cmd.mtx);

        snap_time = time(NULL);
        if(0 != get_next_task(snap_time, &last_tasktime)) {
            sem_wait_timeout = 10;
            last_tasktime = -1;
        }
        else {
            sem_wait_timeout = last_tasktime - snap_time;
        }
        rt_kprintf("wait time = %d:%d:%d\n\n", sem_wait_timeout/3600, (sem_wait_timeout / 60) % 60, sem_wait_timeout % 60);
        sem_wait_timeout *= 1000;
    }
}

void snap_key_press(void) {
    if(inited != 1) {
        return;
    }
    rt_mutex_take(ev_cmd.mtx, RT_WAITING_FOREVER);
    ev_cmd.wakeup_why = 1;
    rt_mutex_release(ev_cmd.mtx);
    //然后再释放信号量
    rt_sem_release(ev_cmd.sem);
}

void snap_task_update(void) {
    if(inited != 1) {
        return;
    }
    rt_mutex_take(ev_cmd.mtx, RT_WAITING_FOREVER);
    ev_cmd.wakeup_why = 2;
    rt_mutex_release(ev_cmd.mtx);
    //然后再释放信号量
    rt_sem_release(ev_cmd.sem);
}
