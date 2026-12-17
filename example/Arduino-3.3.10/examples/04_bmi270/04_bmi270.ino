#include <Arduino.h>
#include "driver/i2c_master.h"
#include "esp_err.h"
#include "bmi270.h"

static constexpr gpio_num_t I2C_SDA = GPIO_NUM_27;
static constexpr gpio_num_t I2C_SCL = GPIO_NUM_26;

static i2c_master_bus_handle_t i2c_bus;
static bmi270_handle_t *sensor;

static bool init_i2c()
{
  i2c_master_bus_config_t bus_config = {};
  bus_config.i2c_port = I2C_NUM_0;
  bus_config.sda_io_num = I2C_SDA;
  bus_config.scl_io_num = I2C_SCL;
  bus_config.clk_source = I2C_CLK_SRC_DEFAULT;
  bus_config.glitch_ignore_cnt = 7;
  bus_config.flags.enable_internal_pullup = true;
  return i2c_new_master_bus(&bus_config, &i2c_bus) == ESP_OK;
}

static bool init_bmi270()
{
  const uint8_t addresses[] = {BMI270_I2C_ADDRESS_L, BMI270_I2C_ADDRESS_H};
  for (uint8_t address : addresses) {
    bmi270_driver_config_t driver = {};
    driver.addr = address;
    driver.interface = BMI270_USE_I2C;
    driver.i2c_bus = i2c_bus;
    if (bmi270_create(&driver, &sensor) == ESP_OK) {
      Serial.printf("BMI270 found at 0x%02X\n", address);
      break;
    }
  }
  if (!sensor) {
    return false;
  }

  bmi270_config_t config = {};
  config.acce_odr = BMI270_ACC_ODR_100_HZ;
  config.acce_range = BMI270_ACC_RANGE_4_G;
  config.gyro_odr = BMI270_GYR_ODR_100_HZ;
  config.gyro_range = BMI270_GYR_RANGE_1000_DPS;
  return bmi270_start(sensor, &config) == ESP_OK;
}

void setup()
{
  Serial.begin(115200);
  delay(1000);
  Serial.println("\nESP32-C5-Touch-LCD-1.54 BMI270 six-axis demo");

  if (!init_i2c()) {
    Serial.println("I2C init failed");
    while (true) delay(1000);
  }
  if (!init_bmi270()) {
    Serial.println("BMI270 init failed");
    while (true) delay(1000);
  }
}

void loop()
{
  float ax, ay, az, gx, gy, gz;
  esp_err_t ret1 = bmi270_get_acce_data(sensor, &ax, &ay, &az);
  esp_err_t ret2 = bmi270_get_gyro_data(sensor, &gx, &gy, &gz);
  if (ret1 == ESP_OK && ret2 == ESP_OK) {
    Serial.printf("ACC[g] X=%+.3f Y=%+.3f Z=%+.3f | GYR[dps] X=%+.2f Y=%+.2f Z=%+.2f\n",
                  ax, ay, az, gx, gy, gz);
  } else {
    Serial.printf("BMI270 read failed: acc=0x%x gyro=0x%x\n", ret1, ret2);
  }
  delay(200);
}
