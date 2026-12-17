#pragma once
#include "bsp/esp-bsp.h"
#ifdef __cplusplus
extern "C" {
#endif
void init_photo_ui_screen(lv_obj_t *parent, generic_file_list_t *files);
bool photo_back_to_list(void);
void deinit_photo_player(void);
#ifdef __cplusplus
}
#endif
