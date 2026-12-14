#include <thread>
#include <iostream>
#include <alsa/asoundlib.h>
#include "CaptureDriver.h"

typedef void (*FillBufferCallback)(short* buffer, int frames, int channel);
typedef const char* (*HandleStateCallback)(int newState);

static const char* stateToString(int state)
{
    switch(state)
    {
        case 0: return "Pause";
        case 1: return "Play";
        default: return "Unknown";
    }
}

class PlaybackDriver
{
public:
	PlaybackDriver(FillBufferCallback fillCallback, HandleStateCallback stateCallback, int schedPriority)
    	: m_fillBufferCb(fillCallback), m_handleStateCb(stateCallback), m_schedPriority(schedPriority), m_running(false) {}

    ~PlaybackDriver()
    {
        stopThread();
        if(g_instance == this){g_instance = nullptr; closeDriver();}
        else if(g_instance == nullptr){closeDriver();}
    }

    static void initDriver(unsigned int sampleRate, unsigned int frames, unsigned int pChannel, int initialVolume, double volumeRampMs)
    {
        if(!g_driverConfigured)
        {
        	const char *pcmDevice = "default";
            snd_pcm_hw_params_t *hwParams;
            snd_pcm_sw_params_t *swParams;
        	snd_pcm_uframes_t periodSize = frames;
        	snd_pcm_uframes_t framesPcm = periodSize * 4;
            int err;

            if((err = snd_pcm_open(&g_pcmPlayback, pcmDevice, SND_PCM_STREAM_PLAYBACK, 0)) < 0)
            {
                fprintf(stderr, "[PlaybackDriver] Error opening playback device: %s\n", snd_strerror(err));
                return;
            }

            snd_pcm_hw_params_malloc(&hwParams);
            snd_pcm_hw_params_any(g_pcmPlayback, hwParams);
            snd_pcm_hw_params_set_access(g_pcmPlayback, hwParams, SND_PCM_ACCESS_RW_INTERLEAVED);
            snd_pcm_hw_params_set_format(g_pcmPlayback, hwParams, SND_PCM_FORMAT_S16_LE);
            snd_pcm_hw_params_set_channels(g_pcmPlayback, hwParams, pChannel);
            snd_pcm_hw_params_set_rate_near(g_pcmPlayback, hwParams, &sampleRate, NULL);
            snd_pcm_hw_params_set_buffer_size_near(g_pcmPlayback, hwParams, &framesPcm);
            if((err = snd_pcm_hw_params(g_pcmPlayback, hwParams)) < 0)
            {
                fprintf(stderr, "[PlaybackDriver] Error setting hw params: %s\n", snd_strerror(err));
                snd_pcm_hw_params_free(hwParams);
                snd_pcm_close(g_pcmPlayback);
                return;
            }
            snd_pcm_hw_params_free(hwParams);

            snd_pcm_sw_params_malloc(&swParams);
            snd_pcm_sw_params_current(g_pcmPlayback, swParams);
            snd_pcm_sw_params_set_start_threshold(g_pcmPlayback, swParams, frames * 2);
            snd_pcm_sw_params_set_avail_min(g_pcmPlayback, swParams, frames);
            if((err = snd_pcm_sw_params(g_pcmPlayback, swParams)) < 0)
            {
                fprintf(stderr, "[PlaybackDriver] Error setting sw params: %s\n", snd_strerror(err));
                snd_pcm_sw_params_free(swParams);
                snd_pcm_close(g_pcmPlayback);
                return;
            }
            snd_pcm_sw_params_free(swParams);

            if((err = snd_pcm_prepare(g_pcmPlayback)) < 0)
            {
                fprintf(stderr, "[PlaybackDriver] Error preparing device: %s\n", snd_strerror(err));
                snd_pcm_close(g_pcmPlayback);
                return;
            }
            g_pBuffer = (short *)malloc((frames * pChannel) * sizeof(short));
            g_sampleRate = sampleRate;
            g_frames = frames;
            g_pChannel = pChannel;
            g_volume = initialVolume;
            g_volumeRampMs = volumeRampMs;
            g_driverConfigured = true;
            std::cout << "[PlaybackDriver] InitDriver: SAMPLE_RATE=" << g_sampleRate
                      << " FRAMES=" << g_frames << " P_CHANNEL=" << g_pChannel
					  << " VOLUME=" << g_volume << " VOLUME_RAMP_MS=" << g_volumeRampMs << std::endl;
        }
        else{std::cout << "[PlaybackDriver] InitDriver: Already configured" << std::endl;}
    }

    static void closeDriver()
    {
        if(g_instance != nullptr){std::cerr << "[PlaybackDriver] CloseDriver[Warning]: Use registerInstance(nullptr) first" << std::endl; return;}
		if(g_recordingFile){recordingFn(0);}
        if(g_driverConfigured)
        {
            g_driverConfigured = false;
			if(g_pcmPlayback){snd_pcm_drain(g_pcmPlayback); snd_pcm_close(g_pcmPlayback); g_pcmPlayback = nullptr;}
			if(g_pBuffer){free(g_pBuffer); g_pBuffer = nullptr;}
            g_sampleRate = 0;
            g_frames = 0;
            g_pChannel = 0;
            g_volume = 0;
            g_volumeRampMs = 0.0;
            std::cout << "[PlaybackDriver] CloseDriver: Done" << std::endl;
        }
    }

    static void registerInstance(PlaybackDriver* driverInstance)
    {
        if(g_instance == driverInstance){return;}
		if(g_instance){g_instance->stopThread();}
        if(g_instance && g_instance->m_handleStateCb){(void)g_instance->m_handleStateCb(2);}
		g_instance = driverInstance;
		if(g_instance && g_instance->m_fillBufferCb){CaptureDriver::getInstance().capture_pcm_drop();}
		if(g_instance && g_instance->m_fillBufferCb){CaptureDriver::getInstance().capture_pcm_prepare();}
		if(g_instance && g_instance->m_fillBufferCb){CaptureDriver::getInstance().capture_pcm_flush();}
		if(g_instance){g_instance->startThread();}
    }

    static void playPauseFn(int newState)
    {
		if(g_playPauseState != newState)
		{
			g_playPauseState = newState;
            std::cout << "[PlaybackDriver] State: " << stateToString(g_playPauseState) << std::endl;
		}
        if(g_instance == nullptr){(void)volumeRamp(nullptr, 0, 0, 0, 0);}
    }

    static const char* prevNextFn(int newState)
    {
    	static std::string label;
        if(g_instance && g_instance->m_handleStateCb)
        {
        	label = g_instance->m_handleStateCb(newState);
            return label.c_str();
        }
        return "";
    }

    static void recordingFn(int state)
    {
    	static int fileIndex = 1;
    	static std::string filename;
        std::lock_guard<std::mutex> lock(g_recordingMutex);
        if(state == 0 && g_recordingFile)
        {
            fclose(g_recordingFile);
            g_recordingFile = nullptr;
            std::cout << "[PlaybackDriver] Recording Stop: " << filename << std::endl;
        }
        else if(state == 1)
        {
            filename = "/tmp/audio_buffer_" + std::to_string(fileIndex++) + ".bin";
            g_recordingFile = fopen(filename.c_str(), "wb");
			if(g_recordingFile){std::cout << "[PlaybackDriver] Recording Start: " << filename << std::endl;}
        }
    }

    static void volumeFn(int newVolume)
    {
        g_volume = newVolume;
        std::cout << "[PlaybackDriver] Volume: " << g_volume << std::endl;
        if(g_instance == nullptr){(void)volumeRamp(nullptr, 0, 0, 0, 0);}
    }

private:
    void startThread()
    {
        m_running = true;
        m_playbackThread = std::thread([this]() { playback(); });
        if(m_schedPriority)
        {
    		sched_param param;
    		param.sched_priority = m_schedPriority;
    		int err = pthread_setschedparam(m_playbackThread.native_handle(), SCHED_FIFO, &param);
    		if(err != 0){std::cerr << "pthread_setschedparam: " << err << std::endl;}
        }
    }

    void stopThread()
    {
        m_running = false;
        if(m_playbackThread.joinable()){m_playbackThread.join();}
    }

    static void sndWrite(short *buffer, int frames)
    {
        int retFrame = snd_pcm_writei(g_pcmPlayback, buffer, frames);
        if(retFrame < 0){snd_pcm_prepare(g_pcmPlayback);}
        else if(retFrame != frames){printf("[PlaybackDriver] snd_pcm_writei return: %d\n", retFrame);}
    }

    static double volumeRamp(short *buffer, int frames, int channel, int volume, double volumeRampMs)
    {
    	static double vRamp = 0.0;
    	double kp = 6.907755 / (g_sampleRate * (volumeRampMs / 1000.0));
    	if(buffer)
    	{
            double ref = volume / 100.0;
            for(int i = 0; i < frames; i++)
            {
            	double error = ref - vRamp;
                vRamp += kp * error;
                for(int ch = 0; ch < channel; ch++){buffer[channel * i + ch] = buffer[channel * i + ch] * vRamp;}
            }
    	}
    	else{vRamp = 0.0;}
    	return vRamp;
    }

    void playback()
    {
		if(g_driverConfigured && g_pcmPlayback)
		{
			while(m_running)
			{
				if(m_fillBufferCb)
				{
					m_fillBufferCb(g_pBuffer, g_frames, g_pChannel);
					if(g_playPauseState == 1){(void)volumeRamp(g_pBuffer, g_frames, g_pChannel, g_volume, g_volumeRampMs);}
					else if(g_playPauseState == 0){(void)volumeRamp(g_pBuffer, g_frames, g_pChannel, 0, g_volumeRampMs);}
				}
				else
				{
					memset(g_pBuffer, 0, g_frames * g_pChannel * sizeof(short));
					volumeRamp(g_pBuffer, g_frames, g_pChannel, 0, g_volumeRampMs);
				}
				sndWrite(g_pBuffer, g_frames);
				{std::lock_guard<std::mutex> lock(g_recordingMutex); if(g_recordingFile){fwrite(g_pBuffer, sizeof(short), g_frames * g_pChannel, g_recordingFile);}}
			}

			if(m_fillBufferCb && g_playPauseState)
			{
				double currentVolume = 1.0;
				while(currentVolume > 0.00001)
				{
					m_fillBufferCb(g_pBuffer, g_frames, g_pChannel);
					currentVolume = volumeRamp(g_pBuffer, g_frames, g_pChannel, 0, g_volumeRampMs);
					sndWrite(g_pBuffer, g_frames);
					{std::lock_guard<std::mutex> lock(g_recordingMutex); if(g_recordingFile){fwrite(g_pBuffer, sizeof(short), g_frames * g_pChannel, g_recordingFile);}}
				}
			}
		}
    }

    FillBufferCallback m_fillBufferCb;
    HandleStateCallback m_handleStateCb;
    int m_schedPriority;
    std::atomic<bool> m_running;
    std::thread m_playbackThread;

    static PlaybackDriver* g_instance;
    static std::atomic<bool> g_driverConfigured;
    static snd_pcm_t* g_pcmPlayback;
    static unsigned int g_sampleRate;
    static int g_frames;
    static unsigned int g_pChannel;
    static short* g_pBuffer;
    static std::atomic<int> g_volume;
    static double g_volumeRampMs;
    static FILE* g_recordingFile;
    static std::mutex g_recordingMutex;
    static std::atomic<int> g_playPauseState;
};

PlaybackDriver* PlaybackDriver::g_instance = nullptr;
std::atomic<bool> PlaybackDriver::g_driverConfigured = false;
snd_pcm_t* PlaybackDriver::g_pcmPlayback = nullptr;
unsigned int PlaybackDriver::g_sampleRate = 0;
int PlaybackDriver::g_frames = 0;
unsigned int PlaybackDriver::g_pChannel = 0;
short* PlaybackDriver::g_pBuffer = nullptr;
std::atomic<int> PlaybackDriver::g_volume{0};
double PlaybackDriver::g_volumeRampMs{0.0};
FILE* PlaybackDriver::g_recordingFile = nullptr;
std::mutex PlaybackDriver::g_recordingMutex;
std::atomic<int> PlaybackDriver::g_playPauseState{0};
