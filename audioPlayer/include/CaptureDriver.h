#pragma once

#include <iostream>
#include <alsa/asoundlib.h>

class CaptureDriver
{
public:
    static CaptureDriver& getInstance()
    {
        static CaptureDriver instance;
        return instance;
    }

    ~CaptureDriver(){closeDriver();}

    void initDriver(unsigned int sampleRate, unsigned int frames, unsigned int pChannel)
    {
        if(!m_driverConfigured)
        {
            const char *pcmDevice = "hw:0,0";
            snd_pcm_hw_params_t *hwParams;
            snd_pcm_sw_params_t *swParams;
            snd_pcm_uframes_t periodSize = frames;
            snd_pcm_uframes_t framesPcm = periodSize * 4;
            unsigned int minCh = 0, maxCh = 0;
            int err;

            if((err = snd_pcm_open(&m_pcmCapture, pcmDevice, SND_PCM_STREAM_CAPTURE, 0)) < 0)
            {
                fprintf(stderr, "[CaptureDriver] Error opening capture device: %s\n", snd_strerror(err));
                return;
            }

            snd_pcm_hw_params_malloc(&hwParams);
            snd_pcm_hw_params_any(m_pcmCapture, hwParams);
            snd_pcm_hw_params_get_channels_min(hwParams, &minCh);
            snd_pcm_hw_params_get_channels_max(hwParams, &maxCh);
            m_cChannel = pChannel;
            if(pChannel < minCh) m_cChannel = minCh;
            if(pChannel > maxCh) m_cChannel = maxCh;
            snd_pcm_hw_params_set_access(m_pcmCapture, hwParams, SND_PCM_ACCESS_RW_INTERLEAVED);
            snd_pcm_hw_params_set_format(m_pcmCapture, hwParams, SND_PCM_FORMAT_S16_LE);
            snd_pcm_hw_params_set_channels(m_pcmCapture, hwParams, m_cChannel);
            snd_pcm_hw_params_set_rate_near(m_pcmCapture, hwParams, &sampleRate, NULL);
            snd_pcm_hw_params_set_buffer_size_near(m_pcmCapture, hwParams, &framesPcm);
            if((err = snd_pcm_hw_params(m_pcmCapture, hwParams)) < 0)
            {
                fprintf(stderr, "[CaptureDriver] Error setting hw params: %s\n", snd_strerror(err));
                snd_pcm_hw_params_free(hwParams);
                snd_pcm_close(m_pcmCapture);
                return;
            }
            snd_pcm_hw_params_free(hwParams);

            snd_pcm_sw_params_malloc(&swParams);
            snd_pcm_sw_params_current(m_pcmCapture, swParams);
            snd_pcm_sw_params_set_avail_min(m_pcmCapture, swParams, frames);
            if((err = snd_pcm_sw_params(m_pcmCapture, swParams)) < 0)
            {
                fprintf(stderr, "[CaptureDriver] Error setting sw params: %s\n", snd_strerror(err));
                snd_pcm_sw_params_free(swParams);
                snd_pcm_close(m_pcmCapture);
                return;
            }
            snd_pcm_sw_params_free(swParams);

            if((err = snd_pcm_prepare(m_pcmCapture)) < 0)
            {
                fprintf(stderr, "[CaptureDriver] Error preparing device: %s\n", snd_strerror(err));
                snd_pcm_close(m_pcmCapture);
                return;
            }
            m_cBuffer = (short *)malloc((frames * m_cChannel) * sizeof(short));
        	m_sampleRate = sampleRate;
        	m_frames = frames;
            m_driverConfigured = true;
            std::cout << "[CaptureDriver] InitDriver: SAMPLE_RATE=" << m_sampleRate
                      << " FRAMES=" << m_frames << " C_CHANNEL=" << m_cChannel << std::endl;
        }
        else{std::cout << "[CaptureDriver] InitDriver: Already configured" << std::endl;}
    }

    void closeDriver()
    {
        if(m_driverConfigured)
        {
            m_driverConfigured = false;
			if(m_pcmCapture){snd_pcm_drop(m_pcmCapture); snd_pcm_close(m_pcmCapture); m_pcmCapture = nullptr;}
            if(m_cBuffer){free(m_cBuffer); m_cBuffer = nullptr;}
            m_sampleRate  = 0;
            m_frames = 0;
            m_cChannel = 0;
            std::cout << "[CaptureDriver] CloseDriver: Done" << std::endl;
        }
    }

    void fillBuffer(short* buffer, int frames, int pChannel)
	{
		if(m_driverConfigured && m_pcmCapture)
		{
			int framesRead = snd_pcm_readi(m_pcmCapture, m_cBuffer, frames);
			if(framesRead < 0)
			{
				printf("[CaptureDriver] framesRead < 0\n");
			    int err = snd_pcm_recover(m_pcmCapture, framesRead, 1);
			    if(err < 0){snd_pcm_drop(m_pcmCapture); snd_pcm_prepare(m_pcmCapture);}
			    framesRead = snd_pcm_readi(m_pcmCapture, m_cBuffer, frames);
			    if(framesRead <= 0)
			    {
			    	printf("[CaptureDriver] framesRead <= 0\n");
			        memset(buffer, 0, static_cast<size_t>(frames) * pChannel * sizeof(short));
			        return;
			    }
			}

			if(m_cChannel == (unsigned int)pChannel){memcpy(buffer, m_cBuffer, framesRead * pChannel * sizeof(short));}
			else if(m_cChannel == 1 && pChannel == 2){for(int i = 0; i < framesRead; i++){for(int ch = 0; ch < pChannel; ch++){buffer[i * pChannel + ch] = m_cBuffer[i];}}}
			else if(m_cChannel == 2 && pChannel == 1){for(int i = 0; i < framesRead; i++){buffer[i] = (m_cBuffer[i * m_cChannel] * 0.5f) + (m_cBuffer[i * m_cChannel + 1] * 0.5f);}}
			else{memset(buffer, 0, frames * pChannel * sizeof(short));}

			if(framesRead < frames)
			{
				printf("[CaptureDriver] framesRead < frames\n");
				for(int i = framesRead; i < frames; i++){for(int ch = 0; ch < pChannel; ch++){buffer[i * pChannel + ch] = buffer[(framesRead - 1) * pChannel + ch];}}
			}
		}
		else{memset(buffer, 0, frames * pChannel * sizeof(short));}
	}

    void capture_pcm_drop(){if(m_driverConfigured && m_pcmCapture){snd_pcm_drop(m_pcmCapture);}}
    void capture_pcm_prepare(){if(m_driverConfigured && m_pcmCapture){snd_pcm_prepare(m_pcmCapture);}}
    void capture_pcm_flush(){if(m_driverConfigured && m_pcmCapture){for(int i = 0; i < 4; i++){snd_pcm_readi(m_pcmCapture, m_cBuffer, m_frames);}}}

private:
    CaptureDriver() : m_driverConfigured(false), m_pcmCapture(nullptr), m_sampleRate(0), m_frames(0), m_cChannel(0), m_cBuffer(nullptr) {}
    CaptureDriver(const CaptureDriver&) = delete;
    CaptureDriver& operator=(const CaptureDriver&) = delete;

    std::atomic<bool> m_driverConfigured;
    snd_pcm_t* m_pcmCapture;
    unsigned int m_sampleRate;
    unsigned int m_frames;
    unsigned int m_cChannel;
    short* m_cBuffer;
};
