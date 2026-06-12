#ifndef __ESP8266_H__
#define __ESP8266_H__

#include "ZComDef.h"
#include <string.h>

// 添加bool类型定义
#ifndef bool
#define bool unsigned char
#define true 1
#define false 0
#endif

extern void WiFi_ConnectToAP(void);
extern void Connect(void);
extern void osal_delay(unsigned int ms);
void send(unsigned char temp1, signed short humi1,unsigned char temp2, signed short humi2);
extern void osal_delay(unsigned int ms); 
extern void Uart1TX_Send_String(unsigned char *Data,int len);
extern void esp8266_send_temp(void);
extern void esp8266_send_humi(void);
extern void esp8266_send_soil(void);
extern void esp8266_send_th_online(bool online);
extern void esp8266_send_s_online(bool online);

// 声明外部变量
extern bool tempHumiNodeOnline;
extern bool soilNodeOnline;
extern int tempwendu, humishidu, soilshidu;

#endif