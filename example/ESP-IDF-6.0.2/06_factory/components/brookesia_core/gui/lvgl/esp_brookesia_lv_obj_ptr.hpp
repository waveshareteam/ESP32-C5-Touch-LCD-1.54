/* SPDX-License-Identifier: Apache-2.0 */
#pragma once

#include <memory>
#include "lvgl.h"

namespace esp_brookesia::gui {

using LvObjSharedPtr = std::shared_ptr<lv_obj_t>;

// LVGL deletes descendants when a parent is deleted. Keep a separate lifetime
// marker: testing a freed object with lv_obj_is_valid() is unsafe in LVGL 9.6.
struct LvObjDeleter {
    std::shared_ptr<lv_obj_t *> live_object;

    void operator()(lv_obj_t *obj) const
    {
        if (live_object && *live_object == obj && obj != nullptr) {
            lv_obj_delete(obj);
        }
    }
};

inline LvObjSharedPtr makeLvObjSharedPtr(lv_obj_t *obj)
{
    if (obj == nullptr) return {};
    auto live_object = std::make_shared<lv_obj_t *>(obj);
    lv_obj_add_event_cb(obj, [](lv_event_t *event) {
        // Ignore delete events bubbled from descendants.
        if (lv_event_get_target(event) == lv_event_get_current_target(event)) {
            *static_cast<lv_obj_t **>(lv_event_get_user_data(event)) = nullptr;
        }
    }, LV_EVENT_DELETE, live_object.get());
    return LvObjSharedPtr(obj, LvObjDeleter{live_object});
}

} // namespace esp_brookesia::gui
