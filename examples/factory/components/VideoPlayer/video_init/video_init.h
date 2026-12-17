#pragma once
#include "bsp/esp-bsp.h"
#ifdef __cplusplus
extern "C" {
#endif
esp_err_t video_player_start(lv_display_t *disp);
void init_video_ui_screen(lv_obj_t *parent, generic_file_list_t *files);
esp_err_t video_player_play_path(const char *path);
void video_player_stop(void);
void video_player_shutdown(void);
#ifdef __cplusplus
}
#endif
