#ifndef APP_SELFTEST_H
#define APP_SELFTEST_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include "app_types.h"


#define SELFTEST_RESULT_LED_FAIL       0x00000001U
#define SELFTEST_RESULT_BUZZER_FAIL    0x00000002U
#define SELFTEST_RESULT_ADC_FAIL       0x00000004U
#define SELFTEST_RESULT_DS18B20_FAIL   0x00000008U
#define SELFTEST_RESULT_MPU6050_FAIL   0x00000010U
#define SELFTEST_RESULT_UART_FAIL      0x00000020U


void AppSelfTest_Init(void);

AppResult AppSelfTest_Start(void);

void AppSelfTest_Task(void);

bool AppSelfTest_IsRunning(void);

bool AppSelfTest_HasFinished(void);

void AppSelfTest_ClearFinishedFlag(void);

const SelfTestResult *AppSelfTest_GetResult(void);


#ifdef __cplusplus
}
#endif

#endif /* APP_SELFTEST_H */