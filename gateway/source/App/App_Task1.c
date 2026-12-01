#include "App_Task1.h"




void console_to_gateway(void *params){
    
    
    Int_MQTT_callBack(console_to_gateway_cb);

    Int_MQTTClient_Init();
    //2.循环上报数据
    while(1){
        Int_MQTTClient_Refresh();
        vTaskDelay(50);
    }
}

//接收到的json的数据
//c语言中没有json数据的概念，本质json形式的字符串*payload
void console_to_gateway_cb(void *payload){
    cJSON *root = cJSON_Parse(payload);

    //提取JSON键值对
    //提取距离
    double target_distance = cJSON_GetObjectItem(root, "target_distance")->valuedouble;
    //提取速度
    double max_speed = cJSON_GetObjectItem(root, "max_speed")->valuedouble;
    //提取电机状态
    char *state = cJSON_GetObjectItem(root, "motor_status")->valuestring;
    printf("target_distance:%f,max_speed:%f,motor_status:%s\n", target_distance, max_speed, state);
    //释放内存
    cJSON_Delete(root);
}
