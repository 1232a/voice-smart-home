/*
 * key1.c
 *
 *  Created on: Sep 17, 2026
 *      Author: 君兮
 */
#include "FreeRTOS.h"
#include "key.h"
#include "key3.h"
#include "main.h"
#include "motor_task.h"

KeyObj_t hkey3;
static void Key3ClickedCallback(void);
void Key3_Init(void)
{
	hkey3.GPIO_Port = KEY3_GPIO_Port;
	hkey3.GPIO_Pin = KEY3_Pin;
	hkey3.callback = Key3ClickedCallback;
	KeyInit(&hkey3);

}
void Key3_Scan(void)
{
	KeyScan(&hkey3);
}

static void Key3ClickedCallback(void)
{
	/* 菜单模式下键值由 KeyGetNum() 轮询获取，回调不再直接控制外设 */
}
