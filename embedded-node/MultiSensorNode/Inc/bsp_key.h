#ifndef BSP_KEY_H
#define BSP_KEY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include "app_types.h"

void BSP_Key_Init(void);

void BSP_Key_Task(void);

uint16_t BSP_Key_GetMask(void);

bool BSP_Key_PopEvent(KeyEvent *event);

void BSP_Key_ClearEvents(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_KEY_H */