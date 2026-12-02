#ifndef INT_CAN_H
#define INT_CAN_H

#include "can.h"
#include "stdio.h"
#define CAN_ID1 0x0001
#define CAN_ID2 0x0002


//用一个结构体表示接收数据帧
typedef struct
{
  uint32_t StdId;                                
  uint32_t IDE;                   
  uint32_t RTR;      
  uint32_t DLC;//数据长度字段
  uint8_t data[8];
} CAN_DATA_FRAME_T;

//1.初始化CAN控制器
void Int_CAN_Init(uint32_t rece_msg_id);

//2.CAN控制器向总线发送数据帧
void Int_CAN_SendData(uint16_t send_msg_id,uint8_t DLC,uint8_t data[]);

//3.CAN控制器从总线接收数据帧
void Int_CAN_ReceiveData(uint8_t *size,CAN_DATA_FRAME_T rec_buf[]);

#endif