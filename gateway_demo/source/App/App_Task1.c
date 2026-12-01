#include "App_Task1.h"

// 给MQTT客户端送过去的函数
void console_to_gateway_cb(char *payload);
void console_to_gateway(void *params)
{

    Int_MQTT_callBack(console_to_gateway_cb);

    // 1.初始化MQTT客户端
    Int_MQTTClient_Init();

    while (1)
    {

        // 2.MQTT客户端持续调用YIELD方法,手打数据
        Int_MQTTClient_Refresh();
        vTaskDelay(50);
    }
}

// 接收到JSON数据
// C语言当中没有JSON数据格式概念,本质JSON形式字符串【字符数组】
void console_to_gateway_cb(char *payload)
{
    cJSON *root = cJSON_Parse(payload);
    // 提取JSON键值对
    // 提取距离
    double target_distance = cJSON_GetObjectItem(root, "target_distance")->valuedouble;
    // 提取速度
    double max_speed = cJSON_GetObjectItem(root, "max_speed")->valuedouble;
    // 提取电机状态
    char *state = cJSON_GetObjectItem(root, "motor_status")->valuestring;
    printf("%f %f %s\r\n", target_distance, max_speed, state);

    // 释放内存
    cJSON_Delete(root);
}