/*
 * dht11_task.c
 *
 *  Created on: Oct 3, 2026
 *      Author: 君兮
 */

#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"
#include "dht11.h"
#include "dht11_task.h"

void vdht11Task(void *pvParameters)
{
	unsigned int ret;

	for(;;)
	{
		ret = DHT11_Read_Data();
		/* DHT11_Read_Data() 内部在校验成功后会更新全局 temperature/humidity；
		 * 返回 0 表示本次读取校验失败，保留上一次的值。 */
		if (ret == 0)
		{
			printf("DHT11 读取失败(校验错误)，保持上次值: 温度=%u 湿度=%u\r\n",
			       (unsigned)temperature, (unsigned)humidity);
		}
		vTaskDelay(pdMS_TO_TICKS(1500));
	}
}


