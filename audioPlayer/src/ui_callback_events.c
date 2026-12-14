#include "ui_callback_events.h"

static void (*callbackFn1)(int) = 0;
void ui_register_play_pause_callback(void (*cb)(int state)){callbackFn1 = cb;}
void ui_invoke_play_pause_callback(int state){if(callbackFn1){callbackFn1(state);}}

static const char* (*callbackFn2)(int) = 0;
void ui_register_prev_next_callback(const char* (*cb)(int state)){callbackFn2 = cb;}
const char* ui_invoke_prev_next_callback(int state)
{
	if(callbackFn2){return callbackFn2(state);}
	return "";
}

static imageDsc_t* (*callbackFn3)(int) = 0;
void ui_register_select_device_callback(imageDsc_t* (*cb)(int value)){callbackFn3 = cb;}
imageDsc_t* ui_invoke_select_device_callback(int value)
{
	if(callbackFn3){return callbackFn3(value);}
	return NULL;
}

static void (*callbackFn4)(int) = 0;
void ui_register_recording_callback(void (*cb)(int state)){callbackFn4 = cb;}
void ui_invoke_recording_callback(int state){if(callbackFn4){callbackFn4(state);}}

static void (*callbackFn5)(int) = 0;
void ui_register_volume_callback(void (*cb)(int value)){callbackFn5 = cb;}
void ui_invoke_volume_callback(int value){if(callbackFn5){callbackFn5(value);}}

int ui_volume = 0;
void ui_set_defaults(int volume, const char* deviceOptions)
{
	ui_volume = volume;
    if(ui_AVolume){lv_arc_set_value(ui_AVolume, ui_volume);}
    if(ui_RSelectDev && deviceOptions)
    {
    	lv_roller_set_options(ui_RSelectDev, deviceOptions, LV_ROLLER_MODE_NORMAL);
    	lv_roller_set_selected(ui_RSelectDev, 0, LV_ANIM_OFF);
    	imageDsc_t *deviceImage = ui_invoke_select_device_callback(lv_roller_get_selected(ui_RSelectDev));
        if(ui_LTitle){lv_label_set_text(ui_LTitle, ui_invoke_prev_next_callback(0));}
        if(deviceImage){lv_obj_set_style_bg_image_src(ui_PApp, (const lv_image_dsc_t *)deviceImage, LV_PART_MAIN | LV_STATE_DEFAULT);}
    }
    lv_spinner_set_anim_params(ui_SAnimation, 20000, 270);
}
