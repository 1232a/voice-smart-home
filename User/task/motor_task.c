/*
 * motor_task.c
 *
 *  Created on: Sep 26, 2026
 *      Author: 君兮
 */

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "motor_task.h"


extern TIM_HandleTypeDef htim2;
volatile uint8_t motor_state = 0;
SemaphoreHandle_t motor_sem;

/* 风扇速度 0~100（占空比）。TIM2 ARR=99，CCR = speed*99/100，默认 90 ≈ 原来的 89 */
static uint8_t motor_speed = 90U;

static void PWM_SetCompare3(uint32_t Copmpare3);


void Motor_Init(void)
{
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);
	motor_sem = xSemaphoreCreateBinary();
	if(motor_sem == NULL)
	{
		// 内存不足，创建失败，错误处理
		Error_Handler();
	}
}


void Motor_ON(void)
{
	// AIN1(PA4)=0  AIN2(PA5)=1  → 正转
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
	PWM_SetCompare3((uint32_t)motor_speed * 99U / 100U);
	motor_state = 1;
}

void Motor_OFF(void)
{
	PWM_SetCompare3(0);
	// AIN1=0，AIN2=0 →停止滑行
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
	motor_state = 0;
}


void vmotorTask(void *pvParameters)
{
	for(;;)
		{
			xSemaphoreTake(motor_sem,portMAX_DELAY);
			if(motor_state == 0)                                  //如果是关闭状态则打开
				{
					Motor_ON();
				}
				else                                               //如果是打开状态则关闭
				{
					Motor_OFF();
				}
		}
}

/**
  * 函    数：PWM设置CCR
  * 参    数：Compare 要写入的CCR的值，范围：0~100
  * 返 回 值：无
  * 注意事项：CCR和ARR共同决定占空比，此函数仅设置CCR的值，并不直接是占空比
  *           占空比Duty = CCR / (ARR + 1)
  */
static void PWM_SetCompare3(uint32_t Copmpare3)
{
	__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_3,Copmpare3);
}

void Motor_Send(void)
{
	xSemaphoreGive(motor_sem);
}

/* 手机 App 下发 on/off 时使用：直接设置目标状态 */
void Motor_Set(uint8_t on)
{
	if (on)
		Motor_ON();
	else
		Motor_OFF();
}

uint8_t Motor_GetSpeed(void)
{
	return motor_speed;
}

void Motor_SetSpeed(uint8_t speed)
{
	if (speed > 100U) { speed = 100U; }
	motor_speed = speed;
	/* 风扇正在转时立即生效，不必等下次开关 */
	if (motor_state != 0U)
	{
		PWM_SetCompare3((uint32_t)motor_speed * 99U / 100U);
	}
}
