/*
 * servo_task.c
 *
 *  Created on: Sep 19, 2026
 *      Author: 君兮
 *
 *  舵机控制：按键 / 手机 App / 语音模块三条输入路径统一为
 *  “设置目标角度 + 给信号量”，由 vservoTask 单独做平滑逼近。
 *  这样避免各路径直接转动造成的状态不同步，且逼近过程不阻塞
 *  MQTT、串口等调用者任务。
 */
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "servo_task.h"

extern TIM_HandleTypeDef htim3;

SemaphoreHandle_t servo_sem;

#define SERVO_OPEN_ANGLE  180.f    /* 打开角度 */
#define SERVO_CLOSE_ANGLE 0.f      /* 关闭角度 */
#define STEP_DELAT_MS     20       /* 每一步延时 ms（tick=100Hz，即 2 tick） */
#define ANGLE_TOL         0.05f    /* 逼近容差 */

/* 速度档 1~10 映射为"每步角度"1~10 度：步延时固定 20ms，
   1 档约 3.6s 转完 180°，10 档约 0.36s。
   不用"改步延时"分档，是因为系统 tick=100Hz(10ms)，小于 10ms 的延时会被取整成 0。 */
static uint8_t servo_speed      = 5U;
static float   servo_angle_step = 5.0f;

static volatile float current_angle = 0.0f;   /* 舵机当前角度 */
static volatile float target_angle  = 0.0f;   /* 目标角度：0=关 180=开 */
uint16_t servo_state = 0;                     /* 对外状态：1=开 0=关（OLED/UI 读取） */

static void PWM_SetCompare2(uint32_t Cpmpare2);
static void Servo_SetAngle(float Angle);
static void Servo_SetTarget(uint8_t on);

void Servo_Init(void)
{
	HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
	servo_sem = xSemaphoreCreateBinary();
	configASSERT(servo_sem != NULL);

	/* 上电先写一个有效脉冲(0°)：否则 CCR=0 舵机收不到 50Hz 信号 */
	current_angle = SERVO_CLOSE_ANGLE;
	target_angle  = SERVO_CLOSE_ANGLE;
	servo_state   = 0;
	Servo_SetAngle(current_angle);
}

/**
  * 函    数：PWM设置CCR
  * 参    数：Compare 要写入的CCR的值
  */
static void PWM_SetCompare2(uint32_t Cpmpare2)
{
	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, Cpmpare2);
}

/**
  * 函    数：舵机设置角度
  * 参    数：Angle 要设置的舵机角度，范围：0~180
  */
static void Servo_SetAngle(float Angle)
{
	PWM_SetCompare2((uint32_t)(Angle / 180.0f * 2000.0f + 500.0f));
}

/**
  * 函    数：统一设置目标状态（非阻塞）
  * 说    明：只更新目标角度并通知舵机任务，调用者不会被渐变过程阻塞。
  */
static void Servo_SetTarget(uint8_t on)
{
	target_angle = on ? SERVO_OPEN_ANGLE : SERVO_CLOSE_ANGLE;
	servo_state  = on ? 1U : 0U;
	if (servo_sem != NULL)
	{
		xSemaphoreGive(servo_sem);
	}
}

/* 手机 App 下发 on/off：1=打开 0=关闭 */
void Servo_Set(uint8_t on)
{
	Servo_SetTarget(on);
}

/* 按键：按当前状态翻转 */
void Servo_Send(void)
{
	Servo_SetTarget(servo_state ? 0U : 1U);
}

/* 语音模块：打开（保留原有对外接口） */
void Servo_ON(void)
{
	Servo_SetTarget(1U);
}

/* 语音模块：关闭（保留原有对外接口） */
void Servo_OFF(void)
{
	Servo_SetTarget(0U);
}

uint8_t Servo_GetSpeed(void)
{
	return servo_speed;
}

void Servo_SetSpeed(uint8_t speed)
{
	if (speed < 1U)  { speed = 1U;  }
	if (speed > 10U) { speed = 10U; }
	servo_speed      = speed;
	servo_angle_step = (float)speed;                /* 1档=1°/步, 10档=10°/步 */
}

/**
  * 函    数：舵机任务
  * 说    明：收到通知后把当前角度平滑逼近到目标角度。
  *           逼近期间若目标被改写会自动跟随新目标，不会丢失命令。
  */
void vservoTask(void *pvParameters)
{
	(void)pvParameters;

	for (;;)
	{
		xSemaphoreTake(servo_sem, portMAX_DELAY);

		for (;;)
		{
			float diff = target_angle - current_angle;

			if (diff > ANGLE_TOL)
			{
				current_angle += servo_angle_step;
				if (current_angle > target_angle)
					current_angle = target_angle;
			}
			else if (diff < -ANGLE_TOL)
			{
				current_angle -= servo_angle_step;
				if (current_angle < target_angle)
					current_angle = target_angle;
			}
			else
			{
				break;
			}

			Servo_SetAngle(current_angle);
			vTaskDelay(pdMS_TO_TICKS(STEP_DELAT_MS));
		}

		/* 保证最终角度准确写入一次 */
		Servo_SetAngle(current_angle);
	}
}
