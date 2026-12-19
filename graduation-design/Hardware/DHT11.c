#include "stm32f10x.h"	//stm32标准外设库
#include "Delay.h"		//延时函数

#define DHT_PORT	GPIOA	//DHT11接GPIOA
#define DHT_PIN		GPIO_Pin_5	//接PA5

static void DHT11_ModeOut(void)	//切换成推挽输出
{
	GPIO_InitTypeDef GPIO_InitStructure;	//GPIO结构体
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;	//推挽输出
	GPIO_InitStructure.GPIO_Pin = DHT_PIN;	//PA5
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	//速度50M
	GPIO_Init(DHT_PORT, &GPIO_InitStructure);	//初始化
}

static void DHT11_ModeIn(void)	//切换成上拉输入
{
	GPIO_InitTypeDef GPIO_InitStructure;	//GPIO结构体
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;	//上拉输入
	GPIO_InitStructure.GPIO_Pin = DHT_PIN;	//PA5
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	//速度50M
	GPIO_Init(DHT_PORT, &GPIO_InitStructure);	//初始化
}

void DHT11_Init(void)	//初始化DHT11
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);	//开GPIOA时钟
	DHT11_ModeOut();	//先设成输出
	GPIO_SetBits(DHT_PORT, DHT_PIN);	//总线拉高，空闲状态
}

static uint8_t DHT11_WaitLevel(uint8_t Level, uint16_t Timeout)	//等电平变化
{
	while (GPIO_ReadInputDataBit(DHT_PORT, DHT_PIN) == Level)	//还是这个电平就继续等
	{
		if (Timeout-- == 0) return 0;	//超时返回0
		Delay_us(1);	//每1us检查一次
	}
	return 1;	//电平变了返回1
}

static uint8_t DHT11_ReadByte(void)	//读一个字节
{
	uint8_t i, Byte = 0;	//循环变量和结果

	for (i = 0; i < 8; i++)	//读8位
	{
		DHT11_WaitLevel(0, 100);	//等50us低电平结束
		Delay_us(40);	//往后看40us
		if (GPIO_ReadInputDataBit(DHT_PORT, DHT_PIN) == 1)	//40us后还是高就是1
		{
			Byte |= (0x80 >> i);	//对应位置1，高位在前
			DHT11_WaitLevel(1, 100);	//等高电平结束
		}
	}
	return Byte;	//返回这个字节
}

uint8_t DHT11_Read(uint8_t *Humi, uint8_t *Temp)	//读温湿度
{
	uint8_t Buf[5];	//5个字节：湿度整数、湿度小数、温度整数、温度小数、校验
	uint8_t i;	//循环变量

	DHT11_ModeOut();	//切输出
	GPIO_ResetBits(DHT_PORT, DHT_PIN);	//拉低总线
	Delay_ms(20);	//保持20ms起始信号

	GPIO_SetBits(DHT_PORT, DHT_PIN);	//释放总线拉高
	DHT11_ModeIn();	//切输入

	if (!DHT11_WaitLevel(0, 100)) return 0;	//等传感器拉低
	if (!DHT11_WaitLevel(1, 100)) return 0;	//等80us低结束

	for (i = 0; i < 5; i++)	//读5个字节
	{
		Buf[i] = DHT11_ReadByte();	//一次读一个字节
	}

	if ((uint8_t)(Buf[0] + Buf[1] + Buf[2] + Buf[3]) != Buf[4])	//校验
		return 0;	//校验错就失败

	*Humi = Buf[0];	//湿度整数
	*Temp = Buf[2];	//温度整数
	return 1;	//成功
}
