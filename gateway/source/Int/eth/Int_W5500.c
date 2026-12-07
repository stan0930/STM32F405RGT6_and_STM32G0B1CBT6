#include "Int_W5500.h"

static void Int_W5500_Reset(void);

static void print_network_info(void);

/* network information */
wiz_NetInfo default_net_info = {
    .mac = {0x00, 0x08, 0xdc, 0x12, 0x22, 0x12},
    .ip = {192, 168, 67, 254},//ip地址
    .gw = {192, 168, 67, 1},//网关地址
    .sn = {255, 255, 255, 0},//子网掩码
}; // static ip

void Int_W5500_Init(void){
    //1.将w5500结构体变量成员进行赋值【使用rtos，通讯spix，spi片选引脚是谁】
    user_register_callback();
    //2.将w5500进行复位，需要将RSTN引脚拉低，至少维持500us
    Int_W5500_Reset();
    //3.设置w5500的mac地址、网关、子网掩码、ip地址
    setSHAR(default_net_info.mac);//设置mac地址
    setGAR(default_net_info.gw);//设置网关
    setSUBR(default_net_info.sn);//设置子网掩码
    setSIPR(default_net_info.ip);//设置ip地址

    //等待网关设备加入到局域网当中，查看网络信息
    HAL_Delay(8000);
    print_network_info();
}

static void print_network_info(void)
{
         uint8_t curip[4] = {0};
        uint8_t curgw[4] = {0};
        uint8_t curmask[4] = {0};
        uint8_t curmac[6] = {0};
        getGAR(curgw);
        getSUBR(curmask);
        getSHAR(curmac);
        getSIPR(curip);
        printf("w5500 ip:%d.%d.%d.%d\n", curip[0], curip[1], curip[2], curip[3]);
        printf("w5500 gw:%d.%d.%d.%d\n", curgw[0], curgw[1], curgw[2], curgw[3]);
        printf("w5500 mask:%d.%d.%d.%d\n", curmask[0], curmask[1], curmask[2], curmask[3]);
        // 打印当前mac
        printf("w5500 mac:%02x:%02x:%02x:%02x:%02x:%02x\n", curmac[0], curmac[1], curmac[2], curmac[3], curmac[4], curmac[5]);

}


static void Int_W5500_Reset(void){

    //2.将w5500进行复位，需要将RSTN引脚拉低，至少维持500us
    HAL_GPIO_WritePin(W5500_RST_GPIO_Port, W5500_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(W5500_RST_GPIO_Port, W5500_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(10);
}