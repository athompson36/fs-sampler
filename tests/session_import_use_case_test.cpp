#include <cmath>
#include <string>

#include "padsmith/audio/AudioFileImporter.h"
#include "padsmith/app/SessionImportUseCase.h"
#include "padsmith/edit/SessionUndoRedo.h"
#include "padsmith/models/SessionModels.h"

int main()
{
    using namespace padsmith::audio;
    using namespace padsmith::app;
    using namespace padsmith::edit;
    using namespace padsmith::models;

    Session session = makeDefaultSession("import-1", "Import", 1.0);
    FakeAudioFileImporter importer;

    importer.setImport("/tmp/mono.wav", ImportedAudio{
        .samples = {0.0f, 1.0f, 0.5f, -0.5f},
        .sampleRate = 4.0,
        .channelMode = ChannelMode::Mono,
    });

    SessionImportUseCase useCase(session, &importer, /*waveformPeakCount=*/2);

    const auto missing = useCase.importFile("/tmp/missing.wav");
    if (missing.has_value() || !session.sourceFiles.empty())
    {
        return 1;
    }

    const auto importedOpt = useCase.importFile("/tmp/mono.wav");
    if (!importedOpt.has_value())
    {
        return 1;
    }

    const auto& imported = importedOpt.value();
    if (imported.path != "/tmp/mono.wav")
    {
        return 1;
    }
    if (imported.channelMode != ChannelMode::Mono)
    {
        return 1;
    }
    if (imported.originalSampleRate != 4.0)
    {
        return 1;
    }
    if (std::fabs(imported.durationSeconds - 1.0) > 0.0001)
    {
        return 1;
    }
    if (session.sourceFiles.size() != 1)
    {
        return 1;
    }
    if (session.sourceFiles.front().id != "src-1")
    {
        return 1;
    }

    const auto& ov = session.sourceFiles.front().waveformOverview;
    if (ov.peakCount != 2 || ov.peaks.size() != 2)
    {
        return 1;
    }
    // Bucket 0: {0.0, 1.0} => min=0, max=1
    if (std::fabs(ov.peaks[0].min - 0.0f) > 0.0001f || std::fabs(ov.peaks[0].max - 1.0f) > 0.0001f)
    {
        return 1;
    }
    // Bucket 1: {0.5, -0.5} => min=-0.5, max=0.5
    if (std::fabs(ov.peaks[1].min + 0.5f) > 0.0001f || std::fabs(ov.peaks[1].max - 0.5f) > 0.0001f)
    {
        return 1;
    }

    importer.setImport("/tmp/stereo.wav", ImportedAudio{
        .samples = {0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, -1.0f, 1.0f},
        .sampleRate = 4.0,
        .channelMode = ChannelMode::Stereo,
    });

    const auto importedStereoOpt = useCase.importFile("/tmp/stereo.wav");
    if (!importedStereoOpt.has_value())
    {
        return 1;
    }
    if (importedStereoOpt->channelMode != ChannelMode::Stereo)
    {
        return 1;
    }
    if (std::fabs(importedStereoOpt->durationSeconds - 1.0) > 0.0001)
    {
        return 1;
    }

    if (session.sourceFiles.size() != 2)
    {
        return 1;
    }
    const auto& ov2 = session.sourceFiles.back().waveformOverview;
    if (ov2.peakCount != 2 || ov2.peaks.size() != 2)
    {
        return 1;
    }
    // Downmix average L/R => frames 4: [0.5, 1.0, 0.0, 0.0]
    // Bucket 0: {0.5, 1.0} => min=0.5 max=1.0
    if (std::fabs(ov2.peaks[0].min - 0.5f) > 0.0001f || std::fabs(ov2.peaks[0].max - 1.0f) > 0.0001f)
    {
        return 1;
    }
    // Bucket 1: {0.0, 0.0} => min=0 max=0
    if (std::fabs(ov2.peaks[1].min - 0.0f) > 0.0001f || std::fabs(ov2.peaks[1].max - 0.0f) > 0.0001f)
    {
        return 1;
    }

    // beforeSessionMutate + undo restores pre-import session
    Session sessionUndo = makeDefaultSession("import-undo", "U", 44100.0);
    FakeAudioFileImporter importerUndo;
    importerUndo.setImport("/tmp/undo.wav", ImportedAudio{
        .samples = {1.0f, 0.0f},
        .sampleRate = 2.0,
        .channelMode = ChannelMode::Mono,
    });
    SessionUndoRedo stack;
    int mutateCalls = 0;
    SessionImportUseCase undoCase(
        sessionUndo,
        &importerUndo,
        2,
        [&]() {
            stack.notifyWillMutate(sessionUndo);
            ++mutateCalls;
        });
    if (!undoCase.importFile("/tmp/undo.wav").has_value())
    {
        return 1;
    }
    if (mutateCalls != 1 || sessionUndo.sourceFiles.size() != 1)
    {
        return 1;
    }
    if (!stack.canUndo() || !stack.undo(sessionUndo))
    {
        return 1;
    }
    if (!sessionUndo.sourceFiles.empty())
    {
        return 1;
    }

    return 0;
}

