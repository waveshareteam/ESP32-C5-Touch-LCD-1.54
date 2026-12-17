#include <Arduino.h>
#include <Wire.h>
#include "rtc_bsp.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#ifndef SENSOR_SDA
#define SENSOR_SDA 27
#endif

#ifndef SENSOR_SCL
#define SENSOR_SCL 26
#endif

static SensorPCF85063 rtc;

void rtc_init(void)
{
  if (!rtc.begin(Wire, SENSOR_SDA, SENSOR_SCL)) {
    Serial.println("Failed to find PCF85063 - check your wiring!");
    while (true) {
      delay(1000);
    }
  }
}

void i2c_rtc_setTime(uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second)
{
  rtc.setDateTime(year, month, day, hour, minute, second);
}

RtcDateTime_t i2c_rtc_get(void)
{
  RtcDateTime_t time = {};
  RTC_DateTime datetime = rtc.getDateTime();
  time.year = datetime.getYear();
  time.month = datetime.getMonth();
  time.day = datetime.getDay();
  time.hour = datetime.getHour();
  time.minute = datetime.getMinute();
  time.second = datetime.getSecond();
  time.week = datetime.getWeek();
  return time;
}

void i2c_rtc_loop_task(void *arg)
{
  (void)arg;
  for (;;) {
    RtcDateTime_t now = i2c_rtc_get();
    Serial.printf("%04u/%02u/%02u %02u:%02u:%02u week=%u\n",
                  now.year, now.month, now.day, now.hour, now.minute, now.second, now.week);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}
