#include "main.h"

int main(int argc, char **argv)
{
	/* AudioDevices + PlaybackDriver + CaptureDriver + DeviceManager */
	AudioDeviceTONE::getInstance().initDevice(std::to_string(SAMPLE_RATE).c_str());
	AudioDeviceAUX::getInstance().initDevice("No track control");
    PlaybackDriver::initDriver(SAMPLE_RATE, FRAMES, CHANNEL, VOLUME, VOLUME_RAMP_MS);
	CaptureDriver::getInstance().initDriver(SAMPLE_RATE, FRAMES, CHANNEL);
    PlaybackDriver deviceTone(AudioDeviceTONE::fillBufferFn, AudioDeviceTONE::handleStateFn, 0);
    PlaybackDriver deviceAux(AudioDeviceAUX::fillBufferFn, AudioDeviceAUX::handleStateFn, 200);
    PlaybackDriver deviceNull(nullptr, nullptr, 0);
    DeviceManager::getInstance().registerDevice(&deviceTone, AudioDeviceTONE::getInstance().getName(), AudioDeviceTONE::getInstance().getImagePath());
    DeviceManager::getInstance().registerDevice(&deviceAux, AudioDeviceAUX::getInstance().getName(), AudioDeviceAUX::getInstance().getImagePath());
    DeviceManager::getInstance().registerDevice(&deviceNull, "No Device", "/tmp/NO-DEVICE.png");

    /* Initialize LVGL library */
    lv_init();

    /* Create a window */
    lv_display_t *disp = lv_qnx_window_create(DISPLAY_WIDTH, DISPLAY_HEIGHT);
    lv_qnx_window_set_title(disp, "Graphics LVGL");
    printf("[Display] InitDisplay: %dx%d\n", DISPLAY_WIDTH, DISPLAY_HEIGHT);

    /* Add keyboard and mouse devices */
    lv_qnx_add_keyboard_device(disp);
    lv_qnx_add_pointer_device(disp);

    /* Generate the UI */
    ui_init();
    ui_register_play_pause_callback(PlaybackDriver::playPauseFn);
    ui_register_prev_next_callback(PlaybackDriver::prevNextFn);
    ui_register_recording_callback(PlaybackDriver::recordingFn);
    ui_register_volume_callback(PlaybackDriver::volumeFn);
    ui_register_select_device_callback(DeviceManager::selectDeviceFn);
    ui_set_defaults(VOLUME, DeviceManager::deviceOptionsFn());

    /* Run the event loop until it exits */
    int ret = lv_qnx_event_loop(disp);
    ui_destroy();
    lv_display_delete(disp);
    printf("[Display] CloseDisplay: Done\n");
    return ret;
}
