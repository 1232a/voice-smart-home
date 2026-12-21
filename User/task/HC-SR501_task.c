/*
 * HC-SR501_task.c
 *
 *  Created on: Oct 5, 2026
 *      Author: 君兮
 */

#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "buzzer_task.h"
#include "HC-SR501_task.h"

/* 人体感应模块已从启动流程移除；此处保留自身定义，避免万一被编译时链接失败 */
uint8_t g_buzzer_enable = 0;

static GPIO_PinState Get_HRSR501_Value(void);

void vhrTask(void *pvParameters)
{
    uint8_t human_flag = 0;
    while(1)
    {
        if( Get_HRSR501_Value() == GPIO_PIN_SET )
        {
            if(human_flag == 0)
            {
                g_buzzer_enable = 1;
                human_flag = 1;
                // 响200ms之后自动关掉
                vTaskDelay(pdMS_TO_TICKS(200));
                g_buzzer_enable = 0;
            }
        }
        else
        {
            human_flag = 0;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}


static GPIO_PinState Get_HRSR501_Value(void)
{
    return HAL_GPIO_ReadPin(HC_SR501_GPIO_Port, HC_SR501_Pin);
}
