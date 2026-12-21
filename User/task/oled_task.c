/*
 * oled_task.c
 *
 *  Created on: Sep 20, 2026
 *      Author: 君兮
 */

#include "FreeRTOS.h"
#include "task.h"
#include "oled.h"
#include "oled_task.h"
#include "ui.h"

TaskHandle_t oledTaskHandle = NULL;

#define STATUS_SHOW_TIME_MS   3000U     // 设备状态页保持3000毫秒

void voledTask(void *pvParameters)
{


    while(1)
    {
    	/* 完整多级菜单主循环，内部各页面自带 20ms 延时并让出 CPU */
    	Menu_Run();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
