#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>

#include "padsmith/app/SessionWorkflow.h"

#include "JuceAudioFileImporter.h"

namespace padsmith::gui
{
// Owns audio engine (stub) + default session for the GUI shell. Real device I/O will replace fakes.
class PadSmithModel final
{
public:
    PadSmithModel();
    ~PadSmithModel();

    PadSmithModel(const PadSmithModel&) = delete;
    PadSmithModel& operator=(const PadSmithModel&) = delete;
    PadSmithModel(PadSmithModel&&) = delete;
    PadSmithModel& operator=(PadSmithModel&&) = delete;

    app::SessionWorkflow& workflow() { return *workflow_; }
    const app::SessionWorkflow& workflow() const { return *workflow_; }

    bool importAudioAssigningToPad(const std::string& absolutePath, int padIndex);

    bool saveSessionToPath(const std::filesystem::path& path);
    bool loadSessionFromPath(const std::filesystem::path& path);
    void resetToUntitledSession();

    const std::optional<std::filesystem::path>& sessionFilePath() const { return sessionFilePath_; }

private:
    std::optional<std::filesystem::path> sessionFilePath_;
    JuceAudioFileImporter fileImporter_;
    struct Impl;
    std::unique_ptr<Impl> impl_;
    std::unique_ptr<app::SessionWorkflow> workflow_;
};
} // namespace padsmith::gui
