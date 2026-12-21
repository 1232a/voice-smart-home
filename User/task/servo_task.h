/*
 * servo_task.h
 *
 *  Created on: Sep 19, 2026
 *      Author: 君兮
 */

#ifndef TASK_SERVO_TASK_H_
#define TASK_SERVO_TASK_H_


void Servo_Init(void);
void vservoTask(void *pvParameters);
void Servo_Send(void);
void Servo_Set(uint8_t on); /* 设置为指定状态：1=打开 0=关闭（手机 App 用） */
void Servo_ON(void);
void Servo_OFF(void);

/* 速度档（菜单"外设"页用）：1~10 档，越大转动越快 */
uint8_t Servo_GetSpeed(void);
void Servo_SetSpeed(uint8_t speed);




#endif /* TASK_SERVO_TASK_H_ */
