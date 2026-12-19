#include "stm32f10x.h"	//stm32标准外设库
#include <stdio.h>		//sprintf要用的库
#include <string.h>		//strlen、strstr、memcpy要用的库
#include "Delay.h"		//延时函数
#include "ESP8266.h"	//自己的头文件，里面有WiFi和平台配置

static char RxBuf[512];				//接收缓冲区，模块回的数据都存这里
static volatile uint16_t RxLen = 0;	//缓冲区当前有多少字节，中断会改所以加volatile

void ESP8266_Init(void)	//初始化USART1
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1, ENABLE);	//开GPIOA和USART1时钟

	GPIO_InitTypeDef GPIO_InitStructure;	//GPIO结构体
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	//PA9复用推挽，发送脚
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;	//PA9接模块RX
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	//速度50M
	GPIO_Init(GPIOA, &GPIO_InitStructure);	//初始化PA9

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;	//PA10浮空输入，接收脚
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;	//PA10接模块TX
	GPIO_Init(GPIOA, &GPIO_InitStructure);	//初始化PA10

	USART_InitTypeDef USART_InitStructure;	//串口结构体
	USART_InitStructure.USART_BaudRate = 115200;	//波特率115200
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;	//无硬件流控
	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;	//收发都要
	USART_InitStructure.USART_Parity = USART_Parity_No;	//无校验
	USART_InitStructure.USART_StopBits = USART_StopBits_1;	//1位停止位
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;	//8位数据
	USART_Init(USART1, &USART_InitStructure);	//初始化USART1

	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);	//开接收中断

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);	//中断分组2
	NVIC_InitTypeDef NVIC_InitStructure;	//NVIC结构体
	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;	//串口1中断
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;	//使能
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;	//抢占优先级2
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;	//子优先级1
	NVIC_Init(&NVIC_InitStructure);	//初始化NVIC

	USART_Cmd(USART1, ENABLE);	//开启串口1
}

void USART1_IRQHandler(void)	//串口1接收中断
{
	if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)	//收到一个字节
	{
		char c = (char)USART_ReceiveData(USART1);	//读走数据并清标志
		if (RxLen < sizeof(RxBuf) - 1)	//缓冲区没满
		{
			RxBuf[RxLen++] = c;	//存进去，长度加1
			RxBuf[RxLen] = '\0';	//补字符串结尾
		}
	}
}

static void ESP8266_SendString(const char *s)	//发字符串
{
	while (*s)	//一个字符一个字符发
	{
		USART_SendData(USART1, (uint8_t)*s++);	//发一个字节
		while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);	//等发完
	}
}

static void ESP8266_SendBytes(const uint8_t *data, uint16_t len)	//发指定长度的字节
{
	uint16_t i;	//循环变量
	for (i = 0; i < len; i++)	//发len个字节
	{
		USART_SendData(USART1, data[i]);	//发一个字节
		while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);	//等发完
	}
}

static void ESP8266_ClearRx(void)	//清接收缓冲区
{
	RxLen = 0;	//长度清零
	RxBuf[0] = '\0';	//第一个字节置结尾
}

static uint8_t ESP8266_WaitFor(const char *expect, uint16_t timeout_ms)	//等指定字符串出现
{
	uint16_t i;	//循环变量
	for (i = 0; i < timeout_ms; i++)	//最多等timeout_ms毫秒
	{
		if (strstr(RxBuf, expect) != NULL)	//找到了
			return 1;	//返回成功
		Delay_ms(1);	//等1ms再看
	}
	return 0;	//超时失败
}

static uint8_t ESP8266_SendAT(const char *cmd, const char *expect, uint16_t timeout_ms)	//发AT指令等回复
{
	ESP8266_ClearRx();	//先清空缓冲区
	ESP8266_SendString(cmd);	//发指令内容
	ESP8266_SendString("\r\n");	//AT指令必须回车换行结尾
	return ESP8266_WaitFor(expect, timeout_ms);	//等期望的回复
}

void ESP8266_SendRaw(const char *cmd)	//直接发字符串，调试用
{
	ESP8266_ClearRx();	//清空缓冲区
	ESP8266_SendString(cmd);	//发字符串
}

const char *ESP8266_GetRx(void)	//取接收缓冲区
{
	return RxBuf;	//返回指针
}

static uint8_t mqtt_encode_len(uint8_t *p, uint16_t n)	//编码MQTT剩余长度
{
	uint8_t i = 0;	//写了几个字节
	do
	{
		uint8_t b = n % 128;	//取低7位
		n /= 128;	//剩下的右移
		if (n > 0) b |= 0x80;	//后面还有就最高位置1
		p[i++] = b;	//存一个字节
	} while (n > 0);
	return i;	//返回占用的字节数
}

static uint16_t mqtt_build_connect(uint8_t *out, const char *cid, const char *user, const char *pwd, uint8_t with_auth)	//组CONNECT报文
{
	uint8_t body[400];	//先拼可变头加负载
	uint16_t n = 0;	//body写了多少字节
	uint16_t l;	//临时存字符串长度
	uint8_t hlen;	//剩余长度占几个字节

	body[n++] = 0x00; body[n++] = 0x04;	//协议名长度4
	body[n++] = 'M'; body[n++] = 'Q'; body[n++] = 'T'; body[n++] = 'T';	//协议名MQTT
	body[n++] = 0x04;	//协议级别4，即MQTT3.1.1
	body[n++] = with_auth ? 0xC2 : 0x02;	//连接标志，带账号时bit6/7置1
	body[n++] = 0x00; body[n++] = 60;	//心跳60秒

	l = strlen(cid);	//ClientID长度
	body[n++] = l >> 8; body[n++] = l & 0xFF;	//长度高字节低字节
	memcpy(&body[n], cid, l); n += l;	//拷贝ClientID

	if (with_auth)	//需要账号密码
	{
		l = strlen(user);	//用户名的长度
		body[n++] = l >> 8; body[n++] = l & 0xFF;	//用户名长度
		memcpy(&body[n], user, l); n += l;	//拷贝用户名

		l = strlen(pwd);	//密码长度
		body[n++] = l >> 8; body[n++] = l & 0xFF;	//密码长度
		memcpy(&body[n], pwd, l); n += l;	//拷贝密码
	}

	out[0] = 0x10;	//固定头第1字节，CONNECT类型
	hlen = mqtt_encode_len(&out[1], n);	//写剩余长度
	memcpy(&out[1 + hlen], body, n);	//把body接在后面
	return 1 + hlen + n;	//返回总长度
}

static uint16_t mqtt_build_publish(uint8_t *out, const char *topic, const char *payload)	//组PUBLISH报文
{
	uint16_t tlen = strlen(topic);	//主题长度
	uint16_t plen = strlen(payload);	//负载长度
	uint16_t n = 2 + tlen + plen;	//剩余长度
	uint8_t hlen;	//剩余长度占几个字节

	out[0] = 0x30;	//固定头，PUBLISH且QoS0
	hlen = mqtt_encode_len(&out[1], n);	//写剩余长度
	out[1 + hlen] = tlen >> 8;	//主题长度高字节
	out[2 + hlen] = tlen & 0xFF;	//主题长度低字节
	memcpy(&out[3 + hlen], topic, tlen);	//拷贝主题
	memcpy(&out[3 + hlen + tlen], payload, plen);	//拷贝负载
	return 1 + hlen + n;	//返回总长度
}

static uint16_t mqtt_build_subscribe(uint8_t *out, uint16_t pid, const char *topic)	//组SUBSCRIBE报文
{
	uint16_t tlen = strlen(topic);	//主题长度
	uint16_t n = 2 + 2 + tlen + 1;	//剩余长度
	uint8_t hlen;	//剩余长度占几个字节

	out[0] = 0x82;	//固定头，SUBSCRIBE且QoS0
	hlen = mqtt_encode_len(&out[1], n);	//写剩余长度
	out[1 + hlen] = pid >> 8;	//报文标识符高字节
	out[2 + hlen] = pid & 0xFF;	//报文标识符低字节
	out[3 + hlen] = tlen >> 8;	//主题长度高字节
	out[4 + hlen] = tlen & 0xFF;	//主题长度低字节
	memcpy(&out[5 + hlen], topic, tlen);	//拷贝主题
	out[5 + hlen + tlen] = 0x00;	//期望QoS为0
	return 1 + hlen + n;	//返回总长度
}

static uint8_t ESP8266_TcpSend(uint8_t link, const uint8_t *data, uint16_t len, const char *wait_str, uint16_t timeout_ms)	//往指定链路发数据
{
	char cmd[32];	//存AT命令

	ESP8266_ClearRx();	//清空缓冲区
	sprintf(cmd, "AT+CIPSEND=%u,%u", (unsigned int)link, (unsigned int)len);	//告诉模块链路号和长度
	ESP8266_SendString(cmd);	//发命令
	ESP8266_SendString("\r\n");	//回车换行
	if (!ESP8266_WaitFor(">", 2000))	//等模块回>提示符
		return 0;	//没等到就失败

	ESP8266_SendBytes(data, len);	//发报文本体

	if (wait_str == 0)	//不需要等确认
		return 1;	//直接成功
	return ESP8266_WaitFor(wait_str, timeout_ms);	//等SEND OK之类的回复
}

uint8_t ESP8266_ConnectWiFi(const char *ssid, const char *pwd)	//连WiFi
{
	char cmd[128];	//存AT命令

	ESP8266_SendAT("AT", "OK", 1500);	//测一下模块在不在
	ESP8266_SendAT("AT+CWMODE=1", "OK", 1500);	//设成Station模式

	sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"", ssid, pwd);	//拼连接WiFi命令
	if (!ESP8266_SendAT(cmd, "OK", 20000))	//连WiFi最多等20秒
		return 0;	//失败

	ESP8266_SendAT("AT+CIPMUX=1", "OK", 1000);	//开多连接模式
	return 1;	//成功
}

uint8_t ESP8266_ConnectMQTT(const char *client_id, const char *username, const char *password)	//连OneNET
{
	char cmd[96];	//存AT命令
	uint8_t pkt[420];	//存MQTT报文
	uint16_t len;	//报文长度

	ESP8266_SendAT("AT+CIPCLOSE=0", "OK", 1000);	//先关旧连接，失败也算

	sprintf(cmd, "AT+CIPSTART=0,\"TCP\",\"%s\",%d", ONENET_MQTT_HOST, ONENET_MQTT_PORT);	//建TCP，链路0
	if (!ESP8266_SendAT(cmd, "OK", 6000))	//等连接成功
		return 0;	//失败

	len = mqtt_build_connect(pkt, client_id, username, password, 1);	//组带账号的CONNECT
	if (!ESP8266_TcpSend(0, pkt, len, 0, 0))	//发出去
		return 0;	//失败

	return ESP8266_WaitFor("+IPD,", 5000);	//等服务器回CONNACK
}

uint8_t ESP8266_ConnectLocal(void)	//连EMQX
{
	char cmd[96];	//存AT命令
	uint8_t pkt[128];	//存MQTT报文
	uint16_t len;	//报文长度

	ESP8266_SendAT("AT+CIPCLOSE=1", "OK", 1000);	//先关旧链路1

	sprintf(cmd, "AT+CIPSTART=1,\"TCP\",\"%s\",%d", LOCAL_MQTT_HOST, LOCAL_MQTT_PORT);	//建TCP，链路1
	if (!ESP8266_SendAT(cmd, "OK", 6000))	//等连接成功
		return 0;	//失败

	len = mqtt_build_connect(pkt, LOCAL_CLIENT_ID, "", "", 0);	//组匿名CONNECT
	if (!ESP8266_TcpSend(1, pkt, len, 0, 0))	//发出去
		return 0;	//失败

	if (!ESP8266_WaitFor("+IPD,", 5000))	//等CONNACK
		return 0;	//失败

	len = mqtt_build_subscribe(pkt, 2, LOCAL_TOPIC_CMD);	//组订阅报文
	ESP8266_TcpSend(1, pkt, len, "SEND OK", 3000);	//订阅命令主题
	return 1;	//成功
}

uint8_t ESP8266_PublishSmoke(uint16_t ppm)	//给OneNET发烟雾浓度
{
	char topic[96];	//主题
	char payload[64];	//JSON负载
	uint8_t pkt[200];	//MQTT报文
	uint16_t len;	//报文长度

	sprintf(topic, "$sys/%s/%s/dp/post/json", ONENET_PRODUCT_ID, ONENET_CLIENT_ID);	//OneNET数据流主题
	sprintf(payload, "{\"id\":123,\"dp\":{\"smoke\":[{\"v\":%u}]}}", (unsigned int)ppm);	//OneNET要求的数据格式
	len = mqtt_build_publish(pkt, topic, payload);	//组PUBLISH
	return ESP8266_TcpSend(0, pkt, len, "SEND OK", 1500);	//走链路0发
}

uint8_t ESP8266_PublishLocal(uint16_t ppm, const char *status, uint16_t th)	//给EMQX发数据
{
	char payload[96];	//JSON负载
	uint8_t pkt[200];	//MQTT报文
	uint16_t len;	//报文长度

	sprintf(payload, "{\"smoke\":%u,\"status\":\"%s\",\"th\":%u}",	//浓度、状态、阈值
	        (unsigned int)ppm, status, (unsigned int)th);
	len = mqtt_build_publish(pkt, LOCAL_TOPIC_SENSOR, payload);	//组PUBLISH
	return ESP8266_TcpSend(1, pkt, len, "SEND OK", 1500);	//走链路1发
}

static uint16_t esp_find(const char *buf, uint16_t len, const char *seq)	//在缓冲区里找子串
{
	uint16_t sl = strlen(seq);	//子串长度
	uint16_t i;	//循环变量

	if (len < sl) return 0xFFFF;	//缓冲区太短，找不到
	for (i = 0; i + sl <= len; i++)	//逐个位置比
	{
		if (memcmp(&buf[i], seq, sl) == 0)	//这个位置完全一样
			return i;	//返回位置
	}
	return 0xFFFF;	//没找到
}

uint8_t ESP8266_PollCommand(char *out, uint16_t out_size)	//解析网页下发的命令
{
	uint16_t pos = esp_find(RxBuf, RxLen, "+IPD,1,");	//找下发帧开头
	uint16_t i, dlen = 0, dstart, end, remain;	//各种位置变量
	uint16_t tlen, pstart, plen;	//主题和负载的位置长度
	uint8_t *d;	//指向数据区
	uint8_t ok = 0;	//解析结果

	if (pos == 0xFFFF)	//没找到
		return 0;	//没有数据

	i = pos + 7;	//跳过+IPD,1,这几个字符
	while (i < RxLen && RxBuf[i] >= '0' && RxBuf[i] <= '9')	//读长度数字
	{
		dlen = dlen * 10 + (uint16_t)(RxBuf[i] - '0');	//字符转数字
		i++;	//下一个字符
	}
	if (i >= RxLen || RxBuf[i] != ':')	//长度后面必须是冒号
		return 0;	//格式不对
	dstart = i + 1;	//数据从冒号后面开始
	if ((uint32_t)dstart + dlen > RxLen)	//数据还没收全
		return 0;	//下次再说

	d = (uint8_t *)&RxBuf[dstart];	//d[0]是MQTT报文第一字节
	if (d[0] == 0x30 && dlen >= 5)	//是PUBLISH报文
	{
		tlen = ((uint16_t)d[2] << 8) | d[3];	//主题长度
		pstart = 4 + tlen;	//负载起点
		if (pstart < dlen)	//负载起点在范围内
		{
			plen = dlen - pstart;	//负载长度
			if (plen >= out_size) plen = out_size - 1;	//别超过调用者缓冲区
			memcpy(out, &d[pstart], plen);	//拷贝负载
			out[plen] = '\0';	//补结尾
			ok = 1;	//解析成功
		}
	}

	end = dstart + dlen;	//这一帧结束位置
	remain = RxLen - end;	//后面还剩多少
	memmove(&RxBuf[pos], &RxBuf[end], remain);	//后面的内容前移
	RxLen = pos + remain;	//更新长度
	RxBuf[RxLen] = '\0';	//补结尾

	return ok;	//返回结果
}
