#pragma once

#include <string>

class IAudioDevice
{
public:
    virtual ~IAudioDevice() = default;

    virtual void initDevice(const std::string& config) = 0;
    virtual void closeDevice() = 0;
    virtual void fillBuffer(short* buffer, int frames, int channel) = 0;
    virtual const char* handleState(int newState) = 0;
    virtual std::string getName() const = 0;
    virtual std::string getImagePath() const = 0;
};
