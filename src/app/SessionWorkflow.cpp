#include "padsmith/app/SessionWorkflow.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>

#include "padsmith/app/SessionFileStore.h"
#include "padsmith/models/SessionDto.h"

namespace padsmith::app
{
namespace
{
uint64_t nextDerivedNumericSuffix(const models::Session& session)
{
    uint64_t maxN = 0;
    for (const auto& d : session.derivedSamples)
    {
        if (d.id.size() > 8 && d.id.rfind("derived-", 0) == 0)
        {
            const unsigned long n = std::strtoul(d.id.c_str() + 8, nullptr, 10);
            maxN = std::max(maxN, static_cast<uint64_t>(n));
        }
    }
    return maxN + 1;
}

uint64_t nextSourceFileCounterValue(const models::Session& session)
{
    uint64_t maxN = 0;
    for (const auto& sf : session.sourceFiles)
    {
        if (sf.id.size() > 4 && sf.id.rfind("src-", 0) == 0)
        {
            const unsigned long n = std::strtoul(sf.id.c_str() + 4, nullptr, 10);
            maxN = std::max(maxN, static_cast<uint64_t>(n));
        }
    }
    return maxN + 1;
}

std::string makeUniqueKitId(const models::Session& session)
{
    for (int n = 1; n < 100000; ++n)
    {
        const std::string id = "kit-" + std::to_string(n);
        bool taken = false;
        for (const auto& k : session.kits)
        {
            if (k.id == id)
            {
                taken = true;
                break;
            }
        }
        if (!taken)
        {
            return id;
        }
    }
    return "kit-new";
}
} // namespace

std::optional<std::string> SessionWorkflow::addEmptyKit(const std::string& displayName)
{
    std::string name = displayName;
    while (!name.empty() && std::isspace(static_cast<unsigned char>(name.front())))
    {
        name.erase(name.begin());
    }
    while (!name.empty() && std::isspace(static_cast<unsigned char>(name.back())))
    {
        name.pop_back();
    }
    if (name.empty())
    {
        return std::nullopt;
    }

    notifySessionWillMutate();
    const std::string id = makeUniqueKitId(session_);
    session_.kits.push_back(models::makeDefaultKit(id, name));
    return id;
}

SessionWorkflow::SessionWorkflow(models::Session session, audio::AudioEngineFacade* audioFacade)
    : session_(std::move(session))
    , audioFacade_(audioFacade)
{
}

const models::Session& SessionWorkflow::session() const
{
    return session_;
}

void SessionWorkflow::notifySessionWillMutate()
{
    sessionUndo_.notifyWillMutate(session_);
}

bool SessionWorkflow::undoSession()
{
    if (!sessionUndo_.undo(session_))
    {
        return false;
    }
    syncSourceFileCounterFromSession();
    return true;
}

bool SessionWorkflow::redoSession()
{
    if (!sessionUndo_.redo(session_))
    {
        return false;
    }
    syncSourceFileCounterFromSession();
    return true;
}

bool SessionWorkflow::canUndoSession() const
{
    return sessionUndo_.canUndo();
}

bool SessionWorkflow::canRedoSession() const
{
    return sessionUndo_.canRedo();
}

SessionImportUseCase SessionWorkflow::makeImportUseCase(audio::IAudioFileImporter* importer, size_t waveformPeakCount)
{
    return SessionImportUseCase(
        session_,
        importer,
        waveformPeakCount,
        [this]() { notifySessionWillMutate(); });
}

SessionDrumUseCase SessionWorkflow::makeDrumUseCase()
{
    return SessionDrumUseCase(
        session_,
        [this]() { notifySessionWillMutate(); });
}

bool SessionWorkflow::selectMonoInput(const std::string& deviceId, int channelIndex)
{
    return audioFacade_ != nullptr && audioFacade_->selectMonoInput(deviceId, channelIndex);
}

bool SessionWorkflow::selectStereoInput(const std::string& deviceId, int leftChannelIndex, int rightChannelIndex)
{
    return audioFacade_ != nullptr && audioFacade_->selectStereoInput(deviceId, leftChannelIndex, rightChannelIndex);
}

bool SessionWorkflow::startMonitoring()
{
    if (audioFacade_ == nullptr)
    {
        return false;
    }
    return audioFacade_->startMonitoringSelectedInput();
}

void SessionWorkflow::stopMonitoring()
{
    if (audioFacade_ == nullptr)
    {
        return;
    }
    audioFacade_->stopMonitoring();
}

bool SessionWorkflow::isMonitoring() const
{
    return audioFacade_ != nullptr && audioFacade_->isMonitoring();
}

bool SessionWorkflow::beginRecording(const std::string& destinationPath, double sampleRate)
{
    if (audioFacade_ == nullptr || destinationPath.empty() || sampleRate <= 0.0)
    {
        return false;
    }
    const auto route = audioFacade_->currentRoute();
    if (route.deviceId.empty())
    {
        return false;
    }

    audio::RecordingRequest request{
        .route = route,
        .sampleRate = sampleRate,
        .destinationPath = destinationPath,
    };

    if (!audioFacade_->startRecording(request))
    {
        return false;
    }
    recordingRoute_ = route;
    return true;
}

std::optional<models::SourceAudioFile> SessionWorkflow::stopRecording()
{
    if (audioFacade_ == nullptr)
    {
        return std::nullopt;
    }

    const auto result = audioFacade_->stopRecording();
    if (!result.has_value() || !recordingRoute_.has_value())
    {
        return std::nullopt;
    }

    const auto route = recordingRoute_.value();
    recordingRoute_.reset();

    models::ChannelMode channelMode = route.mode == audio::InputRouteMode::Stereo
        ? models::ChannelMode::Stereo
        : models::ChannelMode::Mono;

    const double durationSeconds = result->sampleRate > 0.0
        ? static_cast<double>(result->frameCount) / result->sampleRate
        : 0.0;

    models::SourceAudioFile source{
        .id = "src-" + std::to_string(nextSourceFileCounter_++),
        .path = result->destinationPath,
        .channelMode = channelMode,
        .originalSampleRate = result->sampleRate,
        .durationSeconds = durationSeconds,
        .waveformCachePath = {},
    };

    sessionUndo_.notifyWillMutate(session_);
    session_.sourceFiles.push_back(source);
    syncSourceFileCounterFromSession();
    return source;
}

bool SessionWorkflow::assignFullSourceToPad(int padIndex, const std::string& sourceFileId)
{
    if (session_.kits.empty())
    {
        return false;
    }
    return assignFullSourceToPadInKit(padIndex, sourceFileId, session_.kits.front().id);
}

bool SessionWorkflow::assignFullSourceToPadInKit(int padIndex, const std::string& sourceFileId, const std::string& kitId)
{
    if (!models::isValidPadIndex(padIndex) || sourceFileId.empty() || kitId.empty())
    {
        return false;
    }
    if (session_.kits.empty())
    {
        return false;
    }

    models::Kit* kitPtr = nullptr;
    for (auto& k : session_.kits)
    {
        if (k.id == kitId)
        {
            kitPtr = &k;
            break;
        }
    }
    if (kitPtr == nullptr)
    {
        return false;
    }

    const models::SourceAudioFile* src = nullptr;
    for (const auto& sf : session_.sourceFiles)
    {
        if (sf.id == sourceFileId)
        {
            src = &sf;
            break;
        }
    }
    if (src == nullptr)
    {
        return false;
    }

    const int64_t totalFrames = static_cast<int64_t>(std::llround(
        src->durationSeconds * src->originalSampleRate));
    if (totalFrames <= 0)
    {
        return false;
    }

    notifySessionWillMutate();

    models::DerivedSample derived;
    derived.id = "derived-" + std::to_string(nextDerivedNumericSuffix(session_));
    derived.sourceFileId = src->id;
    derived.startSample = 0;
    derived.endSample = totalFrames;

    session_.derivedSamples.push_back(std::move(derived));

    return models::tryReplacePadSample(*kitPtr, padIndex, session_.derivedSamples.back().id);
}

bool SessionWorkflow::saveSessionToFile(const std::filesystem::path& path) const
{
    return saveSessionDtoAtomic(path, models::toDto(session_));
}

bool SessionWorkflow::loadSessionFromFile(const std::filesystem::path& path)
{
    const auto dtoOpt = loadSessionWithRecovery(path);
    if (!dtoOpt.has_value())
    {
        return false;
    }

    models::Session loaded = models::fromDto(dtoOpt.value());
    if (loaded.kits.empty())
    {
        loaded.kits.push_back(models::makeDefaultKit("kit-1", "Main kit"));
    }

    session_ = std::move(loaded);
    sessionUndo_.clear();
    recordingRoute_.reset();
    syncSourceFileCounterFromSession();
    return true;
}

void SessionWorkflow::syncSourceFileCounterFromSession()
{
    nextSourceFileCounter_ = nextSourceFileCounterValue(session_);
}
} // namespace padsmith::app

