#include "Int_MQTTClient.h"
//以太网通信通道相关参数
Network network;
#define SN 0
uint8_t broker_ip[4] = {192, 168, 67, 94};

CallBack g_cb;

//MQTT初始化客户端需要的参数
MQTTClient mqttClient;
//MQTT收发缓冲区
#define MAXSIZE 512
uint8_t send_buf[MAXSIZE];
uint8_t read_buf[MAXSIZE];

//主题
#define TOPIC "console_to_gateway"
//1.以太网通信通道选择与服务器
static void Int_MQTTClient_SelectSocketAndConnectServer(void);
//2.创建mqtt客户端
static void Int_MQTTClient_CreateMQTTClient(void);
//3.接收回调函数
static void mqtt_receive_handler(MessageData *info);

void Int_MQTTClient_Init(void){
    //1.初始化w5500
    Int_W5500_Init();
    //2.以太网芯片通信通道选择：以太网芯片W5500,最大八个通道【0-7】，选择一个！
    Int_MQTTClient_SelectSocketAndConnectServer();
    //3.创建mqtt客户端
    Int_MQTTClient_CreateMQTTClient();
}
static void Int_MQTTClient_SelectSocketAndConnectServer(){
    //1.选择以太网通信编号，进行通信
    NewNetwork(&network, SN);

    //2.以太网连接本地服务器
    int result = ConnectNetwork(&network, broker_ip, 1883);
    if(result == SOCK_OK){
        printf("TCP connection to local server succeeded\n");
    }else{
        printf("TCP connection to local server failed\n");
    }
}
//创建mqtt客户端
static void Int_MQTTClient_CreateMQTTClient(void){
    //创建MQTT客户端
    MQTTClientInit(&mqttClient, &network,1000,send_buf,MAXSIZE,read_buf,MAXSIZE);
    MQTTPacket_connectData connect_data = MQTTPacket_connectData_initializer;

    //MQTT客户单连接broker服务器！
    int result = MQTTConnect(&mqttClient, &connect_data);
    if(result == SUCCESSS){
        printf("MQTT connection to broker succeeded\n");
    }else{
        printf("MQTT connection to broker failed\n");
    }

    //MQTT订阅主题  收
    //第一个参数：MQTT客户端 第二个参数：订阅主题 第三个参数：QOS 第四个参数：接收回调函数
    MQTTSubscribe(&mqttClient, TOPIC, QOS0,mqtt_receive_handler);



}
void mqtt_receive_handler(MessageData *info){
    printf("MQTT receive message:%s\n", (char *)info->message->payload);
    g_cb((char *)info->message->payload);
}
void Int_MQTTClient_Refresh(void){
    //此方法必须轮询调用，要不然接收不到消息
    MQTTYield(&mqttClient,50);
}
void Int_MQTTClient_Publish(char *topic,char *payload){
    //发送消息
    MQTTMessage message;
    message.payload = payload;
    message.payloadlen = strlen(payload);
    message.qos = QOS0;

    MQTTPublish(&mqttClient, topic,&message);
}
//注册回调：获取别人的回调函数
void Int_MQTT_callBack(CallBack cb){
    //将回调函数地址赋值给全局变量
    g_cb = cb;
}
