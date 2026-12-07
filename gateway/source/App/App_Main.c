#include "App_Main.h"
#include "App_Task1.h"

void App_Main(void)
{
    //1.用于给电机下发数据任务
    xTaskCreate(console_to_gateway,"task1",512,NULL,3,NULL);
    // //2.用于上报数据任务
    // //xTaskCreate(gateway_to_console,"task2",512,NULL,3,NULL);

    vTaskStartScheduler();

    // Int_CAN_Init(CAN2_ID);
    // while(1){
    //     //发送数据
    //     uint8_t data[4] = {0x01,0x02,0x03,0x04};
    //     Int_CAN_SendData(CAN2_ID,4,data);
    //     HAL_Delay(1000);

    //     //接收数据
    //     uint8_t size;//返回数据帧个数
    //     CAN_FRAME_T receive_buf[3];//最多3个数据帧
    //     Int_CAN_ReceiveData(&size,receive_buf);

    //     HAL_Delay(1000);
    // }

}