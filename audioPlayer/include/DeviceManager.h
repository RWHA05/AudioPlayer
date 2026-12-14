#include "png_to_dsc.h"

class DeviceManager
{
public:
    struct DeviceEntry
	{
		PlaybackDriver* device = nullptr;
		std::string name;
		imageDsc_t* image = nullptr;
	};

    static DeviceManager& getInstance()
    {
        static DeviceManager instance;
        return instance;
    }

    ~DeviceManager(){closeManager();}

    void registerDevice(PlaybackDriver* device, const std::string& name, const std::string& imagePath)
    {
        m_devices.push_back(DeviceEntry{device, name, pngToDsc(imagePath.c_str())});

        if(m_devices.size() == 1)
        {
            m_currentIndex = 0;
            PlaybackDriver::registerInstance(m_devices[m_currentIndex].device);
        }
    }

    void closeManager()
	{
    	for(DeviceEntry& entry : m_devices){if(entry.image){freeImageDsc(entry.image);}}
		m_devices.clear();
		m_deviceOption.clear();
		m_currentIndex = 0;
		std::cout << "[DeviceManager] CloseManager: Done" << std::endl;
	}

    const char* deviceOptions()
	{
    	m_deviceOption.clear();
		for(size_t i = 0; i < m_devices.size(); ++i)
		{
			m_deviceOption += m_devices[i].name;
			if(i < m_devices.size() - 1){m_deviceOption += "\n";}
		}
		return m_deviceOption.c_str();
	}

    imageDsc_t* selectDevice(int newState)
    {
        if(newState < 0 || newState >= (int)m_devices.size()){return nullptr;}

        m_currentIndex = newState;
        std::cout << "[DeviceManager] Device: " << m_devices[m_currentIndex].name << std::endl;
        PlaybackDriver::registerInstance(m_devices[m_currentIndex].device);
        return m_devices[m_currentIndex].image;
    }

	static const char* deviceOptionsFn()
	{
		return getInstance().deviceOptions();
	}

    static imageDsc_t* selectDeviceFn(int newState)
    {
    	return getInstance().selectDevice(newState);
    }

private:
    DeviceManager(){std::cout << "[DeviceManager] InitManager: Done" << std::endl;};
    DeviceManager(const DeviceManager&) = delete;
    DeviceManager& operator=(const DeviceManager&) = delete;

    std::vector<DeviceEntry> m_devices;
    std::string m_deviceOption;
    int m_currentIndex = 0;
};
