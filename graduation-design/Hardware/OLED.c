#include "stm32f10x.h"	//stm32标准外设库
#include "OLED_Font.h"	//字模数据表

#define OLED_W_SCL(x)		GPIO_WriteBit(GPIOB, GPIO_Pin_8, (BitAction)(x))	//写SCL线，PB8
#define OLED_W_SDA(x)		GPIO_WriteBit(GPIOB, GPIO_Pin_9, (BitAction)(x))	//写SDA线，PB9

void OLED_I2C_Init(void)	//初始化I2C引脚
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);	//开GPIOB时钟

	GPIO_InitTypeDef GPIO_InitStructure;	//GPIO结构体
 	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;	//开漏输出，I2C必须用开漏
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	//速度50M
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;	//PB8
 	GPIO_Init(GPIOB, &GPIO_InitStructure);	//初始化SCL
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;	//PB9
 	GPIO_Init(GPIOB, &GPIO_InitStructure);	//初始化SDA

	OLED_W_SCL(1);	//SCL默认高
	OLED_W_SDA(1);	//SDA默认高
}

void OLED_I2C_Start(void)	//I2C起始条件
{
	OLED_W_SDA(1);	//SDA先拉高
	OLED_W_SCL(1);	//SCL拉高
	OLED_W_SDA(0);	//SCL高时SDA拉低，这是起始
	OLED_W_SCL(0);	//SCL拉低，准备发数据
}

void OLED_I2C_Stop(void)	//I2C停止条件
{
	OLED_W_SDA(0);	//SDA先拉低
	OLED_W_SCL(1);	//SCL拉高
	OLED_W_SDA(1);	//SCL高时SDA拉高，这是停止
}

void OLED_I2C_SendByte(uint8_t Byte)	//I2C发一个字节
{
	uint8_t i;	//循环变量
	for (i = 0; i < 8; i++)	//发8位
	{
		OLED_W_SDA(!!(Byte & (0x80 >> i)));	//从最高位开始一位一位放上SDA
		OLED_W_SCL(1);	//SCL拉高，从机采样
		OLED_W_SCL(0);	//SCL拉低
	}
	OLED_W_SCL(1);	//额外一个时钟，不处理应答
	OLED_W_SCL(0);	//SCL拉低
}

void OLED_WriteCommand(uint8_t Command)	//写命令
{
	OLED_I2C_Start();	//起始
	OLED_I2C_SendByte(0x78);	//从机地址
	OLED_I2C_SendByte(0x00);	//0x00表示后面是命令
	OLED_I2C_SendByte(Command);	//命令内容
	OLED_I2C_Stop();	//停止
}

void OLED_WriteData(uint8_t Data)	//写数据
{
	OLED_I2C_Start();	//起始
	OLED_I2C_SendByte(0x78);	//从机地址
	OLED_I2C_SendByte(0x40);	//0x40表示后面是数据
	OLED_I2C_SendByte(Data);	//数据内容
	OLED_I2C_Stop();	//停止
}

void OLED_SetCursor(uint8_t Y, uint8_t X)	//设置光标位置
{
	OLED_WriteCommand(0xB0 | Y);	//设置页地址Y
	OLED_WriteCommand(0x10 | ((X & 0xF0) >> 4));	//设置X高4位
	OLED_WriteCommand(0x00 | (X & 0x0F));	//设置X低4位
}

void OLED_Clear(void)	//清屏
{
	uint8_t i, j;	//循环变量
	for (j = 0; j < 8; j++)	//8页
	{
		OLED_SetCursor(j, 0);	//光标移到每页开头
		for(i = 0; i < 128; i++)	//每页128列
		{
			OLED_WriteData(0x00);	//写0，屏幕变黑
		}
	}
}

void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char)	//显示一个字符
{
	uint8_t i;	//循环变量
	OLED_SetCursor((Line - 1) * 2, (Column - 1) * 8);	//定位到字符上半部分
	for (i = 0; i < 8; i++)	//上半部分8列
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i]);	//查字模写上去
	}
	OLED_SetCursor((Line - 1) * 2 + 1, (Column - 1) * 8);	//定位到下半部分
	for (i = 0; i < 8; i++)	//下半部分8列
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i + 8]);	//查字模写上去
	}
}

void OLED_ShowString(uint8_t Line, uint8_t Column, char *String)	//显示字符串
{
	uint8_t i;	//循环变量
	for (i = 0; String[i] != '\0'; i++)	//一个一个字符显示
	{
		OLED_ShowChar(Line, Column + i, String[i]);	//显示第i个字符
	}
}

uint32_t OLED_Pow(uint32_t X, uint32_t Y)	//算X的Y次方
{
	uint32_t Result = 1;	//结果从1开始
	while (Y--)	//乘Y次
	{
		Result *= X;	//乘一次X
	}
	return Result;	//返回结果
}

void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)	//显示无符号数字
{
	uint8_t i;	//循环变量
	for (i = 0; i < Length; i++)	//显示Length位
	{
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(10, Length - i - 1) % 10 + '0');	//取出一位转成字符
	}
}

void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length)	//显示带符号数字
{
	uint8_t i;	//循环变量
	uint32_t Number1;	//数字的绝对值
	if (Number >= 0)	//正数
	{
		OLED_ShowChar(Line, Column, '+');	//显示加号
		Number1 = Number;	//直接取
	}
	else	//负数
	{
		OLED_ShowChar(Line, Column, '-');	//显示减号
		Number1 = -Number;	//取绝对值
	}
	for (i = 0; i < Length; i++)	//显示数字部分
	{
		OLED_ShowChar(Line, Column + i + 1, Number1 / OLED_Pow(10, Length - i - 1) % 10 + '0');	//取出一位
	}
}

void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)	//显示十六进制
{
	uint8_t i, SingleNumber;	//循环变量和当前位
	for (i = 0; i < Length; i++)	//显示Length位
	{
		SingleNumber = Number / OLED_Pow(16, Length - i - 1) % 16;	//取出一位
		if (SingleNumber < 10)	//0~9
		{
			OLED_ShowChar(Line, Column + i, SingleNumber + '0');	//显示数字
		}
		else	//10~15
		{
			OLED_ShowChar(Line, Column + i, SingleNumber - 10 + 'A');	//显示A~F
		}
	}
}

void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)	//显示二进制
{
	uint8_t i;	//循环变量
	for (i = 0; i < Length; i++)	//显示Length位
	{
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(2, Length - i - 1) % 2 + '0');	//取出一位0或1
	}
}

void OLED_Init(void)	//OLED初始化
{
	uint32_t i, j;	//循环变量

	for (i = 0; i < 1000; i++)	//上电延时
	{
		for (j = 0; j < 1000; j++);	//空循环
	}

	OLED_I2C_Init();	//初始化I2C引脚

	OLED_WriteCommand(0xAE);	//关闭显示

	OLED_WriteCommand(0xD5);	//设置时钟分频
	OLED_WriteCommand(0x80);	//分频参数

	OLED_WriteCommand(0xA8);	//设置多路复用率
	OLED_WriteCommand(0x3F);	//1/64

	OLED_WriteCommand(0xD3);	//设置显示偏移
	OLED_WriteCommand(0x00);	//不偏移

	OLED_WriteCommand(0x40);	//设置显示开始行

	OLED_WriteCommand(0xA1);	//设置左右方向，0xA1正常

	OLED_WriteCommand(0xC8);	//设置上下方向，0xC8正常

	OLED_WriteCommand(0xDA);	//设置COM引脚配置
	OLED_WriteCommand(0x12);	//参数

	OLED_WriteCommand(0x81);	//设置对比度
	OLED_WriteCommand(0xCF);	//对比度值

	OLED_WriteCommand(0xD9);	//设置预充电周期
	OLED_WriteCommand(0xF1);	//参数

	OLED_WriteCommand(0xDB);	//设置VCOMH电压
	OLED_WriteCommand(0x30);	//参数

	OLED_WriteCommand(0xA4);	//按RAM内容显示

	OLED_WriteCommand(0xA6);	//正常显示，不用反色

	OLED_WriteCommand(0x8D);	//开电荷泵
	OLED_WriteCommand(0x14);	//参数

	OLED_WriteCommand(0xAF);	//开启显示

	OLED_Clear();	//清屏
}
