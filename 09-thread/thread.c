#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

// 公共资源
int g_data = 50;

// 任务函数：生产资源
void producer(void)
{
    while(1)
    {
        g_data++;
        printf("[生产者]%s 生产了一个资源，当前资源数：%d.\r\n", osThreadGetName(osThreadGetId()), g_data);

        osDelay(20); // 单位是10毫秒
    }
}

// 任务函数：消费资源
void consumer(void)
{
    while(1)
    {
        g_data--;
        printf("[消费者]%s 消费了一个资源，当前资源数：%d.\r\n", osThreadGetName(osThreadGetId()), g_data);

        osDelay(4); // 单位是10毫秒
    }
}


void testTask(void)
{
    // 指定任务的属性
    osThreadAttr_t attr;

    attr.name = "task";
    attr.attr_bits = 0;

    // 系统分配控制块内存的位置和大小
    attr.cb_mem  = NULL;
    attr.cb_size = 0U;

    // 系统分配栈内存的位置，指定为1024大小
    attr.stack_mem = NULL;
    attr.stack_size = 1024;

    attr.priority = osPriorityNormal;


    // 学员补充：创建生产者线程
attr.name = "producer";
osThreadId_t t1 = osThreadNew((osThreadFunc_t)producer, NULL, &attr);

    // 学员补充：创建消费者线程
attr.name = "consumer";
osThreadId_t t2 = osThreadNew((osThreadFunc_t)consumer, NULL, &attr);

osDelay(500);

osThreadTerminate(t1);
osThreadTerminate(t2);

}

APP_FEATURE_INIT(testTask);