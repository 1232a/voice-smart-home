/*
 * key.c
 *
 *  Created on: Sep 17, 2026
 *      Author: 君兮
 */
#include "key.h"
#include "FreeRTOS.h"
#include "main.h"

//
//@作用：按键初始化
//@参数：按键句柄指针
//返回值：无
//
void KeyInit(KeyObj_t *Handle)
{
	Handle->Perivous = GPIO_PIN_SET;
	Handle->Current = GPIO_PIN_SET;
}

//
//@作用：按键扫描
//@参数：按键句柄指针
//返回值：无
//
void KeyScan(KeyObj_t *Handle)
{
	Handle->Current = HAL_GPIO_ReadPin(Handle->GPIO_Port, Handle->GPIO_Pin);
	if(Handle->Current == GPIO_PIN_SET && Handle->Perivous == GPIO_PIN_RESET)
	{
		Handle->callback();
	}
	Handle->Perivous = Handle->Current;
}

int KeyGetNum(void)
{
	if(HAL_GPIO_ReadPin(KEY1_GPIO_Port, KEY1_Pin) == GPIO_PIN_RESET)
	{
		return 1;
	}
	else if(HAL_GPIO_ReadPin(KEY2_GPIO_Port, KEY2_Pin) == GPIO_PIN_RESET)
	{
		return 2;
	}
	else if(HAL_GPIO_ReadPin(KEY3_GPIO_Port, KEY3_Pin) == GPIO_PIN_RESET)
	{
		return 3;
	}
	return 0;   /* 无按键按下 */
}

