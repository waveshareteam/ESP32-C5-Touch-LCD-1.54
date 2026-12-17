#include "rtc_bsp.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void setup()
{
  Serial.begin(115200);
  delay(1000);
  Serial.println("\nESP32-C5-Touch-LCD-1.54 PCF85063A RTC demo");

  rtc_init();
  RtcDateTime_t now = i2c_rtc_get();
  if (now.year < 2025 || now.month == 0 || now.day == 0) {
    i2c_rtc_setTime(2025, 1, 1, 12, 0, 0);
  }
  xTaskCreatePinnedToCore(i2c_rtc_loop_task, "i2c_rtc_loop_task", 3 * 1024, NULL, 2, NULL, 0);
}

void loop()
{
  delay(1000);
}
