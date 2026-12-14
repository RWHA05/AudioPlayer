#include "IAudioDevice.h"
#include "CaptureDriver.h"

class AudioDeviceAUX : public IAudioDevice
{
public:
    static AudioDeviceAUX& getInstance()
    {
        static AudioDeviceAUX instance;
        return instance;
    }

    ~AudioDeviceAUX(){closeDevice();}

    void initDevice(const std::string& config) override
    {
    	if(!m_deviceConfigured)
    	{
			m_trackLabels = {config};
			m_deviceConfigured = true;
			std::cout << "[AudioDevice:" << m_deviceName << "] InitDevice: Done" << std::endl;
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
            std::cout << "[AudioDevice:" << m_deviceName << "] CloseDevice: Done" << std::endl;
        }
    }

    void fillBuffer(short* buffer, int frames, int channel) override
    {
        if(!m_deviceConfigured){memset(buffer, 0, frames * channel * sizeof(short)); return;}
        CaptureDriver::getInstance().fillBuffer(buffer, frames, channel);
    }

    const char* handleState(int newState) override
    {
        if(!m_deviceConfigured || m_trackLabels.empty()) return "";
        if(newState == 0)
        {
            m_label = m_trackLabels[m_state];
            return m_label.c_str();
        }
        else if(newState == 2){return "";}

        int labelCount = m_trackLabels.size();
        m_state = (m_state + newState + labelCount) % labelCount;
        m_label = m_trackLabels[m_state];
        std::cout << "[AudioDevice:" << m_deviceName << "] State: " << (newState == -1 ? "Prev" : "Next") << std::endl;
        return m_label.c_str();
    }

    std::string getName() const override {return m_deviceName;}
    std::string getImagePath() const override {return "/tmp/AUX.png";}

    static void fillBufferFn(short* buffer, int frames, int channel)
    {
    	AudioDeviceAUX::getInstance().fillBuffer(buffer, frames, channel);
    }

    static const char* handleStateFn(int newState)
    {
        return AudioDeviceAUX::getInstance().handleState(newState);
    }

private:
    AudioDeviceAUX() : m_deviceConfigured(false), m_deviceName("Aux"), m_state(0), m_label(), m_trackLabels() {}
    AudioDeviceAUX(const AudioDeviceAUX&) = delete;
    AudioDeviceAUX& operator=(const AudioDeviceAUX&) = delete;

    std::atomic<bool> m_deviceConfigured;
    std::string m_deviceName;
    std::atomic<int> m_state;
    std::string m_label;
    std::vector<std::string> m_trackLabels;
};
