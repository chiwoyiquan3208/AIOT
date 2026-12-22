/*
 * Copyright (c) 2006-2020, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2020-11-29     wudding       the first version
 */
#include <rtdevice.h>
#include <dfs_posix.h>
#include <time.h>
#include "network.h"
#include "common.h"
#include "event.h"

#define CONFIG_FILE "/sdcard/config.txt"
#define TASK_FILE   "/sdcard/task.txt"
#define BUF_LEN 1024

extern rt_thread_t tid_net;
extern int camera_sample(int argc, char **argv);

struct SDcmd {
    int id;
    int time;
    int ret;
    int *time_list;
    int *time_num;
    char *filename;
    rt_mutex_t mtx;
    rt_sem_t sem_start;
    rt_sem_t sem_done;
};

struct STask {
    int task[MAX_TASK];
    int num;
};

struct SDcmd sd_cmd;
struct STask snap_task;

static int _load_task(void) {
    int i, j;
    int len;
    char tmp[128];
    char *buf = rt_malloc(10240);
    if(buf == NULL) {
        rt_kprintf("no valid memory\n");
        return -1;
    }
    FILE *fp = fopen(TASK_FILE, "r");
    if(fp == NULL) {
        rt_kprintf("open task file failed\n");
        fclose(fp);
        rt_free(buf);
        return -1;
    }
    len = fread(buf, sizeof(char), 10240, fp);
    fclose(fp);
    if(len <= 0) {
        rt_kprintf("read task file failed\n");
        rt_free(buf);
        return -1;
    }
    snap_task.num = 0;
    j = 0;
    for(i = 0; i < len; i ++) {
        if(buf[i] == ' ') {
            tmp[j] = 0;
            snap_task.task[snap_task.num ++] = atoi(tmp);
            j = 0;
        }
        else {
            tmp[j ++] = buf[i];
        }
    }
    rt_free(buf);
    return 0;
}

static int _save_task(void) {
    int i;
    char tmp[128];
    FILE *fp;
    char *buf = rt_malloc(10240);
    if(buf == NULL) {
        rt_kprintf("no valid memory\n");
        return -1;
    }
    buf[0] = 0;
    for(i = 0; i < snap_task.num; i ++) {
        sprintf(tmp, "%d ", snap_task.task[i]);
        strcat(buf, tmp);
    }
    if(strlen(buf) > 1) {
        fp = fopen(TASK_FILE, "w");
        if(fp == NULL) {
            rt_kprintf("open task file failed\n");
            rt_free(buf);
            return -1;
        }
        fwrite(buf, sizeof(char), strlen(buf), fp);
        fclose(fp);
    }
    rt_free(buf);
    rt_kprintf("*****************************************\n");
    snap_task_update();
    rt_kprintf("#########################################\n");
    return 0;
}

static int _format_sdcard(void) {
    int fd;
    int len;
    int ret = -1;
    char *buf = rt_malloc(BUF_LEN);
    fd = open(CONFIG_FILE, O_RDONLY);
    if(fd > 0) {
        len = read(fd, buf, BUF_LEN);
        close(fd);
        ret = dfs_mkfs("elm", "sd0");
        if(ret < 0) {
            ret = -1;
            goto out;
        }
        if(len > 0) {
            fd = open(CONFIG_FILE, O_WRONLY | O_CREAT);
            if(fd > 0) {
                write(fd, buf, len);
                close(fd);
                ret = 0;
            }
            else {
                ret = -1;
            }
        }
    }
    snap_task.num = 0;
out:
    free(buf);
    return ret;
}

static int _snap_now(void) {
    char *buf = sd_cmd.filename;
    int ts = time(NULL);
    char *arg[2];
    rt_kprintf("time = %d\n", ts);
    sd_cmd.time = ts;
    sprintf(buf, "/sdcard/%d.jpg", 0);
    arg[1] = buf;
    if(0 != camera_sample(2, arg)) {
        return -1;
    }
    return 0;
}

static int _add_new_task(void) {
    int i;
    if(snap_task.num >= MAX_TASK) {
        return -1;
    }

    for(i = 0; i < snap_task.num; i ++) {
        if(sd_cmd.time > snap_task.task[i]) {
            continue;
        }
        else if(sd_cmd.time == snap_task.task[i]) {
            return 0;
        }
        else {
            break;
        }
    }
    if(i == snap_task.num) {
        snap_task.task[i] = sd_cmd.time;
        snap_task.num ++;
    }
    else {
        int swap1 = sd_cmd.time, swap2;
        for(; i < snap_task.num; i ++) {
            swap2 = snap_task.task[i];
            snap_task.task[i] = swap1;
            swap1 = swap2;
        }
        snap_task.task[i] = swap1;
        snap_task.num ++;
    }
    if(0 != _save_task()) {
        rt_kprintf("save task failed\n");
    }
    return 0;
}

static int _query_task(void) {
    int i;
    for(i = 0; i < snap_task.num; i ++) {
        sd_cmd.time_list[i] = snap_task.task[i];
    }
    *sd_cmd.time_num = snap_task.num;
    return 0;
}

static int _del_task() {
    int i;
    if(snap_task.num == 0) {
        return 0;
    }
    for(i = 0; i < snap_task.num; i ++) {
        if(sd_cmd.time == snap_task.task[i]) {
            break;
        }
    }
    if(i >= snap_task.num) {
        return 0;
    }
    for(; i < snap_task.num - 1; i ++) {
        snap_task.task[i] = snap_task.task[i + 1];
    }
    snap_task.num --;
    rt_kprintf("snap_task.num = %d\n", snap_task.num);
    if(0 != _save_task()) {
        rt_kprintf("save task failed\n");
    }
    return 0;
}

static int _event_snap() {
    char *arg[2];
    int ts = time(NULL);
    arg[1] = sd_cmd.filename;
    if(0 != camera_sample(2, arg)) {
        return -1;
    }
    *sd_cmd.time_list = ts;
    return 0;
}

static int _get_next_task() {
    int i;
    int last_time;
    struct tm *local;
    if(snap_task.num == 0) {
        return -1;
    }
    local = localtime((time_t *)&sd_cmd.time);
    last_time = (local->tm_hour * 60 + local->tm_min) * 60 + local->tm_min;
    for(i = 0; i < snap_task.num; i ++) {
        if(snap_task.task[i] > last_time) {
            break;
        }
    }
    local->tm_hour = 0;
    local->tm_min = 0;
    local->tm_sec = 0;
    if(i >= snap_task.num) {
        i = 0;
        *sd_cmd.time_list = mktime(local) + 24 * 60 * 60 + snap_task.task[i];
        rt_kprintf("next snap_time: %d:%d:%d\n", snap_task.task[i] / 3600, (snap_task.task[i] / 60) % 60, snap_task.task[i] % 60);
    }
    else {
        *sd_cmd.time_list = mktime(local) + snap_task.task[i];
        rt_kprintf("next snap_time: %d:%d:%d\n", snap_task.task[i] / 3600, (snap_task.task[i] / 60) % 60, snap_task.task[i] % 60);
    }
    rt_kprintf("**********time = %d %d**************\n", snap_task.task[i], *sd_cmd.time_list);
    return 0;
}

void start_sd_associate_thread(void *param)
{
    int fd;
    int len;
    int i, j;
    char *buf;
    char *wifi_ptr[8];

    buf = rt_malloc(BUF_LEN);
    if(buf == NULL) {
        rt_kprintf("No encough memory\n");
        return;
    }
find_sd:
    while(rt_device_find("sd0") == RT_NULL) {
        rt_kprintf("Cannot find [sd0], keep waiting\n");
        rt_thread_mdelay(3000);
    }
    rt_thread_mdelay(1000);
    memset(buf, 0, BUF_LEN);
    rt_kprintf("Found [sd0], start sd associate thread\n");
    fd = open(CONFIG_FILE, O_RDONLY);
    if(fd < 0) {
        rt_kprintf("Cannot find config file, please check sd file and reboot\n");
        rt_thread_mdelay(1000);
        goto find_sd;
    }
    len = read(fd, buf, BUF_LEN);
    if(len <= 0) {
        rt_kprintf("Config file error, please check file [%s] in sd-card and reboot\n", CONFIG_FILE);
        close(fd);
        rt_thread_mdelay(1000);
        goto find_sd;
    }
    close(fd);
    j = 0;
    for(i = 0; i < len; i ++) {
        if(i == 0) {
            wifi_ptr[j ++] = buf + i;
        }
        else {
            if(buf[i] == 0x0D || buf[i] == 0x0A) {
                buf[i] = 0;
            }
            else if(buf[i - 1] == 0) {
                wifi_ptr[j ++] = buf + i;
            }
        }
        if(j >= 8) {
            break;
        }
    }
    if(j < 6) {
        rt_thread_mdelay(1000);
        rt_kprintf("Config file error, please check file [%s] in sd-card and reboot\n", CONFIG_FILE);
    }
    sd_cmd.mtx = rt_mutex_create("sd_mtx", RT_IPC_FLAG_PRIO);
    sd_cmd.sem_start = rt_sem_create("st_sem", 0, RT_IPC_FLAG_PRIO);
    sd_cmd.sem_done = rt_sem_create("dn_sem", 0, RT_IPC_FLAG_PRIO);

    if(sd_cmd.mtx == NULL || sd_cmd.sem_start == NULL || sd_cmd.sem_done == NULL) {
        rt_kprintf("create sem or mutex failed\n");
        return;
    }
    tid_net = rt_thread_create("network", network_thread, wifi_ptr, 2048, 10, 20);
    if(tid_net == RT_NULL) {
        rt_kprintf("create network thread failed\n");
    }
    else{
        rt_kprintf("create network thread success\n");
        rt_thread_startup(tid_net);
    }
    rt_thread_mdelay(1000);
    rt_free(buf);
    _load_task();
/*
    rt_kprintf("start to init database\n");
    ret = init_database();
    if(ret != 0) {
        rt_kprintf("Init database failed\n");
    }
    else {
        rt_kprintf("Init database success\n");
    }
*/
    /*
    while(1) {
        int ts = time(NULL);
        rt_kprintf("time = %d\n", ts);
        rt_kprintf("time: %s\n", ctime((time_t *)&ts));
        rt_thread_mdelay(1000);
    }
    */
    while(1) {
        if(rt_sem_take(sd_cmd.sem_start, RT_WAITING_FOREVER) != RT_EOK) {
            rt_kprintf("%s[%d]: wait sem failed\n", __FUNCTION__, __LINE__);
            continue;
        }
        switch(sd_cmd.id) {
        case CMD_FORMAT:
            sd_cmd.ret = _format_sdcard();
            break;
        case CMD_SNAP:
            sd_cmd.ret = _snap_now();
            break;
        case CMD_NEW_TASK:
            sd_cmd.ret = _add_new_task();
            break;
        case CMD_QUERY_TASK:
            sd_cmd.ret = _query_task();
            break;
        case CMD_DEL_TASK:
            sd_cmd.ret = _del_task();
            break;
        case CMD_EVENT_SNAP:
            sd_cmd.ret = _event_snap();
            break;
        case CMD_GET_NEXT_TASK:
            sd_cmd.ret = _get_next_task();
            break;
        default:
            break;
        }
        rt_sem_release(sd_cmd.sem_done);
    }
}

int format_sdcard(void) {
    if(rt_mutex_take(sd_cmd.mtx, 3000) != RT_EOK) {
        return -1;
    }
    sd_cmd.id = CMD_FORMAT;
    rt_sem_release(sd_cmd.sem_start);
    if(rt_sem_take(sd_cmd.sem_done, 10000) != RT_EOK) {
        rt_mutex_release(sd_cmd.mtx);
        return -1;
    }
    rt_mutex_release(sd_cmd.mtx);
    return sd_cmd.ret;
}

int snap_now(char *filename, int *time) {
    if(rt_mutex_take(sd_cmd.mtx, 3000) != RT_EOK) {
        return -1;
    }
    sd_cmd.id = CMD_SNAP;
    sd_cmd.filename = filename;
    rt_sem_release(sd_cmd.sem_start);
    if(rt_sem_take(sd_cmd.sem_done, 10000) != RT_EOK) {
        rt_mutex_release(sd_cmd.mtx);
        return -1;
    }
    rt_mutex_release(sd_cmd.mtx);
    *time = sd_cmd.time;
    return sd_cmd.ret;
}

int add_new_task(int time) {
    if(rt_mutex_take(sd_cmd.mtx, 3000) != RT_EOK) {
        return -1;
    }
    sd_cmd.id = CMD_NEW_TASK;
    sd_cmd.time = time;
    rt_sem_release(sd_cmd.sem_start);
    if(rt_sem_take(sd_cmd.sem_done, 10000) != RT_EOK) {
        rt_mutex_release(sd_cmd.mtx);
        return -1;
    }
    rt_mutex_release(sd_cmd.mtx);
    return sd_cmd.ret;
}

int query_task(int *time_list, int *num) {
    if(rt_mutex_take(sd_cmd.mtx, 3000) != RT_EOK) {
        return -1;
    }
    sd_cmd.id = CMD_QUERY_TASK;
    sd_cmd.time_list = time_list;
    sd_cmd.time_num = num;
    rt_sem_release(sd_cmd.sem_start);
    if(rt_sem_take(sd_cmd.sem_done, 10000) != RT_EOK) {
        rt_mutex_release(sd_cmd.mtx);
        return -1;
    }
    rt_mutex_release(sd_cmd.mtx);
    return sd_cmd.ret;
}

int del_task(int time) {
    if(rt_mutex_take(sd_cmd.mtx, 3000) != RT_EOK) {
        return -1;
    }
    sd_cmd.id = CMD_DEL_TASK;
    sd_cmd.time = time;
    rt_sem_release(sd_cmd.sem_start);
    if(rt_sem_take(sd_cmd.sem_done, 10000) != RT_EOK) {
        rt_mutex_release(sd_cmd.mtx);
        return -1;
    }
    rt_mutex_release(sd_cmd.mtx);
    return sd_cmd.ret;
}

int event_snap(char *filename, int *time) {
    if(rt_mutex_take(sd_cmd.mtx, 3000) != RT_EOK) {
        return -1;
    }
    sd_cmd.id = CMD_EVENT_SNAP;
    sd_cmd.filename = filename;
    sd_cmd.time_list = time;
    rt_sem_release(sd_cmd.sem_start);
    if(rt_sem_take(sd_cmd.sem_done, 10000) != RT_EOK) {
        rt_mutex_release(sd_cmd.mtx);
        return -1;
    }
    rt_mutex_release(sd_cmd.mtx);
    return sd_cmd.ret;
}

int get_next_task(int time, int *next_time) {
    if(rt_mutex_take(sd_cmd.mtx, 3000) != RT_EOK) {
        return -1;
    }
    sd_cmd.id = CMD_GET_NEXT_TASK;
    sd_cmd.time = time;
    sd_cmd.time_list = next_time;
    rt_sem_release(sd_cmd.sem_start);
    if(rt_sem_take(sd_cmd.sem_done, 10000) != RT_EOK) {
        rt_mutex_release(sd_cmd.mtx);
        return -1;
    }
    rt_mutex_release(sd_cmd.mtx);
    return sd_cmd.ret;
}
