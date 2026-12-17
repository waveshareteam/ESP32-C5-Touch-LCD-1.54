#include <Arduino.h>
#include "ESP_I2S.h"
#include "Wire.h"
#include "es8311.h"
#include "esp_check.h"
#include "music.h"

static const char *TAG = "audio_out";

#define I2S_SDOUT 3
#define I2S_DIN 1
#define I2S_BCLK 0
#define I2S_LRCK 2
#define I2S_MCLK -1

#define EXAMPLE_SAMPLE_RATE 22050
#define EXAMPLE_MCLK_MULTIPLE 256
#define EXAMPLE_MCLK_FREQ_HZ (EXAMPLE_SAMPLE_RATE * EXAMPLE_MCLK_MULTIPLE)
#define EXAMPLE_VOICE_VOLUME 70

#define I2C_SDA 27
#define I2C_SCL 26

#define IO_EXPANDER_ADDR 0x24
#define IO_EXPANDER_MODE_REG 0x02
#define IO_EXPANDER_OUTPUT_REG 0x03
#define IO_EXPANDER_LCD_RST 0
#define IO_EXPANDER_TP_RST 1
#define IO_EXPANDER_PA_CTRL 3

#define PCM_FRAMES 512

I2SClass i2s;

static uint8_t io_expander_output = 0;
static int16_t pcm_buffer[PCM_FRAMES * 2];
static uint32_t audio_pos = 0;

static bool io_expander_write(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(IO_EXPANDER_ADDR);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

static bool io_expander_init(void) {
  const uint8_t output_pins = (1 << IO_EXPANDER_LCD_RST) |
                              (1 << IO_EXPANDER_TP_RST) |
                              (1 << IO_EXPANDER_PA_CTRL);

  io_expander_output = output_pins;

  if (!io_expander_write(IO_EXPANDER_MODE_REG, output_pins)) {
    return false;
  }

  return io_expander_write(IO_EXPANDER_OUTPUT_REG, io_expander_output);
}

static void audio_pa_enable(bool enable) {
  if (enable) {
    io_expander_output |= (1 << IO_EXPANDER_PA_CTRL);
  } else {
    io_expander_output &= ~(1 << IO_EXPANDER_PA_CTRL);
  }

  if (io_expander_write(IO_EXPANDER_OUTPUT_REG, io_expander_output)) {
    Serial.printf("Audio PA %s on EXIO%d\r\n", enable ? "enabled" : "disabled", IO_EXPANDER_PA_CTRL);
  } else {
    Serial.println("Audio PA control failed: IO expander not found");
  }
}

static void fill_music_buffer(void) {
  for (int i = 0; i < PCM_FRAMES; i++) {
    int16_t sample = (int16_t)audio_data[audio_pos++];
    pcm_buffer[i * 2] = sample;
    pcm_buffer[i * 2 + 1] = sample;

    if (audio_pos >= AUDIO_SAMPLES) {
      audio_pos = 0;
    }
  }
}

static esp_err_t es8311_codec_init(void) {
  es8311_handle_t es_handle = es8311_create(I2C_NUM_0, ES8311_ADDRRES_0);
  ESP_RETURN_ON_FALSE(es_handle, ESP_FAIL, TAG, "es8311 create failed");

  const es8311_clock_config_t es_clk = {
    .mclk_inverted = false,
    .sclk_inverted = false,
    .mclk_from_mclk_pin = false,
    .mclk_frequency = EXAMPLE_MCLK_FREQ_HZ,
    .sample_frequency = EXAMPLE_SAMPLE_RATE
  };

  ESP_RETURN_ON_ERROR(es8311_init(es_handle, &es_clk, ES8311_RESOLUTION_16, ES8311_RESOLUTION_16), TAG, "es8311 init failed");
  ESP_RETURN_ON_ERROR(es8311_voice_volume_set(es_handle, EXAMPLE_VOICE_VOLUME, NULL), TAG, "set es8311 volume failed");
  ESP_RETURN_ON_ERROR(es8311_microphone_config(es_handle, false), TAG, "set es8311 microphone failed");

  return ESP_OK;
}

static bool setup_i2s(void) {
  i2s.setPins(I2S_BCLK, I2S_LRCK, I2S_SDOUT, I2S_DIN, I2S_MCLK);

  return i2s.begin(I2S_MODE_STD,
                   EXAMPLE_SAMPLE_RATE,
                   I2S_DATA_BIT_WIDTH_16BIT,
                   I2S_SLOT_MODE_STEREO,
                   I2S_STD_SLOT_BOTH);
}

void setup() {
  Serial.begin(115200);
  Serial.println("\r\nESP32-C5-Touch-LCD-1.54 ES8311 PCM audio out, no TF card");

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(400000);

  if (!io_expander_init()) {
    Serial.println("IO expander init failed, audio PA may stay disabled");
  }
  audio_pa_enable(false);

  esp_err_t codec_ret = es8311_codec_init();
  if (codec_ret != ESP_OK) {
    Serial.printf("ES8311 init failed: 0x%x\r\n", codec_ret);
    while (true) {
      delay(1000);
    }
  }

  if (!setup_i2s()) {
    Serial.println("Failed to initialize I2S bus!");
    while (true) {
      delay(1000);
    }
  }

  audio_pa_enable(true);
  Serial.println("I2S initialized, playing music.h PCM data");
}

void loop() {
  fill_music_buffer();
  size_t written = i2s.write((uint8_t *)pcm_buffer, sizeof(pcm_buffer));

  if (written != sizeof(pcm_buffer)) {
    Serial.printf("I2S write short: %u / %u bytes\r\n", (unsigned)written, (unsigned)sizeof(pcm_buffer));
  }
}
