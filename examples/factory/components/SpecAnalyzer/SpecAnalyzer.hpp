#pragma once

#include "systems/phone/esp_brookesia_phone_app.hpp"
#include "esp_codec_dev.h"
#include "esp_dsp.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace esp_brookesia::apps {

class SpecAnalyzer : public systems::phone::App {
public:
    static SpecAnalyzer *requestInstance(bool use_status_bar = false, bool use_navigation_bar = false);
    ~SpecAnalyzer();

protected:
    SpecAnalyzer(bool use_status_bar, bool use_navigation_bar);

    bool run(void) override;
    bool back(void) override;
    bool close(void) override;
    bool init(void) override;
    bool deinit(void) override;
    bool pause(void) override;
    bool resume(void) override;

private:
    static constexpr int SAMPLE_RATE = 24000;
    static constexpr int AUDIO_CHANNELS = 2;
    static constexpr int N_SAMPLES = 512;
    static constexpr int BAR_COUNT = 24;

    static SpecAnalyzer *_instance;

    esp_codec_dev_handle_t _mic;
    TaskHandle_t _audio_task;
    volatile bool _task_running;

    lv_obj_t *_root;
    lv_obj_t *_bars[BAR_COUNT];
    lv_obj_t *_level_label;
    lv_timer_t *_ui_timer;

    int16_t _samples[N_SAMPLES * AUDIO_CHANNELS];
    float _window[N_SAMPLES];
    float _fft[N_SAMPLES * 2];
    float _levels[BAR_COUNT];
    portMUX_TYPE _levels_lock;

    static void audioTask(void *arg);
    static void uiTimerCallback(lv_timer_t *timer);
    static void exitButtonCallback(lv_event_t *event);
    void processSamples();
    void createUi();
    void destroyUi();
};

} // namespace esp_brookesia::apps
