#pragma once

#include <array>
#include <functional>

#include <juce_gui_extra/juce_gui_extra.h>

#include "padsmith/models/SessionModels.h"

class PadGridComponent final : public juce::Component
{
public:
    PadGridComponent();

    int getSelectedPad() const { return selectedPad_; }
    void setSelectedPad(int padIndex);
    void syncPadLabelsFromSession(const padsmith::models::Session& session);

    std::function<void(int padIndex)> onSelectionChanged;

    void resized() override;

private:
    void armPad(int padIndex);

    int selectedPad_{0};
    std::array<juce::TextButton, 16> pads_{};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PadGridComponent)
};
