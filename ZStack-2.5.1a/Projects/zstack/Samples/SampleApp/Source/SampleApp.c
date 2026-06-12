/**************************************************************************************************
  Filename:       SampleApp.c
  Revised:        $Date: 2009-03-18 15:56:27 -0700 (Wed, 18 Mar 2009) $
  Revision:       $Revision: 19453 $

  Description:    Sample Application (no Profile).


  Copyright 2007 Texas Instruments Incorporated. All rights reserved.

  IMPORTANT: Your use of this Software is limited to those specific rights
  granted under the terms of a software license agreement between the user
  who downloaded the software, his/her employer (which must be your employer)
  and Texas Instruments Incorporated (the "License").  You may not use this
  Software unless you agree to abide by the terms of the License. The License
  limits your use, and you acknowledge, that the Software may not be modified,
  copied or distributed unless embedded on a Texas Instruments microcontroller
  or used solely and exclusively in conjunction with a Texas Instruments radio
  frequency transceiver, which is integrated into your product.  Other than for
  the foregoing purpose, you may not use, reproduce, copy, prepare derivative
  works of, modify, distribute, perform, display or sell this Software and/or
  its documentation for any purpose.

  YOU FURTHER ACKNOWLEDGE AND AGREE THAT THE SOFTWARE AND DOCUMENTATION ARE
  PROVIDED 揂S IS?WITHOUT WARRANTY OF ANY KIND, EITHER EXPRESS OR IMPLIED,
  INCLUDING WITHOUT LIMITATION, ANY WARRANTY OF MERCHANTABILITY, TITLE,
  NON-INFRINGEMENT AND FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT SHALL
  TEXAS INSTRUMENTS OR ITS LICENSORS BE LIABLE OR OBLIGATED UNDER CONTRACT,
  NEGLIGENCE, STRICT LIABILITY, CONTRIBUTION, BREACH OF WARRANTY, OR OTHER
  LEGAL EQUITABLE THEORY ANY DIRECT OR INDIRECT DAMAGES OR EXPENSES
  INCLUDING BUT NOT LIMITED TO ANY INCIDENTAL, SPECIAL, INDIRECT, PUNITIVE
  OR CONSEQUENTIAL DAMAGES, LOST PROFITS OR LOST DATA, COST OF PROCUREMENT
  OF SUBSTITUTE GOODS, TECHNOLOGY, SERVICES, OR ANY CLAIMS BY THIRD PARTIES
  (INCLUDING BUT NOT LIMITED TO ANY DEFENSE THEREOF), OR OTHER SIMILAR COSTS.

  Should you have any questions regarding your right to use this Software,
  contact Texas Instruments Incorporated at www.TI.com.
**************************************************************************************************/

/*********************************************************************
 * INCLUDES
 */
#include "OSAL.h"
#include "ZGlobals.h"
#include "AF.h"
#include "aps_groups.h"
#include "ZDApp.h"

#include "SampleApp.h"
#include "SampleAppHw.h"

#include "OnBoard.h"

#include <stdio.h>  
#include <string.h>  
#include <stdbool.h>

/* HAL */
#include "hal_lcd.h"
#include "hal_led.h"
#include "hal_key.h"
#include "MT_UART.h"
#include "MT_APP.h"
#include "MT.h"

#include "DHT11.h"
#include "SOIL.h"
#include "ESP8266.h"
extern int sprintf(char *, const char *, ...);
extern int sscanf(const char *, const char *, ...);
/*********************************************************************
 * MACROS
 */

/*********************************************************************
 * CONSTANTS
 */

/*********************************************************************
 * TYPEDEFS
 */

/*********************************************************************
 * GLOBAL VARIABLES
 */
uint8 AppTitle[] = "ALD2530 DHT11"; //应用程序名称

// 在SampleApp.c的全局变量区域添加：
bool tempHumiNodeOnline = false;
bool soilNodeOnline = false;
int tempwendu = 0, humishidu = 0, soilshidu = 0;

// This list should be filled with Application specific Cluster IDs.
const cId_t SampleApp_ClusterList[SAMPLEAPP_MAX_CLUSTERS] =
{
  SAMPLEAPP_PERIODIC_CLUSTERID,
  SAMPLEAPP_FLASH_CLUSTERID,
  SAMPLEAPP_P2P_CLUSTERID,
  SAMPLEAPP_SOIL_CLUSTERID  // 新增土壤湿度簇ID
};

const SimpleDescriptionFormat_t SampleApp_SimpleDesc =
{
  SAMPLEAPP_ENDPOINT,              //  int Endpoint;
  SAMPLEAPP_PROFID,                //  uint16 AppProfId[2];
  SAMPLEAPP_DEVICEID,              //  uint16 AppDeviceId[2];
  SAMPLEAPP_DEVICE_VERSION,        //  int   AppDevVer:4;
  SAMPLEAPP_FLAGS,                 //  int   AppFlags:4;
  SAMPLEAPP_MAX_CLUSTERS,          //  uint8  AppNumInClusters;
  (cId_t *)SampleApp_ClusterList,  //  uint8 *pAppInClusterList;
  SAMPLEAPP_MAX_CLUSTERS,          //  uint8  AppNumInClusters;
  (cId_t *)SampleApp_ClusterList   //  uint8 *pAppInClusterList;
};

// This is the Endpoint/Interface description.  It is defined here, but
// filled-in in SampleApp_Init().  Another way to go would be to fill
// in the structure here and make it a "const" (in code space).  The
// way it's defined in this sample app it is define in RAM.
endPointDesc_t SampleApp_epDesc;

/*********************************************************************
 * EXTERNAL VARIABLES
 */

/*********************************************************************
 * EXTERNAL FUNCTIONS
 */

/*********************************************************************
 * LOCAL VARIABLES
 */
uint8 SampleApp_TaskID;   // Task ID for internal task/event processing
                          // This variable will be received when
                          // SampleApp_Init() is called.
devStates_t SampleApp_NwkState;

uint8 SampleApp_TransID;  // This is the unique message ID (counter)

afAddrType_t SampleApp_Periodic_DstAddr; //广播
afAddrType_t SampleApp_Flash_DstAddr;    //组播
afAddrType_t SampleApp_P2P_DstAddr;      //点播

aps_Group_t SampleApp_Group;

uint8 SampleAppPeriodicCounter = 0;
uint8 SampleAppFlashCounter = 0;

// 新增：节点状态管理
static uint32 lastTempHumiRecvTime = 0;  // 最后接收温湿度数据时间
static uint32 lastSoilRecvTime = 0;      // 最后接收土壤湿度数据时间


/*********************************************************************
 * LOCAL FUNCTIONS
 */
void SampleApp_HandleKeys( uint8 shift, uint8 keys );
void SampleApp_MessageMSGCB( afIncomingMSGPacket_t *pckt );
void SampleApp_SendPeriodicMessage( void );
void SampleApp_SendFlashMessage( uint16 flashTime );
void SampleApp_Send_P2P_Message(void);
void SampleApp_Send_SOIL_Message( void );
void SampleApp_CheckNodeTimeout( void );  // 新增：节点超时检查
/*********************************************************************
 * NETWORK LAYER CALLBACKS
 */

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

/*********************************************************************
 * @fn      SampleApp_Init
 *
 * @brief   Initialization function for the Generic App Task.
 *          This is called during initialization and should contain
 *          any application specific initialization (ie. hardware
 *          initialization/setup, table initialization, power up
 *          notificaiton ... ).
 *
 * @param   task_id - the ID assigned by OSAL.  This ID should be
 *                    used to send messages and set timers.
 *
 * @return  none
 */
//初始化
void SampleApp_Init( uint8 task_id )
{ 
  SampleApp_TaskID = task_id;
  SampleApp_NwkState = DEV_INIT;
  SampleApp_TransID = 0;
  
  // 删除重复的变量初始化
  lastTempHumiRecvTime = 0;
  lastSoilRecvTime = 0;
  
    // 启动心跳定时器
  osal_start_timerEx( SampleApp_TaskID, SAMPLEAPP_HEARTBEAT_EVT, 10000 ); // 10秒后开始第一次心跳
  osal_start_timerEx( SampleApp_TaskID, SAMPLEAPP_SOIL_EVT, 8000);
//  MT_UartInit();                  //串口初始化
//  MT_UartRegisterTaskID(task_id); //注册串口任务
  WiFi_ConnectToAP();               //串口0、1初始化，ESP8266连接云平台初始化
  //土壤湿度初始化
  SoilMoisture_Init();
  P0SEL &= 0x7f;                  //P0_7配置成通用io
  
  // Device hardware initialization can be added here or in main() (Zmain.c).
  // If the hardware is application specific - add it here.
  // If the hardware is other parts of the device add it in main().

 #if defined ( BUILD_ALL_DEVICES )
  // The "Demo" target is setup to have BUILD_ALL_DEVICES and HOLD_AUTO_START
  // We are looking at a jumper (defined in SampleAppHw.c) to be jumpered
  // together - if they are - we will start up a coordinator. Otherwise,
  // the device will start as a router.
  if ( readCoordinatorJumper() )
    zgDeviceLogicalType = ZG_DEVICETYPE_COORDINATOR;
  else
    zgDeviceLogicalType = ZG_DEVICETYPE_ROUTER;
#endif // BUILD_ALL_DEVICES

#if defined ( HOLD_AUTO_START )
  // HOLD_AUTO_START is a compile option that will surpress ZDApp
  //  from starting the device and wait for the application to
  //  start the device.
  ZDOInitDevice(0);
#endif

  // Setup for the periodic message's destination address
  // Broadcast to everyone
  SampleApp_Periodic_DstAddr.addrMode = (afAddrMode_t)AddrBroadcast;
  SampleApp_Periodic_DstAddr.endPoint = SAMPLEAPP_ENDPOINT;
  SampleApp_Periodic_DstAddr.addr.shortAddr = 0xFFFF;

  // Setup for the flash command's destination address - Group 1
  SampleApp_Flash_DstAddr.addrMode = (afAddrMode_t)afAddrGroup;
  SampleApp_Flash_DstAddr.endPoint = SAMPLEAPP_ENDPOINT;
  SampleApp_Flash_DstAddr.addr.shortAddr = SAMPLEAPP_FLASH_GROUP;
  
  SampleApp_P2P_DstAddr.addrMode = (afAddrMode_t)Addr16Bit; //点播 
  SampleApp_P2P_DstAddr.endPoint = SAMPLEAPP_ENDPOINT; 
  SampleApp_P2P_DstAddr.addr.shortAddr = 0x0000;            //发给协调器

  // Fill out the endpoint description.
  SampleApp_epDesc.endPoint = SAMPLEAPP_ENDPOINT;
  SampleApp_epDesc.task_id = &SampleApp_TaskID;
  SampleApp_epDesc.simpleDesc
            = (SimpleDescriptionFormat_t *)&SampleApp_SimpleDesc;
  SampleApp_epDesc.latencyReq = noLatencyReqs;

  // Register the endpoint description with the AF
  afRegister( &SampleApp_epDesc );

  // Register for all key events - This app will handle all key events
  RegisterForKeys( SampleApp_TaskID );

  // By default, all devices start out in Group 1
  SampleApp_Group.ID = 0x0001;
  osal_memcpy( SampleApp_Group.name, "Group 1", 7 );
  aps_AddGroup( SAMPLEAPP_ENDPOINT, &SampleApp_Group );

  // 启动节点超时检查定时器
  osal_start_timerEx( SampleApp_TaskID, SAMPLEAPP_NODE_TIMEOUT_CHECK_EVT, 5000 );

#if defined ( LCD_SUPPORTED )
  HalLcdWriteString( "SampleApp", HAL_LCD_LINE_1 );
#endif
}

/*********************************************************************
 * @fn      SampleApp_ProcessEvent
 *
 * @brief   Generic Application Task event processor.  This function
 *          is called to process all events for the task.  Events
 *          include timers, messages and any other user defined events.
 *
 * @param   task_id  - The OSAL assigned task ID.
 * @param   events - events to process.  This is a bit map and can
 *                   contain more than one event.
 *
 * @return  none
 */
//Z-Stack中SampleApp任务的事件处理函数
//负责处理所有发送给该任务的事件
uint16 SampleApp_ProcessEvent( uint8 task_id, uint16 events )
{
  afIncomingMSGPacket_t *MSGpkt;
  (void)task_id;  // Intentionally unreferenced parameter

  if ( events & SYS_EVENT_MSG ) //0x8000
  {
    MSGpkt = (afIncomingMSGPacket_t *)osal_msg_receive( SampleApp_TaskID );
    while ( MSGpkt )
    {
      switch ( MSGpkt->hdr.event )
      {
        // Received when a key is pressed
        // 按键事件
        case KEY_CHANGE:
          SampleApp_HandleKeys( ((keyChange_t *)MSGpkt)->state, ((keyChange_t *)MSGpkt)->keys );
          break;

        // Received when a messages is received (OTA) for this endpoint
        // 无线数据接收事件
        case AF_INCOMING_MSG_CMD://来自无线信道的数据
          SampleApp_MessageMSGCB( MSGpkt );
          break;

        // Received whenever the device changes state in the network
          // 网络状态变化事件
        case ZDO_STATE_CHANGE:
          SampleApp_NwkState = (devStates_t)(MSGpkt->hdr.status);
          if ( //(SampleApp_NwkState == DEV_ZB_COORD) ||
                 (SampleApp_NwkState == DEV_ROUTER)
              || (SampleApp_NwkState == DEV_END_DEVICE) )
          {

            // Start sending the periodic message in a regular interval.
            // 设备成功加入网络，启动温湿度定时器
            osal_start_timerEx( SampleApp_TaskID,
                              SAMPLEAPP_SEND_PERIODIC_MSG_EVT,
                              SAMPLEAPP_SEND_PERIODIC_MSG_TIMEOUT );
     
            // 设备成功加入网络，启动土壤湿度定时器
            osal_start_timerEx( SampleApp_TaskID,
                              SAMPLEAPP_SEND_SOIL_MSG_EVT,
                              SAMPLEAPP_SEND_SOIL_MSG_TIMEOUT );
  
            
          }
          else
          {
            // Device is no longer in the network
            // 重置节点状态
            tempHumiNodeOnline = false;
            soilNodeOnline = false;
          }
          break;

        default:
          break;
      }

      // Release the memory
      osal_msg_deallocate( (uint8 *)MSGpkt );

      // Next - if one is available
      MSGpkt = (afIncomingMSGPacket_t *)osal_msg_receive( SampleApp_TaskID );
    }

    // return unprocessed events
    return (events ^ SYS_EVENT_MSG);
  }

  // Send a message out - This event is generated by a timer
  //  (setup in SampleApp_Init()).

  // 温湿度发送事件
  if ( events & SAMPLEAPP_SEND_PERIODIC_MSG_EVT )
  {
    // Send the periodic message
    //SampleApp_SendPeriodicMessage();
    SampleApp_Send_P2P_Message();

    // Setup to send message again in normal period (+ a little jitter)
    osal_start_timerEx( SampleApp_TaskID, SAMPLEAPP_SEND_PERIODIC_MSG_EVT,
        (SAMPLEAPP_SEND_PERIODIC_MSG_TIMEOUT + (osal_rand() & 0x00FF)) );

    // return unprocessed events
    return (events ^ SAMPLEAPP_SEND_PERIODIC_MSG_EVT);
  }

  
    // 土壤湿度发送事件
  if ( events & SAMPLEAPP_SEND_SOIL_MSG_EVT )
  {
    // Send the periodic message
    //SampleApp_SendPeriodicMessage();
    SampleApp_Send_SOIL_Message();

    // Setup to send message again in normal period (+ a little jitter)
    osal_start_timerEx( SampleApp_TaskID, SAMPLEAPP_SEND_SOIL_MSG_EVT,
        (SAMPLEAPP_SEND_SOIL_MSG_TIMEOUT + (osal_rand() & 0x00FF)) );

    // return unprocessed events
    return (events ^ SAMPLEAPP_SEND_SOIL_MSG_EVT);
  }
  
  // 节点超时检查事件
  if ( events & SAMPLEAPP_NODE_TIMEOUT_CHECK_EVT )
  {
    SampleApp_CheckNodeTimeout();
    
    // 5秒后再次检查
    osal_start_timerEx( SampleApp_TaskID, SAMPLEAPP_NODE_TIMEOUT_CHECK_EVT, 5000 );
    
    return (events ^ SAMPLEAPP_NODE_TIMEOUT_CHECK_EVT);
  }
  
    // 心跳事件 - 新增
  if ( events & SAMPLEAPP_HEARTBEAT_EVT )
  {
    // 只在节点在线时发送心跳，离线时不重复发送
    if (tempHumiNodeOnline) {
        esp8266_send_th_online(true);
    }
  
    // 30秒后再次发送心跳
    osal_start_timerEx( SampleApp_TaskID, SAMPLEAPP_HEARTBEAT_EVT, 7000 );
    
    return (events ^ SAMPLEAPP_HEARTBEAT_EVT);
  }
  
   if ( events & SAMPLEAPP_SOIL_EVT )
  {
    // 只在节点在线时发送心跳，离线时不重复发送
    if(soilNodeOnline){
        esp8266_send_s_online(true);
    }

    // 秒后再次发送心跳
    osal_start_timerEx( SampleApp_TaskID, SAMPLEAPP_SOIL_EVT, 5000 );
    
    return (events ^ SAMPLEAPP_SOIL_EVT);
  }
  
  
  
  
  
  // Discard unknown events
  return 0;
}

/*********************************************************************
 * Event Generation Functions
 */
/*********************************************************************
 * @fn      SampleApp_HandleKeys
 *
 * @brief   Handles all key events for this device.
 *
 * @param   shift - true if in shift/alt.
 * @param   keys - bit field for key events. Valid entries:
 *                 HAL_KEY_SW_2
 *                 HAL_KEY_SW_1
 *
 * @return  none
 */
void SampleApp_HandleKeys( uint8 shift, uint8 keys )
{
  (void)shift;  // Intentionally unreferenced parameter
  
  if ( keys & HAL_KEY_SW_1 )
  {
    /* This key sends the Flash Command is sent to Group 1.
     * This device will not receive the Flash Command from this
     * device (even if it belongs to group 1).
     */
    SampleApp_SendFlashMessage( SAMPLEAPP_FLASH_DURATION );
  }

  if ( keys & HAL_KEY_SW_2 )
  {
    /* The Flashr Command is sent to Group 1.
     * This key toggles this device in and out of group 1.
     * If this device doesn't belong to group 1, this application
     * will not receive the Flash command sent to group 1.
     */
    aps_Group_t *grp;
    grp = aps_FindGroup( SAMPLEAPP_ENDPOINT, SAMPLEAPP_FLASH_GROUP );
    if ( grp )
    {
      // Remove from the group
      aps_RemoveGroup( SAMPLEAPP_ENDPOINT, SAMPLEAPP_FLASH_GROUP );
    }
    else
    {
      // Add to the flash group
      aps_AddGroup( SAMPLEAPP_ENDPOINT, &SampleApp_Group );
    }
  }
}

/*********************************************************************
 * LOCAL FUNCTIONS
 */

/*********************************************************************
 * @fn      SampleApp_MessageMSGCB
 *
 * @brief   Data message processor callback.  This function processes
 *          any incoming data - probably from other devices.  So, based
 *          on cluster ID, perform the intended action.
 *
 * @param   none
 *
 * @return  none
 */
//协调器处理来自其他节点的数据包
void SampleApp_MessageMSGCB( afIncomingMSGPacket_t *pkt )
{
    uint16 flashTime;
    uint32 currentTime = osal_GetSystemClock();
    char tempBuffer[16];  // 用于温湿度数据
    int dataLen;

    switch ( pkt->clusterId )
    {
        case SAMPLEAPP_P2P_CLUSTERID:
            HalUARTWrite(0, "T&H:", 4);
            HalUARTWrite(0, pkt->cmd.Data, pkt->cmd.DataLength);
            HalUARTWrite(0, "\n", 1);
            
            dataLen = (pkt->cmd.DataLength < sizeof(tempBuffer)-1) ? pkt->cmd.DataLength : sizeof(tempBuffer)-1;
            memcpy(tempBuffer, pkt->cmd.Data, dataLen);
            tempBuffer[dataLen] = '\0';
            
           if (sscanf(tempBuffer, "%d %d", &tempwendu, &humishidu) == 2) {
              HalUARTWrite(0, "OK\n", 3);
              lastTempHumiRecvTime = currentTime;
              
             // 只有在状态变化时才发送在线状态
              if (!tempHumiNodeOnline) {
                  tempHumiNodeOnline = true;
                  esp8266_send_th_online(true);
              }
              
              esp8266_send_humi();
              esp8266_send_temp();
          }
          break;
 
        case SAMPLEAPP_SOIL_CLUSTERID:
        {
            char soilBuffer[16];  // 为土壤湿度单独定义缓冲区
            HalUARTWrite(0, "SOIL:", 6);
            HalUARTWrite(0, pkt->cmd.Data, pkt->cmd.DataLength);
            HalUARTWrite(0, "\n", 1);
            
            dataLen = (pkt->cmd.DataLength < sizeof(soilBuffer)-1) ? pkt->cmd.DataLength : sizeof(soilBuffer)-1;
            memcpy(soilBuffer, pkt->cmd.Data, dataLen);
            soilBuffer[dataLen] = '\0';
            
            if (sscanf(soilBuffer, "%d", &soilshidu) == 1) {
                HalUARTWrite(0, "OK\n", 3);
                lastSoilRecvTime = currentTime;
       
           // 只有在状态变化时才发送在线状态
            if (!soilNodeOnline) {
                soilNodeOnline = true;
                esp8266_send_s_online(true);
            }
            
            esp8266_send_soil();
            }
            break;
        }
        
        case SAMPLEAPP_PERIODIC_CLUSTERID:
            break;

        case SAMPLEAPP_FLASH_CLUSTERID:
            flashTime = BUILD_UINT16(pkt->cmd.Data[1], pkt->cmd.Data[2] );
            HalLedBlink( HAL_LED_4, 4, 50, (flashTime / 4) );
            break;
    }
}

/*********************************************************************
 * @fn      SampleApp_CheckNodeTimeout
 *
 * @brief   检查节点超时状态
 *
 * @param   none
 *
 * @return  none
 */
void SampleApp_CheckNodeTimeout( void )
{
  uint32 currentTime = osal_GetSystemClock();
  
  // 检查温湿度节点超时
 if (tempHumiNodeOnline && (currentTime - lastTempHumiRecvTime > SAMPLEAPP_NODE_TIMEOUT)) {
    tempHumiNodeOnline = false;
    
    HalUARTWrite(0, "TempHumi Node Timeout!\n", 22);
    esp8266_send_th_online(false);  // 只在状态变化时发送离线
  }
  
  // 检查土壤湿度节点超时
  if (soilNodeOnline && (currentTime - lastSoilRecvTime > SAMPLEAPP_NODE_TIMEOUT)) {
    soilNodeOnline = false;
    
    HalUARTWrite(0, "Soil Node Timeout!\n", 19);
    esp8266_send_s_online(false);  // 只在状态变化时发送离线
  }
}

/*********************************************************************
 * @fn      SampleApp_SendPeriodicMessage
 *
 * @brief   Send the periodic message.
 *
 * @param   none
 *
 * @return  none
 */
//广播进行测试和演示
void SampleApp_SendPeriodicMessage( void )
{
  if ( AF_DataRequest( &SampleApp_Periodic_DstAddr, &SampleApp_epDesc,
                       SAMPLEAPP_PERIODIC_CLUSTERID,
                       1,
                       (uint8*)&SampleAppPeriodicCounter,
                       &SampleApp_TransID,
                       AF_DISCV_ROUTE,
                       AF_DEFAULT_RADIUS ) == afStatus_SUCCESS )
  {
  }
  else
  {
    // Error occurred in request to send.
  }
}

/*********************************************************************
 * @fn      SampleApp_SendFlashMessage
 *
 * @brief   Send the flash message to group 1.
 *
 * @param   flashTime - in milliseconds
 *
 * @return  none
 */
void SampleApp_SendFlashMessage( uint16 flashTime )
{
  uint8 buffer[3];
  buffer[0] = (uint8)(SampleAppFlashCounter++);
  buffer[1] = LO_UINT16( flashTime );
  buffer[2] = HI_UINT16( flashTime );

  if ( AF_DataRequest( &SampleApp_Flash_DstAddr, &SampleApp_epDesc,
                       SAMPLEAPP_FLASH_CLUSTERID,
                       3,
                       buffer,
                       &SampleApp_TransID,
                       AF_DISCV_ROUTE,
                       AF_DEFAULT_RADIUS ) == afStatus_SUCCESS )
  {
  }
  else
  {
    // Error occurred in request to send.
  }
}

/*********************************************************************
 * @fn      SampleApp_Send_P2P_Message
 *
 * @brief   point to point.
 *
 * @param   none
 *
 * @return  none
 */
// 温湿度发送函数修改
void SampleApp_Send_P2P_Message( void )
{

    char temp[4], humidity[4], strTemp[9];
    DHT11();

    // 使用安全的字符串格式化
    temp[0] = wendu_shi + 0x30;
    temp[1] = wendu_ge + 0x30;
    temp[2] = '\0';
    humidity[0] = shidu_shi + 0x30;
    humidity[1] = shidu_ge + 0x30;
    humidity[2] = '\0';
    
    // 手动构建字符串
    strTemp[0] = temp[0];
    strTemp[1] = temp[1];
    strTemp[2] = ' ';
    strTemp[3] = humidity[0];
    strTemp[4] = humidity[1];
    strTemp[5] = '\0';
    
    HalUARTWrite(0, "T&H:", 4);
    HalUARTWrite(0, (uint8 *)strTemp, 5);
    HalUARTWrite(0, "\n",1);
    
    if ( AF_DataRequest( &SampleApp_P2P_DstAddr, &SampleApp_epDesc,
                       SAMPLEAPP_P2P_CLUSTERID,
                       5,
                       (uint8 *)strTemp,
                       &SampleApp_TransID,
                       AF_DISCV_ROUTE,
                       AF_DEFAULT_RADIUS ) == afStatus_SUCCESS )
    {
    }

}

// 土壤湿度发送函数修改
void SampleApp_Send_SOIL_Message( void )
{
  
    char soil[4], strSoil[4];
    uint16 soilValue = SoilMoisture_Read_Percentage();

    // 手动格式化字符串
    soil[0] = (soilValue / 10) + 0x30;
    soil[1] = (soilValue % 10) + 0x30;
    soil[2] = '\0';
    
    strSoil[0] = soil[0];
    strSoil[1] = soil[1];
    strSoil[2] = '\0';
    
    HalUARTWrite(0, "Soil:", 5);
    HalUARTWrite(0, (uint8 *)strSoil, 2);
    HalUARTWrite(0, "%\n", 2);

    if ( AF_DataRequest( &SampleApp_P2P_DstAddr, &SampleApp_epDesc,
                       SAMPLEAPP_SOIL_CLUSTERID,
                       2,
                       (uint8 *)strSoil,
                       &SampleApp_TransID,
                       AF_DISCV_ROUTE,
                       AF_DEFAULT_RADIUS ) == afStatus_SUCCESS )
    {
    }
  
}