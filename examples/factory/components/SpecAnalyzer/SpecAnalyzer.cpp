#include "SpecAnalyzer.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "bsp/esp-bsp.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "lvgl.h"

#ifdef ESP_UTILS_LOG_TAG
#undef ESP_UTILS_LOG_TAG
#endif
#define ESP_UTILS_LOG_TAG "BS:SpecAnalyzer"
#include "esp_lib_utils.h"

#define APP_NAME "Mic Spectrum"

LV_IMG_DECLARE(img_app_specanalyzer);

namespace esp_brookesia::apps {

SpecAnalyzer *SpecAnalyzer::_instance = nullptr;

SpecAnalyzer *SpecAnalyzer::requestInstance(bool use_status_bar, bool use_navigation_bar)
{
    if (_instance == nullptr) {
        _instance = new SpecAnalyzer(use_status_bar, use_navigation_bar);
    }
    return _instance;
}

SpecAnalyzer::SpecAnalyzer(bool use_status_bar, bool use_navigation_bar) :
    App(APP_NAME, &img_app_specanalyzer, true, use_status_bar, use_navigation_bar),
    _mic(nullptr),
    _audio_task(nullptr),
    _task_running(false),
    _root(nullptr),
    _level_label(nullptr),
    _ui_timer(nullptr),
    _levels_lock(portMUX_INITIALIZER_UNLOCKED)
{
    memset(_bars, 0, sizeof(_bars));
    memset(_samples, 0, sizeof(_samples));
    memset(_window, 0, sizeof(_window));
    memset(_fft, 0, sizeof(_fft));
    memset(_levels, 0, sizeof(_levels));
}

SpecAnalyzer::~SpecAnalyzer()
{
    close();
}

bool SpecAnalyzer::init()
{
    _mic = bsp_audio_codec_microphone_init();
    if (_mic == nullptr) {
        ESP_UTILS_LOGE("ES8311 microphone init failed");
        return false;
    }

    esp_err_t ret = dsps_fft2r_init_fc32(nullptr, CONFIG_DSP_MAX_FFT_SIZE);
    if (ret != ESP_OK) {
        ESP_UTILS_LOGE("FFT init failed: %s", esp_err_to_name(ret));
        return false;
    }
    dsps_wind_hann_f32(_window, N_SAMPLES);
    return true;
}

bool SpecAnalyzer::run()
{
    createUi();

    // The music player opens the shared ES8311/I2S device at 24 kHz stereo.
    // Reopening it here with another format is slow and closing it later also
    // breaks subsequent MP3 playback, so only reuse its already-open input.
    esp_codec_dev_set_in_gain(_mic, 36.0f);

    _task_running = true;
    if (xTaskCreate(audioTask, "mic_spectrum", 6144, this, 5, &_audio_task) != pdPASS) {
        _task_running = false;
        lv_label_set_text(_level_label, "Spectrum task failed");
    }
    return true;
}

bool SpecAnalyzer::back()
{
    return notifyCoreClosed();
}

bool SpecAnalyzer::close()
{
    _task_running = false;
    for (int i = 0; i < 50 && _audio_task != nullptr; ++i) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    if (_audio_task != nullptr) {
        vTaskDelete(_audio_task);
        _audio_task = nullptr;
    }
    destroyUi();
    return true;
}

bool SpecAnalyzer::deinit()
{
    close();
    dsps_fft2r_deinit_fc32();
    return true;
}

bool SpecAnalyzer::pause()
{
    return close();
}

bool SpecAnalyzer::resume()
{
    return run();
}

void SpecAnalyzer::audioTask(void *arg)
{
    auto *app = static_cast<SpecAnalyzer *>(arg);
    while (app->_task_running) {
        esp_err_t ret = esp_codec_dev_read(app->_mic, app->_samples, sizeof(app->_samples));
        if (ret != ESP_OK) {
            ESP_UTILS_LOGW("Microphone read failed: %s", esp_err_to_name(ret));
            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }
        app->processSamples();
    }
    app->_audio_task = nullptr;
    vTaskDelete(nullptr);
}

void SpecAnalyzer::processSamples()
{
    float mean = 0.0f;
    for (int i = 0; i < N_SAMPLES; ++i) {
        mean += static_cast<float>(_samples[i * AUDIO_CHANNELS]);
    }
    mean /= N_SAMPLES;

    for (int i = 0; i < N_SAMPLES; ++i) {
        _fft[2 * i] = ((static_cast<float>(_samples[i * AUDIO_CHANNELS]) - mean) / 32768.0f) * _window[i];
        _fft[2 * i + 1] = 0.0f;
    }

    dsps_fft2r_fc32(_fft, N_SAMPLES);
    dsps_bit_rev_fc32(_fft, N_SAMPLES);

    float next_levels[BAR_COUNT] = {};
    const float min_bin = 2.0f;
    const float max_bin = N_SAMPLES / 2.0f;
    for (int bar = 0; bar < BAR_COUNT; ++bar) {
        int first = static_cast<int>(min_bin * powf(max_bin / min_bin,
                                                    static_cast<float>(bar) / BAR_COUNT));
        int last = static_cast<int>(min_bin * powf(max_bin / min_bin,
                                                   static_cast<float>(bar + 1) / BAR_COUNT));
        first = std::clamp(first, 1, N_SAMPLES / 2 - 1);
        last = std::clamp(last, first + 1, N_SAMPLES / 2);

        float magnitude = 0.0f;
        for (int bin = first; bin < last; ++bin) {
            float real = _fft[2 * bin];
            float imag = _fft[2 * bin + 1];
            magnitude = std::max(magnitude, sqrtf(real * real + imag * imag));
        }
        float db = 20.0f * log10f(magnitude / (N_SAMPLES / 2) + 1e-8f);
        next_levels[bar] = std::clamp((db + 75.0f) / 65.0f, 0.0f, 1.0f);
    }

    portENTER_CRITICAL(&_levels_lock);
    for (int i = 0; i < BAR_COUNT; ++i) {
        float coefficient = next_levels[i] > _levels[i] ? 0.65f : 0.18f;
        _levels[i] += (next_levels[i] - _levels[i]) * coefficient;
    }
    portEXIT_CRITICAL(&_levels_lock);
}

void SpecAnalyzer::createUi()
{
    destroyUi();
    _root = lv_obj_create(lv_screen_active());
    lv_obj_set_size(_root, 240, 240);
    lv_obj_center(_root);
    lv_obj_set_style_bg_color(_root, lv_color_hex(0x050814), LV_PART_MAIN);
    lv_obj_set_style_border_width(_root, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(_root, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(_root, 0, LV_PART_MAIN);
    lv_obj_remove_flag(_root, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(_root);
    lv_label_set_text(title, "MIC SPECTRUM");
    lv_obj_set_style_text_color(title, lv_color_hex(0x7DEBFF), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 8, 7);

    lv_obj_t *exit_button = lv_button_create(_root);
    lv_obj_set_size(exit_button, 32, 26);
    lv_obj_align(exit_button, LV_ALIGN_TOP_RIGHT, -5, 3);
    lv_obj_set_style_radius(exit_button, 13, LV_PART_MAIN);
    lv_obj_set_style_bg_color(exit_button, lv_color_hex(0x26364D), LV_PART_MAIN);
    lv_obj_add_event_cb(exit_button, exitButtonCallback, LV_EVENT_CLICKED, this);
    lv_obj_t *exit_label = lv_label_create(exit_button);
    lv_label_set_text(exit_label, LV_SYMBOL_CLOSE);
    lv_obj_center(exit_label);

    lv_obj_t *plot = lv_obj_create(_root);
    lv_obj_set_size(plot, 228, 178);
    lv_obj_align(plot, LV_ALIGN_TOP_MID, 0, 30);
    lv_obj_set_style_bg_color(plot, lv_color_hex(0x091225), LV_PART_MAIN);
    lv_obj_set_style_border_color(plot, lv_color_hex(0x1E4160), LV_PART_MAIN);
    lv_obj_set_style_border_width(plot, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(plot, 4, LV_PART_MAIN);
    lv_obj_set_style_pad_all(plot, 4, LV_PART_MAIN);
    lv_obj_remove_flag(plot, LV_OBJ_FLAG_SCROLLABLE);

    for (int i = 0; i < BAR_COUNT; ++i) {
        _bars[i] = lv_bar_create(plot);
        lv_obj_set_size(_bars[i], 7, 164);
        lv_obj_align(_bars[i], LV_ALIGN_BOTTOM_LEFT, i * 9, 0);
        lv_bar_set_range(_bars[i], 0, 100);
        lv_bar_set_value(_bars[i], 2, LV_ANIM_OFF);
        lv_obj_set_style_bg_opa(_bars[i], LV_OPA_TRANSP, LV_PART_MAIN);
        uint16_t hue = 190 - (i * 150 / BAR_COUNT);
        lv_obj_set_style_bg_color(_bars[i], lv_color_hsv_to_rgb(hue, 90, 100), LV_PART_INDICATOR);
        lv_obj_set_style_radius(_bars[i], 2, LV_PART_INDICATOR);
    }

    _level_label = lv_label_create(_root);
    lv_label_set_text(_level_label, "47 Hz                        12 kHz");
    lv_obj_set_style_text_color(_level_label, lv_color_hex(0x8494A8), LV_PART_MAIN);
    lv_obj_align(_level_label, LV_ALIGN_BOTTOM_MID, 0, -8);

    _ui_timer = lv_timer_create(uiTimerCallback, 33, this);
}

void SpecAnalyzer::destroyUi()
{
    if (_ui_timer != nullptr) {
        lv_timer_delete(_ui_timer);
        _ui_timer = nullptr;
    }
    if (_root != nullptr) {
        lv_obj_delete(_root);
        _root = nullptr;
    }
    memset(_bars, 0, sizeof(_bars));
    _level_label = nullptr;
}

void SpecAnalyzer::uiTimerCallback(lv_timer_t *timer)
{
    auto *app = static_cast<SpecAnalyzer *>(lv_timer_get_user_data(timer));
    float levels[BAR_COUNT];
    portENTER_CRITICAL(&app->_levels_lock);
    memcpy(levels, app->_levels, sizeof(levels));
    portEXIT_CRITICAL(&app->_levels_lock);

    for (int i = 0; i < BAR_COUNT; ++i) {
        if (app->_bars[i] != nullptr) {
            lv_bar_set_value(app->_bars[i], std::max(2, static_cast<int>(levels[i] * 100.0f)), LV_ANIM_OFF);
        }
    }
}

void SpecAnalyzer::exitButtonCallback(lv_event_t *event)
{
    auto *app = static_cast<SpecAnalyzer *>(lv_event_get_user_data(event));
    if (app != nullptr) {
        app->notifyCoreClosed();
    }
}

} // namespace esp_brookesia::apps
