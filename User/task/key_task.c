/*
 * key_task.c
 *
 *  Created on: Sep 17, 2026
 *      Author: 君兮
 */
#include "FreeRTOS.h"
#include "task.h"
#include "key_task.h"
#include "key1.h"
#include "key2.h"
#include "key3.h"

void vkeyTask(void *Parameters)
{
	Key1_Init();
	Key2_Init();
	Key3_Init();
	for(;;)
	{
		Key1_Scan();
		Key2_Scan();
		Key3_Scan();
		vTaskDelay(pdMS_TO_TICKS(10));
	}
}
