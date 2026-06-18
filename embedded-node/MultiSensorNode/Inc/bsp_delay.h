#ifndef BSP_DELAY_H
#define BSP_DELAY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

void BSP_Delay_Init(void);

void BSP_DelayUs(uint32_t us);

#ifdef __cplusplus
}
#endif

#endif /* BSP_DELAY_H */