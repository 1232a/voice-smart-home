/*
 * su_task.h
 *
 *  Created on: Sep 30, 2026
 *      Author: 君兮
 */

#ifndef TASK_SU_TASK_H_
#define TASK_SU_TASK_H_

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "led_task.h"
#include "servo_task.h"
#include "motor_task.h"



extern QueueHandle_t su_que;
void SU_Init(void);
void vsuTask(void *pvParameters);






#endif /* TASK_SU_TASK_H_ */
