#include "stm32f10x.h"	//stm32标准外设库

#define BUZZER_PORT		GPIOB	//蜂鸣器接GPIOB
#define BUZZER_PIN		GPIO_Pin_12	//接PB12

void Buzzer_Init(void)	//初始化蜂鸣器
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);	//开GPIOB时钟

	GPIO_InitTypeDef GPIO_InitStructure;	//GPIO结构体
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;	//推挽输出
	GPIO_InitStructure.GPIO_Pin = BUZZER_PIN;	//PB12
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	//速度50M
	GPIO_Init(BUZZER_PORT, &GPIO_InitStructure);	//初始化PB12

}

void Buzzer_ON(void)	//蜂鸣器响
{
	GPIO_SetBits(BUZZER_PORT, BUZZER_PIN);//高电平触发
}

void Buzzer_OFF(void)	//蜂鸣器停
{
	GPIO_ResetBits(BUZZER_PORT, BUZZER_PIN);//低电平停止
}
