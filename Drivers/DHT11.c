/*
 * DHT11.c
 *
 *  Created on: Oct 3, 2026
 *      Author: 君兮
 */
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "dht11.h"
#include "delay_us.h"

uint8_t temperature = 0;      //温度
uint8_t humidity = 0;         //湿度

static void DHT11_Set_Mode_OUT(void);
static void DHT11_Set_Mode_IN(void);

/******************************************************************
 * 函 数 名 称：DHT11_GPIO_Mode_OUT
 * 函 数 说 明：配置DHT11的数据引脚为输出模式
 * 函 数 形 参：无
 * 函 数 返 回：无
******************************************************************/
static void DHT11_Set_Mode_OUT(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStructure.Pin = DHT11_Pin;
	GPIO_InitStructure.Pull = GPIO_PULLUP;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(DHT11_GPIO_Port,&GPIO_InitStructure);
}
/******************************************************************
 * 函 数 名 称：DHT11_GPIO_Mode_OUT
 * 函 数 说 明：配置DHT11的数据引脚为输入模式
 * 函 数 形 参：无
 * 函 数 返 回：无
******************************************************************/
static void DHT11_Set_Mode_IN(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.Mode = GPIO_MODE_INPUT;
	GPIO_InitStructure.Pin = DHT11_Pin;
	GPIO_InitStructure.Pull = GPIO_PULLUP;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(DHT11_GPIO_Port,&GPIO_InitStructure);
}
/******************************************************************
 * 函 数 名 称：DHT11_Read_Data
 * 函 数 说 明：根据时序读取温湿度数据
 * 函 数 形 参：无
 * 函 数 返 回：0=数据校验失败  其他=温湿度未处理的数据
 * 作       者：LC
 * 备       注：无
******************************************************************/
unsigned int DHT11_Read_Data(void)
{
    int i;
    long long val=0;
    int timeout=0;
    unsigned char verify_num = 0;

    DATA_GPIO_OUT(0);
    HAL_Delay(19);      //起始19ms，放在临界区外面
    DATA_GPIO_OUT(1);

    taskENTER_CRITICAL();   //关闭任务抢占，保护微秒时序
    delay_us(30);           //30微秒
    DHT11_Set_Mode_IN();

    timeout = 5000;
    while( (! DATA_GPIO_IN ) && ( timeout >0 ) )timeout--;

    timeout = 5000;
    while( DATA_GPIO_IN && ( timeout >0 ) )timeout-- ;

    #define CHECK_TIME 28U
    for(i=0;i<40;i++)
    {
        timeout = 5000;
        while( ( !DATA_GPIO_IN ) && (timeout > 0) ) timeout--;
        delay_us(CHECK_TIME);   //28微秒采样
        if ( DATA_GPIO_IN )
        {
            val=(val<<1)+1;
        }
        else
        {
            val<<=1;
        }
        timeout = 5000;
        while( DATA_GPIO_IN && (timeout > 0) ) timeout-- ;
    }

    DHT11_Set_Mode_OUT();
    DATA_GPIO_OUT(1);
    taskEXIT_CRITICAL();    //恢复任务调度

    //校验
    verify_num = (val>>32) + (val>>24) + (val>>16) + (val>>8);
    verify_num = verify_num - (val&0xff);
    if( verify_num  )
    {
        return 0; //校验失败返回0
    }
    else
    {
        //DHT11：高字节=整数，低字节小数固定为0，直接取整数
        humidity  = (val>>32) & 0xFFU;
        temperature = (val>>16) & 0xFFU;
        return val>>8;
    }
}



/******************************************************************
 * 函 数 名 称：Get_temperature
 * 函 数 说 明：获取温度数据
 * 函 数 形 参：无
 * 函 数 返 回：温度值
 * 备       注：使用前必须先调用 DHT11_ReadData 读取有数据
******************************************************************/
float Get_temperature(void)
{
    return temperature;
}

/******************************************************************
 * 函 数 名 称：Get_humidity
 * 函 数 说 明：获取湿度数据
 * 函 数 形 参：无
 * 函 数 返 回：湿度
 * 备       注：使用前必须先调用 DHT11_ReadData 读取有数据
******************************************************************/
float Get_humidity(void)
{
    return humidity;
}
