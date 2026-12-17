#pragma once

#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

enum {
    MOTION_SENSOR_CAP_ACCELEROMETER = 1U << 0,
    MOTION_SENSOR_CAP_GYROSCOPE     = 1U << 1,
    MOTION_SENSOR_CAP_MAGNETOMETER  = 1U << 2,
};

typedef struct {
    float x;
    float y;
    float z;
} motion_sensor_vector_t;

typedef struct {
    motion_sensor_vector_t acceleration_g;
    motion_sensor_vector_t angular_rate_dps;
} motion_sensor_imu_sample_t;

typedef struct {
    motion_sensor_vector_t magnetic_field_ut;
} motion_sensor_magnetic_sample_t;

/**
 * Initialize the board motion sensor hub. BMI270 currently supplies the
 * accelerometer and gyroscope. BMM350 can later be added behind this API
 * without coupling applications to either concrete sensor driver.
 */
esp_err_t motion_sensor_init(void);
esp_err_t motion_sensor_init_magnetometer(void);
uint32_t motion_sensor_get_capabilities(void);
esp_err_t motion_sensor_read_imu(motion_sensor_imu_sample_t *sample);
esp_err_t motion_sensor_read_magnetic(motion_sensor_magnetic_sample_t *sample);

#ifdef __cplusplus
}
#endif
