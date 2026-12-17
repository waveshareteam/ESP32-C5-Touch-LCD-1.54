#pragma once

#include "systems/phone/esp_brookesia_phone_app.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"

namespace esp_brookesia::apps {

class ImuBall : public systems::phone::App {
public:
    static ImuBall *requestInstance(bool use_status_bar = false, bool use_navigation_bar = false);
    ~ImuBall();

protected:
    ImuBall(bool use_status_bar, bool use_navigation_bar);
    bool init() override;
    bool run() override;
    bool back() override;
    bool close() override;
    bool deinit() override;
    bool pause() override;
    bool resume() override;

private:
    static constexpr int BALL_RADIUS = 16;
    static constexpr int SAMPLE_PERIOD_MS = 25;
    static constexpr int CALIBRATION_SAMPLES = 80;

    static ImuBall *_instance;
    TaskHandle_t _task;
    volatile bool _running;
    lv_obj_t *_root;
    lv_obj_t *_ball;
    lv_obj_t *_status;
    lv_area_t _area;
    float _bias_x;
    float _bias_y;

    void createUi();
    void destroyUi();
    void sensorLoop();
    static void taskEntry(void *arg);
    static void exitCallback(lv_event_t *event);
};

} // namespace esp_brookesia::apps
