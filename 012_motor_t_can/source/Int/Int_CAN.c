#include "Int_CAN.h"

void Int_CAN_Init(uint32_t rece_msg_id)
{
    

    //1.配置过滤器：CAN节点接收配置

    //过滤器相关配置
    CAN_FilterTypeDef filter_config;
    //滤波器开启使能：它的工作
    filter_config.FilterActivation = CAN_FILTER_ENABLE;
    //滤波器将来配置ID：标准(11)，拓展的(29)
    filter_config.FilterScale = CAN_FILTERSCALE_32BIT;//选大的，匹配两个，每个id 11位
    //滤波器模式：列表模式(精准匹配)，屏蔽模式(模糊匹配)
    filter_config.FilterMode = CAN_FILTERMODE_IDLIST;
    //选择滤波器
    filter_config.FilterBank = 0;
    //设置接收报文的FIFO编码【0-1】
    filter_config.FilterFIFOAssignment = CAN_FILTER_FIFO0;

    filter_config.FilterIdHigh = (rece_msg_id <<5);//只能匹配一个ID，我们故意设置两个id一样，熟悉语法
    filter_config.FilterIdLow = 0;
    filter_config.FilterMaskIdHigh = (rece_msg_id <<5);
    filter_config.FilterMaskIdLow = 0;

    HAL_CAN_ConfigFilter(&hcan1,&filter_config);
    //2.开启CAN控制器
    HAL_CAN_Start(&hcan1);
}

//发送方法
void Int_CAN_SendData(uint16_t send_msg_id,uint8_t DLC,uint8_t data[])
{   
    //获取当前空闲邮箱数量
    //1.下面判断发送邮箱没有空闲的，当前报文没办法发送，只能等待！
    while (HAL_CAN_GetTxMailboxesFreeLevel(&hcan1)==0)
    {
        HAL_Delay(10);
    }
    //2.有空闲邮箱，发送数据帧！
    CAN_TxHeaderTypeDef tx_header;
    tx_header.IDE = CAN_ID_STD;//标准ID，11位
    tx_header.RTR = CAN_RTR_DATA;//数据帧，不是远程传输
    tx_header.DLC = DLC;//数据长度字段
    tx_header.StdId = send_msg_id;//数据帧id

    uint32_t mailbox;
    HAL_CAN_AddTxMessage(&hcan1,&tx_header,data,&mailbox);

    //dat区别发送数据打出来
    printf("send_msg_id = %d, DLC = %d, data = %d, %d, %d, %d, %d, %d, %d, %d\n",send_msg_id,DLC,data[0],data[1],data[2],data[3],data[4],data[5],data[6],data[7]);
}

//接收方法
void Int_CAN_ReceiveData(uint8_t *size,CAN_DATA_FRAME_T rec_buf[]){
    //查看FIFO0接收到几个数据帧
    uint32_t number_t = HAL_CAN_GetRxFifoFillLevel(&hcan1,CAN_RX_FIFO0);

    for(uint8_t i=0;i<*size;i++){
        //此方法执行一次，取出一个数据帧
        //1.定义结构体
        CAN_RxHeaderTypeDef rx_header;
        HAL_CAN_GetRxMessage(&hcan1,CAN_RX_FIFO0,&rx_header,&rec_buf[i].data);

        rec_buf[i].StdId = rx_header.StdId;
        rec_buf[i].IDE = rx_header.IDE;
        rec_buf[i].RTR = rx_header.RTR;
        rec_buf[i].DLC = rx_header.DLC;

        for(uint8_t j=0;j<rx_header.DLC;j++){
            printf("%d ",rec_buf[i].data[j]);
        }
        printf("\r\n");
}
