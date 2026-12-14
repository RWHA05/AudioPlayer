#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl/lvgl.h"
#include "png_to_dsc.h"
#include "ui.h"

extern int ui_volume;
void ui_register_play_pause_callback(void (*cb)(int state));
void ui_invoke_play_pause_callback(int state);
void ui_register_prev_next_callback(const char* (*cb)(int state));
const char* ui_invoke_prev_next_callback(int state);
void ui_register_select_device_callback(imageDsc_t* (*cb)(int value));
imageDsc_t* ui_invoke_select_device_callback(int value);
void ui_register_recording_callback(void (*cb)(int state));
void ui_invoke_recording_callback(int state);
void ui_register_volume_callback(void (*cb)(int value));
void ui_invoke_volume_callback(int value);
void ui_set_defaults(int volume, const char* deviceOptions);

#ifdef __cplusplus
}
#endif
