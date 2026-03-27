#include "MainComponent.h"

#include <filesystem>

#include "PadSmithModel.h"

#include "padsmith/core/AppIdentity.h"

namespace
{
juce::String joinSessionLines(const padsmith::gui::PadSmithModel& model)
{
    const auto& s = model.workflow().session();
    juce::String out;
    out << "Session: " << juce::String(s.name) << "\n";
    out << "Sample rate: " << juce::String(s.sampleRate, 0) << " Hz";
    if (model.sessionFilePath().has_value())
    {
        out << "\nFile: " << juce::String(model.sessionFilePath()->string());
    }
    return out;
}

juce::String joinStatsLines(const padsmith::gui::PadSmithModel& model)
{
    const auto& s = model.workflow().session();
    juce::String out;
    const int kitCount = static_cast<int>(s.kits.size());
    int padCount = 0;
    if (!s.kits.empty())
    {
        padCount = static_cast<int>(s.kits.front().pads.size());
    }
    out << "Kits: " << kitCount << "   Pads (first kit): " << padCount << "\n";
    out << "Source files: " << static_cast<int>(s.sourceFiles.size()) << "   Derived: "
        << static_cast<int>(s.derivedSamples.size());
    return out;
}
} // namespace

MainComponent::MainComponent()
{
    model_ = std::make_unique<padsmith::gui::PadSmithModel>();

    setSize(860, 560);

    newSessionButton_.setButtonText("New");
    newSessionButton_.setTooltip("Start a fresh untitled session (not saved yet).");
    newSessionButton_.onClick = [this] { newSession(); };

    openSessionButton_.setButtonText("Open…");
    openSessionButton_.setTooltip("Load session JSON (with recovery from .autosave if needed).");
    openSessionButton_.onClick = [this] { openSessionChooser(); };

    saveSessionButton_.setButtonText("Save");
    saveSessionButton_.setTooltip("Save to the current file, or prompt if none.");
    saveSessionButton_.onClick = [this] { saveSessionQuick(); };

    saveSessionAsButton_.setButtonText("Save As…");
    saveSessionAsButton_.setTooltip("Save session to a new JSON file.");
    saveSessionAsButton_.onClick = [this] { saveSessionAsChooser(); };

    importButton_.setButtonText("Import audio…");
    importButton_.setTooltip("Imports the chosen file to the selected pad (full file, new derived sample).");

    playButton_.setButtonText("Play");
    playButton_.setTooltip("Play the derived sample on the selected pad (if loaded).");
    playButton_.onClick = [this] { playSelectedPad(); };

    undoButton_.setButtonText("Undo");
    undoButton_.onClick = [this] { undoPressed(); };

    redoButton_.setButtonText("Redo");
    redoButton_.onClick = [this] { redoPressed(); };

    titleLabel_.setText(
        juce::String(padsmith::core::appName()) + " " + juce::String(padsmith::core::appVersion()),
        juce::dontSendNotification);
    titleLabel_.setJustificationType(juce::Justification::centredLeft);
    titleLabel_.setFont(juce::FontOptions(22.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel_);

    addAndMakeVisible(newSessionButton_);
    addAndMakeVisible(openSessionButton_);
    addAndMakeVisible(saveSessionButton_);
    addAndMakeVisible(saveSessionAsButton_);
    addAndMakeVisible(importButton_);
    addAndMakeVisible(playButton_);
    addAndMakeVisible(undoButton_);
    addAndMakeVisible(redoButton_);

    addAndMakeVisible(padGrid_);
    padGrid_.onSelectionChanged = [this](int) {
        hintLabel_.setText(
            "Selected pad " + juce::String(padGrid_.getSelectedPad() + 1)
                + " — Import assigns here; Play previews the pad if it has a sample.",
            juce::dontSendNotification);
    };

    sessionLabel_.setJustificationType(juce::Justification::topLeft);
    sessionLabel_.setFont(juce::FontOptions(15.0f));
    addAndMakeVisible(sessionLabel_);

    statsLabel_.setJustificationType(juce::Justification::topLeft);
    statsLabel_.setFont(juce::FontOptions(14.0f));
    addAndMakeVisible(statsLabel_);

    hintLabel_.setJustificationType(juce::Justification::topLeft);
    hintLabel_.setFont(juce::FontOptions(13.0f));
    hintLabel_.setMinimumHorizontalScale(0.75f);
    addAndMakeVisible(hintLabel_);

    importButton_.onClick = [this] { openImportChooser(); };

    refreshSessionDisplay();
}

void MainComponent::refreshSessionDisplay()
{
    sessionLabel_.setText(joinSessionLines(*model_), juce::dontSendNotification);
    statsLabel_.setText(joinStatsLines(*model_), juce::dontSendNotification);
    padGrid_.syncPadLabelsFromSession(model_->workflow().session());

    undoButton_.setEnabled(model_->workflow().canUndoSession());
    redoButton_.setEnabled(model_->workflow().canRedoSession());
}

void MainComponent::newSession()
{
    previewAudio_.stop();
    model_->resetToUntitledSession();
    padGrid_.setSelectedPad(0);
    refreshSessionDisplay();
}

void MainComponent::openSessionChooser()
{
    fileChooser_ = std::make_unique<juce::FileChooser>(
        "Open session",
        juce::File{},
        "*.json");

    constexpr auto flags =
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;

    fileChooser_->launchAsync(flags, [this](const juce::FileChooser& chooser) {
        const juce::URL url = chooser.getURLResult();
        fileChooser_.reset();

        if (!url.isLocalFile())
        {
            return;
        }

        const juce::File file = url.getLocalFile();
        if (model_->loadSessionFromPath(std::filesystem::path(file.getFullPathName().toStdString())))
        {
            previewAudio_.stop();
            padGrid_.setSelectedPad(0);
            refreshSessionDisplay();
        }
    });
}

void MainComponent::saveSessionQuick()
{
    const auto& path = model_->sessionFilePath();
    if (!path.has_value())
    {
        saveSessionAsChooser();
        return;
    }

    if (model_->saveSessionToPath(*path))
    {
        refreshSessionDisplay();
    }
}

void MainComponent::saveSessionAsChooser()
{
    juce::File start{};
    if (model_->sessionFilePath().has_value())
    {
        start = juce::File{model_->sessionFilePath()->string()};
    }

    fileChooser_ = std::make_unique<juce::FileChooser>("Save session", start, "*.json");

    constexpr auto flags =
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles;

    fileChooser_->launchAsync(flags, [this](const juce::FileChooser& chooser) {
        fileChooser_.reset();

        const juce::File file = chooser.getResult();
        if (file == juce::File{})
        {
            return;
        }

        if (model_->saveSessionToPath(std::filesystem::path(file.getFullPathName().toStdString())))
        {
            previewAudio_.stop();
            refreshSessionDisplay();
        }
    });
}

void MainComponent::playSelectedPad()
{
    previewAudio_.playPad(model_->workflow().session(), padGrid_.getSelectedPad());
}

void MainComponent::undoPressed()
{
    if (model_->workflow().undoSession())
    {
        previewAudio_.stop();
        refreshSessionDisplay();
    }
}

void MainComponent::redoPressed()
{
    if (model_->workflow().redoSession())
    {
        previewAudio_.stop();
        refreshSessionDisplay();
    }
}

void MainComponent::openImportChooser()
{
    fileChooser_ = std::make_unique<juce::FileChooser>(
        "Import audio",
        juce::File{},
        "*.wav;*.aiff;*.aif;*.flac;*.mp3");

    constexpr auto flags =
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;

    fileChooser_->launchAsync(flags, [this](const juce::FileChooser& chooser) {
        const juce::URL url = chooser.getURLResult();
        fileChooser_.reset();

        if (!url.isLocalFile())
        {
            return;
        }

        const juce::String path = url.getLocalFile().getFullPathName();
        if (path.isEmpty())
        {
            return;
        }

        if (model_->importAudioAssigningToPad(path.toStdString(), padGrid_.getSelectedPad()))
        {
            previewAudio_.stop();
            refreshSessionDisplay();
        }
    });
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
}

void MainComponent::resized()
{
    auto r = getLocalBounds().reduced(24);
    const int titleH = 34;
    const int gap = 10;
    const int rowH = 30;
    titleLabel_.setBounds(r.removeFromTop(titleH));
    r.removeFromTop(gap);

    auto fileRow = r.removeFromTop(rowH);
    newSessionButton_.setBounds(fileRow.removeFromLeft(52));
    fileRow.removeFromLeft(6);
    openSessionButton_.setBounds(fileRow.removeFromLeft(72));
    fileRow.removeFromLeft(6);
    saveSessionButton_.setBounds(fileRow.removeFromLeft(58));
    fileRow.removeFromLeft(6);
    saveSessionAsButton_.setBounds(fileRow.removeFromLeft(88));

    r.removeFromTop(6);
    auto editRow = r.removeFromTop(rowH);
    importButton_.setBounds(editRow.removeFromLeft(130));
    editRow.removeFromLeft(8);
    playButton_.setBounds(editRow.removeFromLeft(72));
    editRow.removeFromLeft(8);
    undoButton_.setBounds(editRow.removeFromLeft(72));
    editRow.removeFromLeft(8);
    redoButton_.setBounds(editRow.removeFromLeft(72));

    r.removeFromTop(gap);
    padGrid_.setBounds(r.removeFromTop(240));
    r.removeFromTop(gap);
    sessionLabel_.setBounds(r.removeFromTop(64));
    r.removeFromTop(6);
    statsLabel_.setBounds(r.removeFromTop(48));
    r.removeFromTop(8);
    hintLabel_.setBounds(r);
}
