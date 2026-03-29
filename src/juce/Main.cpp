#include "MainComponent.h"

#include <juce_data_structures/juce_data_structures.h>

namespace
{
juce::File findJsonSessionFileInCommandLine(const juce::String& commandLine)
{
    if (commandLine.isEmpty())
    {
        return {};
    }

    juce::StringArray tokens;
    tokens.addTokens(commandLine, true);

    for (const auto& raw : tokens)
    {
        juce::String t = raw.trim().unquoted();
        if (t.isEmpty() || t.startsWithChar('-'))
        {
            continue;
        }

        juce::File f(t);
        if (!juce::File::isAbsolutePath(t))
        {
            f = juce::File::getCurrentWorkingDirectory().getChildFile(t);
        }

        if (f.hasFileExtension(".json") && f.existsAsFile())
        {
            return f;
        }
    }

    return {};
}
} // namespace

class PadSmithApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override { return false; }

    void initialise(const juce::String& commandLine) override
    {
        juce::PropertiesFile::Options opts;
        opts.applicationName = getApplicationName();
        opts.filenameSuffix = ".settings";
        opts.osxLibrarySubFolder = "Application Support";
        appProperties.setStorageParameters(opts);

        mainWindow.reset(new MainWindow(getApplicationName(), appProperties));

        tryOpenSessionFromCommandLine(commandLine);
    }

    void shutdown() override
    {
        mainWindow = nullptr;
        appProperties.closeFiles();
    }

    void systemRequestedQuit() override;

    void anotherInstanceStarted(const juce::String& commandLine) override;

    void tryOpenSessionFromCommandLine(const juce::String& commandLine);

    class MainWindow final : public juce::DocumentWindow, public juce::KeyListener
    {
    public:
        using juce::Component::keyPressed;

        MainWindow(juce::String name, juce::ApplicationProperties& appProps)
            : DocumentWindow(
                  name,
                  juce::Desktop::getInstance().getDefaultLookAndFeel().findColour(backgroundColourId),
                  allButtons)
        {
            setUsingNativeTitleBar(true);
            setContentOwned(new MainComponent(appProps), true);
            addKeyListener(this);
#if JUCE_IOS || JUCE_ANDROID
            setFullScreen(true);
#else
            setResizable(true, true);
            centreWithSize(getWidth(), getHeight());
#endif
            setVisible(true);
        }

        ~MainWindow() override { removeKeyListener(this); }

        void closeButtonPressed() override
        {
            if (auto* main = dynamic_cast<MainComponent*>(getContentComponent()))
            {
                main->requestApplicationQuit();
            }
            else if (auto* app = juce::JUCEApplication::getInstance())
            {
                app->quit();
            }
        }

        bool keyPressed(const juce::KeyPress& key, juce::Component* originating) override
        {
            juce::ignoreUnused(originating);
            if (auto* main = dynamic_cast<MainComponent*>(getContentComponent()))
            {
                if (main->handleAppShortcuts(key))
                {
                    return true;
                }
            }
            return false;
        }

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
    };

private:
    juce::ApplicationProperties appProperties;
    std::unique_ptr<MainWindow> mainWindow;
};

void PadSmithApplication::tryOpenSessionFromCommandLine(const juce::String& commandLine)
{
    const juce::File f = findJsonSessionFileInCommandLine(commandLine);
    if (!f.existsAsFile())
    {
        return;
    }

    juce::MessageManager::callAsync([this, f] {
        if (mainWindow == nullptr)
        {
            return;
        }

        if (auto* main = dynamic_cast<MainComponent*>(mainWindow->getContentComponent()))
        {
            main->openSessionFileFromLaunch(f);
        }
    });
}

void PadSmithApplication::anotherInstanceStarted(const juce::String& commandLine)
{
    const juce::File f = findJsonSessionFileInCommandLine(commandLine);

    juce::MessageManager::callAsync([this, f] {
        if (mainWindow == nullptr)
        {
            return;
        }

        mainWindow->toFront(true);

        if (f.existsAsFile())
        {
            if (auto* main = dynamic_cast<MainComponent*>(mainWindow->getContentComponent()))
            {
                main->openSessionFileFromLaunch(f);
            }
        }
    });
}

void PadSmithApplication::systemRequestedQuit()
{
    if (mainWindow != nullptr)
    {
        if (auto* main = dynamic_cast<MainComponent*>(mainWindow->getContentComponent()))
        {
            main->requestApplicationQuit();
            return;
        }
    }

    quit();
}

START_JUCE_APPLICATION(PadSmithApplication)
