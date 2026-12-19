#include "stm32f10x.h"	//stm32标准外设库
#include "Delay.h"		//延时函数

static volatile uint8_t RxBuf[9];	//接收缓冲区，一次9个字节
static volatile uint8_t RxCnt = 0;	//已收到几个字节

void MHZ19C_Init(void)	//初始化USART2
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);	//开USART2时钟，注意在APB1上
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);	//开GPIOA时钟

	GPIO_InitTypeDef GPIO_InitStructure;	//GPIO结构体
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	//PA2复用推挽输出，发数据
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;	//PA2接模块RX
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	//速度50M
	GPIO_Init(GPIOA, &GPIO_InitStructure);	//初始化PA2

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;	//PA3浮空输入，收数据
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;	//PA3接模块TX
	GPIO_Init(GPIOA, &GPIO_InitStructure);	//初始化PA3

	USART_InitTypeDef USART_InitStructure;	//串口结构体
	USART_InitStructure.USART_BaudRate = 9600;	//波特率9600
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;	//无硬件流控
	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;	//收发都要
	USART_InitStructure.USART_Parity = USART_Parity_No;	//无校验
	USART_InitStructure.USART_StopBits = USART_StopBits_1;	//1位停止位
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;	//8位数据
	USART_Init(USART2, &USART_InitStructure);	//初始化USART2

	USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);	//开接收中断

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);	//中断分组2
	NVIC_InitTypeDef NVIC_InitStructure;	//NVIC结构体
	NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;	//串口2中断
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;	//使能
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;	//抢占优先级2
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;	//子优先级1
	NVIC_Init(&NVIC_InitStructure);	//初始化NVIC

	USART_Cmd(USART2, ENABLE);	//开启串口2
}

void USART2_IRQHandler(void)	//串口2接收中断
{
	if (USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)	//收到一个字节
	{
		uint8_t c = (uint8_t)USART_ReceiveData(USART2);	//读走数据并清标志
		if (RxCnt < 9)	//还没存满9个
		{
			RxBuf[RxCnt++] = c;	//存进缓冲区
		}
	}
}

uint8_t MHZ19C_ReadCO2(uint16_t *ppm)	//读CO2浓度
{
	uint8_t Cmd[9] = {0xFF, 0x01, 0x86, 0x00, 0x00, 0x00, 0x00, 0x00, 0x79};	//读浓度命令
	uint8_t i, Sum = 0;	//循环变量、校验和
	uint16_t Timeout;	//超时计数

	RxCnt = 0;	//清接收计数

	for (i = 0; i < 9; i++)	//发9个字节
	{
		USART_SendData(USART2, Cmd[i]);	//发一个字节
		while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);	//等发完
	}

	for (Timeout = 0; Timeout < 100 && RxCnt < 9; Timeout++)	//最多等100ms
	{
		Delay_ms(1);	//等1ms再看一次
	}
	if (RxCnt < 9) return 0;	//没收到9个，失败

	if (RxBuf[0] != 0xFF || RxBuf[1] != 0x86) return 0;	//帧头不对，失败

	for (i = 1; i <= 7; i++)	//第2~8字节求和
	{
		Sum += RxBuf[i];	//累加
	}
	Sum = (uint8_t)(~Sum + 1);	//取反加一
	if (Sum != RxBuf[8]) return 0;	//校验不对，失败

	*ppm = ((uint16_t)RxBuf[2] << 8) | RxBuf[3];	//浓度高字节在前
	return 1;	//成功
}
