#ifndef __DHT11_H
#define __DHT11_H

#include <stdint.h>

void DHT11_Init(void);	//初始化PA5
uint8_t DHT11_Read(uint8_t *Humi, uint8_t *Temp);	//读温湿度，成功1失败0

#endif
