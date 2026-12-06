#include "stm32f10x.h"
#include <math.h>
#include "timer.h"
#include "MPU6050.h"

#define FILTER_SIZE           3

/* ±16g 量程：满量程 2048 LSB/g，这里除以 2048 换算成 g */
#define ACC_LSB_PER_G         2048.0f

/* 判步阈值（单位 g）：
   高于 HIGH 才算一步；计完后必须降到 LOW 以下，才能计下一步（回滞防重复计数） */
#define STEP_THRESHOLD_HIGH   1.25f
#define STEP_THRESHOLD_LOW    1.10f
#define STEP_MIN_INTERVAL     300     /* 两步之间最小间隔 ms */

static float acc_buffer[FILTER_SIZE];
static uint8_t buffer_index = 0;

static uint32_t last_step_time = 0;
static uint32_t step_count = 0;
static uint8_t  step_active = 0;      /* 1 = 已计一步，等信号回落到 LOW 以下 */

static float Acc_Filter(float acc)
{
    float sum = 0;
    acc_buffer[buffer_index] = acc;
    buffer_index = (buffer_index + 1) % FILTER_SIZE;
    for (uint8_t i = 0; i < FILTER_SIZE; i++)
        sum += acc_buffer[i];
    return sum / FILTER_SIZE;
}

void Pedometer_Init(void)
{
    for (uint8_t i = 0; i < FILTER_SIZE; i++) acc_buffer[i] = 1.0f;
    buffer_index   = 0;
    step_count     = 0;
    last_step_time = 0;
    step_active    = 0;
}

void Pedometer_Update(int16_t AX, int16_t AY, int16_t AZ)
{
    float ax, ay, az, acc, filtered_acc;
    uint32_t now_ms, interval;

    ax = (float)AX / ACC_LSB_PER_G;
    ay = (float)AY / ACC_LSB_PER_G;
    az = (float)AZ / ACC_LSB_PER_G;

    acc = sqrtf(ax * ax + ay * ay + az * az);
    filtered_acc = Acc_Filter(acc);

    now_ms = mills();

    if (step_active)
    {
        /* 已计一步：等回落到低阈值以下，才允许计下一脚 */
        if (filtered_acc < STEP_THRESHOLD_LOW)
            step_active = 0;
    }
    else
    {
        if (filtered_acc > STEP_THRESHOLD_HIGH)
        {
            interval = now_ms - last_step_time;
            if (interval > STEP_MIN_INTERVAL)
            {
                step_count++;
                last_step_time = now_ms;
                step_active    = 1;
            }
        }
    }
}

void Pedometer_Tick(void)
{
    static uint32_t last_sample_time = 0;
    uint32_t now_ms;
    int16_t AccX, AccY, AccZ, GyroX, GyroY, GyroZ;

    now_ms = mills();
    if (now_ms - last_sample_time >= 20)
    {
        last_sample_time = now_ms;
        MPU6050_GetData(&AccX, &AccY, &AccZ, &GyroX, &GyroY, &GyroZ);
        Pedometer_Update(AccX, AccY, AccZ);
    }
}

uint32_t Pedometer_GetStep(void)
{
    return step_count;
}

void Pedometer_Reset(void)
{
    step_count  = 0;
    step_active = 0;
    last_step_time = mills();
}