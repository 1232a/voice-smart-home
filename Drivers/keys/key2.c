/*
 * key1.c
 *
 *  Created on: Sep 17, 2026
 *      Author: 君兮
 */
#include "FreeRTOS.h"
#include "key.h"
#include "key2.h"
#include "main.h"
#include "semphr.h"
#include "servo_task.h"

KeyObj_t hkey2;
static void Key2ClickedCallback(void);
void Key2_Init(void)
{
	hkey2.GPIO_Port = KEY2_GPIO_Port;
	hkey2.GPIO_Pin = KEY2_Pin;
	hkey2.callback = Key2ClickedCallback;
	KeyInit(&hkey2);

}
void Key2_Scan(void)
{
	KeyScan(&hkey2);
}

static void Key2ClickedCallback(void)
{
	/* 菜单模式下键值由 KeyGetNum() 轮询获取，回调不再直接控制外设 */
}
