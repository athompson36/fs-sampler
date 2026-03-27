#pragma once

#include <optional>
#include <string>

#include "padsmith/audio/AudioDeviceService.h"

namespace padsmith::audio
{
struct RecordingRequest
{
    SelectedInputRoute route;
    double sampleRate{44100.0};
    std::string destinationPath;
};

struct RecordingResult
{
    std::string destinationPath;
    uint64_t frameCount{0};
    double sampleRate{44100.0};
};

class IRecordingEngine
{
public:
    virtual ~IRecordingEngine() = default;
    virtual bool startRecording(const RecordingRequest& request) = 0;
    virtual std::optional<RecordingResult> stopRecording() = 0;
    virtual bool isRecording() const = 0;
    virtual std::optional<RecordingRequest> activeRequest() const = 0;
};

class FakeRecordingEngine final : public IRecordingEngine
{
public:
    bool startRecording(const RecordingRequest& request) override;
    std::optional<RecordingResult> stopRecording() override;
    bool isRecording() const override;
    std::optional<RecordingRequest> activeRequest() const override;

private:
    std::optional<RecordingRequest> activeRequest_;
};
} // namespace padsmith::audio
