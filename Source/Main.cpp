// =============================================================================
//  VOIX L - application Windows (JUCE)
// =============================================================================
#include <juce_gui_extra/juce_gui_extra.h>
#include "ComposantVoixL.h"

class ApplicationVoixL : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return "Voix L"; }
    const juce::String getApplicationVersion() override { return "1.0.0"; }
    bool moreThanOneInstanceAllowed() override          { return false; }

    void initialise (const juce::String&) override      { fenetre = std::make_unique<Fenetre>(); }
    void shutdown() override                            { fenetre.reset(); }
    void systemRequestedQuit() override                 { quit(); }
    void anotherInstanceStarted (const juce::String&) override
    {
        if (fenetre != nullptr)
            fenetre->toFront (true);
    }

private:
    class Fenetre : public juce::DocumentWindow
    {
    public:
        Fenetre()
            : DocumentWindow ("Voix L", couleurs::fond, DocumentWindow::closeButton | DocumentWindow::minimiseButton)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (new ComposantVoixL(), true);
            setResizable (false, false);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }

        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

    std::unique_ptr<Fenetre> fenetre;
};

START_JUCE_APPLICATION (ApplicationVoixL)
