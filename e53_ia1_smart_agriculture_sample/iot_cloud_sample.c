/*
 * Copyright (c) 2020 Nanjing Xiaoxiongpai Intelligent Technology Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"

#include "wifi_connect.h"
#include "huawei_iot.h"
#include "nfc_app.h"

#include <cJSON.h>
#include "E53_IA1.h"


#define CONFIG_WIFI_SSID          "******"                                        //修改为自己的WiFi 热点账号
#define CONFIG_WIFI_PWD           "******"                                  //修改为自己的WiFi 热点密码

#define CONFIG_APP_SERVERIP       "******"                               //华为IoT平台IP
#define CONFIG_APP_SERVERPORT     "******"                                        //华为IoT平台端口

#define CONFIG_APP_DEVICEID       "******"         //替换为注册设备后生成的deviceid
#define CONFIG_APP_DEVICEPWD      "******"                                   //替换为注册设备后生成的密钥

#define CONFIG_APP_LIFETIME       60     ///< seconds
#define CONFIG_QUEUE_TIMEOUT      (5*1000)
#define NFC_LIGHT_ON_SECONDS      10



extern int button_task_entry(void);
extern char product[50],wifissid[50], wifipwd[50],deviceid[50], devicepwd[50];
app_cb_t  g_app_cb;

/* 新增：独立的 NFC 倒计时全局变量 */
int g_nfc_light_countdown = 0;

/**************************************************
 * deal_report_msg
 * 处理数据，并将数据上报到平台
 * ***********************************************/
static void deal_report_msg(report_t *report)
{
    oc_mqtt_profile_service_t    service;//构造 `oc_mqtt_profile_service_t` 链表
    oc_mqtt_profile_kv_t         temperature;
    oc_mqtt_profile_kv_t         humidity;
    oc_mqtt_profile_kv_t         luminance;
    oc_mqtt_profile_kv_t         led;
    oc_mqtt_profile_kv_t         motor;

    if(g_app_cb.connected != 1){
        return;
    }

    /* 打包要发送的数据 */
    service.event_time = NULL;
    service.service_id = "Agriculture";
    service.service_property = &temperature;
    service.nxt = NULL;

    temperature.key = "Temperature";
    temperature.value = &report->temp;
    temperature.type = EN_OC_MQTT_PROFILE_VALUE_INT;//int类型
    temperature.nxt = &humidity;

    humidity.key = "Humidity";
    humidity.value = &report->hum;
    humidity.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    humidity.nxt = &luminance;

    luminance.key = "Luminance";
    luminance.value = &report->lum;
    luminance.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    luminance.nxt = &led;

    led.key = "LightStatus";
    led.value = g_app_cb.led?"ON":"OFF";
    led.type = EN_OC_MQTT_PROFILE_VALUE_STRING;//string字符串
    led.nxt = &motor;

    motor.key = "MotorStatus";
    motor.value = g_app_cb.motor?"ON":"OFF";
    motor.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    motor.nxt = NULL;

    /* 将数据发送到华为IoT平台 */
    oc_mqtt_profile_propertyreport(NULL,&service);
    return;
}


/**************************************************
 * msg_rcv_callback
 * 接收从平台下发的数据
 *华为云 IoT 平台下行消息的 MQTT 回调函数。将收到的命令封装为 `app_msg_t` 并推入消息队列
 * ***********************************************/
static int msg_rcv_callback(oc_mqtt_profile_msgrcv_t *msg)
{
    int    ret = 0;
    char  *buf;
    int    buf_len;
    app_msg_t *app_msg;

    if((NULL == msg)|| (msg->request_id == NULL) || (msg->type != EN_OC_MQTT_PROFILE_MSG_TYPE_DOWN_COMMANDS)){
        return ret;
    }

    buf_len = sizeof(app_msg_t) + strlen(msg->request_id) + 1 + msg->msg_len + 1;
    buf = malloc(buf_len);
    if(NULL == buf){
        return ret;
    }
    app_msg = (app_msg_t *)buf;
    buf += sizeof(app_msg_t);

    //将接收到的数据打包到结构体
    app_msg->msg_type = en_msg_cmd;
    app_msg->msg.cmd.request_id = buf;
    buf_len = strlen(msg->request_id);
    buf += buf_len + 1;
    memcpy(app_msg->msg.cmd.request_id, msg->request_id, buf_len);
    app_msg->msg.cmd.request_id[buf_len] = '\0';
    buf_len = msg->msg_len;
    app_msg->msg.cmd.payload = buf;
    memcpy(app_msg->msg.cmd.payload, msg->msg, buf_len);
    app_msg->msg.cmd.payload[buf_len] = '\0';

    //将结构体数据放到队列中
    ret = queue_push(g_app_cb.app_msg,app_msg,10);
    if(ret != 0){
        free(app_msg);
    }

    return ret;
}


/**************************************************
 * deal_cmd_msg
 * 处理平台下发的命令
 * ***********************************************/
static void deal_cmd_msg(cmd_t *cmd)
{
    cJSON *obj_root;
    cJSON *obj_cmdname;
    cJSON *obj_paras;
    cJSON *obj_para;

    int cmdret = 1;
    oc_mqtt_profile_cmdresp_t cmdresp;
    obj_root = cJSON_Parse(cmd->payload);
    if (NULL == obj_root)
    {
        goto EXIT_JSONPARSE;
    }

    obj_cmdname = cJSON_GetObjectItem(obj_root, "command_name");
    if (NULL == obj_cmdname)
    {
        goto EXIT_CMDOBJ;
    }
    if (0 == strcmp(cJSON_GetStringValue(obj_cmdname), "Agriculture_Control_light"))
    {
        obj_paras = cJSON_GetObjectItem(obj_root, "paras");
        if (NULL == obj_paras)
        {
            goto EXIT_OBJPARAS;
        }
        obj_para = cJSON_GetObjectItem(obj_paras, "Light");
        if (NULL == obj_para)
        {
            goto EXIT_OBJPARA;
        }

        if (0 == strcmp(cJSON_GetStringValue(obj_para), "ON"))
        {
            g_app_cb.led = 1;
            
            /* 打开灯 */
            Light_StatusSet(ON);
            printf("Light On!\r\n");
        }
        else
        {
            g_app_cb.led = 0;

            /* 关闭灯 */
            Light_StatusSet(OFF);
            printf("Light Off!\r\n");
        }
        cmdret = 0;
    }
    else if (0 == strcmp(cJSON_GetStringValue(obj_cmdname), "Agriculture_Control_Motor"))
    {
        obj_paras = cJSON_GetObjectItem(obj_root, "Paras");
        if (NULL == obj_paras)
        {
            goto EXIT_OBJPARAS;
        }
        obj_para = cJSON_GetObjectItem(obj_paras, "Motor");
        if (NULL == obj_para)
        {
            goto EXIT_OBJPARA;
        }

        if (0 == strcmp(cJSON_GetStringValue(obj_para), "ON"))
        {
            g_app_cb.motor = 1;

            /* 打开电机 */
            Motor_StatusSet(ON);
            printf("Motor On!\r\n");
        }
        else
        {
            g_app_cb.motor = 0;

            /* 关闭电机 */
            Motor_StatusSet(OFF);
            printf("Motor Off!\r\n");
        }
        cmdret = 0;
    }

EXIT_OBJPARA:
EXIT_OBJPARAS:
EXIT_CMDOBJ:
    cJSON_Delete(obj_root);
EXIT_JSONPARSE:
    ///< do the response
    cmdresp.paras = NULL;
    cmdresp.request_id = cmd->request_id;
    cmdresp.ret_code = cmdret;
    cmdresp.ret_name = NULL;
    (void)oc_mqtt_profile_cmdresp(NULL, &cmdresp);
    return;
}


/**************************************************
 * 任务：sensor_task_entry
 * 传感器采集 + 本地自动控制 + 云端数据上报
 * ***********************************************/
static int sensor_task_entry(void)
{
    app_msg_t *app_msg;
    E53_IA1_Data_TypeDef data;

    E53_IA1_Init();
    while (1)
    {
        E53_IA1_Read_Data(&data);
        printf("SENSOR:lum:%.2f temp:%.2f hum:%.2f\r\n", data.Lux, data.Temperature, data.Humidity);

        /* 只有在 NFC 倒计时结束时，才允许传感器自动控制灯光 */
        /* 只有在 NFC 倒计时结束时，才允许传感器自动控制灯光 */
        if (g_nfc_light_countdown <= 0) {
            /* 光照强度 < 20 Lux → 开启补光灯 */
            if (data.Lux < 20) {
                Light_StatusSet(ON);
                g_app_cb.led = 1;
                printf("  -> Light ON\r\n");
            } else {
                Light_StatusSet(OFF);
                g_app_cb.led = 0;
            }
        }

        /* 湿度 > 70% 或 温度 > 35°C → 开启电机通风 (电机不受NFC灯光逻辑影响) */
        if ((data.Humidity > 70) || (data.Temperature > 35)) {
            Motor_StatusSet(ON);
            g_app_cb.motor = 1;
            printf("  -> Motor ON\r\n");
        } else {
            Motor_StatusSet(OFF);
            g_app_cb.motor = 0;
        }

        /* 推送到云端 */
        app_msg = malloc(sizeof(app_msg_t));
        if (NULL != app_msg) {
            app_msg->msg_type = en_msg_report;
            app_msg->msg.report.hum = (int)data.Humidity;
            app_msg->msg.report.lum = (int)data.Lux;
            app_msg->msg.report.temp = (int)data.Temperature;
            if (0 != queue_push(g_app_cb.app_msg, app_msg, CONFIG_QUEUE_TIMEOUT)) {
                free(app_msg);
            }
        }

        sleep(3);
    }
    return 0;
}


/**************************************************
 * 任务：iot_cloud_task_entry
 * 端云互通任务（跳过NFC，直接用硬编码WiFi）
 * ***********************************************/
static int iot_cloud_task_entry(void)
{
    app_msg_t *app_msg;
    uint32_t ret;

    /* 跳过NFC，直接用硬编码WiFi连接 */
    printf("Connecting WiFi: %s\r\n", CONFIG_WIFI_SSID);
    WifiConnect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);

    /* 初始化华为云IoT平台 */
    huawei_iot_init();

    /* 创建消息队列 */
    g_app_cb.app_msg = queue_create("queue_rcvmsg", 10, 1);
    if (NULL == g_app_cb.app_msg) {
        printf("Create receive msg queue failed\r\n");
        return -1;
    }

    /* 打包连接参数 */
    oc_mqtt_profile_connect_t connect_para;
    (void)memset(&connect_para, 0, sizeof(connect_para));
    connect_para.boostrap = 0;
    connect_para.device_id = CONFIG_APP_DEVICEID;
    connect_para.device_passwd = CONFIG_APP_DEVICEPWD;
    connect_para.server_addr = CONFIG_APP_SERVERIP;
    connect_para.server_port = CONFIG_APP_SERVERPORT;
    connect_para.life_time = CONFIG_APP_LIFETIME;
    connect_para.rcvfunc = msg_rcv_callback;
    connect_para.security.type = EN_DTLS_AL_SECURITY_TYPE_NONE;

    /* 连接华为云IoT平台 */
    printf("Connecting huawei iot cloud!\r\n");
    ret = oc_mqtt_profile_connect(&connect_para);
    if ((ret == (int)en_oc_mqtt_err_ok)) {
        g_app_cb.connected = 1;
        printf("Huawei iot cloud connect success!\r\n");
    } else {
        printf("Huawei iot cloud connect faild!\r\n");
    }

    /* 主循环：处理云端命令和上报数据 */
    while (1) {
        app_msg = NULL;
        (void)queue_pop(g_app_cb.app_msg, (void **)&app_msg, 0xFFFFFFFF);
        if (NULL != app_msg) {
            switch (app_msg->msg_type) {
                case en_msg_cmd:
                    deal_cmd_msg(&app_msg->msg.cmd);
                    break;
                case en_msg_report:
                    deal_report_msg(&app_msg->msg.report);
                    break;
                default:
                    break;
            }
            free(app_msg);
        }
    }
    return 0;
}


static int nfc_light_task_entry(void)
{
    while (1)
    {
        int cmd = nfc_get_light_cmd(); // 从NFC获取控制命令
        if (cmd == 1) {
            g_nfc_light_countdown = NFC_LIGHT_ON_SECONDS;
            Light_StatusSet(ON);
            g_app_cb.led = 1;
            printf("[NFC] Light will turn off after %d seconds.\r\n", NFC_LIGHT_ON_SECONDS);
        } else if (cmd == 0) {
            g_nfc_light_countdown = 0;
            Light_StatusSet(OFF);
            g_app_cb.led = 0;
            printf("[NFC] Light Off!\r\n");
        }

        /* 处理倒计时自动关灯 */
        if (g_nfc_light_countdown > 0) {
            g_nfc_light_countdown--;
            if (g_nfc_light_countdown == 0) {
                Light_StatusSet(OFF);
                g_app_cb.led = 0;
                printf("[NFC timeout] Light Off!\r\n");
            }
        }

        sleep(1);
    }
    return 0;
}

/**************************************************
 * 任务：OC_Demo
 * 主任务，创建传感器任务和云端任务
 * ***********************************************/
static void main_entry(void) //程序的总入口   有三个任务sensor_task、nfc_light_task、cloud_task
{
    osThreadAttr_t attr;

    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;

    printf("=======================================\r\n");
    printf("***** E53 IA1 Smart Agriculture ******\r\n");
    printf("=======================================\r\n");

    /* 初始化 NFC 控制相关的倒计时状态 */
    g_nfc_light_countdown = 0;

    /* 传感器采集 + 本地控制 + 云端上报 */
    attr.name = "sensor_task";
    attr.stack_size = 4096;
    attr.priority = 25;
    if (osThreadNew((osThreadFunc_t)sensor_task_entry, NULL, &attr) == NULL) {
        printf("Failed to create sensor_task!\n");
    }

    /* NFC 灯光控制任务 */
    attr.name = "nfc_light_task";
    attr.stack_size = 4096;
    attr.priority = 26; // 优先级可介于传感器和云端任务之间
    if (osThreadNew((osThreadFunc_t)nfc_light_task_entry, NULL, &attr) == NULL) {
        printf("Failed to create nfc_light_task!\n");
    }

    /* 云端通信任务 */
    attr.name = "cloud_task";
    attr.stack_size = 1024 * 20;
    attr.priority = 24;
    if (osThreadNew((osThreadFunc_t)iot_cloud_task_entry, NULL, &attr) == NULL) {
        printf("Failed to create cloud_task!\n");
    }
}

/* 将main_entry任务加入到harmonyOS系统主任务中 */
APP_FEATURE_INIT(main_entry);