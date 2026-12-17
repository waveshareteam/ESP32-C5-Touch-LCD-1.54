#include "ImuBall.hpp"

#include <algorithm>
#include <cmath>
#include "bsp/esp-bsp.h"
#include "esp_log.h"
#include "motion_sensor.h"

LV_IMG_DECLARE(img_app_qmi8658ball);

namespace esp_brookesia::apps {

static const char *TAG = "ImuBall";
ImuBall *ImuBall::_instance = nullptr;

ImuBall *ImuBall::requestInstance(bool use_status_bar, bool use_navigation_bar)
{
    if (_instance == nullptr) {
        _instance = new ImuBall(use_status_bar, use_navigation_bar);
    }
    return _instance;
}

ImuBall::ImuBall(bool use_status_bar, bool use_navigation_bar)
    : App("Gravity Ball", &img_app_qmi8658ball, true, use_status_bar, use_navigation_bar),
      _task(nullptr), _running(false), _root(nullptr), _ball(nullptr), _status(nullptr),
      _area({0}), _bias_x(0), _bias_y(0)
{
}

ImuBall::~ImuBall()
{
    close();
}

bool ImuBall::init()
{
    esp_err_t ret = motion_sensor_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "BMI270 initialization failed: %s", esp_err_to_name(ret));
        return false;
    }
    return true;
}

bool ImuBall::run()
{
    _area = getVisualArea();
    createUi();
    _running = true;
    if (xTaskCreate(taskEntry, "imu_ball", 4096, this, 4, &_task) != pdPASS) {
        _running = false;
        lv_label_set_text(_status, "Sensor task failed");
    }
    return true;
}

bool ImuBall::back()
{
    return notifyCoreClosed();
}

bool ImuBall::close()
{
    _running = false;
    for (int i = 0; i < 10 && _task != nullptr; ++i) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    if (_task != nullptr) {
        vTaskDelete(_task);
        _task = nullptr;
    }
    destroyUi();
    return true;
}

bool ImuBall::deinit()
{
    return close();
}

bool ImuBall::pause()
{
    return close();
}

bool ImuBall::resume()
{
    return run();
}

void ImuBall::createUi()
{
    destroyUi();
    _root = lv_obj_create(lv_screen_active());
    lv_obj_set_size(_root, 240, 240);
    lv_obj_center(_root);
    lv_obj_set_style_bg_color(_root, lv_color_hex(0x07111D), 0);
    lv_obj_set_style_border_width(_root, 0, 0);
    lv_obj_set_style_radius(_root, 0, 0);
    lv_obj_set_style_pad_all(_root, 0, 0);
    lv_obj_remove_flag(_root, LV_OBJ_FLAG_SCROLLABLE);

    _status = lv_label_create(_root);
    lv_label_set_text(_status, "Keep level - calibrating...");
    lv_obj_set_style_text_color(_status, lv_color_hex(0xA9C9DC), 0);
    lv_obj_align(_status, LV_ALIGN_TOP_LEFT, 8, 9);

    lv_obj_t *exit_button = lv_button_create(_root);
    lv_obj_set_size(exit_button, 32, 28);
    lv_obj_align(exit_button, LV_ALIGN_TOP_RIGHT, -5, 4);
    lv_obj_add_event_cb(exit_button, exitCallback, LV_EVENT_CLICKED, this);
    lv_obj_t *exit_label = lv_label_create(exit_button);
    lv_label_set_text(exit_label, LV_SYMBOL_CLOSE);
    lv_obj_center(exit_label);

    _ball = lv_obj_create(_root);
    lv_obj_set_size(_ball, BALL_RADIUS * 2, BALL_RADIUS * 2);
    lv_obj_set_style_radius(_ball, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(_ball, lv_color_hex(0x35D5FF), 0);
    lv_obj_set_style_border_color(_ball, lv_color_hex(0xE9FBFF), 0);
    lv_obj_set_style_border_width(_ball, 2, 0);
    lv_obj_set_style_shadow_color(_ball, lv_color_hex(0x35D5FF), 0);
    lv_obj_set_style_shadow_width(_ball, 12, 0);
    lv_obj_remove_flag(_ball, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(_ball, LV_OBJ_FLAG_HIDDEN);
}

void ImuBall::destroyUi()
{
    if (_root != nullptr) {
        lv_obj_delete(_root);
        _root = nullptr;
    }
    _ball = nullptr;
    _status = nullptr;
}

void ImuBall::sensorLoop()
{
    float sum_x = 0;
    float sum_y = 0;
    int valid = 0;
    motion_sensor_imu_sample_t sample = {};

    for (int i = 0; i < CALIBRATION_SAMPLES && _running; ++i) {
        if (motion_sensor_read_imu(&sample) == ESP_OK) {
            sum_x += sample.acceleration_g.x;
            sum_y += sample.acceleration_g.y;
            ++valid;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    if (!_running) {
        _task = nullptr;
        vTaskDelete(nullptr);
        return;
    }
    if (valid == 0) {
        bsp_display_lock(pdMS_TO_TICKS(50));
        lv_label_set_text(_status, "BMI270 read failed");
        bsp_display_unlock();
        _task = nullptr;
        vTaskDelete(nullptr);
        return;
    }
    _bias_x = sum_x / valid;
    _bias_y = sum_y / valid;

    const int width = _area.x2 - _area.x1 + 1;
    const int height = _area.y2 - _area.y1 + 1;
    float pos_x = width * 0.5f;
    float pos_y = height * 0.5f;
    float vel_x = 0;
    float vel_y = 0;

    bsp_display_lock(pdMS_TO_TICKS(50));
    lv_label_set_text(_status, "BMI270 Gravity Ball");
    lv_obj_clear_flag(_ball, LV_OBJ_FLAG_HIDDEN);
    bsp_display_unlock();

    while (_running) {
        if (motion_sensor_read_imu(&sample) == ESP_OK) {
            // The BMI270 is mounted with its X/Y axes rotated relative to the
            // display, so map sensor Y to screen X and sensor X to screen Y.
            float ax = sample.acceleration_g.y - _bias_y;
            float ay = sample.acceleration_g.x - _bias_x;
            if (fabsf(ax) < 0.025f) ax = 0;
            if (fabsf(ay) < 0.025f) ay = 0;

            vel_x = (vel_x + ax * 1.5f) * 0.94f;
            vel_y = (vel_y + ay * 1.5f) * 0.94f;
            pos_x += vel_x;
            pos_y += vel_y;

            const float min_x = BALL_RADIUS;
            const float max_x = width - BALL_RADIUS;
            const float min_y = 38 + BALL_RADIUS;
            const float max_y = height - BALL_RADIUS;
            if (pos_x < min_x || pos_x > max_x) {
                pos_x = std::clamp(pos_x, min_x, max_x);
                vel_x *= -0.55f;
            }
            if (pos_y < min_y || pos_y > max_y) {
                pos_y = std::clamp(pos_y, min_y, max_y);
                vel_y *= -0.55f;
            }

            if (bsp_display_lock(pdMS_TO_TICKS(20)) == ESP_OK) {
                lv_obj_set_pos(_ball,
                               static_cast<int>(pos_x) - BALL_RADIUS,
                               static_cast<int>(pos_y) - BALL_RADIUS);
                bsp_display_unlock();
            }
        }
        vTaskDelay(pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
    }
    _task = nullptr;
    vTaskDelete(nullptr);
}

void ImuBall::taskEntry(void *arg)
{
    static_cast<ImuBall *>(arg)->sensorLoop();
}

void ImuBall::exitCallback(lv_event_t *event)
{
    auto *app = static_cast<ImuBall *>(lv_event_get_user_data(event));
    if (app != nullptr) {
        app->notifyCoreClosed();
    }
}

} // namespace esp_brookesia::apps
