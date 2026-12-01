#include "Int_W5500.h"

// 配置网关网络信息:MAC、IP、子网掩码、网关
wiz_NetInfo default_net_info = {
    .mac = {0x00, 0x08, 0xdc, 0x12, 0x22, 0x12}, // 网关加入以太网当中MAC地址
    .ip = {192, 168, 67, 135},                   // 网关加入局域网络当中:IP地址
    .gw = {192, 168, 67, 1},                     // 路由器(网关)地址
    .sn = {255, 255, 255, 0}};

// 复位
static void Int_W5500_Reset(void);

// 查看网络信息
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

void Int_W5500_Init(void)
{

    // 1.将W5500结构体变量成员进行赋值【使用RTOS、通信SPIX、SPI通信片选引脚是谁】
    user_register_callBack();

    // 2.将W5500进行复位,需要将RSTN引脚拉低,至少维持500us
    Int_W5500_Reset();

    // 3.配置网络信息:SPI2将网络信息给W5500送过去!!!!!!
    setSHAR(default_net_info.mac); // MAC地址
    setGAR(default_net_info.gw);   // 网关地址
    setSUBR(default_net_info.sn);  // 子网掩码
    setSIPR(default_net_info.ip);  // IP地址

    // 等待网关设备加入到局域网络当中,查看网络信息
    HAL_Delay(8000);
    print_network_info();
}
static void Int_W5500_Reset(void)
{
    HAL_GPIO_WritePin(W5500_RST_GPIO_Port, W5500_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(W5500_RST_GPIO_Port, W5500_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(10);
}
