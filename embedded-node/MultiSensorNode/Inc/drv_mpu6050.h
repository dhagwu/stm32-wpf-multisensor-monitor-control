#ifndef DRV_MPU6050_H
#define DRV_MPU6050_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#include "app_types.h"


typedef enum
{
    MPU6050_STATE_OFFLINE = 0,
    MPU6050_STATE_READY = 1,
    MPU6050_STATE_ERROR = 2
} MPU6050_State;


typedef struct
{
    int16_t raw_acc_x;
    int16_t raw_acc_y;
    int16_t raw_acc_z;

    int16_t raw_gyro_x;
    int16_t raw_gyro_y;
    int16_t raw_gyro_z;

    int16_t acc_x_mg;
    int16_t acc_y_mg;
    int16_t acc_z_mg;

    int32_t gyro_x_dps_x100;
    int32_t gyro_y_dps_x100;
    int32_t gyro_z_dps_x100;

    int16_t roll_x100;
    int16_t pitch_x100;

    uint16_t vibration_mg;
} MPU6050_Data;


void DRV_MPU6050_Init(void);

void DRV_MPU6050_Task(void);

AppResult DRV_MPU6050_Detect(void);

AppResult DRV_MPU6050_Configure(void);

AppResult DRV_MPU6050_ReadSample(void);

AppResult DRV_MPU6050_CalibrateZero(void);

bool DRV_MPU6050_IsOnline(void);

bool DRV_MPU6050_HasNewSample(void);

void DRV_MPU6050_ClearNewSampleFlag(void);

MPU6050_State DRV_MPU6050_GetState(void);

const MPU6050_Data *DRV_MPU6050_GetData(void);

int16_t DRV_MPU6050_GetAccXMg(void);

int16_t DRV_MPU6050_GetAccYMg(void);

int16_t DRV_MPU6050_GetAccZMg(void);

int32_t DRV_MPU6050_GetGyroXDpsX100(void);

int32_t DRV_MPU6050_GetGyroYDpsX100(void);

int32_t DRV_MPU6050_GetGyroZDpsX100(void);

int16_t DRV_MPU6050_GetRollX100(void);

int16_t DRV_MPU6050_GetPitchX100(void);

uint16_t DRV_MPU6050_GetVibrationMg(void);


#ifdef __cplusplus
}
#endif

#endif /* DRV_MPU6050_H */