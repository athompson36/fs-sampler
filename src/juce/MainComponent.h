#pragma once

#include <memory>

#include <juce_gui_extra/juce_gui_extra.h>

#include "PadGridComponent.h"
#include "PadPreviewAudio.h"

namespace padsmith::gui
{
class PadSmithModel;
}

class MainComponent final : public juce::Component
{
public:
    MainComponent();
    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void refreshSessionDisplay();
    void openImportChooser();
    void playSelectedPad();
    void undoPressed();
    void redoPressed();
    void newSession();
    void openSessionChooser();
    void saveSessionQuick();
    void saveSessionAsChooser();

    std::unique_ptr<padsmith::gui::PadSmithModel> model_;
    juce::Label titleLabel_;
    juce::TextButton newSessionButton_;
    juce::TextButton openSessionButton_;
    juce::TextButton saveSessionButton_;
    juce::TextButton saveSessionAsButton_;
    juce::TextButton importButton_;
    juce::TextButton playButton_;
    juce::TextButton undoButton_;
    juce::TextButton redoButton_;
    PadGridComponent padGrid_;
    juce::Label sessionLabel_;
    juce::Label statsLabel_;
    juce::Label hintLabel_;
    std::unique_ptr<juce::FileChooser> fileChooser_;
    padsmith::gui::PadPreviewAudio previewAudio_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
