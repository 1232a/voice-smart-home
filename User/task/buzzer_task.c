/*
 * buzzer_task.c
 *
 *  Created on: Oct 5, 2026
 *      Author: 君兮
 */

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "main.h"
#include "buzzer_task.h"
#include "MyRTC.h"

SemaphoreHandle_t xBUzzersemphr;

/* 默认 07:00、关闭；由 OLED「设置->闹钟」页修改 */
volatile AlarmTypeDef g_alarm = { 7U, 0U, 0U };
volatile uint8_t g_alarm_ringing = 0U;
volatile uint8_t g_alarm_active = 0U;
volatile uint8_t g_alarm_stop = 0U;

void vBuzzerTask(void *pvParameters)
{
    uint8_t last_hour = 0xFFU;
    uint8_t last_min  = 0xFFU;
    uint8_t phase     = 0U;        /* 响铃相位 0~24，每格 20ms */
    uint16_t ring_ticks = 0U;      /* 剩余响铃时间：500*20ms=10s */
    uint8_t rtc_tick   = 0U;       /* 每 25 次(500ms)读一次 RTC */
    uint8_t hour = 0U, min = 0U;

    while(1)
    {
        /* 每 500ms 检查一次是否到点，避免高频访问 RTC */
        if (rtc_tick >= 24U)
        {
            MyRTC_DateTimeTypeDef t;
            rtc_tick = 0U;
            MyRTC_ReadDateTime(&t);
            hour = t.hour;
            min  = t.min;

            /* 进入闹钟所在分钟触发一次；last 记录防止整分钟反复响 */
            if (g_alarm.enable != 0U &&
                hour == g_alarm.hour && min == g_alarm.min &&
                (last_hour != hour || last_min != min) &&
                g_alarm_stop == 0U)          /* 刚被按键停掉则本分钟不再重响 */
            {
                ring_ticks = 500U;
                phase = 0U;
            }
            last_hour = hour;
            last_min  = min;
        }
        rtc_tick++;

        /* 任意键停止：清掉剩余时间，本分钟不再重响 */
        if (g_alarm_stop != 0U)
        {
            g_alarm_stop = 0U;
            ring_ticks = 0U;
            g_alarm_active = 0U;
        }

        /* 间歇提示音：300ms 响 + 200ms 停 */
        if (ring_ticks > 0U)
        {
            g_alarm_active = 1U;
            ring_ticks--;
            phase++;
            if (phase >= 25U) { phase = 0U; }
            g_alarm_ringing = (phase < 15U) ? 1U : 0U;
        }
        else
        {
            g_alarm_active = 0U;
            g_alarm_ringing = 0U;
        }

        /* 蜂鸣器只由闹钟驱动 */
        if (g_alarm_ringing != 0U)
        {
            HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
        }
        else
        {
            HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_SET);
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
