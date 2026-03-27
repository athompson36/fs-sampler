#include "padsmith/audio/RecordingEngine.h"

namespace padsmith::audio
{
bool FakeRecordingEngine::startRecording(const RecordingRequest& request)
{
    if (activeRequest_.has_value())
    {
        return false;
    }
    if (request.route.deviceId.empty() || request.sampleRate <= 0.0 || request.destinationPath.empty())
    {
        return false;
    }

    activeRequest_ = request;
    return true;
}

std::optional<RecordingResult> FakeRecordingEngine::stopRecording()
{
    if (!activeRequest_.has_value())
    {
        return std::nullopt;
    }

    const RecordingResult result{
        .destinationPath = activeRequest_->destinationPath,
        .frameCount = static_cast<uint64_t>(activeRequest_->sampleRate),
        .sampleRate = activeRequest_->sampleRate,
    };
    activeRequest_.reset();
    return result;
}

bool FakeRecordingEngine::isRecording() const
{
    return activeRequest_.has_value();
}

std::optional<RecordingRequest> FakeRecordingEngine::activeRequest() const
{
    return activeRequest_;
}
} // namespace padsmith::audio
