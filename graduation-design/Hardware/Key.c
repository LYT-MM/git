#include "stm32f10x.h"	//stm32标准外设库
#include "Delay.h"		//延时函数

void Key_Init()	//初始化按键
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB	,ENABLE);	//开GPIOB时钟

	GPIO_InitTypeDef GPIO_InitStructure;	//GPIO结构体
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;	//上拉输入，不按是1，按下是0
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 |GPIO_Pin_11;	//两个按键PB1和PB11
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	//速度50M
	GPIO_Init(GPIOB , &GPIO_InitStructure);	//初始化
}

uint8_t Key_GetNum(void)	//读按键值
{
	uint8_t KeyNum = 0;	//0表示没按
	if(GPIO_ReadInputDataBit(GPIOB , GPIO_Pin_1) == 0)	//PB1是0，可能按了
	{
		Delay_ms(20);	//延时20ms去抖
		while(GPIO_ReadInputDataBit(GPIOB , GPIO_Pin_1) == 0);	//等松手
		Delay_ms(20);	//松手再去抖
		KeyNum = 1;	//返回1
	}
	if(GPIO_ReadInputDataBit(GPIOB , GPIO_Pin_11) == 0)	//PB11是0，可能按了
	{
		Delay_ms(20);	//延时20ms去抖
		while(GPIO_ReadInputDataBit(GPIOB , GPIO_Pin_11) == 0);	//等松手
		Delay_ms(20);	//松手再去抖
		KeyNum = 2;	//返回2
	}

	return KeyNum;	//返回按键值
}
