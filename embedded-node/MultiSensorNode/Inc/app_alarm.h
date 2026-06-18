#ifndef APP_ALARM_H
#define APP_ALARM_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#include "app_types.h"


typedef struct
{
    uint32_t active_mask;
    uint32_t newly_active_mask;
    uint32_t recovered_mask;
    uint32_t acknowledged_mask;
    uint32_t unacknowledged_mask;
} AppAlarmStatus;


void AppAlarm_Init(void);

uint32_t AppAlarm_Update(const TelemetryData *telemetry,
                         const DeviceConfig *config,
                         const CommStats *comm_stats);

void AppAlarm_Acknowledge(void);

void AppAlarm_ClearAll(void);

void AppAlarm_TriggerLocal(void);

uint32_t AppAlarm_GetActiveMask(void);

uint32_t AppAlarm_GetNewlyActiveMask(void);

uint32_t AppAlarm_GetRecoveredMask(void);

uint32_t AppAlarm_GetAcknowledgedMask(void);

uint32_t AppAlarm_GetUnacknowledgedMask(void);

bool AppAlarm_HasActiveAlarm(void);

bool AppAlarm_HasUnacknowledgedAlarm(void);

AppAlarmStatus AppAlarm_GetStatus(void);

const char *AppAlarm_MaskToEventCode(uint32_t alarm_bit);


#ifdef __cplusplus
}
#endif

#endif /* APP_ALARM_H */