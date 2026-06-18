#ifndef BSP_BUZZER_H
#define BSP_BUZZER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "app_types.h"

void BSP_Buzzer_Init(void);

void BSP_Buzzer_On(void);

void BSP_Buzzer_Off(void);

void BSP_Buzzer_Beep(uint32_t duration_ms);

void BSP_Buzzer_AlarmOn(void);

void BSP_Buzzer_Task(void);

BuzzerState BSP_Buzzer_GetState(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_BUZZER_H */