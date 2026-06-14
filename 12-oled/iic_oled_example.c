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
#include <unistd.h>

#include "iic_oled.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_errno.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_i2c.h"
#include "iot_i2c_ex.h"

#define I2C_TASK_STACK_SIZE 1024 * 8
#define I2C_TASK_PRIO 25

static void OLEDI2CTask(void)
{
    uint8_t ret;
    // 初始化引脚，0和1分别对应GPIO_0和GPIO_1
    IoTGpioInit(0); 
    IoTGpioInit(1);

    // GPIO_0复用为I2C1_SDA (复用值为6)
    IoTGpioSetFunc(0, 6);

    // GPIO_1复用为I2C1_SCL (复用值为6)
    IoTGpioSetFunc(1, 6);

    // 初始化I2C1，波特率400000 (I2C设备的ID为1)
    IoTI2cInit(1, 400000);
    IoTI2cSetBaudrate(1, 400000);

    printf("OLED I2C Test Start\n");

    //init oled
    oled_init();    

    printf("OLED Init success\n");
    
    //task cycle
    while(1)
    {
        //wait message queue
        printf("wait...\n");
        usleep(1000000);
    }
}

static void OLEDI2CExampleEntry(void)
{
    osThreadAttr_t attr;

    attr.name = "OLEDI2CTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = I2C_TASK_STACK_SIZE;
    attr.priority = I2C_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)OLEDI2CTask, NULL, &attr) == NULL)
    {
        printf("Falied to create I2CTask!\n");
    }
}

APP_FEATURE_INIT(OLEDI2CExampleEntry);
