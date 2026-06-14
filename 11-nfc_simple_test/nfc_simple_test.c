#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_i2c.h"
#include "iot_i2c_ex.h"

#define LED_GPIO       14
#define MOTOR_GPIO      8
#define I2C_IDX         1
#define NFC_ADDR        0x55
#define NFC_SRAM_START  0xF8
#define LIGHT_ON_TIME  10   /* 亮灯持续秒数 */

/* ---------- E53模块控制（和E53_IA1.c一致）---------- */
static void Light_StatusSet(int on)
{
    IoTGpioSetOutputVal(LED_GPIO, on ? 1 : 0);
}

static void Motor_StatusSet(int on)
{
    IoTGpioSetOutputVal(MOTOR_GPIO, on ? 1 : 0);
}

static void E53_IO_Init(void)
{
    /* LED灯 - GPIO_14 */
    IoTGpioInit(14);
    IoTGpioSetFunc(14, 4);
    IoTGpioSetDir(14, IOT_GPIO_DIR_OUT);
    Light_StatusSet(0);

    /* 电机 - GPIO_08 */
    IoTGpioInit(8);
    IoTGpioSetFunc(8, 0);
    IoTGpioSetDir(8, IOT_GPIO_DIR_OUT);
    Motor_StatusSet(0);

    /* NFC I2C - GPIO_00(SDA) + GPIO_01(SCL) */
    IoTGpioInit(0);
    IoTGpioSetFunc(0, 6);
    IoTGpioInit(1);
    IoTGpioSetFunc(1, 6);
    IoTI2cInit(I2C_IDX, 400000);

    printf("[OK] E53 + NFC I2C initialized\r\n");
}

/* ---------- NFC触碰检测 ---------- */
static int NFC_DetectTap(void)
{
    IotI2cData data = {0};
    uint8_t reg = NFC_SRAM_START;
    uint8_t buf[16] = {0};

    data.sendBuf = &reg;
    data.sendLen = 1;
    data.receiveBuf = buf;
    data.receiveLen = 16;

    if (IoTI2cWriteread(I2C_IDX, (NFC_ADDR << 1), &data) != 0)
        return 0;

    /* buf[6] = NS_REG(0xFE): bit0=RF场, bit4=数据被读 */
    if ((buf[6] & 0x01) || (buf[6] & 0x10))
        return 1;

    return 0;
}

/* ---------- 主任务 ---------- */
static void NFC_Task(void)
{
    printf("\r\n========================================\r\n");
    printf("    NFC -> E53 Light Control          \r\n");
    printf("    Touch phone to turn on light      \r\n");
    printf("    Light stays on for %d seconds      \r\n", LIGHT_ON_TIME);
    printf("========================================\r\n\r\n");

    E53_IO_Init();

    while (1) {
        if (NFC_DetectTap()) {
            printf(">>> NFC TAP! Light ON <<<\r\n");
            Light_StatusSet(1);
            osDelay(LIGHT_ON_TIME * 1000);   /* 亮10秒 */
            Light_StatusSet(0);
            printf("    Light OFF\r\n");
        }
        osDelay(100);   /* 100ms轮询 */
    }
}

static void main_entry(void)
{
    osThreadAttr_t attr = {0};
    attr.name = "nfc_task";
    attr.stack_size = 4096;
    attr.priority = 25;
    osThreadNew((osThreadFunc_t)NFC_Task, NULL, &attr);
}

APP_FEATURE_INIT(main_entry);
