#include "PadSmithModel.h"

#include "padsmith/audio/AudioDeviceService.h"
#include "padsmith/audio/AudioEngineFacade.h"
#include "padsmith/audio/InputMonitor.h"
#include "padsmith/audio/RecordingEngine.h"
#include "padsmith/app/SessionImportUseCase.h"
#include "padsmith/models/SessionModels.h"

namespace padsmith::gui
{
struct PadSmithModel::Impl
{
    std::unique_ptr<audio::FakeAudioDeviceService> deviceService;
    std::unique_ptr<audio::FakeRecordingEngine> recordingEngine;
    std::unique_ptr<audio::FakeInputMonitor> inputMonitor;
    std::unique_ptr<audio::AudioEngineFacade> facade;
};

PadSmithModel::PadSmithModel()
    : impl_(std::make_unique<Impl>())
{
    impl_->deviceService = std::make_unique<audio::FakeAudioDeviceService>();
    impl_->recordingEngine = std::make_unique<audio::FakeRecordingEngine>();
    impl_->inputMonitor = std::make_unique<audio::FakeInputMonitor>();

    impl_->deviceService->setDevices({
        audio::AudioDevice{
            .id = "stub-input",
            .name = "Stub input (replace with Core Audio)",
            .inputChannels = {
                audio::AudioInputChannel{.index = 0, .name = "1"},
                audio::AudioInputChannel{.index = 1, .name = "2"},
            },
        },
    });

    impl_->facade = std::make_unique<audio::AudioEngineFacade>(
        std::move(impl_->deviceService),
        std::move(impl_->recordingEngine),
        std::move(impl_->inputMonitor));

    models::Session session = models::makeDefaultSession("gui-session", "Untitled session", 48000.0);
    session.kits.push_back(models::makeDefaultKit("kit-1", "Main kit"));

    workflow_ = std::make_unique<app::SessionWorkflow>(std::move(session), impl_->facade.get());
    sessionDirty_ = false;
}

bool PadSmithModel::importAudioAssigningToPad(const std::string& absolutePath, int padIndex, const std::string& kitId)
{
    if (!models::isValidPadIndex(padIndex) || kitId.empty())
    {
        return false;
    }
    app::SessionImportUseCase uc = workflow_->makeImportUseCase(&fileImporter_, 512);
    const auto src = uc.importFile(absolutePath);
    if (!src.has_value())
    {
        return false;
    }
    if (!workflow_->assignFullSourceToPadInKit(padIndex, src->id, kitId))
    {
        return false;
    }
    sessionDirty_ = true;
    return true;
}

std::optional<std::string> PadSmithModel::addEmptyKit(const std::string& displayName)
{
    const auto id = workflow_->addEmptyKit(displayName);
    if (!id.has_value())
    {
        return std::nullopt;
    }
    sessionDirty_ = true;
    return id;
}

bool PadSmithModel::saveSessionToPath(const std::filesystem::path& path)
{
    if (!workflow_->saveSessionToFile(path))
    {
        return false;
    }
    sessionFilePath_ = path;
    sessionDirty_ = false;
    return true;
}

bool PadSmithModel::loadSessionFromPath(const std::filesystem::path& path)
{
    if (!workflow_->loadSessionFromFile(path))
    {
        return false;
    }
    sessionFilePath_ = path;
    sessionDirty_ = false;
    return true;
}

void PadSmithModel::resetToUntitledSession()
{
    models::Session session = models::makeDefaultSession("gui-session", "Untitled session", 48000.0);
    session.kits.push_back(models::makeDefaultKit("kit-1", "Main kit"));
    workflow_ = std::make_unique<app::SessionWorkflow>(std::move(session), impl_->facade.get());
    sessionFilePath_.reset();
    sessionDirty_ = false;
}

bool PadSmithModel::undoSessionEdit()
{
    if (!workflow_->undoSession())
    {
        return false;
    }
    sessionDirty_ = true;
    return true;
}

bool PadSmithModel::redoSessionEdit()
{
    if (!workflow_->redoSession())
    {
        return false;
    }
    sessionDirty_ = true;
    return true;
}

PadSmithModel::~PadSmithModel() = default;
} // namespace padsmith::gui
