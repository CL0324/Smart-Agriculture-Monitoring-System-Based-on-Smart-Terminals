#include <ioCC2530.h>
#include "OnBoard.h"
#include "OSAL.h"
#include "hal_uart.h"
#include "hal_mcu.h"
#include "ESP8266.h"
#include "MT_UART.h"
#include "hal_defs.h"

// 添加sprintf的声明
extern int sprintf(char *, const char *, ...);

// 使用Z-Stack提供的字符串函数
#define osal_strlen strlen
#define osal_memset memset

void osal_delay(unsigned int n);
void WiFi_InitUART1(void);
void WiFi_ConnectToAP(void);
void zclSampleSw_InitUart(void);
static void zclSampleSw_UartCB0(unsigned char port, unsigned char event);
static void zclSampleSw_UartCB1(unsigned char port, unsigned char event);
void Connect(void);
void Uart1TX_Send_String(unsigned char *Data,int len);
void esp8266_send_temp(void);
void esp8266_send_humi(void);
void esp8266_send_soil(void);
void esp8266_send_th_online(bool online);
void esp8266_send_s_online(bool online);

#define RX_MAX_LENGTH       20
uint8   RX_BUFFER[RX_MAX_LENGTH];
#define ZCLSAMPLESW_UART_BUF_LEN 256

void osal_delay(unsigned int ms) {
    while(ms--) {
        Onboard_wait(1000);
    }
}

char rx_buf[200];

void zclSampleSw_InitUart(void) {    
    halUARTCfg_t uartConfig;    
    uartConfig.configured          = TRUE;
    uartConfig.baudRate            = HAL_UART_BR_115200;
    uartConfig.flowControl         = FALSE;
    uartConfig.flowControlThreshold= 0;
    uartConfig.rx.maxBufSize       = ZCLSAMPLESW_UART_BUF_LEN;
    uartConfig.tx.maxBufSize       = 0;
    uartConfig.idleTimeout         = 6;
    uartConfig.intEnable           = TRUE;
    uartConfig.callBackFunc        = zclSampleSw_UartCB0;
    HalUARTOpen(HAL_UART_PORT_0, &uartConfig);
}

static void zclSampleSw_UartCB0(unsigned char port, unsigned char event) {    
    uint8 RX_Length = 0;
    RX_Length = Hal_UART_RxBufLen(0);
    if(RX_Length != 0) {
        HalUARTRead(0 , RX_BUFFER , RX_Length);
        HalUARTWrite(0 ,  RX_BUFFER , RX_Length);
    }  
}

void WiFi_InitUART1(void) { 
    halUARTCfg_t uartConfig;    
    P0SEL &= ~0x30;
    P0SEL |= 0x30;
    P0DIR |= 0x10;
    P0DIR &= ~0x20;
    P0INP &= ~0x20;
    
    PERCFG &= ~0x02;
    U1CSR |= 0x80;
    U1GCR = 11;
    U1BAUD = 216;
    
    uartConfig.configured           = TRUE;
    uartConfig.baudRate             = HAL_UART_BR_115200;
    uartConfig.flowControl          = HAL_UART_FLOW_OFF;
    uartConfig.flowControlThreshold = 0;
    uartConfig.rx.maxBufSize        = ZCLSAMPLESW_UART_BUF_LEN;
    uartConfig.tx.maxBufSize        = ZCLSAMPLESW_UART_BUF_LEN;
    uartConfig.idleTimeout          = 6;
    uartConfig.intEnable            = TRUE;
    uartConfig.callBackFunc         = zclSampleSw_UartCB1;
    
    HalUARTOpen(HAL_UART_PORT_1, &uartConfig);
}

static void zclSampleSw_UartCB1(unsigned char port, unsigned char event) {    
    uint8 RX_Length = 0;
    static int s_count = 99;
    s_count++; 
    RX_Length = Hal_UART_RxBufLen(HAL_UART_PORT_1);
    if(RX_Length==0) return;
    HalUARTRead(1 , RX_BUFFER , RX_Length);
    HalUARTWrite(0 ,  RX_BUFFER , RX_Length);
}

void Uart1TX_Send_String(unsigned char *Data,int len) {
    int j;
    for(j=0;j<len;j++) {
        U1DBUF = *Data++;   
        while(UTX1IF == 0);
        UTX1IF = 0;
    }
}

#define AT_CWMODE_CMD         "AT+CWMODE=1\r\n"
#define AT_CIPMUX_CMD         "AT+CIPMUX=0\r\n"
#define AT_CWJAP_CMD          "AT+CWJAP=\"chx\",\"12345678\"\r\n"
#define AT_CIPSTART_CMD       "AT+CIPSTART=\"TCP\",\"183.230.40.96\",1883\r\n"
#define AT_MQTTUSERCFG_CMD       "AT+MQTTUSERCFG=0,1,\"ESP8266\",\"eCBf6866Ij\",\"version=2018-10-31&res=products%2FeCBf6866Ij%2Fdevices%2FESP8266&et=1919690639&method=sha1&sign=Qfo%2B2p%2F6Z97YP05Rd0DgDzn0ljk%3D\",0,0,\"\"\r\n"
#define AT_MQTTCONN_CMD      "AT+MQTTCONN=0,\"183.230.40.96\",1883,1\r\n"
#define AT_MQTTSUB_CMD     "AT+MQTTSUB=0,\"$sys/eCBf6866Ij/ESP8266/thing/property/post/reply\",1\r\n"

void Connect(void) {
    Uart1TX_Send_String((unsigned char *)AT_CWMODE_CMD, strlen(AT_CWMODE_CMD));
    osal_delay(1000);  
    
    Uart1TX_Send_String((unsigned char *)AT_CIPMUX_CMD, strlen(AT_CIPMUX_CMD));
    osal_delay(1000); 
  
   Uart1TX_Send_String((unsigned char *)AT_CWJAP_CMD, strlen(AT_CWJAP_CMD));
   osal_delay(1500);  
  
   Uart1TX_Send_String((unsigned char *)AT_CIPSTART_CMD, strlen(AT_CIPSTART_CMD));
   osal_delay(1500);  
   
   Uart1TX_Send_String((unsigned char *)AT_MQTTUSERCFG_CMD, strlen(AT_MQTTUSERCFG_CMD));
   osal_delay(15000);
   
   Uart1TX_Send_String((unsigned char *)AT_MQTTCONN_CMD, strlen(AT_MQTTCONN_CMD));
   osal_delay(1500);

   Uart1TX_Send_String((unsigned char *)AT_MQTTSUB_CMD, strlen(AT_MQTTSUB_CMD));
   osal_delay(1500);  
}

void WiFi_ConnectToAP(void) {
   zclSampleSw_InitUart();
   WiFi_InitUART1();
   Connect();
}

// 声明外部变量（在SampleApp.c中定义）
extern bool tempHumiNodeOnline;
extern bool soilNodeOnline;
extern int tempwendu, humishidu, soilshidu;

void esp8266_send_humi(void) {

    
    char cmd[256];
    memset(cmd, 0, sizeof(cmd));
    osal_delay(20);
    sprintf(cmd, "AT+MQTTPUB=0,\"$sys/eCBf6866Ij/ESP8266/thing/property/post\",\"{\\\"id\\\":\\\"123\\\"\\,\\\"params\\\":{\\\"HUMI\\\":{\\\"value\\\":%d}}}\",0,0\r\n", humishidu);
    Uart1TX_Send_String((unsigned char *)cmd, strlen(cmd)); 
    osal_delay(1500); 
}

void esp8266_send_temp(void) {

    
    char cmd[256];
    memset(cmd, 0, sizeof(cmd));
    osal_delay(20);
    sprintf(cmd, "AT+MQTTPUB=0,\"$sys/eCBf6866Ij/ESP8266/thing/property/post\",\"{\\\"id\\\":\\\"123\\\"\\,\\\"params\\\":{\\\"TEMP\\\":{\\\"value\\\":%d}}}\",0,0\r\n", tempwendu);
    Uart1TX_Send_String((unsigned char *)cmd, strlen(cmd)); 
    osal_delay(1500); 
}

void esp8266_send_soil(void) {

    
    char cmd[256];
    memset(cmd, 0, sizeof(cmd));
    osal_delay(20);
    sprintf(cmd, "AT+MQTTPUB=0,\"$sys/eCBf6866Ij/ESP8266/thing/property/post\",\"{\\\"id\\\":\\\"123\\\"\\,\\\"params\\\":{\\\"SOIL\\\":{\\\"value\\\":%d}}}\",0,0\r\n", soilshidu);
    Uart1TX_Send_String((unsigned char *)cmd, strlen(cmd)); 
    osal_delay(1500); 
}

// 新增：发送温湿度传感器在线状态
void esp8266_send_th_online(bool online) {
    char cmd[256];
    memset(cmd, 0, sizeof(cmd));
    osal_delay(20);
    
    if (online) {
        sprintf(cmd, "AT+MQTTPUB=0,\"$sys/eCBf6866Ij/ESP8266/thing/property/post\",\"{\\\"id\\\":\\\"123\\\"\\,\\\"params\\\":{\\\"TH_online\\\":{\\\"value\\\":true}}}\",0,0\r\n");
    } else {
        sprintf(cmd, "AT+MQTTPUB=0,\"$sys/eCBf6866Ij/ESP8266/thing/property/post\",\"{\\\"id\\\":\\\"123\\\"\\,\\\"params\\\":{\\\"TH_online\\\":{\\\"value\\\":false}}}\",0,0\r\n");
    }
    
    Uart1TX_Send_String((unsigned char *)cmd, strlen(cmd)); 
    osal_delay(1500); 
}

// 新增：发送土壤湿度传感器在线状态
void esp8266_send_s_online(bool online) {
    char cmd[256];
    memset(cmd, 0, sizeof(cmd));
    osal_delay(20);
    
    if (online) {
        sprintf(cmd, "AT+MQTTPUB=0,\"$sys/eCBf6866Ij/ESP8266/thing/property/post\",\"{\\\"id\\\":\\\"123\\\"\\,\\\"params\\\":{\\\"S_online\\\":{\\\"value\\\":true}}}\",0,0\r\n");
    } else {
        sprintf(cmd, "AT+MQTTPUB=0,\"$sys/eCBf6866Ij/ESP8266/thing/property/post\",\"{\\\"id\\\":\\\"123\\\"\\,\\\"params\\\":{\\\"S_online\\\":{\\\"value\\\":false}}}\",0,0\r\n");
    }
    
    Uart1TX_Send_String((unsigned char *)cmd, strlen(cmd)); 
    osal_delay(1500); 
}