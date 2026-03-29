#include "MainComponent.h"

#include <filesystem>

#include <juce_data_structures/juce_data_structures.h>

#include "PadSmithModel.h"
#include "RecentSessionPaths.h"

#include "padsmith/app/SessionExportUseCase.h"
#include "padsmith/core/AppIdentity.h"

namespace
{
juce::String sanitizeExportFolderName(juce::String s)
{
    s = s.trim();
    for (int i = s.length(); --i >= 0;)
    {
        const juce::juce_wchar c = s[i];
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' ||
            c == '|' || c == '\r' || c == '\n')
        {
            s = s.replaceSection(i, 1, "-");
        }
    }
    while (s.isNotEmpty() && (s.getLastCharacter() == '.' || s.getLastCharacter() == ' '))
    {
        s = s.dropLastCharacters(1);
    }
    if (s.isEmpty())
    {
        return "Export";
    }
    return s;
}

juce::String joinSessionLines(const padsmith::gui::PadSmithModel& model)
{
    const auto& s = model.workflow().session();
    juce::String out;
    out << "Session: " << juce::String(s.name);
    if (model.sessionDirty())
    {
        out << "  · unsaved";
    }
    out << "\n";
    out << "Sample rate: " << juce::String(s.sampleRate, 0) << " Hz";
    if (model.sessionFilePath().has_value())
    {
        out << "\nFile: " << juce::String(model.sessionFilePath()->string());
    }
    return out;
}

juce::String joinStatsLines(const padsmith::gui::PadSmithModel& model, const std::string& activeKitId)
{
    const auto& s = model.workflow().session();
    juce::String out;
    const int kitCount = static_cast<int>(s.kits.size());

    const padsmith::models::Kit* kitPtr = nullptr;
    if (!activeKitId.empty())
    {
        for (const auto& k : s.kits)
        {
            if (k.id == activeKitId)
            {
                kitPtr = &k;
                break;
            }
        }
    }
    if (kitPtr == nullptr && !s.kits.empty())
    {
        kitPtr = &s.kits.front();
    }

    juce::String kitLine = "Kits: " + juce::String(kitCount);
    if (kitPtr != nullptr)
    {
        kitLine << "   Active: \"" << juce::String(kitPtr->name) << "\" (" << juce::String(kitPtr->id) << ")   Pads: "
                << static_cast<int>(kitPtr->pads.size());
    }
    out << kitLine << "\n";
    out << "Source files: " << static_cast<int>(s.sourceFiles.size()) << "   Derived: "
        << static_cast<int>(s.derivedSamples.size());
    return out;
}

juce::String menuShortcutCmd(char keyChar)
{
    return juce::KeyPress(static_cast<int>(keyChar), juce::ModifierKeys::commandModifier, 0)
        .getTextDescriptionWithIcons();
}

juce::String menuShortcutCmdShift(char keyChar)
{
    return juce::KeyPress(
               static_cast<int>(keyChar),
               juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier,
               0)
        .getTextDescriptionWithIcons();
}

enum MenuCommand : int
{
    fileNew = 1,
    fileOpen = 2,
    fileSave = 3,
    fileSaveAs = 4,
    fileExportKit = 5,
    fileImportAudio = 6,
    fileQuit = 7,
    fileNewKit = 8,
    editUndo = 20,
    editRedo = 21,
    fileRecentBase = 1000,
    fileClearRecent = 1090,
};
} // namespace

MainComponent::MainComponent(juce::ApplicationProperties& appProperties)
    : appProperties_(appProperties)
    , menuBar_(nullptr)
{
    model_ = std::make_unique<padsmith::gui::PadSmithModel>();
    menuBar_.setModel(this);
    addAndMakeVisible(menuBar_);

    setSize(1020, 584);

    newSessionButton_.setButtonText("New");
    newSessionButton_.setTooltip("Start a fresh untitled session (Cmd+N).");
    newSessionButton_.onClick = [this] { newSession(); };

    openSessionButton_.setButtonText("Open…");
    openSessionButton_.setTooltip("Load session JSON (Cmd+O; recovery from .autosave if needed).");
    openSessionButton_.onClick = [this] { openSessionChooser(); };

    saveSessionButton_.setButtonText("Save");
    saveSessionButton_.setTooltip("Save to the current file, or prompt if none (Cmd+S).");
    saveSessionButton_.onClick = [this] { saveSessionQuick(); };

    saveSessionAsButton_.setButtonText("Save As…");
    saveSessionAsButton_.setTooltip("Save session to a new JSON file (Cmd+Shift+S).");
    saveSessionAsButton_.onClick = [this] { saveSessionAsChooser(); };

    exportKitButton_.setButtonText("Export kit…");
    exportKitButton_.setTooltip("Export the selected kit: manifest.json + Samples/ (Cmd+E).");
    exportKitButton_.onClick = [this] { openExportKitChooser(); };

    exportKitLabel_.setText("Active kit", juce::dontSendNotification);
    exportKitLabel_.setJustificationType(juce::Justification::centredRight);
    exportKitLabel_.setFont(juce::FontOptions(14.0f));
    addAndMakeVisible(exportKitLabel_);

    exportKitCombo_.setTooltip("Pads, import, preview, and export use this kit.");
    exportKitCombo_.onChange = [this] {
        const auto& kits = model_->workflow().session().kits;
        const int i = exportKitCombo_.getSelectedItemIndex();
        if (i >= 0 && i < static_cast<int>(kits.size()))
        {
            exportKitSelectionId_ = kits[static_cast<size_t>(i)].id;
        }
        refreshSessionDisplay();
    };
    addAndMakeVisible(exportKitCombo_);

    newKitButton_.setButtonText("New kit…");
    newKitButton_.setTooltip("Add an empty 16-pad kit and make it active (Cmd+Shift+K).");
    newKitButton_.onClick = [this] { addNewKitPressed(); };
    addAndMakeVisible(newKitButton_);

    importButton_.setButtonText("Import audio…");
    importButton_.setTooltip(
        "Assigns the file to the selected pad on the active kit (same as drag-and-drop; Cmd+Shift+I).");

    playButton_.setButtonText("Play");
    playButton_.setTooltip("Play the derived sample on the selected pad (if loaded).");
    playButton_.onClick = [this] { playSelectedPad(); };

    stopButton_.setButtonText("Stop");
    stopButton_.setTooltip("Stop pad preview playback (Escape).");
    stopButton_.setEnabled(false);
    stopButton_.onClick = [this] { stopPreview(); };

    undoButton_.setButtonText("Undo");
    undoButton_.setTooltip("Undo session edit (Cmd+Z).");
    undoButton_.onClick = [this] { undoPressed(); };

    redoButton_.setButtonText("Redo");
    redoButton_.setTooltip("Redo session edit (Cmd+Shift+Z or Cmd+Y).");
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
    addAndMakeVisible(exportKitButton_);
    addAndMakeVisible(importButton_);
    addAndMakeVisible(playButton_);
    addAndMakeVisible(stopButton_);
    addAndMakeVisible(undoButton_);
    addAndMakeVisible(redoButton_);

    addAndMakeVisible(padGrid_);
    padGrid_.onSelectionChanged = [this](int) {
        hintLabel_.setText(
            "Selected pad " + juce::String(padGrid_.getSelectedPad() + 1)
                + " — Import or drop supported audio on a pad; Play or double-click; Stop or Esc. Keys: "
                  "Cmd+N/O/S, Cmd+Shift+S, Cmd+Shift+K new kit, Cmd+Shift+I import, Cmd+E export, "
                  "Cmd+Z, Cmd+Shift+Z or Cmd+Y, Cmd+Q quit, Esc.",
            juce::dontSendNotification);
    };

    previewAudio_.onPlayingChanged = [this](bool playing) { stopButton_.setEnabled(playing); };
    padGrid_.onPadDoubleClick = [this](int padIndex) { playPad(padIndex); };

    padGrid_.isImportableAudioFile = [this](const juce::File& file) { return model_->canImportAudioFile(file); };

    padGrid_.onAudioFileDropped = [this](int padIndex, const juce::File& file) {
        if (model_->importAudioAssigningToPad(file.getFullPathName().toStdString(), padIndex, activeKitId()))
        {
            previewAudio_.stop();
            padGrid_.setSelectedPad(padIndex);
            refreshSessionDisplay();
        }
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

MainComponent::~MainComponent()
{
    menuBar_.setModel(nullptr);
}

juce::StringArray MainComponent::getMenuBarNames()
{
    return {"File", "Edit"};
}

juce::PopupMenu MainComponent::getMenuForIndex(int topLevelMenuIndex, const juce::String& menuName)
{
    juce::ignoreUnused(menuName);
    juce::PopupMenu menu;

    if (model_ == nullptr)
    {
        return menu;
    }

    if (topLevelMenuIndex == 0)
    {
        {
            juce::PopupMenu::Item it("New");
            it.itemID = fileNew;
            it.shortcutKeyDescription = menuShortcutCmd('n');
            menu.addItem(it);
        }
        {
            juce::PopupMenu::Item it("Open…");
            it.itemID = fileOpen;
            it.shortcutKeyDescription = menuShortcutCmd('o');
            menu.addItem(it);
        }

        recentPathsForMenu_ = padsmith::gui::RecentSessionPaths::list(appProperties_);
        juce::PopupMenu recentSub;
        for (int i = 0; i < recentPathsForMenu_.size(); ++i)
        {
            const juce::File rf(recentPathsForMenu_[i]);
            recentSub.addItem(fileRecentBase + i, rf.getFileName(), true, false);
        }
        menu.addSubMenu("Open Recent", recentSub, recentPathsForMenu_.size() > 0);
        menu.addItem(
            fileClearRecent,
            "Clear Recent",
            recentPathsForMenu_.size() > 0,
            false);

        {
            juce::PopupMenu::Item newKitItem("New Kit…");
            newKitItem.itemID = fileNewKit;
            newKitItem.shortcutKeyDescription = menuShortcutCmdShift('k');
            menu.addItem(newKitItem);
        }
        menu.addSeparator();
        {
            juce::PopupMenu::Item it("Save");
            it.itemID = fileSave;
            it.shortcutKeyDescription = menuShortcutCmd('s');
            menu.addItem(it);
        }
        {
            juce::PopupMenu::Item it("Save As…");
            it.itemID = fileSaveAs;
            it.shortcutKeyDescription = menuShortcutCmdShift('s');
            menu.addItem(it);
        }
        menu.addSeparator();
        {
            juce::PopupMenu::Item it("Export Kit…");
            it.itemID = fileExportKit;
            it.shortcutKeyDescription = menuShortcutCmd('e');
            menu.addItem(it);
        }
        {
            juce::PopupMenu::Item importItem("Import Audio…");
            importItem.itemID = fileImportAudio;
            importItem.shortcutKeyDescription = menuShortcutCmdShift('i');
            menu.addItem(importItem);
        }
        menu.addSeparator();
        {
            juce::PopupMenu::Item it("Quit");
            it.itemID = fileQuit;
            it.shortcutKeyDescription = menuShortcutCmd('q');
            menu.addItem(it);
        }
    }
    else if (topLevelMenuIndex == 1)
    {
        {
            juce::PopupMenu::Item it("Undo");
            it.itemID = editUndo;
            it.isEnabled = model_->workflow().canUndoSession();
            it.shortcutKeyDescription = menuShortcutCmd('z');
            menu.addItem(it);
        }
        {
            juce::PopupMenu::Item it("Redo");
            it.itemID = editRedo;
            it.isEnabled = model_->workflow().canRedoSession();
            it.shortcutKeyDescription = menuShortcutCmdShift('z') + "   " + menuShortcutCmd('y');
            menu.addItem(it);
        }
    }

    return menu;
}

void MainComponent::menuItemSelected(int menuItemID, int topLevelMenuIndex)
{
    juce::ignoreUnused(topLevelMenuIndex);

    switch (menuItemID)
    {
    case fileNew:
        newSession();
        break;
    case fileOpen:
        openSessionChooser();
        break;
    case fileSave:
        saveSessionQuick();
        break;
    case fileSaveAs:
        saveSessionAsChooser();
        break;
    case fileExportKit:
        openExportKitChooser();
        break;
    case fileImportAudio:
        openImportChooser();
        break;
    case fileQuit:
        requestApplicationQuit();
        break;
    case fileNewKit:
        addNewKitPressed();
        break;
    case editUndo:
        undoPressed();
        break;
    case editRedo:
        redoPressed();
        break;
    default:
        if (menuItemID == fileClearRecent)
        {
            padsmith::gui::RecentSessionPaths::clear(appProperties_);
            menuItemsChanged();
            break;
        }
        if (menuItemID >= fileRecentBase
            && menuItemID < fileRecentBase + padsmith::gui::RecentSessionPaths::kMaxEntries)
        {
            const int idx = menuItemID - fileRecentBase;
            if (idx >= 0 && idx < recentPathsForMenu_.size())
            {
                const juce::File f(recentPathsForMenu_[idx]);
                withUnsavedChangesHandled([this, f] { loadSessionFromFileReplacing(f); });
            }
        }
        break;
    }
}

bool MainComponent::handleAppShortcuts(const juce::KeyPress& key)
{
    const auto mods = key.getModifiers();
    if (mods.isCommandDown())
    {
        const int k = key.getKeyCode();
        if (k == 'n' || k == 'N')
        {
            newSession();
            return true;
        }
        if (k == 'o' || k == 'O')
        {
            openSessionChooser();
            return true;
        }
        if ((k == 'k' || k == 'K') && mods.isShiftDown())
        {
            addNewKitPressed();
            return true;
        }
        if ((k == 'i' || k == 'I') && mods.isShiftDown())
        {
            openImportChooser();
            return true;
        }
        if (k == 's' || k == 'S')
        {
            if (mods.isShiftDown())
            {
                saveSessionAsChooser();
            }
            else
            {
                saveSessionQuick();
            }
            return true;
        }
        if (k == 'z' || k == 'Z')
        {
            if (mods.isShiftDown())
            {
                redoPressed();
            }
            else
            {
                undoPressed();
            }
            return true;
        }
        if (k == 'y' || k == 'Y')
        {
            redoPressed();
            return true;
        }
        if (k == 'e' || k == 'E')
        {
            openExportKitChooser();
            return true;
        }
        if (k == 'q' || k == 'Q')
        {
            requestApplicationQuit();
            return true;
        }
    }

    if (key == juce::KeyPress::escapeKey)
    {
        stopPreview();
        return true;
    }

    return false;
}

void MainComponent::syncExportKitCombo()
{
    const auto& kits = model_->workflow().session().kits;
    exportKitCombo_.clear(juce::dontSendNotification);

    if (kits.empty())
    {
        exportKitCombo_.setEnabled(false);
        exportKitSelectionId_.clear();
        return;
    }

    exportKitCombo_.setEnabled(true);
    int selectIdx = 0;
    bool matched = false;
    for (size_t i = 0; i < kits.size(); ++i)
    {
        const juce::String itemLabel =
            juce::String(kits[i].name) + "  (" + juce::String(kits[i].id) + ")";
        exportKitCombo_.addItem(itemLabel, static_cast<int>(i + 1));
        if (kits[i].id == exportKitSelectionId_)
        {
            selectIdx = static_cast<int>(i);
            matched = true;
        }
    }

    if (!matched)
    {
        selectIdx = 0;
    }

    exportKitSelectionId_ = kits[static_cast<size_t>(selectIdx)].id;
    exportKitCombo_.setSelectedItemIndex(selectIdx, juce::dontSendNotification);
}

std::string MainComponent::activeKitId() const
{
    if (!exportKitSelectionId_.empty())
    {
        return exportKitSelectionId_;
    }

    const auto& kits = model_->workflow().session().kits;
    return kits.empty() ? std::string{} : kits.front().id;
}

void MainComponent::refreshSessionDisplay()
{
    sessionLabel_.setText(joinSessionLines(*model_), juce::dontSendNotification);
    statsLabel_.setText(joinStatsLines(*model_, activeKitId()), juce::dontSendNotification);
    padGrid_.syncPadLabelsFromSession(model_->workflow().session(), activeKitId());

    syncExportKitCombo();

    undoButton_.setEnabled(model_->workflow().canUndoSession());
    redoButton_.setEnabled(model_->workflow().canRedoSession());

    menuItemsChanged();

    syncNativeWindowChrome();
}

void MainComponent::parentHierarchyChanged()
{
    juce::Component::parentHierarchyChanged();
    syncNativeWindowChrome();
}

void MainComponent::openSessionFileFromLaunch(const juce::File& file)
{
    withUnsavedChangesHandled([this, file] { loadSessionFromFileReplacing(file); });
}

void MainComponent::loadSessionFromFileReplacing(const juce::File& file)
{
    if (!file.existsAsFile())
    {
        return;
    }

    if (!model_->loadSessionFromPath(std::filesystem::path(file.getFullPathName().toStdString())))
    {
        juce::NativeMessageBox::showMessageBoxAsync(
            juce::AlertWindow::WarningIcon,
            "Open failed",
            "Could not read this session file (or recovery copy).");
        return;
    }

    previewAudio_.stop();
    padGrid_.setSelectedPad(0);
    padsmith::gui::RecentSessionPaths::add(appProperties_, file);
    refreshSessionDisplay();
}

void MainComponent::syncNativeWindowChrome()
{
    auto* doc = findParentComponentOfClass<juce::DocumentWindow>();
    if (doc == nullptr)
    {
        return;
    }

    juce::String docTitle;
    if (const auto& pathOpt = model_->sessionFilePath(); pathOpt.has_value())
    {
        docTitle = juce::File(pathOpt->string()).getFileName();
    }
    else
    {
        docTitle = juce::String(model_->workflow().session().name).trim();
        if (docTitle.isEmpty())
        {
            docTitle = "Untitled";
        }
    }

    doc->setName(docTitle);

    if (auto* peer = doc->getPeer())
    {
        peer->setDocumentEditedStatus(model_->sessionDirty());

        if (model_->sessionFilePath().has_value())
        {
            peer->setRepresentedFile(juce::File(model_->sessionFilePath()->string()));
        }
        else
        {
            peer->setRepresentedFile(juce::File{});
        }
    }
}

void MainComponent::newSession()
{
    withUnsavedChangesHandled([this] {
        previewAudio_.stop();
        model_->resetToUntitledSession();
        padGrid_.setSelectedPad(0);
        refreshSessionDisplay();
    });
}

void MainComponent::openSessionChooser()
{
    withUnsavedChangesHandled([this] { performOpenSessionChooser(); });
}

void MainComponent::performOpenSessionChooser()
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
        loadSessionFromFileReplacing(file);
    });
}

void MainComponent::withUnsavedChangesHandled(std::function<void()> proceed)
{
    if (!model_->sessionDirty())
    {
        proceed();
        return;
    }

    auto* w = new juce::AlertWindow(
        "Unsaved changes",
        "Save changes to the current session before continuing?",
        juce::AlertWindow::WarningIcon,
        this);
    w->addButton("Save", 3, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Don't Save", 1, {});
    w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

    auto proceedWork = std::move(proceed);

    w->enterModalState(
        true,
        juce::ModalCallbackFunction::create([this, w, work = std::move(proceedWork)](int result) {
            delete w;

            if (result == 0)
            {
                return;
            }

            if (result == 1)
            {
                work();
                return;
            }

            if (result != 3)
            {
                return;
            }

            if (model_->sessionFilePath().has_value())
            {
                if (model_->saveSessionToPath(*model_->sessionFilePath()))
                {
                    refreshSessionDisplay();
                    work();
                }
                else
                {
                    juce::NativeMessageBox::showMessageBoxAsync(
                        juce::AlertWindow::WarningIcon,
                        "Save failed",
                        "Could not write the session file.");
                }
                return;
            }

            launchSaveSessionChooserThen(std::move(work));
        }),
        false);
}

void MainComponent::launchSaveSessionChooserThen(std::function<void()> proceedAfterSuccessfulSave)
{
    juce::File start{};
    if (model_->sessionFilePath().has_value())
    {
        start = juce::File{model_->sessionFilePath()->string()};
    }

    fileChooser_ = std::make_unique<juce::FileChooser>("Save session", start, "*.json");

    constexpr auto flags =
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles;

    auto saveThenWork = std::move(proceedAfterSuccessfulSave);

    fileChooser_->launchAsync(flags, [this, after = std::move(saveThenWork)](const juce::FileChooser& chooser) mutable {
        fileChooser_.reset();

        const juce::File file = chooser.getResult();
        if (file == juce::File{})
        {
            return;
        }

        if (model_->saveSessionToPath(std::filesystem::path(file.getFullPathName().toStdString())))
        {
            previewAudio_.stop();
            padsmith::gui::RecentSessionPaths::add(appProperties_, file);
            refreshSessionDisplay();
            after();
        }
        else
        {
            juce::NativeMessageBox::showMessageBoxAsync(
                juce::AlertWindow::WarningIcon,
                "Save failed",
                "Could not write the session file.");
        }
    });
}

void MainComponent::requestApplicationQuit()
{
    withUnsavedChangesHandled([] {
        if (auto* app = juce::JUCEApplication::getInstance())
        {
            app->quit();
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
        padsmith::gui::RecentSessionPaths::add(appProperties_, juce::File(path->string()));
        refreshSessionDisplay();
    }
}

void MainComponent::addNewKitPressed()
{
    const int nextNum = static_cast<int>(model_->workflow().session().kits.size()) + 1;
    const juce::String defaultName = "Kit " + juce::String(nextNum);

    auto* w = new juce::AlertWindow("New kit", "Name for the new kit:", juce::AlertWindow::NoIcon, this);
    w->addTextEditor("kitName", defaultName, "Name:");
    w->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

    w->enterModalState(
        true,
        juce::ModalCallbackFunction::create([this, w](int result) {
            juce::String rawName;
            if (result == 1)
            {
                rawName = w->getTextEditorContents("kitName");
            }
            delete w;

            if (result != 1)
            {
                return;
            }

            const juce::String trimmed = rawName.trim();
            const std::string nameUtf8 =
                trimmed.isEmpty() ? std::string{"New kit"} : trimmed.toStdString();

            const auto kitId = model_->addEmptyKit(nameUtf8);
            if (!kitId.has_value())
            {
                return;
            }

            previewAudio_.stop();
            exportKitSelectionId_ = *kitId;
            refreshSessionDisplay();
        }),
        false);
}

void MainComponent::openExportKitChooser()
{
    const auto& session = model_->workflow().session();
    if (session.kits.empty())
    {
        juce::NativeMessageBox::showMessageBoxAsync(
            juce::AlertWindow::WarningIcon,
            "Export",
            "There is no kit in this session to export.");
        return;
    }

    fileChooser_ = std::make_unique<juce::FileChooser>(
        "Choose parent folder for export (a subfolder will be created)",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
        "*");

    constexpr auto flags =
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories;

    fileChooser_->launchAsync(flags, [this](const juce::FileChooser& chooser) {
        const juce::URL url = chooser.getURLResult();
        fileChooser_.reset();

        if (!url.isLocalFile())
        {
            return;
        }

        juce::File dir = url.getLocalFile();
        if (!dir.isDirectory())
        {
            return;
        }

        juce::String defaultName = sanitizeExportFolderName(juce::String(model_->workflow().session().name));

        auto* nameDlg = new juce::AlertWindow(
            "Export kit",
            "Name for the export folder:",
            juce::AlertWindow::NoIcon,
            this);
        nameDlg->addTextEditor("exportName", defaultName, "Name:");
        nameDlg->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey));
        nameDlg->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

        const juce::File exportParentDir = dir;

        nameDlg->enterModalState(
            true,
            juce::ModalCallbackFunction::create([this, nameDlg, exportParentDir](int result) {
                juce::String rawName;
                if (result == 1)
                {
                    rawName = nameDlg->getTextEditorContents("exportName");
                }
                delete nameDlg;

                if (result != 1)
                {
                    return;
                }

                const juce::String exportNameJ = sanitizeExportFolderName(rawName);
                if (exportNameJ.isEmpty())
                {
                    return;
                }

                const auto& kits = model_->workflow().session().kits;
                int kitIdx = exportKitCombo_.getSelectedItemIndex();
                if (kitIdx < 0 || kitIdx >= static_cast<int>(kits.size()))
                {
                    kitIdx = 0;
                }
                const std::string kitId = kits[static_cast<size_t>(kitIdx)].id;
                const auto exportResult = padsmith::app::exportSessionKit(
                    model_->workflow().session(),
                    kitId,
                    exportNameJ.toStdString(),
                    std::filesystem::path(exportParentDir.getFullPathName().toStdString()));

                if (!exportResult.has_value())
                {
                    juce::NativeMessageBox::showMessageBoxAsync(
                        juce::AlertWindow::WarningIcon,
                        "Export failed",
                        "Could not write manifest or copy samples. Check permissions and that assigned pads reference valid files.");
                    return;
                }

                juce::NativeMessageBox::showMessageBoxAsync(
                    juce::AlertWindow::InfoIcon,
                    "Export complete",
                    "Manifest: " + juce::String(exportResult->manifestPath.string()) + "\nCopied "
                        + juce::String(exportResult->copiedFileCount) + " file(s).");
            }),
            false);
    });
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
            padsmith::gui::RecentSessionPaths::add(appProperties_, file);
            refreshSessionDisplay();
        }
    });
}

void MainComponent::playSelectedPad()
{
    playPad(padGrid_.getSelectedPad());
}

void MainComponent::playPad(int padIndex)
{
    previewAudio_.playPad(model_->workflow().session(), padIndex, activeKitId());
}

void MainComponent::stopPreview()
{
    previewAudio_.stop();
}

void MainComponent::undoPressed()
{
    if (model_->undoSessionEdit())
    {
        previewAudio_.stop();
        refreshSessionDisplay();
    }
}

void MainComponent::redoPressed()
{
    if (model_->redoSessionEdit())
    {
        previewAudio_.stop();
        refreshSessionDisplay();
    }
}

void MainComponent::openImportChooser()
{
    juce::String patterns = model_->audioImportWildcards();
    if (patterns.isEmpty())
    {
        patterns = "*.wav;*.aiff;*.aif;*.flac;*.mp3";
    }

    fileChooser_ = std::make_unique<juce::FileChooser>("Import audio", juce::File{}, patterns);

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

        if (model_->importAudioAssigningToPad(path.toStdString(), padGrid_.getSelectedPad(), activeKitId()))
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
    auto outer = getLocalBounds();
    const int menuH = 24;
    menuBar_.setBounds(outer.removeFromTop(menuH));

    auto r = outer.reduced(24);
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
    fileRow.removeFromLeft(6);
    exportKitButton_.setBounds(fileRow.removeFromLeft(92));
    fileRow.removeFromLeft(10);
    exportKitLabel_.setBounds(fileRow.removeFromLeft(86));
    fileRow.removeFromLeft(6);
    exportKitCombo_.setBounds(fileRow.removeFromLeft(juce::jmin(220, juce::jmax(120, fileRow.getWidth()))));
    fileRow.removeFromLeft(8);
    newKitButton_.setBounds(fileRow.removeFromLeft(78));

    r.removeFromTop(6);
    auto editRow = r.removeFromTop(rowH);
    importButton_.setBounds(editRow.removeFromLeft(130));
    editRow.removeFromLeft(8);
    playButton_.setBounds(editRow.removeFromLeft(72));
    editRow.removeFromLeft(8);
    stopButton_.setBounds(editRow.removeFromLeft(72));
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
