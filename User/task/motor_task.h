/*
 * motor_task.h
 *
 *  Created on: Sep 26, 2026
 *      Author: 君兮
 */

#ifndef TASK_MOTOR_TASK_H_
#define TASK_MOTOR_TASK_H_



void Motor_Init(void);
void vmotorTask(void *pvParameters);
void Motor_Send(void);
void Motor_ON(void);
void Motor_OFF(void);
void Motor_Set(uint8_t on);  /* 设置为指定状态：1=开 0=关（手机 App 用） */

/* 速度（菜单"外设"页用）：0~100 对应 PWM 占空比 */
uint8_t Motor_GetSpeed(void);
void Motor_SetSpeed(uint8_t speed);



#endif /* TASK_MOTOR_TASK_H_ */
