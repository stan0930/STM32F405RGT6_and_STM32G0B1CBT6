#ifndef APP_TASK1_H
#define APP_TASK1_H
#include "App_Main.h"
#include "MQTTClient.h"
#include "FreeRTOS.h"
#include "task.h"
#include "cJSON.h"



void console_to_gateway(void *params);

void console_to_gateway_cb(void *payload);

#endif