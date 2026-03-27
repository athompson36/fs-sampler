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
}

PadPreviewAudio::~PadPreviewAudio()
{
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
}

void PadPreviewAudio::playPad(const padsmith::models::Session& session, int padIndex)
{
    stop();

    if (!models::isValidPadIndex(padIndex) || session.kits.empty())
    {
        return;
    }

    const auto& kit = session.kits.front();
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
        return;
    }

    const juce::File file(juce::String{srcPtr->path});
    if (!file.existsAsFile())
    {
        return;
    }

    const int64_t regionLen = derivedPtr->endSample - derivedPtr->startSample;
    if (regionLen <= 0)
    {
        return;
    }

    std::unique_ptr<juce::AudioFormatReader> baseReader(formatManager_.createReaderFor(file));
    if (baseReader == nullptr)
    {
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
}
} // namespace padsmith::gui
