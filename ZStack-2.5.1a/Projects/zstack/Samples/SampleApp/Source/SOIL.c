#include <ioCC2530.h>
#include "OnBoard.h"
#include "SOIL.h"

// 土壤湿度传感器初始化（使用P0.6引脚）
void SoilMoisture_Init(void)
{
// 1. 配置IO口
    P0SEL |= 0x40;     // P0.6作为外设功能(ADC)
    P0DIR &= ~0x40;    // 确保设置为输入
    APCFG |= 0x40;     // 使能P0.6模拟功能
    
    // 2. 完整配置ADC
    ADCCFG |= 0x40;    // 配置P0.6为ADC输入
    
    // 3. 配置ADC控制寄存器
    ADCCON1 = 0x30;    // STOP模式，手动启动
    ADCCON2 = 0x00;    // 不使用DMA
    ADCCON3 = 0xB6;    // AVDD5参考电压, 12位分辨率, 通道6(P0.6)
}

// 读取土壤湿度百分比（0-100%）
uint8 SoilMoisture_Read_Percentage(void)
{
     uint16 adc_value;
    
    // 启动ADC转换
    ADCCON3 = 0xB6;    // AVDD5参考电压, 12位分辨率, 通道6(P0.6)
    ADCCON1 |= 0x40;   // 启动转换 (START)
    
    // 等待转换完成 - 重要！
    while (!(ADCCON1 & 0x80)); // 等待EOC位变为1
    
    // 读取12位ADC值
    adc_value = ADCL;
    adc_value |= (uint16)(ADCH & 0x0F) << 8; // ADCH只有低4位有效
    
    // 转换为0-1023范围（12位转10位）
    adc_value = adc_value >> 2;
    
    
    // 土壤湿度映射：ADC值越高，湿度越低
    if (adc_value >= 1023) return 0;
    if (adc_value <= 0) return 100;
    
    uint8 moisture = (1023 - adc_value) * 100 / 1023;
    
    return moisture;
}