#ifndef __MHZ19C_H
#define __MHZ19C_H

#include <stdint.h>

void MHZ19C_Init(void);	//初始化USART2
uint8_t MHZ19C_ReadCO2(uint16_t *ppm);	//读CO2浓度，成功1失败0

#endif
