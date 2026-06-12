#ifndef __SOILMOISTURE_H__
#define __SOILMOISTURE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "ZComDef.h"

// º¯ÊýÉùÃ÷
void SoilMoisture_Init(void);
uint8 SoilMoisture_Read_Percentage(void);

#ifdef __cplusplus
}
#endif

#endif /* SOILMOISTURE_H */