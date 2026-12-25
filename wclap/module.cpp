/*
    ZL Warm as module.wasm: the original's processor, wrapped by the kit's plugin.cpp. ZLWARM_HEADLESS leaves out the
    editor, which is ui.wasm (editor.cpp). sync.h lists what the two exchange beside parameters and states.
*/

#include "sync.h"

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

namespace
{
using namespace zl_sync;

/** Runs on the main thread, while the audio thread may be processing. */
struct Page final : wclap_juce::PageExtension
{
    void receive (juce::AudioProcessor& processor, std::uint8_t type, const void* payload, std::size_t size) override
    {
        if (type == kFile)
        {
            files.receive (payload, size);
        }
        else if (ResetPeak reset {}; type == kResetPeak && read (payload, size, reset) && reset.meter < numMeters)
        {
            getMeter (static_cast<PluginProcessor&> (processor), reset.meter).reset();
            resetCounts[reset.meter] = reset.count;
        }
    }

    void opened() override
    {
        files.forget();
        justOpened = true;
        resetCounts = {};
    }

    void update (juce::AudioProcessor& processor, const Sender& send) override
    {
        if (justOpened)
        {
            if (! files.sendChanges ([&] (const auto& frame) { send (kFile, frame.data(), frame.size()); }, 1 << 20))
                return;
            send (kReady, nullptr, 0);
        }

        auto& p = static_cast<PluginProcessor&> (processor);
        for (size_t m = 0; justOpened && m < numMeters; ++m)
            getMeter (p, m).enable (true); // as the original's editor does

        const auto levels = getLevels (p);
        if (std::exchange (justOpened, false) || levels != sent)
        {
            sent = levels;
            send (kLevels, &levels, sizeof (levels));
        }
    }

private:
    Levels getLevels (PluginProcessor& p) const
    {
        Levels levels {};
        for (size_t m = 0; m < numMeters; ++m)
        {
            auto& meter = getMeter (p, m);
            const juce::ScopedLock lock (meter.getLock()); // the audio thread doesn't take it
            const auto& peak = meter.getBufferPeak();
            const auto& maxPeak = meter.getmaxPeak();

            levels.numChannels = (uint32_t) juce::jmin (maxChannels, peak.size());
            for (size_t i = 0; i < levels.numChannels; ++i)
            {
                levels.meters[m].peak[i] = peak[i].load();
                levels.meters[m].maxPeak[i] = maxPeak[i].load();
            }
            levels.meters[m].resetCount = resetCounts[m];
        }
        return levels;
    }

    wclap_juce::FileSync files { getSettingsFolder() };
    Levels sent {};
    std::array<uint32_t, numMeters> resetCounts {};
    bool justOpened = false;
};
} // namespace

std::unique_ptr<wclap_juce::PageExtension> wclap_juce::createPageExtension() { return std::make_unique<Page>(); }

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_AUDIO_EFFECT, CLAP_PLUGIN_FEATURE_DISTORTION, nullptr };

    static const PluginInfo info {
        "com.zlaudio.plugins.ZLWarm", // the original's bundle id is the same for several plugins
        JucePlugin_Name,
        JucePlugin_Manufacturer,
        "https://github.com/ZL-Audio/ZLWarm",
        JucePlugin_VersionString,
        "Distortion and saturation",
        features,
        "/ui/index.html",
        (std::uint32_t) zlstate::windowW::defaultV,
        (std::uint32_t) zlstate::windowH::defaultV
    };

    return info;
}
