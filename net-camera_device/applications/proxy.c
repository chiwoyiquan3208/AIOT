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
#include <string.h>
#include <lwip/ip_addr.h>
#include <netdev.h>
#include "paho_mqtt.h"
#include "cjson_util.h"
#include "sd_card.h"
#include "base64.h"
#include "common.h"

static char sn[64];
static MQTTClient client;

struct Pcmd{
    int id;
    int time[MAX_TASK];
    int time_num;
    rt_mutex_t mtx;
    rt_sem_t sem;
};

struct Pcmd proxy_cmd;


static int hex_to_num(const char *hex) {
    int ret = 0;
    const char *ptr = hex;
    while(*ptr != 0) {
        int shift = 0, plus = 0;
        if(*ptr >= '0' && *ptr <= '9') {
            shift = 4;
            plus = *ptr - '0';
        }
        else if(*ptr >= 'a' && *ptr <= 'f') {
            shift = 4;
            plus = *ptr - 'a' + 10;
        }
        else if(*ptr >= 'A' && *ptr <= 'F') {
            shift = 4;
            plus = *ptr - 'A' + 10;
        }
        ret <<= shift;
        ret += plus;
        ptr ++;
    }
    return ret;
}

static void publish_message(const char *topic, cJSON *param, const char *code, const char *sn) {
    cJSON *msg = cJSON_CreateObject();
    cJSON *params = cJSON_CreateObject();
    cJSON_AddItemToObject(params, "param", param);
    cJSON_AddItemToObject(params, "code", cJSON_CreateString(code));
    if(sn != NULL) {
        cJSON_AddItemToObject(params, "sn", cJSON_CreateString(sn));
    }
    cJSON_AddItemToObject(msg, "params", params);
    cJSON_AddItemToObject(msg, "ecode", cJSON_CreateNumber(0));
    char *str = cJSON_Print(msg);
    cJSON_Delete(msg);
    rt_kprintf("publish message\n");     //不加这句会发送不成功，原因未知
    rt_kprintf("topic = %s\n", topic);
    rt_kprintf("str_len = %d\n", strlen(str));
    paho_mqtt_publish(&client, QOS1, topic, str);
    cJSON_free(str);
}

static int exec_cmd_reboot(void) {
    char buf[32];
    cJSON *rep_param = cJSON_CreateObject();
    sprintf(buf, "/dev/%s/response", sn);
    cJSON_AddItemToObject(rep_param, "action", cJSON_CreateNumber(1));
    publish_message(buf, rep_param, "0x21", sn);
    rt_thread_mdelay(1000);
    rt_hw_cpu_reset();
    return 0;
}

static int exec_cmd_format(void) {
    char buf[32];
    int ret = format_sdcard();
    cJSON *rep_param = cJSON_CreateObject();
    sprintf(buf, "/dev/%s/response", sn);
    cJSON_AddItemToObject(rep_param, "result", cJSON_CreateNumber(ret >= 0 ? 1 : 0));
    publish_message(buf, rep_param, "0x22", sn);
    rt_thread_mdelay(1000);
    return 0;
}

static int exec_cmd_snap(void) {
    char filename[128];
    char buf[32];
    char *enstr = NULL;
    int snap_time;
    int result = 0;
    cJSON *rep_param;

    if(snap_now(filename, &snap_time) != 0) {
        rt_kprintf("snap failed\n");
        result = -1;
        goto out;
    }
    if(file_base64_encode(filename, &enstr) != 0) {
        rt_kprintf("base64 encode failed\n");
        result = -1;
        goto out;
    }

out:
    rep_param = cJSON_CreateObject();
    sprintf(buf, "/dev/%s/response", sn);
    cJSON_AddItemToObject(rep_param, "time", cJSON_CreateNumber(snap_time));
    if(result != 0) {
        cJSON_AddItemToObject(rep_param, "result", cJSON_CreateNumber(0));
    }
    else {
        cJSON_AddItemToObject(rep_param, "pic", cJSON_CreateString(enstr));
        cJSON_AddItemToObject(rep_param, "result", cJSON_CreateNumber(1));

    }
    publish_message(buf, rep_param, "0x23", sn);
    rt_kprintf("send done\n");
    if(enstr != NULL) {
        free(enstr);
    }
    return 0;
}

static int exec_cmd_new_task(void) {
    int i;
    char buf[32];
    int result = 1;
    cJSON *rep_param = cJSON_CreateObject();
    for(i = 0; i < proxy_cmd.time_num; i ++) {
        if(0 != add_new_task(proxy_cmd.time[i])) {
            result = 0;
            break;
        }
    }

    sprintf(buf, "/dev/%s/response", sn);
    cJSON_AddItemToObject(rep_param, "result", cJSON_CreateNumber(result));
    publish_message(buf, rep_param, "0x24", sn);
    return 0;

}

static int exec_cmd_query_task(void) {
    char buf[32];
    int i;
    proxy_cmd.time_num = 0;
    int ret = query_task(proxy_cmd.time, &proxy_cmd.time_num);
    rt_kprintf("time_num = %d\n", proxy_cmd.time_num);
    cJSON *rep_param = cJSON_CreateObject();
    if(ret != 0) {
        cJSON_AddItemToObject(rep_param, "result", cJSON_CreateNumber(0));
    }
    else {
        cJSON *arr = cJSON_CreateArray();
        cJSON_AddItemToObject(rep_param, "result", cJSON_CreateNumber(1));
        cJSON_AddItemToObject(rep_param, "total", cJSON_CreateNumber(proxy_cmd.time_num));
        for(i = 0; i < proxy_cmd.time_num; i ++) {
            cJSON_AddItemToArray(arr, cJSON_CreateNumber(proxy_cmd.time[i]));
        }
        cJSON_AddItemToObject(rep_param, "time_list", arr);
    }
    sprintf(buf, "/dev/%s/response", sn);
    cJSON_AddItemToObject(rep_param, "result", cJSON_CreateNumber(ret >= 0 ? 1 : 0));
    publish_message(buf, rep_param, "0x25", sn);
    rt_thread_mdelay(1000);
    return 0;
}

static int exec_cmd_del_task(void) {
    char buf[32];
    int ret = del_task(proxy_cmd.time[0]);
    cJSON *rep_param = cJSON_CreateObject();
    sprintf(buf, "/dev/%s/response", sn);
    cJSON_AddItemToObject(rep_param, "result", cJSON_CreateNumber(ret >= 0 ? 1 : 0));
    publish_message(buf, rep_param, "0x26", sn);
    rt_thread_mdelay(1000);
    return 0;
}
/*
static void mqtt_sub_callback(MQTTClient *c, MessageData *msg_data)
{
    *((char *)msg_data->message->payload + msg_data->message->payloadlen) = '\0';
    rt_kprintf("mqtt sub callback: %.*s %.*s",
               msg_data->topicName->lenstring.len,
               msg_data->topicName->lenstring.data,
               msg_data->message->payloadlen,
               (char *)msg_data->message->payload);

}
*/
static void mqtt_rcv_discovery_callback(MQTTClient *c, MessageData *msg_data)
{
    char buf[32];
    struct netdev *net = netdev_get_by_name("w0");
    int i;
    if(net == RT_NULL) {
        return;
    }

    cJSON *param = cJSON_CreateObject();
    cJSON_AddItemToObject(param, "ip", cJSON_CreateString(ipaddr_ntoa_r(&net->ip_addr, buf, 32)));
    for(i = 0; i < net->hwaddr_len; i ++) {
        sprintf(buf + i * 3, "%02X:", net->hwaddr[i]);
    }
    cJSON_AddItemToObject(param, "mac", cJSON_CreateString(buf));
    publish_message("/dev/response/discovery", param, "0x01", sn);
}

static void mqtt_rcv_request_callback(MQTTClient *c, MessageData *msg_data)
{
    cJSON *msg = cJSON_Parse((char *)msg_data->message->payload);
    cJSON *params = cJSON_GetObjectItem(msg, "params");
    cJSON *param = cJSON_GetObjectItem(params, "param");
    cJSON *arr_param = NULL;
    int arr_size;
    int i;
    const char *code_str = cJSON_item_get_string(params, "code");
    int code = hex_to_num(code_str);
    rt_kprintf("code = %02x\n", code);
    if(rt_mutex_take(proxy_cmd.mtx, 10000) != RT_EOK) {
        goto out;
    }
    switch(code) {
    case 0x21://重启
        proxy_cmd.id = CMD_REBOOT;
        rt_sem_release(proxy_cmd.sem);
        break;
    case 0x22://格式化sd卡
        proxy_cmd.id = CMD_FORMAT;
        rt_sem_release(proxy_cmd.sem);
        break;
    case 0x23://实时截图
        proxy_cmd.id = CMD_SNAP;
        rt_sem_release(proxy_cmd.sem);
        break;
    case 0x24://下发截图任务
        arr_param = cJSON_GetObjectItem(param, "time_list");
        arr_size = cJSON_GetArraySize(arr_param);
        if(arr_size > MAX_TASK) {
            arr_size = MAX_TASK;
        }
        for(i = 0; i < arr_size; i ++) {
            proxy_cmd.time[i] = cJSON_GetArrayItem(arr_param, i)->valueint;
        }
        proxy_cmd.time_num = i;
        proxy_cmd.id = CMD_NEW_TASK;
        rt_sem_release(proxy_cmd.sem);
        break;
    case 0x25://查询截图定时任务
        proxy_cmd.id = CMD_QUERY_TASK;
        rt_sem_release(proxy_cmd.sem);
        break;
    case 0x26://删除截图定时任务
        proxy_cmd.id = CMD_DEL_TASK;
        rt_sem_release(proxy_cmd.sem);
        break;
    default:
        break;
    }
    rt_mutex_release(proxy_cmd.mtx);
out:
    cJSON_Delete(msg);
}

static void mqtt_connect_callback(MQTTClient *c)
{
    rt_kprintf("inter mqtt_connect_callback!");
}

static void mqtt_online_callback(MQTTClient *c)
{
    rt_kprintf("inter mqtt_online_callback!");
}

static void mqtt_offline_callback(MQTTClient *c)
{
    rt_kprintf("inter mqtt_offline_callback!");
}

void proxy_thread(void *param) {
    static char url[64], user[64], passwd[64];
    static char buf[32];
    MQTTPacket_connectData condata = MQTTPacket_connectData_initializer;
    static char cid[20] = {0};

    strcpy(url, ((char **)param)[0]);
    strcpy(user, ((char **)param)[1]);
    strcpy(passwd, ((char **)param)[2]);
    strcpy(sn, ((char **)param)[3]);

    proxy_cmd.mtx = rt_mutex_create("mq_mtx", RT_IPC_FLAG_PRIO);
    proxy_cmd.sem = rt_sem_create("mq_sem", 0, RT_IPC_FLAG_PRIO);

    client.isconnected = 0;
    client.uri = url;

    rt_snprintf(cid, sizeof(cid), "rtthread%d", rt_tick_get());
    memcpy(&client.condata, &condata, sizeof(condata));
    client.condata.clientID.cstring = cid;
    client.condata.username.cstring = user;
    client.condata.password.cstring = passwd;
    client.condata.keepAliveInterval = 60;
    client.condata.cleansession = 1;

    sprintf(buf, "{\"params\":{\"code\":\"0x11\", \"sn\":\"%s\", \"param\":{}},\"ecode\":0}", sn);
    client.condata.willFlag = 1;
    client.condata.will.qos = 1;
    client.condata.will.retained = 0;
    client.condata.will.topicName.cstring = "/dev/response/will";
    client.condata.will.message.cstring = rt_strdup(buf);

    client.buf_size = client.readbuf_size = 65536;
    client.buf = rt_calloc(1, client.buf_size);
    client.readbuf = rt_calloc(1, client.readbuf_size);
    if(!(client.buf && client.readbuf)) {
        rt_kprintf("no memory for MQTT client buffer!\n");
        return;
    }

    /* set event callback function */
    client.connect_callback = mqtt_connect_callback;
    client.online_callback = mqtt_online_callback;
    client.offline_callback = mqtt_offline_callback;
    client.defaultMessageHandler = NULL;

    client.messageHandlers[0].topicFilter = "/ter/query/discovery";
    client.messageHandlers[0].callback = mqtt_rcv_discovery_callback;
    client.messageHandlers[0].qos = QOS1;

    sprintf(buf, "/ter/%s/request", sn);
    rt_kprintf("topic: %s\n", buf);
    client.messageHandlers[1].topicFilter = rt_strdup(buf);
    client.messageHandlers[1].callback = mqtt_rcv_request_callback;
    client.messageHandlers[1].qos = QOS1;
    paho_mqtt_start(&client);
    rt_kprintf("start to subscribe\n");
    while(1) {
        if(rt_sem_take(proxy_cmd.sem, RT_WAITING_FOREVER) != RT_EOK) {
            rt_kprintf("%s[%d]: wait sem failed\n", __FUNCTION__, __LINE__);
            continue;
        }
        if(rt_mutex_take(proxy_cmd.mtx, 1000) != RT_EOK) {
            rt_kprintf("%s[%d]: wait mutex failed\n", __FUNCTION__, __LINE__);
            continue;
        }
        switch(proxy_cmd.id) {
        case CMD_REBOOT:
            exec_cmd_reboot();
            break;
        case CMD_FORMAT:
            exec_cmd_format();
            break;
        case CMD_SNAP:
            exec_cmd_snap();
            break;
        case CMD_NEW_TASK:
            exec_cmd_new_task();
            break;
        case CMD_QUERY_TASK:
            exec_cmd_query_task();
            break;
        case CMD_DEL_TASK:
            exec_cmd_del_task();
            break;
        default:
            break;
        }
        rt_mutex_release(proxy_cmd.mtx);
    }

}

int send_event(const char *filename, int snap_time, int type)
{
    char buf[32];
    char *enstr = NULL;
    cJSON *rep_param;
    rt_kprintf("encode file: %s\n", filename);
    rt_thread_mdelay(1000);
    if(file_base64_encode(filename, &enstr) != 0) {
        rt_kprintf("base64 encode failed\n");
        return -1;
    }
    rep_param = cJSON_CreateObject();
    sprintf(buf, "/dev/%s/event", sn);
    cJSON_AddItemToObject(rep_param, "time", cJSON_CreateNumber(snap_time));
    cJSON_AddItemToObject(rep_param, "pic", cJSON_CreateString(enstr));
    cJSON_AddItemToObject(rep_param, "type", cJSON_CreateNumber(type));
    publish_message(buf, rep_param, "0xf0", sn);
    rt_kprintf("send event done\n");
    if(enstr != NULL) {
        free(enstr);
    }
    return 0;
}
