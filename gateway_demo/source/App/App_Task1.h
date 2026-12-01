#ifndef __APP_TASK1_H__
#define __APP_TASK1_H__
#include "FreeRTOS.h"
#include "task.h"
#include "Int_MQTTClient.h"
//要修改源码:175行,malloc替换!
#include "cJSON.h"
void console_to_gateway(void *params);

#endif /* __APP_TASK1_H__ */