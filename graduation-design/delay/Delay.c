#include "stm32f10x.h"	//stm32标准外设库

void Delay_us(uint32_t xus)	//微秒延时
{
	SysTick->LOAD = 72 * xus;	//重装值，72MHz下1us数72下
	SysTick->VAL = 0x00;	//清当前计数值
	SysTick->CTRL = 0x00000005;	//选HCLK时钟并启动
	while(!(SysTick->CTRL & 0x00010000));	//等数到0
	SysTick->CTRL = 0x00000004;	//关闭定时器
}

void Delay_ms(uint32_t xms)	//毫秒延时
{
	while(xms--)	//循环xms次
	{
		Delay_us(1000);	//每次1ms
	}
}

void Delay_s(uint32_t xs)	//秒延时
{
	while(xs--)	//循环xs次
	{
		Delay_ms(1000);	//每次1秒
	}
}
