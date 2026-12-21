/*
 * oled_task.h
 *
 *  Created on: Sep 20, 2026
 *      Author: 君兮
 */

#ifndef TASK_OLED_TASK_H_
#define TASK_OLED_TASK_H_

#include "oled.h"

typedef enum
{
    OLED_SHOW_STATUS,   //设备状态页
    OLED_SHOW_DATA      //传感器数据页（你要写的DHT11温度湿度显示函数）
}OLED_Page_t;

extern TaskHandle_t oledTaskHandle;
void voledTask(void *pvParameters);


#endif /* TASK_OLED_TASK_H_ */
