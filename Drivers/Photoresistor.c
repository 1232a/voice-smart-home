/*
 * Photoresistor.c
 *
 *  Created on: Oct 5, 2026
 *      Author: 君兮
 */


#include "main.h"
#include "Photoresistor.h"

extern ADC_HandleTypeDef hadc1;

uint16_t Get_ADC_Value(void)
{
    // 启动ADC单次转换
    HAL_ADC_Start(&hadc1);
    // 有限超时，不要HAL_MAX_DELAY！防止卡死任务
    if(HAL_ADC_PollForConversion(&hadc1, 20) != HAL_OK)
    {
        HAL_ADC_Stop(&hadc1);
        return 0; //超时返回0，避免死等
    }
    uint16_t adc_val = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);
    return adc_val;
}


uint32_t Get_illume_Percentage_value(void)
{
    //ADC精度都是12位
    //2的12次方 = 4096
    //因为单片机是从0开始算，所以要4096-1=4095
    int adc_max = 4095;
    int adc_new = 0;
    int Percentage_value = 0;

    adc_new = Get_ADC_Value();
    //百分比 = （ 当前值 / 最大值 ）* 100
    Percentage_value = ( 1 - ( (float)adc_new / adc_max ) ) * 100;

    return Percentage_value;
}
