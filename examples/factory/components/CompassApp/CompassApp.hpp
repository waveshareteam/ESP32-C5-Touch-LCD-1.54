#pragma once

#include "systems/phone/esp_brookesia_phone_app.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"

namespace esp_brookesia::apps {

class CompassApp : public systems::phone::App {
public:
    static CompassApp *requestInstance(bool use_status_bar = false, bool use_navigation_bar = false);
    ~CompassApp();

protected:
    CompassApp(bool use_status_bar, bool use_navigation_bar);
    bool init() override;
    bool run() override;
    bool back() override;
    bool close() override;
    bool deinit() override;
    bool pause() override;
    bool resume() override;

private:
    struct Calibration {
        float offset[3];
        float scale[3];
        bool valid;
    };

    static CompassApp *_instance;
    TaskHandle_t _task;
    volatile bool _running;
    volatile bool _recalibrate;
    lv_obj_t *_root;
    lv_obj_t *_needle;
    lv_obj_t *_heading_label;
    lv_obj_t *_status_label;
    lv_point_precise_t _needle_points[2];
    Calibration _calibration;
    float _filtered_sin;
    float _filtered_cos;
    bool _filter_ready;

    void createUi();
    void destroyUi();
    void sensorLoop();
    bool calibrate();
    float calculateHeading();
    bool loadCalibration();
    bool saveCalibration();
    void updateDisplay(float heading);
    static void taskEntry(void *arg);
    static void exitCallback(lv_event_t *event);
    static void calibrateCallback(lv_event_t *event);
};

} // namespace esp_brookesia::apps
