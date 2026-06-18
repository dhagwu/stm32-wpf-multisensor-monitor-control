#include "drv_mpu6050.h"

#include "i2c.h"
#include "app_config.h"

#include <string.h>


#define MPU6050_REG_SMPLRT_DIV        0x19U
#define MPU6050_REG_CONFIG            0x1AU
#define MPU6050_REG_GYRO_CONFIG       0x1BU
#define MPU6050_REG_ACCEL_CONFIG      0x1CU
#define MPU6050_REG_INT_ENABLE        0x38U
#define MPU6050_REG_ACCEL_XOUT_H      0x3BU
#define MPU6050_REG_PWR_MGMT_1        0x6BU
#define MPU6050_REG_WHO_AM_I          0x75U

#define MPU6050_WHO_AM_I_VALUE        0x68U

#define MPU6050_I2C_TIMEOUT_MS        50U
#define MPU6050_RETRY_PERIOD_MS       1000U

#define MPU6050_SAMPLE_BUFFER_SIZE    14U

#define MPU6050_ACCEL_SENS_2G         16384L
#define MPU6050_GYRO_SENS_250DPS      131L


static MPU6050_State s_state = MPU6050_STATE_OFFLINE;

static MPU6050_Data s_data;

static bool s_online = false;
static bool s_new_sample = false;

static uint32_t s_last_sample_ms = 0U;
static uint32_t s_last_retry_ms = 0U;

static int16_t s_roll_offset_x100 = 0;
static int16_t s_pitch_offset_x100 = 0;

static int32_t s_gyro_x_offset_dps_x100 = 0;
static int32_t s_gyro_y_offset_dps_x100 = 0;
static int32_t s_gyro_z_offset_dps_x100 = 0;

static uint16_t s_i2c_addr = (uint16_t)(APP_MPU6050_I2C_ADDR_LOW << 1U);


static int32_t Abs32(int32_t value)
{
    return value < 0 ? -value : value;
}


static uint32_t ISqrt32(uint32_t value)
{
    uint32_t result = 0U;
    uint32_t bit = 1UL << 30U;

    while (bit > value)
    {
        bit >>= 2U;
    }

    while (bit != 0U)
    {
        if (value >= result + bit)
        {
            value -= result + bit;
            result = (result >> 1U) + bit;
        }
        else
        {
            result >>= 1U;
        }

        bit >>= 2U;
    }

    return result;
}


static int16_t CombineInt16(uint8_t high, uint8_t low)
{
    return (int16_t)(((uint16_t)high << 8U) | low);
}


static AppResult MPU6050_WriteReg(uint8_t reg, uint8_t value)
{
    HAL_StatusTypeDef status = HAL_I2C_Mem_Write(
        &hi2c1,
        s_i2c_addr,
        reg,
        I2C_MEMADD_SIZE_8BIT,
        &value,
        1U,
        MPU6050_I2C_TIMEOUT_MS
    );

    return status == HAL_OK ? APP_OK : APP_ERROR;
}


static AppResult MPU6050_ReadReg(uint8_t reg, uint8_t *value)
{
    if (value == NULL)
    {
        return APP_INVALID_PARAM;
    }

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        &hi2c1,
        s_i2c_addr,
        reg,
        I2C_MEMADD_SIZE_8BIT,
        value,
        1U,
        MPU6050_I2C_TIMEOUT_MS
    );

    return status == HAL_OK ? APP_OK : APP_ERROR;
}


static AppResult MPU6050_ReadBytes(uint8_t reg, uint8_t *buffer, uint16_t length)
{
    if (buffer == NULL || length == 0U)
    {
        return APP_INVALID_PARAM;
    }

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        &hi2c1,
        s_i2c_addr,
        reg,
        I2C_MEMADD_SIZE_8BIT,
        buffer,
        length,
        MPU6050_I2C_TIMEOUT_MS
    );

    return status == HAL_OK ? APP_OK : APP_ERROR;
}


static int16_t ConvertAccelRawToMg(int16_t raw)
{
    /*
     * ±2g 量程：
     *   16384 LSB = 1g = 1000mg
     */
    return (int16_t)(((int32_t)raw * 1000L) / MPU6050_ACCEL_SENS_2G);
}


static int32_t ConvertGyroRawToDpsX100(int16_t raw)
{
    /*
     * ±250dps 量程：
     *   131 LSB = 1 dps
     *
     * 转成 dps_x100：
     *   raw * 100 / 131
     */
    return ((int32_t)raw * 100L) / MPU6050_GYRO_SENS_250DPS;
}


static int16_t AtanApproxDegX100(uint32_t abs_y, uint32_t abs_x)
{
    /*
     * 固定点 atan 近似，避免使用 atan2f 和 libm。
     *
     * 近似公式：
     *   atan(r) ≈ r * (pi/4 + 0.273 * (1 - r))
     *
     * 输出单位：
     *   0.01°
     */

    if (abs_y == 0U && abs_x == 0U)
    {
        return 0;
    }

    if (abs_x == 0U)
    {
        return 9000;
    }

    if (abs_y == 0U)
    {
        return 0;
    }

    bool swapped = false;

    uint32_t numerator = abs_y;
    uint32_t denominator = abs_x;

    if (abs_y > abs_x)
    {
        numerator = abs_x;
        denominator = abs_y;
        swapped = true;
    }

    uint32_t r_q15 = (numerator << 15U) / denominator;

    /*
     * pi/4 = 45.00°
     * 0.273 rad ≈ 15.64°
     */
    int32_t one_minus_r_q15 = (int32_t)32768L - (int32_t)r_q15;

    int32_t correction_deg_x100 =
        4500L + ((1564L * one_minus_r_q15) / 32768L);

    int32_t angle = ((int32_t)r_q15 * correction_deg_x100) / 32768L;

    if (swapped)
    {
        angle = 9000L - angle;
    }

    if (angle < 0)
    {
        angle = 0;
    }

    if (angle > 9000)
    {
        angle = 9000;
    }

    return (int16_t)angle;
}


static int16_t Atan2ApproxDegX100(int32_t y, int32_t x)
{
    uint32_t abs_y = (uint32_t)Abs32(y);
    uint32_t abs_x = (uint32_t)Abs32(x);

    int16_t angle = AtanApproxDegX100(abs_y, abs_x);

    /*
     * 这里只需要姿态角 -90°~90° 的近似值。
     * 对于本项目的倾斜监测已经足够。
     */
    if (y < 0)
    {
        angle = (int16_t)(-angle);
    }

    return angle;
}


static void CalculateAngleAndVibration(void)
{
    int32_t ax = s_data.acc_x_mg;
    int32_t ay = s_data.acc_y_mg;
    int32_t az = s_data.acc_z_mg;

    uint32_t ay2_az2 = (uint32_t)(ay * ay + az * az);
    uint32_t gravity_plane = ISqrt32(ay2_az2);

    int16_t roll = Atan2ApproxDegX100(ay, az);
    int16_t pitch = Atan2ApproxDegX100(-ax, (int32_t)gravity_plane);

    s_data.roll_x100 = (int16_t)(roll - s_roll_offset_x100);
    s_data.pitch_x100 = (int16_t)(pitch - s_pitch_offset_x100);

    uint32_t magnitude_square =
        (uint32_t)(ax * ax + ay * ay + az * az);

    uint32_t magnitude_mg = ISqrt32(magnitude_square);

    int32_t vibration = (int32_t)magnitude_mg - 1000L;

    if (vibration < 0)
    {
        vibration = -vibration;
    }

    if (vibration > 65535L)
    {
        vibration = 65535L;
    }

    s_data.vibration_mg = (uint16_t)vibration;
}


void DRV_MPU6050_Init(void)
{
    memset(&s_data, 0, sizeof(s_data));

    s_state = MPU6050_STATE_OFFLINE;

    s_online = false;
    s_new_sample = false;

    s_last_sample_ms = HAL_GetTick();
    s_last_retry_ms = 0U;

    s_roll_offset_x100 = 0;
    s_pitch_offset_x100 = 0;

    s_gyro_x_offset_dps_x100 = 0;
    s_gyro_y_offset_dps_x100 = 0;
    s_gyro_z_offset_dps_x100 = 0;

    if (DRV_MPU6050_Configure() == APP_OK)
    {
        s_state = MPU6050_STATE_READY;
        s_online = true;
    }
    else
    {
        s_state = MPU6050_STATE_ERROR;
        s_online = false;
        s_last_retry_ms = HAL_GetTick();
    }
}


AppResult DRV_MPU6050_Detect(void)
{
    uint8_t who_am_i = 0U;

    AppResult result = MPU6050_ReadReg(MPU6050_REG_WHO_AM_I, &who_am_i);

    if (result != APP_OK)
    {
        s_online = false;
        s_state = MPU6050_STATE_ERROR;
        return result;
    }

    if (who_am_i != MPU6050_WHO_AM_I_VALUE)
    {
        s_online = false;
        s_state = MPU6050_STATE_ERROR;
        return APP_NOT_FOUND;
    }

    s_online = true;
    return APP_OK;
}


AppResult DRV_MPU6050_Configure(void)
{
    AppResult result;

    result = DRV_MPU6050_Detect();

    if (result != APP_OK)
    {
        return result;
    }

    /*
     * PWR_MGMT_1 = 0x00
     * 唤醒 MPU6050，使用内部 8MHz 时钟。
     */
    result = MPU6050_WriteReg(MPU6050_REG_PWR_MGMT_1, 0x00U);

    if (result != APP_OK)
    {
        s_online = false;
        s_state = MPU6050_STATE_ERROR;
        return result;
    }

    HAL_Delay(100U);

    /*
     * SMPLRT_DIV = 7
     * 采样率约 1kHz / (1 + 7) = 125Hz。
     */
    result = MPU6050_WriteReg(MPU6050_REG_SMPLRT_DIV, 0x07U);

    if (result != APP_OK)
    {
        s_online = false;
        s_state = MPU6050_STATE_ERROR;
        return result;
    }

    /*
     * CONFIG = 0x03
     * DLPF 配置，约 44Hz 加速度低通、42Hz 陀螺仪低通。
     */
    result = MPU6050_WriteReg(MPU6050_REG_CONFIG, 0x03U);

    if (result != APP_OK)
    {
        s_online = false;
        s_state = MPU6050_STATE_ERROR;
        return result;
    }

    /*
     * GYRO_CONFIG = 0x00
     * 陀螺仪量程 ±250°/s。
     */
    result = MPU6050_WriteReg(MPU6050_REG_GYRO_CONFIG, 0x00U);

    if (result != APP_OK)
    {
        s_online = false;
        s_state = MPU6050_STATE_ERROR;
        return result;
    }

    /*
     * ACCEL_CONFIG = 0x00
     * 加速度量程 ±2g。
     */
    result = MPU6050_WriteReg(MPU6050_REG_ACCEL_CONFIG, 0x00U);

    if (result != APP_OK)
    {
        s_online = false;
        s_state = MPU6050_STATE_ERROR;
        return result;
    }

    /*
     * INT_ENABLE = 0x00
     * 当前阶段不使用 MPU6050 中断。
     */
    result = MPU6050_WriteReg(MPU6050_REG_INT_ENABLE, 0x00U);

    if (result != APP_OK)
    {
        s_online = false;
        s_state = MPU6050_STATE_ERROR;
        return result;
    }

    s_online = true;
    s_state = MPU6050_STATE_READY;

    return APP_OK;
}


AppResult DRV_MPU6050_ReadSample(void)
{
    uint8_t buffer[MPU6050_SAMPLE_BUFFER_SIZE];

    memset(buffer, 0, sizeof(buffer));

    AppResult result = MPU6050_ReadBytes(
        MPU6050_REG_ACCEL_XOUT_H,
        buffer,
        MPU6050_SAMPLE_BUFFER_SIZE
    );

    if (result != APP_OK)
    {
        s_online = false;
        s_state = MPU6050_STATE_ERROR;
        return result;
    }

    s_data.raw_acc_x = CombineInt16(buffer[0], buffer[1]);
    s_data.raw_acc_y = CombineInt16(buffer[2], buffer[3]);
    s_data.raw_acc_z = CombineInt16(buffer[4], buffer[5]);

    /*
     * buffer[6], buffer[7] 是 MPU6050 内部温度，本项目暂时不用。
     */

    s_data.raw_gyro_x = CombineInt16(buffer[8], buffer[9]);
    s_data.raw_gyro_y = CombineInt16(buffer[10], buffer[11]);
    s_data.raw_gyro_z = CombineInt16(buffer[12], buffer[13]);

    s_data.acc_x_mg = ConvertAccelRawToMg(s_data.raw_acc_x);
    s_data.acc_y_mg = ConvertAccelRawToMg(s_data.raw_acc_y);
    s_data.acc_z_mg = ConvertAccelRawToMg(s_data.raw_acc_z);

    s_data.gyro_x_dps_x100 =
        ConvertGyroRawToDpsX100(s_data.raw_gyro_x) - s_gyro_x_offset_dps_x100;

    s_data.gyro_y_dps_x100 =
        ConvertGyroRawToDpsX100(s_data.raw_gyro_y) - s_gyro_y_offset_dps_x100;

    s_data.gyro_z_dps_x100 =
        ConvertGyroRawToDpsX100(s_data.raw_gyro_z) - s_gyro_z_offset_dps_x100;

    CalculateAngleAndVibration();

    s_online = true;
    s_state = MPU6050_STATE_READY;
    s_new_sample = true;

    return APP_OK;
}


void DRV_MPU6050_Task(void)
{
    uint32_t now = HAL_GetTick();

    if (s_state != MPU6050_STATE_READY)
    {
        if ((now - s_last_retry_ms) < MPU6050_RETRY_PERIOD_MS)
        {
            return;
        }

        s_last_retry_ms = now;

        if (DRV_MPU6050_Configure() == APP_OK)
        {
            s_state = MPU6050_STATE_READY;
            s_online = true;
        }

        return;
    }

    if ((now - s_last_sample_ms) < APP_TASK_IMU_SAMPLE_PERIOD_MS)
    {
        return;
    }

    s_last_sample_ms = now;

    if (DRV_MPU6050_ReadSample() != APP_OK)
    {
        s_last_retry_ms = now;
    }
}


AppResult DRV_MPU6050_CalibrateZero(void)
{
    AppResult result = DRV_MPU6050_ReadSample();

    if (result != APP_OK)
    {
        return result;
    }

    s_roll_offset_x100 = s_data.roll_x100;
    s_pitch_offset_x100 = s_data.pitch_x100;

    s_gyro_x_offset_dps_x100 = ConvertGyroRawToDpsX100(s_data.raw_gyro_x);
    s_gyro_y_offset_dps_x100 = ConvertGyroRawToDpsX100(s_data.raw_gyro_y);
    s_gyro_z_offset_dps_x100 = ConvertGyroRawToDpsX100(s_data.raw_gyro_z);

    return APP_OK;
}


bool DRV_MPU6050_IsOnline(void)
{
    return s_online;
}


bool DRV_MPU6050_HasNewSample(void)
{
    return s_new_sample;
}


void DRV_MPU6050_ClearNewSampleFlag(void)
{
    s_new_sample = false;
}


MPU6050_State DRV_MPU6050_GetState(void)
{
    return s_state;
}


const MPU6050_Data *DRV_MPU6050_GetData(void)
{
    return &s_data;
}


int16_t DRV_MPU6050_GetAccXMg(void)
{
    return s_data.acc_x_mg;
}


int16_t DRV_MPU6050_GetAccYMg(void)
{
    return s_data.acc_y_mg;
}


int16_t DRV_MPU6050_GetAccZMg(void)
{
    return s_data.acc_z_mg;
}


int32_t DRV_MPU6050_GetGyroXDpsX100(void)
{
    return s_data.gyro_x_dps_x100;
}


int32_t DRV_MPU6050_GetGyroYDpsX100(void)
{
    return s_data.gyro_y_dps_x100;
}


int32_t DRV_MPU6050_GetGyroZDpsX100(void)
{
    return s_data.gyro_z_dps_x100;
}


int16_t DRV_MPU6050_GetRollX100(void)
{
    return s_data.roll_x100;
}


int16_t DRV_MPU6050_GetPitchX100(void)
{
    return s_data.pitch_x100;
}


uint16_t DRV_MPU6050_GetVibrationMg(void)
{
    return s_data.vibration_mg;
}