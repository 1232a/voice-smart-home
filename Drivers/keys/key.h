/*
 * key.h
 *
 *  Created on: Sep 17, 2026
 *      Author: 君兮
 */

#ifndef KEY_H_
#define KEY_H_

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"

//单个按键结构体
typedef struct
{
    GPIO_TypeDef *GPIO_Port;    //端口号
    uint16_t GPIO_Pin;          //引脚号
    GPIO_PinState Perivous;     //上一次的状态
    GPIO_PinState Current;      //当前的状态
    void (*callback)(void);     //按键事件回调函数
}KeyObj_t;

void KeyInit(KeyObj_t *Handle);
void KeyScan(KeyObj_t *Handle);
int KeyGetNum(void);

#endif /* KEY_H_ */
