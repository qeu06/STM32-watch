#ifndef __PEDOMETER_H
#define __PEDOMETER_H

static float Acc_Filter(float acc);
void Pedometer_Init(void);
void Pedometer_Update(int16_t AX, int16_t AY, int16_t AZ);
void Pedometer_Tick(void);
uint32_t Pedometer_GetStep(void);
void Pedometer_Reset(void);

#endif
