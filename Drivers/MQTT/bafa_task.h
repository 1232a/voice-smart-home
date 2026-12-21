/*
 * bafa_task.h
 *
 *  Created on: Dec 18, 2026
 *      Author: 君兮
 */

#ifndef MQTT_BAFA_TASK_H_
#define MQTT_BAFA_TASK_H_

/* 巴法云 MQTT 任务：订阅灯/风扇/舵机主题，处理手机 App 下发的开关指令 */
void vBafaTask(void *pvParameters);

#endif /* MQTT_BAFA_TASK_H_ */
