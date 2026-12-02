#include "App_Main.h"
#include "Int_CAN.h"

void App_Main(void)
{
    // 1.初始化CAN控制器
    Int_CAN_Init(CAN_ID1);

    while(1){
        //1.发送数据
        uint8_t data[8] = {0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08};
        Int_CAN_SendData(CAN_ID1,8,data);

        //2.接收数据
        uint8_t size;
        CAN_DATA_FRAME_T rec_buf[3];

        Int_CAN_ReceiveData(&size,rec_buf);

        delay_ms(1000);
    }

}
