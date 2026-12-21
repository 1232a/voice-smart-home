/*
 * led_task.h
 *
 *  Created on: Sep 19, 2026
 *      Author: 君兮
 */

#ifndef TASK_LED_TASK_H_
#define TASK_LED_TASK_H_

#include "FreeRTOS.h"
#include "semphr.h"


void vledTask(void *Parameters);
void LED_Light(void);
void Led_Init(void);
void Led_OFF(void);
void Led_ON(void);
void LED_Set(uint8_t on);   /* 设置为指定状态：1=开 0=关（手机 App 用） */

/* 亮度设置（菜单"外设"页用）：0~100，10 级软件 PWM */
uint8_t LED_GetBrightness(void);
void LED_SetBrightness(uint8_t brightness);
void LED_PwmTick(void);     /* TIM4 1ms 中断中调用，勿在其他地方调用 */




#endif /* TASK_LED_TASK_H_ */
