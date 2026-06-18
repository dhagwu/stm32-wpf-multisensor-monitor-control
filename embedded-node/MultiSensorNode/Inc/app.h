#ifndef APP_H
#define APP_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "app_types.h"

void App_Init(void);

void App_Loop(void);

void App_SetMode(DeviceMode mode);

DeviceMode App_GetMode(void);

uint32_t App_GetSensorStatusMask(void);

uint32_t App_GetAlarmMask(void);

const TelemetryData *App_GetTelemetry(void);

void App_ClearAlarm(void);

void App_AcknowledgeAlarm(void);

void App_TriggerLocalAlarm(void);

AppResult App_CalibrateImu(void);

AppResult App_StartSelfTest(void);

bool App_IsSelfTestRunning(void);

const SelfTestResult *App_GetSelfTestResult(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_H */