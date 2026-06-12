<img width="46" height="6" alt="image" src="https://github.com/user-attachments/assets/44c686f0-a1b0-46d5-aed3-7894fb93ce19" />智慧农业环境检测系统
项目简介
本项目是物联网工程课程设计作品，一套基于ZigBee、WiFi、云平台与微信小程序的智慧农业环境检测系统。系统使用CC2530搭建无线传感网络，搭配ESP8266模块完成数据传输，将温湿度、土壤湿度等农田环境数据上传至OneNET云平台，最终通过微信小程序实现远程查看与监控，形成完整的物联网应用链路。

系统可解决传统农业人工巡检数据滞后、管理缺乏数据支撑等问题，具备低功耗、组网稳定、部署简单、移动端访问便捷等特点，适用于农田、温室大棚等场景。

一、系统整体架构
项目采用感知层、传输层、云端层、应用层四层物联网架构。
<img width="1026" height="730" alt="屏幕截图 2026-06-12 120508" src="https://github.com/user-attachments/assets/5b52f8d2-d70f-41ef-a77a-085ce538c2c4" />


感知层：以CC2530为核心，搭载DHT11温湿度传感器、电容式土壤湿度传感器，定时采集环境数据，节点支持低功耗运行与断网重连。
传输层：采用ZigBee+ESP8266组合，协调器汇聚终端数据，通过串口转发至WiFi模块，完成协议转换后接入公网。
云端层：依托中国移动OneNET平台，实现设备管理、数据存储与接口对外开放。
应用层：微信小程序调用云端接口，完成数据可视化展示与设备状态查看。

二、硬件组成
硬件清单
主控芯片CC2530、DHT11温湿度传感器、电容式土壤湿度传感器、ESP8266 WiFi模块、串口调试助手。

硬件接线：土壤湿度传感器接入CC2530 P0_6引脚，配置为ADC模拟输入；DHT11接入P0_7引脚，配置为通用IO口；协调器双串口分别用于调试和连接ESP8266。
<img width="323" height="170" alt="image" src="https://github.com/user-attachments/assets/6888ec62-7f54-412c-95f4-5d8d0171cf7c" />
<img width="290" height="235" alt="image" src="https://github.com/user-attachments/assets/4f4db1bd-fa2f-4ae3-854a-b4c91d0cae6d" />

三、软件功能与流程
1. 终端节点程序
土壤湿度终端：硬件初始化、接入ZigBee网络、定时采集数据、无线发送至协调器循环运行。
<img width="155" height="496" alt="image" src="https://github.com/user-attachments/assets/4ea53cd5-d1fa-4628-b48b-7d5747dc5751" />


温湿度终端：完成组网后周期性采集DHT11数据，上报至协调器。
<img width="226" height="609" alt="image" src="https://github.com/user-attachments/assets/5a223c19-aecb-4472-97a4-e4060a246db2" />


 2. 协调器程序
完成系统与外设初始化，创建ZigBee网络，接收终端数据并分类解析，调用WiFi指令将数据上传至云平台。
<img width="286" height="481" alt="image" src="https://github.com/user-attachments/assets/2572a0d2-8452-47c2-a318-57648dab3f8e" />


3. 云平台与小程序
OneNET平台采用MQTT协议接入，定义对应数据点位，存储所有采集数据。
微信小程序对接平台接口，实现数据实时展示、状态查看功能。
<img width="403" height="242" alt="image" src="https://github.com/user-attachments/assets/1b801926-eb71-4ddd-bde8-d120e59555cc" />


四、核心代码
CC2530 ADC引脚配置
```c
P0SEL |= 0x40;
P0DIR &= ~0x40;
APCFG |= 0x40;
ADCCFG |= 0x40;
ADCCON1 = 0x30;
ADCCON3 = 0xB6;
```

ZigBee数据发送函数
```c
if ( AF_DataRequest( &SampleApp_SOIL_DstAddr, &SampleApp_epDesc,
SAMPLEAPP_SOIL_CLUSTERID,
2,
(uint8 *)strSoil,
&SampleApp_TransID,
AF_DISCV_ROUTE,
AF_DEFAULT_RADIUS ) == afStatus_SUCCESS ){ }
```

协调器数据解析
```c
switch(pkt->clusterId) {
  case SAMPLEAPP_TH_CLUSTERID:
    if(sscanf((char*)pkt->cmd.Data, "%d %d", &Temperature, &AirHumidity) == 2) {
      Wi_Fi_SEND_TH_HUMI();
    }
    break;
  case SAMPLEAPP_SOIL_CLUSTERID:
    if(sscanf((char*)pkt->cmd.Data, "%d", &SoilMoisture) == 1) {
      Wi_Fi_SEND_SOIL();
    }
    break;
}
```

ESP8266联网指令
```c
#define CWJAP "AT+CWJAP=\"chx\",\"12345678\"\r\n"
#define MQTTUSERCFG "AT+MQTTUSERCFG=0,1,\"ESP8266\",\"eCBf6866Ij\",\"version=2018-10-31...\",0,0,\"\"\r\n"
```

五、运行效果与测试结果
传感器采集数据精度符合农业监测标准，ZigBee网络组网稳定，断网后可自动重连。整套数据链路从传感器采集、无线传输、云端存储到小程序展示全程运行正常，无数据丢失与乱码问题。

硬件实物、调试日志、平台与小程序运行效果展示：
<img width="198" height="118" alt="image" src="https://github.com/user-attachments/assets/c5043527-73a5-4023-b44b-5835110d4ad7" />
<img width="92" height="203" alt="image" src="https://github.com/user-attachments/assets/fa5aa014-f0f8-4ffb-819e-6908f00ee65a" />
<img width="415" height="311" alt="image" src="https://github.com/user-attachments/assets/5fe33a4b-6f2d-44a7-9334-e70508ba1139" />
<img width="119" height="182" alt="image" src="https://github.com/user-attachments/assets/4dba671c-34bd-4d2d-97f5-2ee7f8f68547" />


六、运行环境与依赖
硬件：CC2530开发板、各类传感器、ESP8266模块、USB转串口工具。
软件：IAR for 8051、ZStack-2.5.1a协议栈、串口调试助手、微信开发者工具。
网络：设备可正常连接WiFi并访问外网。

七、项目总结
本项目完整实现智慧农业环境监测物联网系统，综合运用无线组网、串口通信、模数采样、物联网协议、云平台对接与小程序开发等技术。系统架构简洁、扩展性强，开发过程中解决了传感器读取异常、节点掉线、串口冲突、云平台上报失败等问题，具备良好的学习与实践参考价值。

八、文件目录
```
智慧农业检测系统/
├── ZStack-2.5.1a/
├── 微信小程序/
├── 课程设计论文/
├── 相关截图/
└── README.md
```

使用提示
1. 烧录程序前检查硬件接线，防止模块损坏。
2. 根据自身网络信息，修改代码内WiFi名称、密码以及OneNET平台鉴权参数。
3. 小程序需替换对应平台ID、Token等信息才可正常使用。
