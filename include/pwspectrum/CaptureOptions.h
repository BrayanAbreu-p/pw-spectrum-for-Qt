#pragma once

#include <cstdint>
#include <string>

namespace pwspectrum {

struct CaptureOptions
{
    std::string nodeName = "pw-spectrum";
    std::string nodeDescription = "Audio spectrum";
    std::string applicationName = "pw-spectrum";
    std::string target;
    bool captureSink = true;
    std::uint32_t preferredRate = 48000;
    std::uint32_t preferredChannels = 2;
};

}
