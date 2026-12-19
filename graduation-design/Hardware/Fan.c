#include "stm32f10x.h"	//stm32标准外设库
#include "Fan.h"		//风扇头文件，里面有继电器有效电平配置

void Fan_Init(void)	//初始化风扇
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);	//开GPIOB时钟

	GPIO_InitTypeDef GPIO_InitStructure;	//GPIO结构体
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;	//推挽输出
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;	//PB13
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	//速度50M
	GPIO_Init(GPIOB, &GPIO_InitStructure);	//初始化PB13

	Fan_OFF();	//默认关闭
}

void Fan_ON(void)	//打开风扇
{
#if FAN_ACTIVE_HIGH	//继电器高电平吸合
	GPIO_SetBits(GPIOB, GPIO_Pin_13);	//输出高电平
#else	//继电器低电平吸合
	GPIO_ResetBits(GPIOB, GPIO_Pin_13);	//输出低电平
#endif
}

void Fan_OFF(void)	//关闭风扇
{
#if FAN_ACTIVE_HIGH	//继电器高电平吸合
	GPIO_ResetBits(GPIOB, GPIO_Pin_13);	//输出低电平断开
#else	//继电器低电平吸合
	GPIO_SetBits(GPIOB, GPIO_Pin_13);	//输出高电平断开
#endif
}
