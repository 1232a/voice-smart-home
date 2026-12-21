/*
 * led_task.c
 *
 *  Created on: Sep 19, 2026
 *      Author: 君兮
 */
#include "FreeRTOS.h"
#include "led_task.h"
#include "main.h"
#include "semphr.h"

SemaphoreHandle_t led_sem;
uint8_t led_state = 0;

/* 灯的亮度：0~100。LED 接在普通 GPIO 上没有硬件 PWM，
   由 TIM4 的 1ms 时基中断做 10 级软件 PWM（100Hz），见 LED_PwmTick() */
static uint8_t led_brightness = 100U;

void Led_Init(void)
{
	HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);
	led_sem = xSemaphoreCreateBinary();
}

void vledTask(void *Parameters)
{

	for(;;)
	{
		xSemaphoreTake(led_sem,portMAX_DELAY);
		if(led_state == 0)
		{
			 Led_ON();
		}
		else
		{
			Led_OFF();
		}
	}
}
 void Led_OFF(void)
{
	HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);
	led_state = 0;
}

void Led_ON(void)
{
	HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);
	led_state = 1;
}

void LED_Light(void)
{
	xSemaphoreGive(led_sem);
}

/* 手机 App 下发 on/off 时使用：直接设置目标状态 */
void LED_Set(uint8_t on)
{
	if (on)
		Led_ON();
	else
		Led_OFF();
}

uint8_t LED_GetBrightness(void)
{
	return led_brightness;
}

void LED_SetBrightness(uint8_t brightness)
{
	led_brightness = (brightness > 100U) ? 100U : brightness;
}

/* TIM4 更新中断(1ms)里调用：10 级软件 PWM，周期 10ms = 100Hz。
   低电平点亮（与 Led_ON 一致），led_state=0 时强制熄灭。
   只做一次 GPIO 写操作，不关中断、不调用任何 HAL 阻塞函数。 */
void LED_PwmTick(void)
{
	static uint8_t pwm_cnt = 0U;

	if (++pwm_cnt >= 10U)
	{
		pwm_cnt = 0U;
	}

	if (led_state == 0U)
	{
		HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);
		return;
	}

	HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin,
	                  (pwm_cnt < (uint8_t)(led_brightness / 10U))
	                      ? GPIO_PIN_RESET : GPIO_PIN_SET);
}
