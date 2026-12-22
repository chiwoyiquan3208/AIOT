/*
 * Copyright (c) 2006-2020, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2020-11-29     wudding       the first version
 */
#include <rtthread.h>
#include <rtdevice.h>
#include <ntp.h>
#include <stdio.h>
#include <string.h>
#include "proxy.h"
#include "event.h"
extern rt_thread_t tid_proxy;
extern rt_thread_t tid_event;
void network_thread(void *param)
{
    char ssid[128], passwd[128];
    char *buf;
    char *proxy_ptr[4];
    rt_err_t ret;

    buf = rt_malloc(64 * 4);
    if(buf == RT_NULL) {
        rt_kprintf("No encough memory\n");
        return;
    }
    rt_memset(buf, 0, 64 * 4);
    proxy_ptr[0] = buf;
    proxy_ptr[1] = buf + 64;
    proxy_ptr[2] = buf + 64 * 2;
    proxy_ptr[3] = buf + 64 * 3;

    strcpy(ssid, ((char **)param)[0]);
    strcpy(passwd, ((char **)param)[1]);
    strcpy(proxy_ptr[0], ((char **)param)[2]);
    strcpy(proxy_ptr[1], ((char **)param)[3]);
    strcpy(proxy_ptr[2], ((char **)param)[4]);
    strcpy(proxy_ptr[3], ((char **)param)[5]);

    rt_kprintf("ssid: %s\n", ssid);
    rt_kprintf("passwd: %s\n", passwd);

init_wifi:
    ret = rt_wlan_init();
    if(ret != RT_EOK) {
        rt_kprintf("cannot init wlan\n");
        rt_thread_mdelay(3000);
        goto init_wifi;
    }
    ret = rt_wlan_set_mode(RT_WLAN_DEVICE_STA_NAME, RT_WLAN_STATION);
    if(ret != RT_EOK) {
        rt_kprintf("cannot set %s to station mode\n", RT_WLAN_DEVICE_STA_NAME);
        rt_thread_mdelay(3000);
        goto init_wifi;
    }
    while(1) {
        ret = rt_wlan_is_connected();
        if(ret != RT_TRUE) {
            ret = rt_wlan_connect(ssid, passwd);
            rt_kprintf("connect to ap success\n");
        }
        else {
            ret = rt_wlan_is_ready();
            if(ret == RT_TRUE) {
                if(tid_proxy == NULL) {
                    if(ntp_sync_to_rtc(NULL) <= 1605024000) {
                        rt_thread_mdelay(3000);
                        continue;
                    }
                    tid_proxy = rt_thread_create("proxy_thread", proxy_thread, proxy_ptr, 2048, 10, 20);
                    if(tid_proxy == RT_NULL) {
                        rt_kprintf("create proxy thread failed\n");
                    }
                    else {
                        rt_kprintf("create proxy thread success\n");
                        rt_thread_startup(tid_proxy);
                        rt_thread_mdelay(1000);
                        rt_free(buf);
                    }
                    if(tid_event == RT_NULL) {
                        tid_event = rt_thread_create("event_thread", event_thread, NULL, 2048, 10, 20);
                        if(tid_event == RT_NULL) {
                            rt_kprintf("create event thread failed\n");
                        }
                        else {
                            rt_kprintf("create event thread success\n");
                            rt_thread_startup(tid_event);
                        }
                    }
                }
            }
        }
        rt_thread_mdelay(3000);
    }
}
