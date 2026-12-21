/*
 * delay.c
 *
 *  Created on: Oct 3, 2026
 *      Author: 君兮
 */

#include "delay_us.h"
#include "main.h"

extern TIM_HandleTypeDef htim1;

void delay_us(uint32_t xus)
{
    __HAL_TIM_SET_COUNTER(&htim1,0);
    while(__HAL_TIM_GET_COUNTER(&htim1) < xus);
}
