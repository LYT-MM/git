#include "stm32f10x.h"	//stm32标准外设库
#include <math.h>		//powf指数函数要用的库
#include "Delay.h"		//延时函数

#define MQ2_VC			3.3f	//模块供电电压3.3V
#define MQ2_RL			10.0f	//模块上的负载电阻10kΩ
#define MQ2_CLEAN_RATIO	9.83f	//洁净空气里Rs/R0约等于9.83

#define ADC_SAMPLES		10		//adc采样次数10
#define SMOKE_ADC_CH	ADC_Channel_1	//MQ-2接PA1，对应ADC通道1

static float R0 = 10.0f;	//标定出来的基准电阻，先给个初始值10

void SmokeSensor_Init(void)	//初始化ADC
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_ADC1, ENABLE);	//开GPIOA和ADC1时钟
	RCC_ADCCLKConfig(RCC_PCLK2_Div6);	//ADC时钟6分频，72/6=12MHz

	GPIO_InitTypeDef GPIO_InitStructure;	//GPIO结构体
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;	//模拟输入
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;	//PA1
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	//速度50M
	GPIO_Init(GPIOA, &GPIO_InitStructure);	//初始化PA1

	ADC_InitTypeDef ADC_InitStructure;	//ADC结构体
	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;	//独立模式，只用ADC1
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;	//关闭扫描，只有1个通道
	ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;	//单次转换，启动一次转一次
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;	//软件触发，不用外部触发
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;	//数据右对齐，读出来0~4095
	ADC_InitStructure.ADC_NbrOfChannel = 1;	//规则组里1个通道
	ADC_Init(ADC1, &ADC_InitStructure);	//把配置写进ADC1

	ADC_Cmd(ADC1, ENABLE);	//开启ADC1
	ADC_TempSensorVrefintCmd(ENABLE);	//打开内部1.2V基准通道
	ADC_ResetCalibration(ADC1);	//复位校准寄存器
	while (ADC_GetResetCalibrationStatus(ADC1));	//等复位完成
	ADC_StartCalibration(ADC1);	//开始校准
	while (ADC_GetCalibrationStatus(ADC1));	//等校准完成
}

static uint16_t SmokeSensor_ReadChannel(uint8_t channel, uint8_t sample_time)	//读一次指定通道
{
	ADC_RegularChannelConfig(ADC1, channel, 1, sample_time);	//配置通道和采样时间
	ADC_SoftwareStartConvCmd(ADC1, ENABLE);	//软件启动转换
	while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);	//等转换完成
	return ADC_GetConversionValue(ADC1);	//返回0~4095
}

uint16_t SmokeSensor_ReadADC(void)	//读烟雾通道原始值
{
	return SmokeSensor_ReadChannel(SMOKE_ADC_CH, ADC_SampleTime_55Cycles5);	//采样55.5个周期
}

uint16_t SmokeSensor_ReadVref(void)	//读内部1.2V基准的ADC值
{
	return SmokeSensor_ReadChannel(ADC_Channel_17, ADC_SampleTime_239Cycles5);	//通道17，采样239.5周期
}

static float SmokeSensor_GetVoltage(void)	//ADC值换算成电压
{
	return (float)SmokeSensor_ReadADC() * 3.3f / 4095.0f;	//0~4095对应0~3.3V
}

static float RsFromVoltage(float v)	//电压换算成传感器内阻
{
	if (v < 0.05f) v = 0.05f;	//下限幅，防止除0
	if (v > MQ2_VC - 0.05f) v = MQ2_VC - 0.05f;	//上限幅，防止算出负数
	return (MQ2_VC - v) / v * MQ2_RL;	//Rs=(Vc-Vout)/Vout*RL
}

void SmokeSensor_Calibrate(void)	//洁净空气里标定R0
{
	uint8_t i;	//循环变量
	float rs = 0.0f;	//Rs累加值

	for (i = 0; i < 20; i++)	//采样20次
	{
		rs += RsFromVoltage(SmokeSensor_GetVoltage());	//累加每次算出的Rs
		Delay_ms(10);	//间隔10ms
	}
	rs /= 20.0f;	//取平均

	R0 = rs / MQ2_CLEAN_RATIO;	//R0=Rs/9.83
	if (R0 < 1.0f) R0 = 1.0f;	//太小就兜底成1
}

float SmokeSensor_GetPPM(void)	//读浓度ppm
{
	uint8_t i;	//循环变量
	float v = 0.0f;	//电压累加值
	float ratio;	//Rs/R0
	float ppm;	//最终浓度

	for (i = 0; i < ADC_SAMPLES; i++)	//采样10次
	{
		v += SmokeSensor_GetVoltage();	//累加电压
	}
	v /= (float)ADC_SAMPLES;	//取平均

	ratio = RsFromVoltage(v) / R0;	//当前内阻除以基准内阻
	if (ratio < 0.01f) ratio = 0.01f;	//防止除0和溢出

	ppm = powf(50.0f / ratio, 2.17f);	//按曲线公式换算
	if (ppm > 9999.0f) ppm = 9999.0f;	//封顶9999

	return ppm;	//返回浓度
}
