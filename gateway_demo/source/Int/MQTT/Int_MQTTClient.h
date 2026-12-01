#ifndef __INT_MQTTCLIENT_H__
#define __INT_MQTTCLIENT_H__
#include "Int_W5500.h"
#include "MQTTClient.h"
#include "socket.h"
#include "stdio.h"
#include "string.h"


//1.初始化MQTT客户单方法
void Int_MQTTClient_Init(void);


//2.MQTT客户端处理网络数据【收发数据】
void Int_MQTTClient_Refresh(void);


//3.MQTT客户端发布消息
void Int_MQTTClient_Publish(char *topic, char *payload);



//4.MQTT客户端提供一个方法,可以获取别人的函数
typedef void (*CallBack)(char * message);


void Int_MQTT_callBack(CallBack cb);
#endif /* __INT_MQTTCLIENT_H__ */
