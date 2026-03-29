#include "PadPreviewAudio.h"

namespace padsmith::gui
{
namespace
{
constexpr int kReadAheadSamples = 32768;
}

PadPreviewAudio::PadPreviewAudio()
    : readAheadThread_("PadSmith preview")
{
    formatManager_.registerBasicFormats();
    readAheadThread_.startThread(juce::Thread::Priority::normal);

    const juce::String err = deviceManager_.initialise(0, 2, nullptr, true);
    juce::ignoreUnused(err);

    deviceManager_.addAudioCallback(&audioSourcePlayer_);
    audioSourcePlayer_.setSource(&transportSource_);
    transportSource_.addChangeListener(this);
}

PadPreviewAudio::~PadPreviewAudio()
{
    transportSource_.removeChangeListener(this);
    stop();
    transportSource_.setSource(nullptr);
    audioSourcePlayer_.setSource(nullptr);
    deviceManager_.removeAudioCallback(&audioSourcePlayer_);
    readAheadThread_.stopThread(-1);
}

void PadPreviewAudio::stop()
{
    transportSource_.stop();
    transportSource_.setSource(nullptr);
    readerSource_.reset();
    postPlayingState();
}

void PadPreviewAudio::changeListenerCallback(juce::ChangeBroadcaster* source)
{
    juce::ignoreUnused(source);
    postPlayingState();
}

void PadPreviewAudio::postPlayingState()
{
    if (onPlayingChanged)
    {
        onPlayingChanged(transportSource_.isPlaying());
    }
}

void PadPreviewAudio::playPad(const padsmith::models::Session& session, int padIndex, const std::string& kitId)
{
    stop();

    if (!models::isValidPadIndex(padIndex) || session.kits.empty())
    {
        postPlayingState();
        return;
    }

    const models::Kit* kitPtr = nullptr;
    if (!kitId.empty())
    {
        for (const auto& k : session.kits)
        {
            if (k.id == kitId)
            {
                kitPtr = &k;
                break;
            }
        }
    }
    if (kitPtr == nullptr)
    {
        kitPtr = &session.kits.front();
    }

    const auto& kit = *kitPtr;
    const models::Pad* padPtr = nullptr;
    for (const auto& p : kit.pads)
    {
        if (p.index == padIndex)
        {
            padPtr = &p;
            break;
        }
    }
    if (padPtr == nullptr || padPtr->sampleId.empty())
    {
        postPlayingState();
        return;
    }

    const models::DerivedSample* derivedPtr = nullptr;
    for (const auto& d : session.derivedSamples)
    {
        if (d.id == padPtr->sampleId)
        {
            derivedPtr = &d;
            break;
        }
    }
    if (derivedPtr == nullptr)
    {
        postPlayingState();
        return;
    }

    const models::SourceAudioFile* srcPtr = nullptr;
    for (const auto& s : session.sourceFiles)
    {
        if (s.id == derivedPtr->sourceFileId)
        {
            srcPtr = &s;
            break;
        }
    }
    if (srcPtr == nullptr)
    {
        postPlayingState();
        return;
    }

    const juce::File file(juce::String{srcPtr->path});
    if (!file.existsAsFile())
    {
        postPlayingState();
        return;
    }

    const int64_t regionLen = derivedPtr->endSample - derivedPtr->startSample;
    if (regionLen <= 0)
    {
        postPlayingState();
        return;
    }

    std::unique_ptr<juce::AudioFormatReader> baseReader(formatManager_.createReaderFor(file));
    if (baseReader == nullptr)
    {
        postPlayingState();
        return;
    }

    auto* subsection = new juce::AudioSubsectionReader(
        baseReader.release(),
        derivedPtr->startSample,
        regionLen,
        true);

    const double sourceRate = subsection->sampleRate;

    readerSource_ = std::make_unique<juce::AudioFormatReaderSource>(subsection, true);

    transportSource_.setSource(
        readerSource_.get(),
        kReadAheadSamples,
        &readAheadThread_,
        sourceRate);

    transportSource_.setPosition(0);
    transportSource_.start();
    postPlayingState();
}
} // namespace padsmith::gui
