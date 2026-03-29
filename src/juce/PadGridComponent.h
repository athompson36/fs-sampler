#pragma once

#include <array>
#include <functional>
#include <string>

#include <juce_gui_extra/juce_gui_extra.h>

#include "padsmith/models/SessionModels.h"

class PadGridComponent final : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    PadGridComponent();

    int getSelectedPad() const { return selectedPad_; }
    void setSelectedPad(int padIndex);
    void syncPadLabelsFromSession(const padsmith::models::Session& session, const std::string& kitId);

    std::function<void(int padIndex)> onSelectionChanged;
    std::function<void(int padIndex)> onPadDoubleClick;
    std::function<void(int padIndex, const juce::File& file)> onAudioFileDropped;
    std::function<bool(const juce::File& file)> isImportableAudioFile;

    void resized() override;
    void paintOverChildren(juce::Graphics& g) override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray& files, int x, int y) override;
    void fileDragMove(const juce::StringArray& files, int x, int y) override;
    void fileDragExit(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

private:
    void armPad(int padIndex);
    void handlePadClick(int padIndex);
    void setDropHoverPad(int padIndex);
    juce::Rectangle<int> getPadCellBounds(int padIndex) const;
    int padIndexAtLocalPosition(int localX, int localY) const;
    bool hasAnyImportableAudioFile(const juce::StringArray& files) const;
    juce::File firstImportableAudioFile(const juce::StringArray& files) const;
    bool fileLooksImportable(const juce::File& f) const;

    int selectedPad_{0};
    int lastClickPad_{-1};
    uint32_t lastClickTimeMs_{0};
    int dropHoverPad_{-1};
    std::array<juce::TextButton, 16> pads_{};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PadGridComponent)
};
