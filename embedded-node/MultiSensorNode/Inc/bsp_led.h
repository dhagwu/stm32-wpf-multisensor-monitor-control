#ifndef BSP_LED_H
#define BSP_LED_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "app_types.h"

void BSP_LED_Init(void);

AppResult BSP_LED_SetState(LedChannel channel, LedState state);

AppResult BSP_LED_SetBrightness(LedChannel channel, uint16_t brightness_permille);

void BSP_LED_ToggleHeartbeat(void);

void BSP_LED_Task(void);

void BSP_LED_AllOff(void);

uint16_t BSP_LED_GetLedMask(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_LED_H */