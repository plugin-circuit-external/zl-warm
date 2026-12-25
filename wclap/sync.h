/*
    What the editor (ui.wasm) and the engine (module.wasm) exchange beside parameters and states. Both hold a complete
    PluginProcessor, but the editor's never plays.

        file        both           the editor's settings (colours and size), ui.xml in the original's folder, see
                                   wclap_juce/file_sync.h. To the module when the user has changed them, back when a page opens
        ready       module -> UI   empty, when a page opens, after the file
        levels      module -> UI   Levels, when they change
        resetPeak   UI -> module   ResetPeak, for a click on a meter

    Everything here runs on the main thread.
*/

#pragma once

#include "PluginProcessor.h"

#include <wclap_juce/file_sync.h>
#include <wclap_juce/protocol.h>

#include <cstring>

namespace zl_sync
{
enum Frame : uint8_t
{
    kFile = juce::webclap::protocol::firstPluginType,
    kReady,
    kLevels,
    kResetPeak
};

constexpr size_t numMeters = 2, maxChannels = 2;

inline zlMeter::SingleMeter<float>& getMeter (PluginProcessor& p, size_t index)
{
    return index == 0 ? p.getController().getInMeter() : p.getController().getOutMeter();
}

/** In dB: the peak that falls slowly, and the highest one until the user resets it. */
struct Levels
{
    struct Meter
    {
        float peak[maxChannels], maxPeak[maxChannels];
        uint32_t resetCount; // the last ResetPeak that is in here

        bool operator== (const Meter&) const = default;
    };

    Meter meters[numMeters];
    uint32_t numChannels; // none before the plugin is activated

    bool operator== (const Levels&) const = default;
};

struct ResetPeak
{
    uint32_t meter, count;
};

/** False if the frame is damaged. */
template <typename T>
bool read (const void* data, size_t size, T& value)
{
    static_assert (std::is_trivially_copyable_v<T>);
    if (size != sizeof (T))
        return false;
    std::memcpy (&value, data, sizeof (T));
    return true;
}

/** The original's, see state/property.h. */
inline juce::File getSettingsFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Audio").getChildFile ("Presets").getChildFile (JucePlugin_Manufacturer).getChildFile (JucePlugin_Name);
}
} // namespace zl_sync
