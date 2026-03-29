#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "padsmith/audio/AudioEngineFacade.h"
#include "padsmith/app/SessionDrumUseCase.h"
#include "padsmith/app/SessionImportUseCase.h"
#include "padsmith/edit/SessionUndoRedo.h"
#include "padsmith/models/SessionModels.h"

namespace padsmith::app
{
class SessionWorkflow
{
public:
    SessionWorkflow(models::Session session, audio::AudioEngineFacade* audioFacade);

    const models::Session& session() const;

    // Call before mutating `session()` from outside this class (pad assignment, imports, etc.).
    void notifySessionWillMutate();

    // Use cases that wire `notifySessionWillMutate` before each session mutation.
    SessionImportUseCase makeImportUseCase(audio::IAudioFileImporter* importer, size_t waveformPeakCount);
    SessionDrumUseCase makeDrumUseCase();

    bool undoSession();
    bool redoSession();
    bool canUndoSession() const;
    bool canRedoSession() const;

    bool selectMonoInput(const std::string& deviceId, int channelIndex);
    bool selectStereoInput(const std::string& deviceId, int leftChannelIndex, int rightChannelIndex);

    bool startMonitoring();
    void stopMonitoring();
    bool isMonitoring() const;

    // Starts recording and prepares the workflow state. On success, the source file is committed
    // to `session.sourceFiles` when `stopRecording()` is called.
    bool beginRecording(const std::string& destinationPath, double sampleRate);
    std::optional<models::SourceAudioFile> stopRecording();

    // Creates a full-span derived sample for the source file and assigns it to the pad in the first kit.
    bool assignFullSourceToPad(int padIndex, const std::string& sourceFileId);

    // Same as assignFullSourceToPad but targets the kit with the given id.
    bool assignFullSourceToPadInKit(int padIndex, const std::string& sourceFileId, const std::string& kitId);

    // Appends a new empty 16-pad kit. Returns the new kit id, or nullopt on invalid name (empty after trim).
    std::optional<std::string> addEmptyKit(const std::string& displayName);

    bool saveSessionToFile(const std::filesystem::path& path) const;
    bool loadSessionFromFile(const std::filesystem::path& path);

private:
    models::Session session_;
    audio::AudioEngineFacade* audioFacade_{nullptr};
    edit::SessionUndoRedo sessionUndo_;

    std::optional<audio::SelectedInputRoute> recordingRoute_;
    uint64_t nextSourceFileCounter_{1};

    void syncSourceFileCounterFromSession();
};
} // namespace padsmith::app

