/*
 * Copyright (c) 2006-2020, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2020-09-02     RT-Thread    first version
 */

#include <rtthread.h>
#include <rtdevice.h>
#include "drv_common.h"
#include "sd_card.h"
#include "event.h"

#define LED_PIN GET_PIN(I, 8)

rt_thread_t tid_sd = RT_NULL;
rt_thread_t tid_net = RT_NULL;
rt_thread_t tid_proxy = RT_NULL;
rt_thread_t tid_event = RT_NULL;

int key_pressed = 0;

void key_irq(void *args)
{
    key_pressed = 1;
}

int main(void)
{
    rt_uint32_t count = 1;

    int btn = GET_PIN(H, 4);
    rt_pin_attach_irq(btn, PIN_IRQ_MODE_FALLING, key_irq, RT_NULL);
    rt_pin_irq_enable(btn, PIN_IRQ_ENABLE);

    rt_pin_mode(LED_PIN, PIN_MODE_OUTPUT);

    tid_sd = rt_thread_create("sd_thread", start_sd_associate_thread, RT_NULL, 10240, 10, 20);
    if(tid_sd == RT_NULL) {
        rt_kprintf("create sd thread failed\n");
    }
    else {
        rt_kprintf("create sd thread success\n");
        rt_thread_startup(tid_sd);
    }

    while(1) {
        count ++;
        if(count == 10) {
            rt_pin_write(LED_PIN, PIN_HIGH);
        }
        else if(count == 20) {
            rt_pin_write(LED_PIN, PIN_LOW);
            count = 0;
        }
        if(key_pressed == 1) {
            key_pressed = 0;
            snap_key_press();
        }

        rt_thread_mdelay(50);
    }
/*
    while(count++)
    {
        rt_thread_mdelay(500);
        rt_pin_write(LED_PIN, PIN_HIGH);
        rt_thread_mdelay(500);
        rt_pin_write(LED_PIN, PIN_LOW);
    }
    */
    return RT_EOK;
}

#include "stm32h7xx.h"
static int vtor_config(void)
{
    /* Vector Table Relocation in Internal QSPI_FLASH */
    SCB->VTOR = QSPI_BASE;
    return 0;
}
INIT_BOARD_EXPORT(vtor_config);


