#include "Int_CAN.h"

void Int_CAN_Init(uint16_t receive_msg_id)
{
    //1.设置滤波器相关【接收相关配置】
    FDCAN_FilterTypeDef filter_config;
    //滤波器接收标准的ID
    filter_config.IdType = FDCAN_STANDARD_ID;
    //指定使用哪一个滤波器
    filter_config.FilterIndex = 0;
    //匹配模式
    filter_config.FilterType = FDCAN_FILTER_DUAL;//双ID匹配模式
    filter_config.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;//接收到的数据存入FIFO0
    //配置滤波器接收数据帧的ID
    filter_config.FilterID1 = receive_msg_id;
    filter_config.FilterID2 = receive_msg_id;
    HAL_FDCAN_ConfigFilter(&hfdcan2, &filter_config);

    //2.启动CAN控制器
    HAL_FDCAN_Start(&hfdcan2);
}
  
//2.CAN发送数据
void Int_CAN_SendData(uint16_t send_msg_id,uint8_t DLC,uint8_t * data){
    //1.是否有空闲邮箱，如果没有空闲邮箱！等待，直到有空闲邮箱再发送数据帧
    while(HAL_FDCAN_GetTxFifoFreeLevel(&hfdcan2)==0){
        HAL_Delay(10);
    }

    //2.有空闲邮箱，可以发送数据！
    FDCAN_TxHeaderTypeDef TxHeader;
    TxHeader.Identifier = send_msg_id;  //数据帧的id
    TxHeader.IdType = FDCAN_STANDARD_ID;//这个canid的类型，这个 CAN ID 是标准 ID，还是扩展 ID？
    TxHeader.TxFrameType = FDCAN_STANDARD_ID;//FDCAN_DATA_FRAME 这帧是数据帧，还是远程帧？
    TxHeader.DataLength = DLC;              //数据帧长度
    TxHeader.BitRateSwitch = FDCAN_BRS_OFF;//是否使用高速波特率
    TxHeader.FDFormat = FDCAN_CLASSIC_CAN;//是否使用FD格式
    HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan2, &TxHeader, data);

    printf("gateway CAN send data!\n");
    for(uint8_t i=0;i< DLC;i++){
        printf("%d ",data[i]);
    }
    printf("\r\n");
}


void Int_CAN_ReceiveData(uint8_t *size,CAN_FRAME_T receive_buf[]){
    //1.can控制器接收数据帧个数，如果有数据帧，则获取数据帧个数
    *size = HAL_FDCAN_GetRxFifoFillLevel(&hfdcan2, FDCAN_RX_FIFO0);

    //2.获取数据帧
    for(uint8_t i=0;i < *size;i++){
        
        //此方法执行一次获取一个数据帧
        FDCAN_RxHeaderTypeDef RxHeader = {0};
        HAL_FDCAN_GetRxMessage(&hfdcan2, FDCAN_RX_FIFO0, &RxHeader, receive_buf[i].data);
        //结构体数组元素：结构体变量，成员在存储数据帧信息！
        receive_buf[i].stdID = RxHeader.Identifier;
        receive_buf[i].DLC = RxHeader.DataLength;

        printf("gateway CAN receive data!\n");
        for(uint8_t j=0;j< receive_buf[i].DLC;j++){
            printf("%d ",receive_buf[i].data[j]);
        }
        printf("\r\n");
    }
}
