#ifndef __KEY_H
#define __KEY_H
uint8_t Key_GetNum(void);	//读按键：0=没按，1=PB1，2=PB11（会阻塞直到松手）
void Key_Init(void);		//初始化PB1、PB11为上拉输入


#endif
