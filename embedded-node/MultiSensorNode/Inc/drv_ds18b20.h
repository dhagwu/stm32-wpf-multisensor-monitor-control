#ifndef DRV_DS18B20_H
#define DRV_DS18B20_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#include "app_types.h"


typedef enum
{
    DS18B20_STATE_IDLE = 0,
    DS18B20_STATE_CONVERTING = 1,
    DS18B20_STATE_ERROR = 2
} DS18B20_State;


void DRV_DS18B20_Init(void);

void DRV_DS18B20_Task(void);

AppResult DRV_DS18B20_StartConversion(void);

AppResult DRV_DS18B20_ReadTemperature(void);

bool DRV_DS18B20_IsOnline(void);

bool DRV_DS18B20_HasNewSample(void);

void DRV_DS18B20_ClearNewSampleFlag(void);

int16_t DRV_DS18B20_GetTemperatureX100(void);

DS18B20_State DRV_DS18B20_GetState(void);


#ifdef __cplusplus
}
#endif

#endif /* DRV_DS18B20_H */