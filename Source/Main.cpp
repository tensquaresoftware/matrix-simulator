// Matrix-Simulator — Universal Device Inquiry responder for Matrix / unknown devices (macOS IAC).

#include <juce_gui_basics/juce_gui_basics.h>

#include "SimulatorMainComponent.h"

class SimulatorApplication final : public juce::JUCEApplication
{
public:
    SimulatorApplication()
    {
        juce::PropertiesFile::Options options;
        options.applicationName = "Matrix-Simulator";
        options.filenameSuffix = ".settings";
        options.osxLibrarySubFolder = "Application Support";
        options.folderName = "Ten Square Software/Matrix-Simulator";
        options.commonToAllUsers = false;
        appProperties_.setStorageParameters(options);
    }

    const juce::String getApplicationName() override { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override { return true; }

    void initialise(const juce::String&) override
    {
        mainWindow_ = std::make_unique<MainWindow>(getApplicationName(), appProperties_);
    }

    void shutdown() override
    {
        mainWindow_.reset();
        if (auto* props = appProperties_.getUserSettings())
            props->saveIfNeeded();
    }

    void systemRequestedQuit() override { quit(); }

private:
    class MainWindow final : public juce::DocumentWindow,
                             private juce::MenuBarModel
    {
    public:
        MainWindow(const juce::String& name, juce::ApplicationProperties& appProperties)
            : DocumentWindow(name,
                             juce::Desktop::getInstance().getDefaultLookAndFeel()
                                 .findColour(juce::ResizableWindow::backgroundColourId),
                             DocumentWindow::closeButton | DocumentWindow::minimiseButton)
        {
            constexpr int kWindowW = 500;
            constexpr int kWindowMinH = 524;
            constexpr int kWindowMaxH = 4096;

            setUsingNativeTitleBar(false);
            setMenuBar(this);

            auto* content = new SimulatorMainComponent(appProperties);
            contentComponent_ = content;
            setContentOwned(content, true);
            // Corner grip + equal min/max width → vertical resize only; Status log fills leftover height.
            setResizable(true, true);
            setResizeLimits(kWindowW, kWindowMinH, kWindowW, kWindowMaxH);
            setSize(kWindowW, kWindowMinH);
            centreWithSize(kWindowW, kWindowMinH);
            setVisible(true);
            toFront(true);
        }

        ~MainWindow() override { setMenuBar(nullptr); }

        void closeButtonPressed() override
        {
            juce::JUCEApplication::getInstance()->systemRequestedQuit();
        }

    private:
        juce::StringArray getMenuBarNames() override { return { "Options" }; }

        juce::PopupMenu getMenuForIndex(int menuIndex, const juce::String&) override
        {
            juce::PopupMenu menu;
            if (menuIndex == 0)
                menu.addItem(1, "Active MIDI Ports...");
            return menu;
        }

        void menuItemSelected(int menuItemID, int) override
        {
            if (menuItemID == 1 && contentComponent_ != nullptr)
                contentComponent_->showMidiPortFilter();
        }

        SimulatorMainComponent* contentComponent_ = nullptr;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
    };

    juce::ApplicationProperties appProperties_;
    std::unique_ptr<MainWindow> mainWindow_;
};

START_JUCE_APPLICATION(SimulatorApplication)
