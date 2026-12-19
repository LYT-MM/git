#ifndef __ESP8266_H
#define __ESP8266_H

#include <stdint.h>
#define WIFI_SSID          "YOUR_WIFI_SSID"	//要连的WiFi名字
#define WIFI_PASSWORD      "YOUR_WIFI_PASSWORD"	//WiFi密码

#define ONENET_PRODUCT_ID  "YOUR_PRODUCT_ID"	//OneNET产品ID
#define ONENET_CLIENT_ID   "YOUR_DEVICE_NAME"	//设备名
#define ONENET_USERNAME    "YOUR_PRODUCT_ID"	//用户名填产品ID
#define ONENET_PASSWORD    "YOUR_ONENET_TOKEN"	//OneNET鉴权token

#define ONENET_MQTT_HOST   "YOUR_PRODUCT_ID.mqtts.acc.cmcconenet.cn"	//OneNET服务器地址
#define ONENET_MQTT_PORT   1883	//OneNET端口

#define LOCAL_MQTT_HOST    "broker.emqx.io"	//公共EMQX服务器
#define LOCAL_MQTT_PORT    1883	//EMQX端口
#define LOCAL_CLIENT_ID    "lihaibo_smoke"	//客户端名字
#define LOCAL_TOPIC_SENSOR "lihaibo/sensor"	//上报数据的主题
#define LOCAL_TOPIC_CMD    "lihaibo/cmd"	//接收命令的主题

void ESP8266_Init(void);	//初始化串口1
void ESP8266_SendRaw(const char *cmd);	//直接发字符串，调试用
const char *ESP8266_GetRx(void);	//取接收缓冲区
uint8_t ESP8266_ConnectWiFi(const char *ssid, const char *pwd);	//连WiFi
uint8_t ESP8266_ConnectMQTT(const char *client_id, const char *username, const char *password);	//连OneNET
uint8_t ESP8266_ConnectLocal(void);	//连EMQX并订阅命令
uint8_t ESP8266_PublishSmoke(uint16_t ppm);	//往OneNET发浓度
uint8_t ESP8266_PublishLocal(uint16_t ppm, const char *status, uint16_t th);	//往EMQX发状态
uint8_t ESP8266_PollCommand(char *out, uint16_t out_size);	//解析网页下发的命令

#endif
