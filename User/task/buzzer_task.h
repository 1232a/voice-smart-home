/*
 * buzzer_task.h
 *
 *  Created on: Oct 5, 2026
 *      Author: 君兮
 */

#ifndef TASK_BUZZER_TASK_H_
#define TASK_BUZZER_TASK_H_

#include <stdint.h>

/* 闹钟配置：hour=0~23，min=0~59，enable=1 启用。
   由 OLED 设置菜单写入，buzzer 任务到点驱动蜂鸣器。 */
typedef struct
{
    uint8_t hour;
    uint8_t min;
    uint8_t enable;
} AlarmTypeDef;

extern volatile AlarmTypeDef g_alarm;
extern volatile uint8_t g_alarm_ringing;   /* 1=当前 20ms 在响（间歇音的高电平） */
extern volatile uint8_t g_alarm_active;    /* 1=闹钟响铃周期进行中（含间歇静音） */
extern volatile uint8_t g_alarm_stop;      /* 1=按键请求停止当前响铃 */

void vBuzzerTask(void *pvParameters);





#endif /* TASK_BUZZER_TASK_H_ */
