#include "IAudioDevice.h"

static unsigned int sampleRate = 1;
static double phase = 0.0;

void fillSineTone(short *buffer, int frames, int channel)
{
    constexpr double twoPi = 2.0 * 3.14159265358979323846;
    const double phaseStep = (twoPi * 440.0) / sampleRate;
	constexpr double amplitude = 32767.0 * 0.2;

    for(int i = 0; i < frames; i++)
    {
    	short sample = static_cast<short>(amplitude * sin(phase));
		phase += phaseStep;
		if(phase >= twoPi){phase -= twoPi;}
		for(int ch = 0; ch < channel; ch++){buffer[channel * i + ch] = sample;}
    }
}

void fillSquareTone(short *buffer, int frames, int channel)
{
	constexpr double twoPi = 2.0 * 3.14159265358979323846;
	const double phaseStep = (twoPi * 440.0) / sampleRate;
	constexpr double amplitude = 32767.0 * 0.2;
	constexpr double halfCycle = twoPi * 0.5;

	for(int i = 0; i < frames; i++)
	{
		short sample = static_cast<short>((phase < halfCycle) ? amplitude : -amplitude);
		phase += phaseStep;
		if(phase >= twoPi){phase -= twoPi;}
		for(int ch = 0; ch < channel; ch++){buffer[channel * i + ch] = sample;}
	}
}

void fillSawtoothTone(short *buffer, int frames, int channel)
{
	constexpr double twoPi = 2.0 * 3.14159265358979323846;
	const double phaseStep = (twoPi * 440.0) / sampleRate;
	constexpr double amplitude = 32767.0 * 0.2;
	constexpr double invTwoPi = 1.0 / twoPi;

	for(int i = 0; i < frames; i++)
	{
		double saw = 1.0 - (2.0 * (phase * invTwoPi));
		short sample = static_cast<short>(amplitude * saw);
		phase += phaseStep;
		if(phase >= twoPi){phase -= twoPi;}
		for(int ch = 0; ch < channel; ch++){buffer[channel * i + ch] = sample;}
	}
}

class AudioDeviceTONE : public IAudioDevice
{
public:
    static AudioDeviceTONE& getInstance()
    {
        static AudioDeviceTONE instance;
        return instance;
    }

    ~AudioDeviceTONE(){closeDevice();}

    void initDevice(const std::string& config) override
    {
        if(!m_deviceConfigured)
        {
            m_sampleRate = config.empty() ? 48000 : std::stoi(config);
            sampleRate = m_sampleRate;
            m_trackLabels = {"Sine - 440 Hz", "Square - 440 Hz", "Sawtooth - 440 Hz"};
            m_fillTones = {fillSineTone, fillSquareTone, fillSawtoothTone};
            m_deviceConfigured = true;
            std::cout << "[AudioDevice:" << m_deviceName << "] InitDevice: SAMPLE_RATE=" << m_sampleRate << std::endl;
        }
        else{std::cout << "[AudioDevice:" << m_deviceName << "] InitDevice: Already configured" << std::endl;}
    }

    void closeDevice() override
    {
        if(m_deviceConfigured)
        {
            m_deviceConfigured = false;
            m_state = 0;
            m_label.clear();
            m_trackLabels.clear();
            m_sampleRate = 0;
            sampleRate = 1;
            m_fillTones.clear();
            std::cout << "[AudioDevice:" << m_deviceName << "] CloseDevice: Done" << std::endl;
        }
    }

    void fillBuffer(short* buffer, int frames, int channel) override
    {
        if(!m_deviceConfigured || m_fillTones.empty()){memset(buffer, 0, frames * channel * sizeof(short)); return;}
        int idx = m_state % m_fillTones.size();
        m_fillTones[idx](buffer, frames, channel);
    }

    const char* handleState(int newState) override
    {
        if(!m_deviceConfigured || m_trackLabels.empty()) return "";
        if(newState == 0)
        {
            m_label = m_trackLabels[m_state];
            return m_label.c_str();
        }
        else if(newState == 2){phase = 0.0; return "";}

        int labelCount = m_trackLabels.size();
        m_state = (m_state + newState + labelCount) % labelCount;
        m_label = m_trackLabels[m_state];
        std::cout << "[AudioDevice:" << m_deviceName << "] State: " << (newState == -1 ? "Prev" : "Next") << std::endl;
        return m_label.c_str();
    }

    std::string getName() const override {return m_deviceName;}
    std::string getImagePath() const override {return "/tmp/SIGNAL.png";}

    static void fillBufferFn(short* buffer, int frames, int channel)
    {
        AudioDeviceTONE::getInstance().fillBuffer(buffer, frames, channel);
    }

    static const char* handleStateFn(int newState)
    {
        return AudioDeviceTONE::getInstance().handleState(newState);
    }

private:
    AudioDeviceTONE() : m_deviceConfigured(false), m_deviceName("Tone"), m_state(0), m_label(), m_trackLabels(), m_sampleRate(0), m_fillTones() {}
    AudioDeviceTONE(const AudioDeviceTONE&) = delete;
    AudioDeviceTONE& operator=(const AudioDeviceTONE&) = delete;

    std::atomic<bool> m_deviceConfigured;
    std::string m_deviceName;
    std::atomic<int> m_state;
    std::string m_label;
    std::vector<std::string> m_trackLabels;
    unsigned int m_sampleRate;
    std::vector<std::function<void(short*, int, int)>> m_fillTones;
};
