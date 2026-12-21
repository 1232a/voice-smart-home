/*
 * DHT11.h
 *
 *  Created on: Oct 3, 2026
 *      Author: 君兮
 */

#ifndef DHT11_H_
#define DHT11_H_

#include "main.h"


extern uint8_t temperature;
extern uint8_t humidity;
//设置DHT11输出高或低电平
#define DATA_GPIO_OUT(x) HAL_GPIO_WritePin(DHT11_GPIO_Port, DHT11_Pin, x? GPIO_PIN_SET : GPIO_PIN_RESET)
//获取DHT11数据引脚高低电平状态
#define DATA_GPIO_IN HAL_GPIO_ReadPin(DHT11_GPIO_Port, DHT11_Pin)

unsigned int DHT11_Read_Data(void);
float Get_temperature(void);
float Get_humidity(void);



#endif /* DHT11_H_ */
