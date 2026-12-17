#include "CompassApp.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include "bsp/esp-bsp.h"
#include "esp_log.h"
#include "motion_sensor.h"
#include "nvs.h"

LV_IMG_DECLARE(img_app_compass);

namespace esp_brookesia::apps {

static const char *TAG = "CompassApp";
static constexpr float PI = 3.14159265358979323846f;
static constexpr char NVS_NAMESPACE[] = "compass_cal";
static constexpr char NVS_KEY[] = "cal_v1";

CompassApp *CompassApp::_instance = nullptr;

CompassApp *CompassApp::requestInstance(bool use_status_bar, bool use_navigation_bar)
{
    if (_instance == nullptr) {
        _instance = new CompassApp(use_status_bar, use_navigation_bar);
    }
    return _instance;
}

CompassApp::CompassApp(bool use_status_bar, bool use_navigation_bar)
    : App("Compass", &img_app_compass, true, use_status_bar, use_navigation_bar),
      _task(nullptr), _running(false), _recalibrate(false), _root(nullptr),
      _needle(nullptr), _heading_label(nullptr), _status_label(nullptr),
      _needle_points{{120, 120}, {120, 52}},
      _calibration{{0, 0, 0}, {1, 1, 1}, false},
      _filtered_sin(0), _filtered_cos(1), _filter_ready(false)
{
}

CompassApp::~CompassApp()
{
    close();
}

bool CompassApp::init()
{
    loadCalibration();
    return true;
}

bool CompassApp::run()
{
    createUi();
    esp_err_t imu = motion_sensor_init();
    esp_err_t mag = motion_sensor_init_magnetometer();
    if (imu != ESP_OK || mag != ESP_OK) {
        lv_label_set_text(_status_label, "BMI270 / BMM350 unavailable");
        return true;
    }
    _running = true;
    _recalibrate = !_calibration.valid;
    if (xTaskCreate(taskEntry, "compass", 5120, this, 4, &_task) != pdPASS) {
        _running = false;
        lv_label_set_text(_status_label, "Compass task failed");
    }
    return true;
}

bool CompassApp::back()
{
    return notifyCoreClosed();
}

bool CompassApp::close()
{
    _running = false;
    for (int i = 0; i < 15 && _task != nullptr; ++i) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    if (_task != nullptr) {
        vTaskDelete(_task);
        _task = nullptr;
    }
    destroyUi();
    return true;
}

bool CompassApp::deinit() { return close(); }
bool CompassApp::pause() { return close(); }
bool CompassApp::resume() { return run(); }

void CompassApp::createUi()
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

    const struct { const char *text; int x; int y; uint32_t color; } marks[] = {
        {"N", 112, 38, 0xFF5757}, {"E", 204, 112, 0xD5E7F0},
        {"S", 113, 198, 0xD5E7F0}, {"W", 24, 112, 0xD5E7F0},
    };
    for (const auto &mark : marks) {
        lv_obj_t *label = lv_label_create(_root);
        lv_label_set_text(label, mark.text);
        lv_obj_set_style_text_color(label, lv_color_hex(mark.color), 0);
        lv_obj_set_pos(label, mark.x, mark.y);
    }

    lv_obj_t *dial = lv_obj_create(_root);
    lv_obj_set_size(dial, 150, 150);
    lv_obj_align(dial, LV_ALIGN_CENTER, 0, 5);
    lv_obj_set_style_radius(dial, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(dial, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_color(dial, lv_color_hex(0x4A7088), 0);
    lv_obj_set_style_border_width(dial, 2, 0);
    lv_obj_remove_flag(dial, LV_OBJ_FLAG_SCROLLABLE);

    _needle = lv_line_create(_root);
    lv_line_set_points(_needle, _needle_points, 2);
    lv_obj_set_style_line_width(_needle, 5, 0);
    lv_obj_set_style_line_color(_needle, lv_color_hex(0xFF4D4D), 0);
    lv_obj_set_style_line_rounded(_needle, true, 0);

    _heading_label = lv_label_create(_root);
    lv_label_set_text(_heading_label, "---");
    lv_obj_set_style_text_color(_heading_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(_heading_label, LV_ALIGN_CENTER, 0, 9);

    _status_label = lv_label_create(_root);
    lv_label_set_text(_status_label, _calibration.valid ? "20 Hz tilt compensated" : "Calibration required");
    lv_obj_set_style_text_color(_status_label, lv_color_hex(0x8FB1C5), 0);
    lv_obj_align(_status_label, LV_ALIGN_BOTTOM_MID, 0, -5);

    lv_obj_t *exit_button = lv_button_create(_root);
    lv_obj_set_size(exit_button, 32, 27);
    lv_obj_align(exit_button, LV_ALIGN_TOP_RIGHT, -4, 4);
    lv_obj_add_event_cb(exit_button, exitCallback, LV_EVENT_CLICKED, this);
    lv_obj_t *exit_label = lv_label_create(exit_button);
    lv_label_set_text(exit_label, LV_SYMBOL_CLOSE);
    lv_obj_center(exit_label);

    lv_obj_t *cal_button = lv_button_create(_root);
    lv_obj_set_size(cal_button, 44, 27);
    lv_obj_align(cal_button, LV_ALIGN_TOP_LEFT, 4, 4);
    lv_obj_add_event_cb(cal_button, calibrateCallback, LV_EVENT_CLICKED, this);
    lv_obj_t *cal_label = lv_label_create(cal_button);
    lv_label_set_text(cal_label, "CAL");
    lv_obj_center(cal_label);
}

void CompassApp::destroyUi()
{
    if (_root != nullptr) {
        lv_obj_delete(_root);
        _root = nullptr;
    }
    _needle = nullptr;
    _heading_label = nullptr;
    _status_label = nullptr;
}

bool CompassApp::calibrate()
{
    float minimum[3] = {10000, 10000, 10000};
    float maximum[3] = {-10000, -10000, -10000};
    int valid_samples = 0;

    if (bsp_display_lock(pdMS_TO_TICKS(50)) == ESP_OK) {
        lv_label_set_text(_status_label, "Move in a figure-8: 0/500");
        bsp_display_unlock();
    }
    while (_running && _recalibrate && valid_samples < 500) {
        motion_sensor_magnetic_sample_t sample;
        if (motion_sensor_read_magnetic(&sample) == ESP_OK) {
            const float values[3] = {sample.magnetic_field_ut.x,
                                     sample.magnetic_field_ut.y,
                                     sample.magnetic_field_ut.z};
            for (int axis = 0; axis < 3; ++axis) {
                minimum[axis] = std::min(minimum[axis], values[axis]);
                maximum[axis] = std::max(maximum[axis], values[axis]);
            }
            ++valid_samples;
            if ((valid_samples % 25) == 0 && bsp_display_lock(pdMS_TO_TICKS(20)) == ESP_OK) {
                lv_label_set_text_fmt(_status_label, "Move in a figure-8: %d/500", valid_samples);
                bsp_display_unlock();
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    if (!_running || !_recalibrate) {
        return false;
    }

    float average_radius = 0;
    float half_range[3];
    for (int axis = 0; axis < 3; ++axis) {
        _calibration.offset[axis] = (maximum[axis] + minimum[axis]) * 0.5f;
        half_range[axis] = (maximum[axis] - minimum[axis]) * 0.5f;
        average_radius += half_range[axis] / 3.0f;
    }
    if (half_range[0] < 10 || half_range[1] < 10 || half_range[2] < 10) {
        if (bsp_display_lock(pdMS_TO_TICKS(50)) == ESP_OK) {
            lv_label_set_text(_status_label, "Calibration range too small - tap CAL");
            bsp_display_unlock();
        }
        _recalibrate = false;
        return false;
    }
    for (int axis = 0; axis < 3; ++axis) {
        _calibration.scale[axis] = average_radius / half_range[axis];
    }
    _calibration.valid = true;
    _recalibrate = false;
    _filter_ready = false;
    saveCalibration();
    return true;
}

float CompassApp::calculateHeading()
{
    motion_sensor_imu_sample_t imu;
    motion_sensor_magnetic_sample_t mag;
    if (motion_sensor_read_imu(&imu) != ESP_OK ||
            motion_sensor_read_magnetic(&mag) != ESP_OK) {
        return -1;
    }

    float mx = (mag.magnetic_field_ut.x - _calibration.offset[0]) * _calibration.scale[0];
    float my = (mag.magnetic_field_ut.y - _calibration.offset[1]) * _calibration.scale[1];
    float mz = (mag.magnetic_field_ut.z - _calibration.offset[2]) * _calibration.scale[2];

    float ax = imu.acceleration_g.x;
    float ay = imu.acceleration_g.y;
    float az = imu.acceleration_g.z;
    float pitch = atan2f(-ax, sqrtf(ay * ay + az * az));
    float roll = atan2f(ay, az);
    float horizontal_x = mx * cosf(pitch) + my * sinf(roll) * sinf(pitch) +
                         mz * cosf(roll) * sinf(pitch);
    float horizontal_y = my * cosf(roll) - mz * sinf(roll);
    float heading = atan2f(horizontal_y, horizontal_x);

    float heading_sin = sinf(heading);
    float heading_cos = cosf(heading);
    if (!_filter_ready) {
        _filtered_sin = heading_sin;
        _filtered_cos = heading_cos;
        _filter_ready = true;
    } else {
        _filtered_sin = 0.85f * _filtered_sin + 0.15f * heading_sin;
        _filtered_cos = 0.85f * _filtered_cos + 0.15f * heading_cos;
    }
    heading = atan2f(_filtered_sin, _filtered_cos) * 180.0f / PI;
    return heading < 0 ? heading + 360.0f : heading;
}

void CompassApp::updateDisplay(float heading)
{
    float radians = heading * PI / 180.0f;
    _needle_points[0] = {120, 120};
    _needle_points[1] = {
        static_cast<lv_coord_t>(120 + 66 * sinf(radians)),
        static_cast<lv_coord_t>(120 - 66 * cosf(radians))
    };
    lv_line_set_points(_needle, _needle_points, 2);
    lv_label_set_text_fmt(_heading_label, "%03d deg", static_cast<int>(heading + 0.5f) % 360);
    lv_label_set_text(_status_label, "20 Hz tilt compensated");
}

void CompassApp::sensorLoop()
{
    while (_running) {
        if (_recalibrate) {
            calibrate();
        } else if (_calibration.valid) {
            float heading = calculateHeading();
            if (heading >= 0 && bsp_display_lock(pdMS_TO_TICKS(20)) == ESP_OK) {
                updateDisplay(heading);
                bsp_display_unlock();
            }
            vTaskDelay(pdMS_TO_TICKS(50));
        } else {
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
    _task = nullptr;
    vTaskDelete(nullptr);
}

bool CompassApp::loadCalibration()
{
    nvs_handle_t handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK) {
        return false;
    }
    size_t size = sizeof(_calibration);
    esp_err_t ret = nvs_get_blob(handle, NVS_KEY, &_calibration, &size);
    nvs_close(handle);
    return ret == ESP_OK && size == sizeof(_calibration) && _calibration.valid;
}

bool CompassApp::saveCalibration()
{
    nvs_handle_t handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle) != ESP_OK) {
        return false;
    }
    esp_err_t ret = nvs_set_blob(handle, NVS_KEY, &_calibration, sizeof(_calibration));
    if (ret == ESP_OK) ret = nvs_commit(handle);
    nvs_close(handle);
    return ret == ESP_OK;
}

void CompassApp::taskEntry(void *arg)
{
    static_cast<CompassApp *>(arg)->sensorLoop();
}

void CompassApp::exitCallback(lv_event_t *event)
{
    auto *app = static_cast<CompassApp *>(lv_event_get_user_data(event));
    if (app) app->notifyCoreClosed();
}

void CompassApp::calibrateCallback(lv_event_t *event)
{
    auto *app = static_cast<CompassApp *>(lv_event_get_user_data(event));
    if (app) {
        app->_calibration.valid = false;
        app->_recalibrate = true;
    }
}

} // namespace esp_brookesia::apps
