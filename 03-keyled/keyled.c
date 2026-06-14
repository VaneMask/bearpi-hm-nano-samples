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
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"

#define MOTOR_GPIO 8
#define Button_F1_GPIO 11
#define Button_F2_GPIO 12

// 电机状态枚举
typedef enum {
    ON = 0,
    OFF
} E53_IA1_Status_ENUM;

// 电机运行状态
enum MotorState {
    MOTOR_OFF = 0,
    MOTOR_ON,
};

enum MotorState g_MotorState = MOTOR_OFF;

/***************************************************************
* 函数名称: Motor_StatusSet
* 说    明: 电机状态设置
* 参    数: status,ENUM枚举的数据
*           OFF,关
*           ON,开
* 返 回 值: 无
***************************************************************/
void Motor_StatusSet(E53_IA1_Status_ENUM status)
{
    if (status == ON)
        //设置GPIO_8输出高电平打开电机
        IoTGpioSetOutputVal(8, 1);

    if (status == OFF)
        //设置GPIO_8输出低电平关闭电机
        IoTGpioSetOutputVal(8, 0);
}

// F1按键回调函数 - KEY1启动电机
static void F1_Pressed(char *arg)
{
    printf("KEY1 (F1) pressed - Motor Start\r\n");
    (void)arg;
    g_MotorState = MOTOR_ON;
}

// F2按键回调函数 - KEY2停止电机
static void F2_Pressed(char *arg)
{
    printf("KEY2 (F2) pressed - Motor Stop\r\n");
    (void)arg;
    g_MotorState = MOTOR_OFF;
}

static void MotorTask(void)
{
    //初始化电机GPIO
    IoTGpioInit(MOTOR_GPIO);
    //设置电机GPIO为输出模式
    IoTGpioSetDir(MOTOR_GPIO, IOT_GPIO_DIR_OUT);
    //设置电机GPIO复用功能为普通GPIO
    IoTGpioSetFunc(MOTOR_GPIO, IOT_GPIO_FUNC_GPIO_8_GPIO);
    //初始化电机为关闭状态
    IoTGpioSetOutputVal(MOTOR_GPIO, 0);

    //按键F1 GPIO初始化
    IoTGpioInit(Button_F1_GPIO);
    //按键F1 GPIO设置为输入方向
    IoTGpioSetDir(Button_F1_GPIO, IOT_GPIO_DIR_IN);
    //按键F1 GPIO设置为复用功能，设置为普通模式
    IoTGpioSetFunc(Button_F1_GPIO, IOT_GPIO_FUNC_GPIO_11_GPIO);
    //按键F1 GPIO设置为上拉模式
    IoTGpioSetPull(Button_F1_GPIO, IOT_GPIO_PULL_UP);
    //注册按键F1的中断回调函数 - KEY1启动电机
    IoTGpioRegisterIsrFunc(Button_F1_GPIO, IOT_INT_TYPE_EDGE,
                           IOT_GPIO_EDGE_FALL_LEVEL_LOW, F1_Pressed, NULL);

    //按键F2 GPIO初始化
    IoTGpioInit(Button_F2_GPIO);
    //按键F2 GPIO设置为输入方向
    IoTGpioSetDir(Button_F2_GPIO, IOT_GPIO_DIR_IN);
    //按键F2 GPIO设置为复用功能，设置为普通模式
    IoTGpioSetFunc(Button_F2_GPIO, IOT_GPIO_FUNC_GPIO_12_GPIO);
    //按键F2 GPIO设置为上拉模式
    IoTGpioSetPull(Button_F2_GPIO, IOT_GPIO_PULL_UP);
    //注册按键F2的中断回调函数 - KEY2停止电机
    IoTGpioRegisterIsrFunc(Button_F2_GPIO, IOT_INT_TYPE_EDGE,
                           IOT_GPIO_EDGE_FALL_LEVEL_LOW, F2_Pressed, NULL);

    printf("Motor Control System Started\r\n");
    printf("KEY1 (F1): Start Motor | KEY2 (F2): Stop Motor\r\n");

    while (1)
    {
        switch (g_MotorState) {
            case MOTOR_ON:
                // 启动电机
                Motor_StatusSet(ON);
                printf("Motor Status: ON\r\n");
                break;
                
            case MOTOR_OFF:
                // 停止电机
                Motor_StatusSet(OFF);
                printf("Motor Status: OFF\r\n");
                break;
                
            default:
                break;
        }
        osDelay(100);
    }
}

static void MotorExampleEntry(void)
{
    osThreadAttr_t attr;

    attr.name = "MotorTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024;
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)MotorTask, NULL, &attr) == NULL)
    {
        printf("Failed to create MotorTask!\r\n");
    }
}

APP_FEATURE_INIT(MotorExampleEntry);