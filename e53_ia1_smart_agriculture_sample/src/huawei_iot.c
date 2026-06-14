#include "huawei_iot.h"
//华为 IoT 平台协议栈初始化（DTLS + MQTT + OC）

void huawei_iot_init(void)
{
    dtls_al_init();
    mqtt_al_init();
    oc_mqtt_init();   
}
