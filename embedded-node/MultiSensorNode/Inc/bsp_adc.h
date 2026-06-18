#ifndef BSP_ADC_H
#define BSP_ADC_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "app_types.h"

void BSP_ADC_Init(void);

AppResult BSP_ADC_Sample(void);

void BSP_ADC_Task(void);

uint16_t BSP_ADC_GetRaw(void);

uint16_t BSP_ADC_GetPermille(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_ADC_H */