#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "nfc_app.h"
#include "NT3H.h"
#include <cJSON.h>
//NFC 应用层：从标签读取 WiFi 配网信息 + 灯光控制命令 JSON 解析

char product[50],wifissid[50], wifipwd[50],deviceid[50], devicepwd[50];

// 辅助字符串比较函数（忽略大小写）
static int nfc_str_equal(const char *left, const char *right)
{
    if ((left == NULL) || (right == NULL)) {
        return 0;
    }

    while ((*left != '\0') && (*right != '\0')) {
        char l = *left;
        char r = *right;
        if ((l >= 'A') && (l <= 'Z')) {
            l = l - 'A' + 'a';
        }
        if ((r >= 'A') && (r <= 'Z')) {
            r = r - 'A' + 'a';
        }
        if (l != r) {
            return 0;
        }
        left++;
        right++;
    }

    return (*left == '\0') && (*right == '\0');
}

// 解析 JSON 数据包中的灯光控制指令
static int parse_light_cmd(cJSON *json)
{
    cJSON *item = cJSON_GetObjectItem(json, "cmd");
    if (item == NULL) {
        item = cJSON_GetObjectItem(json, "nfc_cmd");
    }
    if (item == NULL) {
        item = cJSON_GetObjectItem(json, "Light");
    }
    if (item == NULL) {
        item = cJSON_GetObjectItem(json, "light");
    }
    if ((item == NULL) || (item->valuestring == NULL)) {
        return -1;
    }

    const char *value = cJSON_GetStringValue(item);
    if (nfc_str_equal(value, "ON") || nfc_str_equal(value, "light_on") ||
        nfc_str_equal(value, "open_light")) {
        return 1;
    }
    if (nfc_str_equal(value, "OFF") || nfc_str_equal(value, "light_off") ||
        nfc_str_equal(value, "close_light")) {
        return 0;
    }

    return -1;
}

/**************************************************
 * get_devived_data
 * 获取WiFi的ssid和密钥及设备DevicesID和密钥
 * ***********************************************/
uint8_t nfc_get_devived_data(void)
{
    uint8_t memary_buf[16 * 15];
    cJSON *json, *jsonTemp; // *jsonArray,
    uint8_t jsonbuf[512] = {0};
    char jsonbuf_string[512] = {0};
    uint8_t payload_len = 0;
    uint8_t json_len = 0;

    NT3H1101_Read_Userpages(15, memary_buf);

    payload_len = memary_buf[4];
    json_len = payload_len - 3;

    //取出真实的json数据包，往后再偏移3位
    for (uint8_t i = 0; i < json_len; i++)
    {
        jsonbuf[i] = memary_buf[9 + i];

    }
    memset(jsonbuf_string, 0x00, sizeof(jsonbuf_string));
    sprintf(jsonbuf_string, "%s", jsonbuf);

    //解析json数据
    json = cJSON_Parse(jsonbuf_string);
    if (!json)
    {
        printf("Error before: [%s]\n", cJSON_GetErrorPtr());
        return -1;
    }
    else
    {
        jsonTemp = cJSON_GetObjectItem(json, "product");
        memset(product, 0, sizeof(product));
        snprintf(product, strlen(jsonTemp->valuestring) + 1, "%s", jsonTemp->valuestring);
        jsonTemp = cJSON_GetObjectItem(json, "device_id");
        memset(deviceid, 0, sizeof(deviceid));
        snprintf(deviceid, strlen(jsonTemp->valuestring) + 1, "%s", jsonTemp->valuestring);
        jsonTemp = cJSON_GetObjectItem(json, "secret");
        memset(devicepwd, 0, sizeof(devicepwd));
        snprintf(devicepwd, strlen(jsonTemp->valuestring) + 1, "%s", jsonTemp->valuestring);
        jsonTemp = cJSON_GetObjectItem(json, "ssid");
        memset(wifissid, 0, sizeof(wifissid));
        snprintf(wifissid, strlen(jsonTemp->valuestring) + 1, "%s", jsonTemp->valuestring);
        jsonTemp = cJSON_GetObjectItem(json, "pwd");
        memset(wifipwd, 0, sizeof(wifipwd));
        snprintf(wifipwd, strlen(jsonTemp->valuestring) + 1, "%s", jsonTemp->valuestring);

        cJSON_Delete(json);
        free(json); // isequal
    }
    return 0;
}

// 获取NFC灯光控制指令
int nfc_get_light_cmd(void)
{
    static int last_cmd = -1;
    uint8_t memary_buf[16 * 15] = {0};
    uint8_t jsonbuf[512] = {0};
    char jsonbuf_string[512] = {0};
    uint8_t payload_len;
    uint8_t json_len;
    int cmd = -1;

    NT3H1101_Read_Userpages(15, memary_buf);
    payload_len = memary_buf[4];
    if ((payload_len <= 3) || (payload_len > 240)) {
        last_cmd = -1;
        return -1;
    }

    json_len = payload_len - 3;
    for (uint8_t i = 0; i < json_len; i++) {
        jsonbuf[i] = memary_buf[9 + i];
    }
    snprintf(jsonbuf_string, sizeof(jsonbuf_string), "%s", jsonbuf);

    cJSON *json = cJSON_Parse(jsonbuf_string);
    if (json == NULL) {
        last_cmd = -1;
        return -1;
    }

    cmd = parse_light_cmd(json);
    cJSON_Delete(json);

    if (cmd == -1) {
        last_cmd = -1;
        return -1;
    }
    if (cmd == last_cmd) {
        return -1;
    }

    last_cmd = cmd;
    return cmd;
}