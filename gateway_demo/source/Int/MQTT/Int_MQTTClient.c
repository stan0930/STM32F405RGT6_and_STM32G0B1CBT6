#include "Int_MQTTClient.h"
// 以太网通信通道相关参数
Network network;
#define SN 0
uint8_t broker_ip[4] = {192, 168, 67, 63};

CallBack g_cb;

// MQTT初始化客户端需要参数
MQTTClient mqttclient;
// MQTT客户端收发数据缓冲区
#define MAXSIZE 512
uint8_t send_buf[MAXSIZE];
uint8_t recv_buf[MAXSIZE];

// 主题
#define TOPIC "console_to_gateway"

void mqtt_receive_handler(MessageData *info);

// 1.以太网通信通道选择与连接服务器
static void Int_MQTTClient_SelectSocketAndConnectServer(void);
// 2.创建MQTT客户端
static void Int_MQTTClient_CreateMQTTClient(void);

void Int_MQTTClient_Init(void)
{
    // 1.初始化W5500,以太网初始化
    Int_W5500_Init();

    // 2.以太网芯片通信通道选择:以太网芯片W5500,最大八个通信通道【0-7】,选择一个!并且以太网连接上服务器!
    Int_MQTTClient_SelectSocketAndConnectServer();

    // 3.创建MQTT客户端
    Int_MQTTClient_CreateMQTTClient();
}
static void Int_MQTTClient_SelectSocketAndConnectServer(void)
{

    // 1.选择以太网通信编号,进行通信【0-7】
    NewNetwork(&network, SN);

    // 2.以太网连接本地的服务器【昨天安装的】
    int result = ConnectNetwork(&network, broker_ip, 1883);
    if (result == SOCK_OK)
    {
        printf("eth connected broker success\n");
    }
    else
    {
        printf("eth connected broker failed\n");
    }
}

// 创建MQTT客户端:收发数据与服务器
static void Int_MQTTClient_CreateMQTTClient(void)
{

    // 创建MQTT客户端
    MQTTClientInit(&mqttclient, &network, 1000, send_buf, MAXSIZE, recv_buf, MAXSIZE);
    MQTTPacket_connectData connect_data = MQTTPacket_connectData_initializer;
    // MQTT客户单连接broker服务器!
    int result = MQTTConnect(&mqttclient, &connect_data);
    if (result == SUCCESS)
    {
        printf("MQTT client connected broker success\n");
    }
    else
    {
        printf("MQTT client connected broker failed\n");
    }

    // MQTT客户端已经连接上broker服务器!订阅消息,当别的客户端发送主题消息,接收消息!
    // 第一个参数:MQTT客户端   第二参数:订阅主题   第三个参数:会话质量等级!  第四个参数:当MQTT客户端接收订阅主题内容会执行一次!
    MQTTSubscribe(&mqttclient, TOPIC, QOS0, mqtt_receive_handler);
}
void mqtt_receive_handler(MessageData *info)
{

    // printf("receive message:%s\n", (char *)info->message->payload);
    g_cb((char *)info->message->payload);
}

void Int_MQTTClient_Refresh(void)
{
    // 此方法务必轮训调用,要不然客户端不接受数据、发送数据
    MQTTYield(&mqttclient, 1000);
}

void Int_MQTTClient_Publish(char *topic, char *payload)
{
    // 发送消息:主题、内容、内容长度、会话质量等级!
    MQTTMessage message;
    message.payload = payload;
    message.payloadlen = strlen(payload);
    message.qos = QOS0;

    MQTTPublish(&mqttclient, topic, &message);
}

// 注册回调:获取别人的函数
void Int_MQTT_callBack(CallBack cb)
{
    g_cb = cb;
}
