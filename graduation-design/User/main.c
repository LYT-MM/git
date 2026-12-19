#include "stm32f10x.h"	//stm32标准外设库
#include "OLED.h"		//OLED驱动
#include "Delay.h"		//延时函数
#include "DHT11.h"		//温湿度传感器
#include "MHZ19C.h"		//二氧化碳传感器

int main(void)	//主函数
{
	uint8_t Humi, Temp;	//湿度、温度
	uint16_t CO2;		//二氧化碳浓度ppm

	OLED_Init();	//OLED初始化
	DHT11_Init();	//DHT11初始化
	MHZ19C_Init();	//CO2传感器初始化

	OLED_ShowString(1, 1, "T:");	//第1行第1列显示T:
	OLED_ShowString(2, 1, "CO2:");	//第2行第1列显示CO2:

	while (1)	//主循环
	{
		if (DHT11_Read(&Humi, &Temp))	//读温湿度，成功返回1
		{
			OLED_ShowNum(1, 3, Temp, 2);	//第1行第3列显示温度2位
			OLED_ShowString(1, 6, "C ");	//显示温度单位C
			OLED_ShowNum(1, 8, Humi, 2);	//第1行第8列显示湿度2位
			OLED_ShowString(1, 11, "%RH");	//显示湿度单位%RH
		}
		else	//读失败
		{
			OLED_ShowString(1, 3, "ERR   ");	//温度位置显示ERR
		}

		if (MHZ19C_ReadCO2(&CO2))	//读CO2，成功返回1
		{
			OLED_ShowNum(2, 5, CO2, 4);	//第2行第5列显示CO2 4位
		}
		else	//读失败
		{
			OLED_ShowString(2, 5, "ERR ");	//CO2位置显示ERR
		}

		Delay_ms(2000);	//延时2秒
	}
}
