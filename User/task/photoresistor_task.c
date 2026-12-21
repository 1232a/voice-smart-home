/*
 * photoresistor_task.c
 *
 *  Created on: Oct 5, 2026
 *      Author: 君兮
 */


#include "FreeRTOS.h"
#include "task.h"
#include "photoresistor_task.h"
#include "photoresistor.h"

uint32_t dr;

void vphotorTask(void *pvParameters)
{
	for(;;)
	{
		 dr = Get_illume_Percentage_value();
		 vTaskDelay(pdMS_TO_TICKS(200));
	}
}

