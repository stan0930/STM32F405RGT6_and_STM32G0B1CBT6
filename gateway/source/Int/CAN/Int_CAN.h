#ifndef INT_CAN_H
#define INT_CAN_H

#include "fdcan.h"
#include "stdio.h"
#define CAN1_ID 0x0001  //网关是CAN1
#define CAN2_ID 0x0002 //电机是CAN2

typedef struct 
{
    uint32_t stdID;//存储数据帧的ID
    uint32_t DLC;//存储接受数据的长度
    uint8_t data[8];//接收到数据
}CAN_FRAME_T;

//1.网关CAN节点初始化
void Int_CAN_Init(uint16_t receive_msg_id);
//2.CAN节点发送数据
void Int_CAN_SendData(uint16_t send_msg_id,uint8_t DLC,uint8_t * data);

void Int_CAN_ReceiveData(uint8_t *size,CAN_FRAME_T receive_buf[]);


#endif