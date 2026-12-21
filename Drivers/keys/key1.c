/*
 * key1.c
 *
 *  Created on: Sep 17, 2026
 *      Author: 君兮
 */
#include "FreeRTOS.h"
#include "key.h"
#include "key1.h"
#include "main.h"
#include "semphr.h"
#include "led_task.h"

KeyObj_t hkey1;
static void Key1ClickedCallback(void);
void Key1_Init(void)
{
	hkey1.GPIO_Port = KEY1_GPIO_Port;
	hkey1.GPIO_Pin = KEY1_Pin;
	hkey1.callback = Key1ClickedCallback;
	KeyInit(&hkey1);

}
void Key1_Scan(void)
{
	KeyScan(&hkey1);
}

static void Key1ClickedCallback(void)
{
	/* 菜单模式下键值由 KeyGetNum() 轮询获取，回调不再直接控制外设 */
}
