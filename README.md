# AudioPlayer
Embedded C/C++ audio player for QNX 8.0 (ARM64 / Raspberry Pi 5) with an LVGL graphical interface and ALSA audio.
It integrates source management, volume control, audio dump recording, and track control.
This project focuses on understanding audio processing using ALSA.

![AudioPlayer running on Raspberry Pi 5 and QNX 8.0](Docs/audioPlayer.png)

### Project Structure

#### `include` folder
* `IAudioDevice.h`: Defines the base C++ interface contract that every audio device must implement.
* `AudioDeviceTONE.h`: Singleton audio tone device that generates Sine, Square, and Sawtooth waveforms.
* `AudioDeviceAUX.h`: Singleton auxiliary audio device that delegates buffer filling to `CaptureDriver`.
* `PlaybackDriver.h`: Responsible for ALSA audio playback (`SND_PCM_STREAM_PLAYBACK`), volume control, and audio device callbacks.
* `CaptureDriver.h`: Singleton responsible for ALSA audio capture (`SND_PCM_STREAM_CAPTURE`).
* `DeviceManager.h`: Singleton that centralizes registered audio devices wrapped as `PlaybackDriver` instances.
* `ui_callback_events.h`: Exposes callback registration and invocation functions for play/pause, prev/next, device selection, audio dump recording, and volume updates.
* `config.h`: Defines global display resolution, ALSA audio parameters, and volume parameters.
* `png_to_dsc.h`: Decodes PNG files via `libpng` into an LVGL-compatible image descriptor.
* `main.h`: Includes the headers of the main components.

#### `src` folder
* `audioPlayer.cpp`: Main application that initializes the program.
* `ui_callback_events.c`: Implements the C callback registration/invocation functions and applies initial UI defaults.

#### `ui` folder
* `ui_events.c`: LVGL UI event functions that invoke the registered callbacks.

#### `images` folder
* Copy images to `/tmp/` on the Raspberry Pi 5 target before running the application.

### Hardware connection diagram
![Hardware setup](Docs/Audio%20capture%20-%20Hardware.png)

### Build & Deployment

- **QNX SDP:** 8.0
- **Target:** Raspberry Pi 5 (`aarch64le`)
- **IDE:** QNX Momentics 8.0.3
- **Note:** `root` user is required, and a USB sound card must be connected to the Raspberry Pi 5.

1. Create a new QNX Project (`audioPlayer`) -> **QNX Executable** (`C++`, `aarch64le`), then copy the folders and files from (audioPlayer).
2. Create a new QNX Project (`lvgl`) -> **QNX Library** (`C`, `Static`, `aarch64le`), then copy the folders and files from (lvgl).
3. Run **Clean Project** and **Build Project** on the `lvgl` library project first.
4. Run **Clean Project** and **Build Project** on the `audioPlayer` executable project.
5. Copy the compiled `audioPlayer` binary and the PNG image assets from `images/` to `/tmp/` on the Raspberry Pi 5 target, then execute:
   ```sh
   ./audioPlayer

## Demo
Watch the project demo on YouTube:
- [Audio Player overview (QNX, C/C++, ALSA, LVGL)](https://youtu.be/z1-vk2fQit4)
