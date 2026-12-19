#ifndef __FAN_H
#define __FAN_H

#define FAN_ACTIVE_HIGH		1	//继电器触发方式，1=高电平吸合，0=低电平吸合

void Fan_Init(void);	//初始化PB13，默认关
void Fan_ON(void);		//开风扇
void Fan_OFF(void);		//关风扇

#endif
