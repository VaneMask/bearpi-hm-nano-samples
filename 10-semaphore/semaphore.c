#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

// 公共资源
int g_data = 100;

// 学员补充：定义代表公共资源总数的信号量
osSemaphoreId_t g_semaphore;  // 定义信号量句柄

// 任务函数：生产资源
void producer(void *arg)  // 注意：CMSIS-RTOS v2 的任务函数需要 void* 参数
{
    (void)arg;  // 避免未使用参数警告
    while(1)
    {
        // 学员补充：试图增加资源
        if(osSemaphoreRelease(g_semaphore) == osOK)  // 释放信号量，增加资源计数
        {
            g_data++;
            printf("[生产者]%s 生产了一个资源，当前资源数：%d.\r\n", osThreadGetName(osThreadGetId()), g_data);
        }

        osDelay(20); // 单位是10毫秒
    }
}

// 任务函数：消费资源
void consumer(void *arg)  // 注意：CMSIS-RTOS v2 的任务函数需要 void* 参数
{
    (void)arg;  // 避免未使用参数警告
    while(1)
    {
        // 学员补充：申请资源
        osSemaphoreAcquire(g_semaphore, osWaitForever);  // 获取信号量，如果资源不足则等待

        g_data--;
        printf("[消费者]%s 消费了一个资源，当前资源数：%d.\r\n", osThreadGetName(osThreadGetId()), g_data);

        osDelay(4); // 单位是10毫秒
    }
}


// 统一对创建新的线程进行封装
osThreadId_t newThread(char *name, osThreadFunc_t func, void *arg)
{
    // 线程属性
    osThreadAttr_t attr = {
        name, 0, NULL, 0, NULL, 1024*2, osPriorityNormal, 0, 0
    };

    // 创建线程
    osThreadId_t tid = osThreadNew(func, arg, &attr);
    if (tid == NULL)
        printf("osThreadNew(%s) failed.\r\n", name);
    else
        printf("osThreadNew(%s) success, thread id: %d.\r\n", name, tid);

    return tid;
}

void testTask(void)
{
    // 学员补充：初始化信号量
    // 参数：最大信号量计数，初始信号量计数，信号量属性（NULL表示默认）
    g_semaphore = osSemaphoreNew(120, 100, NULL);
    if (g_semaphore == NULL) {
        printf("Failed to create semaphore!\r\n");
        return;
    }
    printf("Semaphore created successfully!\r\n");

    // 学员补充：创建生产者线程
    osThreadId_t t1 = newThread("producer", producer, NULL);

    // 学员补充：创建消费者线程
    osThreadId_t t2 = newThread("consumer", consumer, NULL);

    // 运行8秒（800个tick，每个tick 10ms，所以是8秒）
    osDelay(800);

    // 学员补充：删除线程
    osThreadTerminate(t1);
    osThreadTerminate(t2);

    // 学员补充：删除信号量
    osSemaphoreDelete(g_semaphore);
    
    printf("Test task finished!\r\n");
}

APP_FEATURE_INIT(testTask);