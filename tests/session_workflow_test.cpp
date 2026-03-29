#include <cmath>
#include <filesystem>
#include <memory>

#include "padsmith/audio/AudioDeviceService.h"
#include "padsmith/audio/AudioEngineFacade.h"
#include "padsmith/audio/AudioFileImporter.h"
#include "padsmith/app/SessionWorkflow.h"
#include "padsmith/audio/InputMonitor.h"
#include "padsmith/audio/RecordingEngine.h"
#include "padsmith/models/SessionModels.h"

int main()
{
    using namespace padsmith::audio;
    using namespace padsmith::models;
    using namespace padsmith::app;

    auto deviceService = std::make_unique<FakeAudioDeviceService>();
    auto recordingEngine = std::make_unique<FakeRecordingEngine>();
    auto inputMonitor = std::make_unique<FakeInputMonitor>();

    deviceService->setDevices({
        AudioDevice{
            .id = "dev-1",
            .name = "Primary",
            .inputChannels = {
                AudioInputChannel{.index = 0, .name = "L"},
                AudioInputChannel{.index = 1, .name = "R"},
            },
        },
    });

    AudioEngineFacade facade(std::move(deviceService), std::move(recordingEngine), std::move(inputMonitor));

    SessionWorkflow workflow(makeDefaultSession("session-1", "S1", 48000.0), &facade);
    if (workflow.beginRecording("/tmp/no-route.wav", 48000.0))
    {
        return 1;
    }

    if (!workflow.selectStereoInput("dev-1", 0, 1))
    {
        return 1;
    }
    if (!workflow.startMonitoring())
    {
        return 1;
    }
    if (!workflow.isMonitoring())
    {
        return 1;
    }

    if (!workflow.beginRecording("/tmp/take.wav", 48000.0))
    {
        return 1;
    }

    const auto sourceOpt = workflow.stopRecording();
    if (!sourceOpt.has_value())
    {
        return 1;
    }

    const auto& source = sourceOpt.value();
    if (source.path != "/tmp/take.wav")
    {
        return 1;
    }
    if (source.channelMode != ChannelMode::Stereo)
    {
        return 1;
    }
    if (std::fabs(source.durationSeconds - 1.0) > 0.001)
    {
        return 1;
    }
    if (workflow.session().sourceFiles.size() != 1)
    {
        return 1;
    }
    if (workflow.stopRecording().has_value())
    {
        return 1;
    }

    workflow.stopMonitoring();
    if (workflow.isMonitoring())
    {
        return 1;
    }

    if (!workflow.canUndoSession())
    {
        return 1;
    }
    if (!workflow.undoSession())
    {
        return 1;
    }
    if (workflow.session().sourceFiles.size() != 0)
    {
        return 1;
    }
    if (workflow.canUndoSession())
    {
        return 1;
    }
    if (!workflow.canRedoSession())
    {
        return 1;
    }
    if (!workflow.redoSession())
    {
        return 1;
    }
    if (workflow.session().sourceFiles.size() != 1)
    {
        return 1;
    }
    if (workflow.session().sourceFiles.front().id != "src-1")
    {
        return 1;
    }

    // Factory wiring: makeImportUseCase triggers undo before mutating session.
    Session wfImp = makeDefaultSession("wf-import", "WF Import", 48000.0);
    SessionWorkflow wfImport(std::move(wfImp), &facade);
    FakeAudioFileImporter fileImporter;
    fileImporter.setImport("/tmp/import-kit.wav", ImportedAudio{
        .samples = {0.25f, 0.25f},
        .sampleRate = 2.0,
        .channelMode = ChannelMode::Mono,
    });
    SessionImportUseCase importer = wfImport.makeImportUseCase(&fileImporter, 2);
    if (!importer.importFile("/tmp/import-kit.wav").has_value())
    {
        return 1;
    }
    if (wfImport.session().sourceFiles.size() != 1)
    {
        return 1;
    }
    if (!wfImport.canUndoSession() || !wfImport.undoSession())
    {
        return 1;
    }
    if (!wfImport.session().sourceFiles.empty())
    {
        return 1;
    }

    Session wfPad = makeDefaultSession("wf-pad", "Pad assign", 48000.0);
    wfPad.kits.push_back(makeDefaultKit("kit-a", "Kit A"));
    SessionWorkflow wfPadFlow(std::move(wfPad), &facade);
    FakeAudioFileImporter padImporter;
    padImporter.setImport("/tmp/pad-assign.wav", ImportedAudio{
        .samples = {0.1f, 0.1f, 0.1f, 0.1f},
        .sampleRate = 2.0,
        .channelMode = ChannelMode::Mono,
    });
    SessionImportUseCase padImport = wfPadFlow.makeImportUseCase(&padImporter, 2);
    const auto importedPad = padImport.importFile("/tmp/pad-assign.wav");
    if (!importedPad.has_value())
    {
        return 1;
    }
    const std::string sid = importedPad->id;
    if (!wfPadFlow.assignFullSourceToPad(3, sid))
    {
        return 1;
    }
    if (wfPadFlow.session().derivedSamples.size() != 1)
    {
        return 1;
    }
    if (wfPadFlow.session().kits[0].pads[3].sampleId != wfPadFlow.session().derivedSamples[0].id)
    {
        return 1;
    }

    const std::filesystem::path savePath = std::filesystem::temp_directory_path() / "padsmith_session_workflow_save_test.json";
    std::filesystem::remove(savePath);
    Session saveS = makeDefaultSession("roundtrip-1", "Roundtrip", 44100.0);
    saveS.kits.push_back(makeDefaultKit("k1", "Kit"));
    SessionWorkflow wfSave(std::move(saveS), &facade);
    if (!wfSave.saveSessionToFile(savePath))
    {
        return 1;
    }
    Session loadSeed = makeDefaultSession("other", "Other", 48000.0);
    SessionWorkflow wfLoad(std::move(loadSeed), &facade);
    if (!wfLoad.loadSessionFromFile(savePath))
    {
        return 1;
    }
    if (wfLoad.session().sessionId != "roundtrip-1" || wfLoad.session().name != "Roundtrip")
    {
        return 1;
    }
    if (wfLoad.session().kits.size() != 1 || wfLoad.session().kits[0].pads.size() != 16)
    {
        return 1;
    }
    std::filesystem::remove(savePath);

    Session multiKit = makeDefaultSession("mk", "Multi", 48000.0);
    multiKit.kits.push_back(makeDefaultKit("kit-a", "A"));
    multiKit.kits.push_back(makeDefaultKit("kit-b", "B"));
    SessionWorkflow wfMulti(std::move(multiKit), &facade);
    FakeAudioFileImporter multiImporter;
    multiImporter.setImport("/tmp/multi-kit.wav", ImportedAudio{
        .samples = {0.2f, 0.2f},
        .sampleRate = 2.0,
        .channelMode = ChannelMode::Mono,
    });
    SessionImportUseCase multiImport = wfMulti.makeImportUseCase(&multiImporter, 2);
    const auto multiSrc = multiImport.importFile("/tmp/multi-kit.wav");
    if (!multiSrc.has_value())
    {
        return 1;
    }
    if (!wfMulti.assignFullSourceToPadInKit(0, multiSrc->id, "kit-b"))
    {
        return 1;
    }
    std::string aPad0Sample;
    std::string bPad0Sample;
    for (const auto& p : wfMulti.session().kits[0].pads)
    {
        if (p.index == 0)
        {
            aPad0Sample = p.sampleId;
            break;
        }
    }
    for (const auto& p : wfMulti.session().kits[1].pads)
    {
        if (p.index == 0)
        {
            bPad0Sample = p.sampleId;
            break;
        }
    }
    if (!aPad0Sample.empty())
    {
        return 1;
    }
    if (bPad0Sample != wfMulti.session().derivedSamples.back().id)
    {
        return 1;
    }

    Session twoKitSeed = makeDefaultSession("tk", "Two", 48000.0);
    twoKitSeed.kits.push_back(makeDefaultKit("kit-a", "A"));
    SessionWorkflow wfTwo(std::move(twoKitSeed), &facade);
    const auto newKitId = wfTwo.addEmptyKit("Kit B");
    if (!newKitId.has_value())
    {
        return 1;
    }
    if (wfTwo.session().kits.size() != 2)
    {
        return 1;
    }
    if (wfTwo.session().kits[1].name != "Kit B" || wfTwo.session().kits[1].id != *newKitId)
    {
        return 1;
    }

    Session noKitsYet = makeDefaultSession("ek", "Empty kits", 48000.0);
    SessionWorkflow wfEmpty(std::move(noKitsYet), &facade);
    if (wfEmpty.addEmptyKit("").has_value())
    {
        return 1;
    }
    if (wfEmpty.addEmptyKit(" \t ").has_value())
    {
        return 1;
    }
    if (!wfEmpty.session().kits.empty())
    {
        return 1;
    }

    Session idSeed = makeDefaultSession("idk", "Id", 48000.0);
    idSeed.kits.push_back(makeDefaultKit("kit-1", "First"));
    SessionWorkflow wfId(std::move(idSeed), &facade);
    const auto skipId = wfId.addEmptyKit("Second");
    if (!skipId.has_value() || *skipId != "kit-2")
    {
        return 1;
    }

    return 0;
}

