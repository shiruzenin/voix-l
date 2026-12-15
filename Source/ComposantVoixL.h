#pragma once
// =============================================================================
//  VOIX L - fenêtre principale + moteur audio de l'application
// =============================================================================
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include "MoteurVoixL.h"
#include "RetourCasque.h"

// ---- Style sombre -----------------------------------------------------------
namespace couleurs
{
const juce::Colour fond       { 0xff0c0c0e };
const juce::Colour carte      { 0xff17171b };
const juce::Colour bordure    { 0xff2a2a31 };
const juce::Colour texte      { 0xfff2f2f4 };
const juce::Colour discret    { 0xff8a8a96 };
const juce::Colour actif      { 0xfff5f5f7 };
const juce::Colour rouge      { 0xffe0484f };
const juce::Colour vert       { 0xff4fd18b };
const juce::Colour orange     { 0xffe7a33e };
}

class StyleVoixL : public juce::LookAndFeel_V4
{
public:
    StyleVoixL();
    juce::Font getTextButtonFont (juce::TextButton&, int hauteur) override;
};

// ---- Gros bouton rond ACTIF / COUPÉ ----------------------------------------
class BoutonEffet : public juce::Component
{
public:
    std::function<void()> onClick;
    void setActif (bool a)  { if (a != actif) { actif = a; repaint(); } }
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent& e) override { if (e.mouseWasClicked() && onClick) onClick(); }
    void mouseEnter (const juce::MouseEvent&) override { survol = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override  { survol = false; repaint(); }
private:
    bool actif = true, survol = false;
};

// ---- Vu-mètre ---------------------------------------------------------------
class Vumetre : public juce::Component
{
public:
    explicit Vumetre (juce::String t) : titre (std::move (t)) {}
    void pousser (float crete);
    void paint (juce::Graphics&) override;
private:
    juce::String titre;
    float niveau = 0.0f;
};

// ---- Composant principal ----------------------------------------------------
class ComposantVoixL : public juce::Component,
                       private juce::AudioIODeviceCallback,
                       private juce::Timer,
                       private juce::ChangeListener
{
public:
    ComposantVoixL();
    ~ComposantVoixL() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    // audio
    void audioDeviceAboutToStart (juce::AudioIODevice*) override;
    void audioDeviceStopped() override {}
    void audioDeviceIOCallbackWithContext (const float* const* entrees, int nbEntrees,
                                           float* const* sorties, int nbSorties, int n,
                                           const juce::AudioIODeviceCallbackContext&) override;

    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;

    void basculerEffet();
    void mettreAJourInfos();
    void sauvegarder();
    void ouvrirReglagesAppareils (juce::AudioDeviceManager&, bool avecMicro, const juce::String& titre);
    void demarrerOuArreterEnregistrement();
    juce::File dossierEnregistrements() const;
    voixl::Reglages chargerReglages();

    // ---- état ----
    StyleVoixL style;
    std::unique_ptr<juce::PropertiesFile> proprietes;
    juce::AudioDeviceManager gestionnaire;
    RetourCasque retour;
    voixl::MoteurVoixL moteur;
    voixl::Reglages reglages;
    juce::String infoReglages;
    std::vector<float> mono;
    std::atomic<double> frequence { 48000.0 };
    std::atomic<bool> boucleDetectee { false };

    // enregistrement
    juce::TimeSliceThread threadEcriture { "Ecriture WAV" };
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> enregistreur;
    juce::CriticalSection verrouEnregistreur;
    std::atomic<juce::AudioFormatWriter::ThreadedWriter*> enregistreurActif { nullptr };
    juce::File fichierEnCours;
    juce::int64 debutEnregistrement = 0;

    // raccourci
    int indexTouche = 0;
    bool toucheEtaitEnfoncee = false;

    // interface
    BoutonEffet bouton;
    juce::Label titreRaccourci, aideRaccourci;
    juce::ComboBox choixTouche;
    Vumetre vuMicro { "Micro" }, vuSortie { "Voix L" };
    juce::Label etiquetteMicro, etiquetteSortie, nomMicro, nomSortie, nomRetour, statut, alerte;
    juce::TextButton changerSortie { "Changer" }, changerRetour { "Changer" };
    juce::ToggleButton caseRetour { "Retour casque" };
    juce::TextButton boutonRec { "Enregistrer" }, boutonDossier { "Dossier" };
    juce::Rectangle<int> zoneAppareils;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ComposantVoixL)
};
