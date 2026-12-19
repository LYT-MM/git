#ifndef __SMOKESENSOR_H
#define __SMOKESENSOR_H

void SmokeSensor_Init(void);		//初始化ADC1 + PA1模拟输入，并做上电校准
void SmokeSensor_Calibrate(void);	//洁净空气中标定R0（上电预热后调用一次）
uint16_t SmokeSensor_ReadADC(void);	//读原始ADC值 0~4095
uint16_t SmokeSensor_ReadVref(void);	//读内部1.2V基准对应的ADC值（自检用）
float SmokeSensor_GetPPM(void);		//返回烟雾浓度 ppm

#endif
