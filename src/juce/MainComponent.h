#pragma once

#include <functional>
#include <memory>
#include <string>

#include <juce_gui_extra/juce_gui_extra.h>

#include "PadGridComponent.h"
#include "PadPreviewAudio.h"

namespace juce
{
class ApplicationProperties;
}

namespace padsmith::gui
{
class PadSmithModel;
}

class MainComponent final : public juce::Component, public juce::MenuBarModel
{
public:
    explicit MainComponent(juce::ApplicationProperties& appProperties);
    ~MainComponent() override;
    void paint(juce::Graphics& g) override;
    void resized() override;
    void parentHierarchyChanged() override;

    juce::StringArray getMenuBarNames() override;
    juce::PopupMenu getMenuForIndex(int topLevelMenuIndex, const juce::String& menuName) override;
    void menuItemSelected(int menuItemID, int topLevelMenuIndex) override;

    // Called from MainWindow key listener (works when focus is on child controls).
    bool handleAppShortcuts(const juce::KeyPress& key);

    // Quit / close window: prompts if there are unsaved edits.
    void requestApplicationQuit();

    // Open a session from argv / "Open With" (unsaved prompt if needed).
    void openSessionFileFromLaunch(const juce::File& file);

private:
    void refreshSessionDisplay();
    void syncNativeWindowChrome();
    void openImportChooser();
    void playSelectedPad();
    void playPad(int padIndex);
    void stopPreview();
    void undoPressed();
    void redoPressed();
    void newSession();
    void openSessionChooser();
    void performOpenSessionChooser();
    void withUnsavedChangesHandled(std::function<void()> proceed);
    void launchSaveSessionChooserThen(std::function<void()> proceedAfterSuccessfulSave);
    void saveSessionQuick();
    void saveSessionAsChooser();
    void openExportKitChooser();
    void addNewKitPressed();
    void syncExportKitCombo();
    std::string activeKitId() const;
    void loadSessionFromFileReplacing(const juce::File& file);

    juce::ApplicationProperties& appProperties_;
    std::unique_ptr<padsmith::gui::PadSmithModel> model_;
    juce::StringArray recentPathsForMenu_;
    juce::MenuBarComponent menuBar_;
    juce::Label exportKitLabel_;
    juce::ComboBox exportKitCombo_;
    juce::TextButton newKitButton_;
    std::string exportKitSelectionId_;
    juce::Label titleLabel_;
    juce::TextButton newSessionButton_;
    juce::TextButton openSessionButton_;
    juce::TextButton saveSessionButton_;
    juce::TextButton saveSessionAsButton_;
    juce::TextButton exportKitButton_;
    juce::TextButton importButton_;
    juce::TextButton playButton_;
    juce::TextButton stopButton_;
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
