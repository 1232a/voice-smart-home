#include "su_task.h"
#include "string.h"

// ✅ 改成 uint8_t，单字节数组
uint8_t led_on[]    = {0x98,0xA0,0x0B,0xFE};
uint8_t led_off[]   = {0x98,0xA1,0x0B,0xFE};
uint8_t servo_on[]  = {0x98,0xA2,0x0B,0xFE};
uint8_t servo_off[] = {0x98,0xA3,0x0B,0xFE};
uint8_t motor_on[]  = {0x98,0xA4,0x0B,0xFE};
uint8_t motor_off[] = {0x98,0xA5,0x0B,0xFE};

QueueHandle_t su_que = NULL;

void SU_Init(void)
{
    // ✅ 队列存储单个 uint8_t 字节
    su_que = xQueueCreate(10, sizeof(uint8_t));
}

void vsuTask(void *pvParameters)
{
    uint8_t cmd_buf[4];  // 缓存收到的4字节指令
    uint8_t idx = 0;
    uint8_t data;
    for(;;)
    {
        // 从队列读取1个字节
        if(xQueueReceive(su_que, &data, portMAX_DELAY) == pdTRUE)
        {
            if(idx == 0)
            {
                // 等待帧头0x98，只有收到帧头才开始存数据
                if(data == 0x98)
                {
                    cmd_buf[idx++] = data;
                }
                // 不是帧头直接丢弃，idx保持0，继续等待
            }
            else
            {
                // 帧头已找到，继续存入后续字节
                cmd_buf[idx++] = data;

                // 收满4字节，校验指令
                if(idx >= 4)
                {
                    idx = 0; // 重置索引，准备下一帧

                    // 逐字节对比数组
                    if(memcmp(cmd_buf, led_on, 4) == 0)
                    {
                        Led_ON();
                    }
                    else if(memcmp(cmd_buf, led_off, 4) == 0)
                    {
                        Led_OFF();
                    }
                    else if(memcmp(cmd_buf, servo_on, 4) == 0)
                    {
                        Servo_ON();
                    }
                    else if(memcmp(cmd_buf, servo_off, 4) == 0)
                    {
                        Servo_OFF();
                    }
                    else if(memcmp(cmd_buf, motor_on, 4) == 0)
                    {
                        Motor_ON();
                    }
                    else if(memcmp(cmd_buf, motor_off, 4) == 0)
                    {
                        Motor_OFF();
                    }
                }
            }
        }
    }
}

