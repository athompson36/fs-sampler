#pragma once

#include <string>
#include <vector>

#include "padsmith/dsp/WaveformOverview.h"

namespace padsmith::models
{

enum class ChannelMode
{
    Mono,
    Stereo
};

enum class PlaybackMode
{
    OneShot,
    Gated
};

struct SourceAudioFile
{
    std::string id;
    std::string path;
    ChannelMode channelMode{ChannelMode::Mono};
    double originalSampleRate{44100.0};
    double durationSeconds{0.0};
    std::string waveformCachePath;
    dsp::WaveformOverview waveformOverview;
};

struct DerivedSample
{
    std::string id;
    std::string sourceFileId;
    int64_t startSample{0};
    int64_t endSample{0};
    int64_t fadeInSamples{0};
    int64_t fadeOutSamples{0};
    bool normalized{false};
    std::string rootNote;
    double bpm{0.0};
};

struct Pad
{
    int index{0};
    std::string label;
    std::string color;
    std::string sampleId;
    int chokeGroup{0};
    PlaybackMode playbackMode{PlaybackMode::OneShot};
};

struct Kit
{
    std::string id;
    std::string name;
    std::vector<Pad> pads;
};

struct Session
{
    std::string sessionId;
    std::string name;
    std::string createdAtIso8601;
    double sampleRate{44100.0};
    std::vector<SourceAudioFile> sourceFiles;
    std::vector<DerivedSample> derivedSamples;
    std::vector<Kit> kits;
};

Kit makeDefaultKit(const std::string& id, const std::string& name);
Session makeDefaultSession(const std::string& sessionId, const std::string& name, double sampleRate);
bool isValidPadIndex(int index);
bool validateKitPads(const Kit& kit);
bool tryReplacePadSample(Kit& kit, int padIndex, const std::string& sampleId);
} // namespace padsmith::models
