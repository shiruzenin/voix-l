#include "ComposantVoixL.h"
#include "RaccourciGlobal.h"

using namespace juce;

namespace
{
String fr (const char* texteUtf8)            { return String::fromUTF8 (texteUtf8); }
Font police (float h, bool gras = false)    { return Font (FontOptions (h, gras ? Font::bold : Font::plain)); }
}

// =============================================================================
//  Style
// =============================================================================
StyleVoixL::StyleVoixL()
{
    using namespace couleurs;
    setColourScheme ({ fond, carte, carte, bordure, texte, bordure, texte, bordure, texte });

    setColour (ResizableWindow::backgroundColourId, fond);
    setColour (TextButton::buttonColourId, carte);
    setColour (TextButton::buttonOnColourId, rouge);
    setColour (TextButton::textColourOffId, texte);
    setColour (TextButton::textColourOnId, Colours::white);
    setColour (ComboBox::backgroundColourId, carte);
    setColour (ComboBox::outlineColourId, bordure);
    setColour (ComboBox::textColourId, texte);
    setColour (ComboBox::arrowColourId, discret);
    setColour (ToggleButton::textColourId, texte);
    setColour (ToggleButton::tickColourId, actif);
    setColour (ToggleButton::tickDisabledColourId, discret);
    setColour (Label::textColourId, texte);
    setColour (PopupMenu::backgroundColourId, carte);
    setColour (PopupMenu::highlightedBackgroundColourId, bordure);
    setColour (PopupMenu::textColourId, texte);
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (ListBox::backgroundColourId, carte);
    setColour (ListBox::outlineColourId, bordure);
}

Font StyleVoixL::getTextButtonFont (TextButton&, int) { return police (14.0f, true); }

// =============================================================================
//  Gros bouton rond
// =============================================================================
void BoutonEffet::paint (Graphics& g)
{
    auto zone = getLocalBounds().toFloat();
    const float d = jmin (zone.getWidth(), zone.getHeight()) - 28.0f;
    auto cercle = Rectangle<float> (d, d).withCentre (zone.getCentre());

    if (actif)
    {
        for (int i = 6; i >= 1; --i)   // halo
        {
            g.setColour (Colours::white.withAlpha (0.018f * (7 - i)));
            g.fillEllipse (cercle.expanded ((float) i * 2.2f));
        }
        g.setColour (survol ? Colours::white : couleurs::actif);
        g.fillEllipse (cercle);
        g.setColour (couleurs::fond);
        g.setFont (police (32.0f, true).withExtraKerningFactor (0.12f));
        g.drawText ("ACTIF", cercle.withTrimmedBottom (d * 0.18f), Justification::centred);
        g.setFont (police (14.0f));
        g.setColour (couleurs::fond.withAlpha (0.7f));
        g.drawText ("voix de L", cercle.withTrimmedTop (d * 0.30f), Justification::centred);
    }
    else
    {
        g.setColour (survol ? couleurs::bordure : couleurs::carte);
        g.fillEllipse (cercle);
        g.setColour (couleurs::bordure.brighter (0.3f));
        g.drawEllipse (cercle.reduced (1.5f), 3.0f);
        g.setColour (couleurs::discret);
        g.setFont (police (32.0f, true).withExtraKerningFactor (0.12f));
        g.drawText (fr ("COUPÉ"), cercle.withTrimmedBottom (d * 0.18f), Justification::centred);
        g.setFont (police (14.0f));
        g.drawText ("voix normale", cercle.withTrimmedTop (d * 0.30f), Justification::centred);
    }
}

// =============================================================================
//  Vu-mètre
// =============================================================================
void Vumetre::pousser (float crete)
{
    const float nouveau = jmax (crete, niveau * 0.82f);
    if (std::abs (nouveau - niveau) > 1.0e-4f || nouveau > 0.0f)
    {
        niveau = nouveau;
        repaint();
    }
}

void Vumetre::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (couleurs::discret);
    g.setFont (police (13.0f));
    g.drawText (titre, r.removeFromLeft (62.0f), Justification::centredLeft);

    auto barre = r.reduced (0.0f, 5.0f);
    g.setColour (couleurs::carte);
    g.fillRoundedRectangle (barre, 3.0f);

    const float db = Decibels::gainToDecibels (niveau, -60.0f);
    const float pos = jlimit (0.0f, 1.0f, jmap (db, -60.0f, 0.0f, 0.0f, 1.0f));
    if (pos > 0.0f)
    {
        g.setColour (db > -1.0f ? couleurs::rouge : (db > -8.0f ? couleurs::orange : couleurs::vert));
        g.fillRoundedRectangle (barre.withWidth (barre.getWidth() * pos), 3.0f);
    }
}

// =============================================================================
//  Composant principal
// =============================================================================
ComposantVoixL::ComposantVoixL()
{
    LookAndFeel::setDefaultLookAndFeel (&style);

    // Fenêtres de choix des appareils (JUCE) en français
    LocalisedStrings::setCurrentMappings (new LocalisedStrings (fr (R"TXT(language: French
"Audio device type:" = "Type de pilote :"
"Output:" = "Sortie :"
"Input:" = "Micro :"
"Device:" = "Appareil :"
"Test" = "Tester"
"Plays a test tone" = "Joue un son de test"
"none" = "aucun"
"Sample rate:" = "Fréquence :"
"Audio buffer size:" = "Taille du tampon :"
"Active output channels:" = "Canaux de sortie :"
"Active input channels:" = "Canaux du micro :"
"Control Panel" = "Panneau de config."
"Reset Device" = "Réinitialiser"
"Show advanced settings..." = "Réglages avancés..."
"(no audio input channels found)" = "(aucun canal d'entrée)"
"(no audio output channels found)" = "(aucun canal de sortie)"
"Error when trying to open audio device!" = "Impossible d'ouvrir la carte son !"
)TXT"), false));

    PropertiesFile::Options options;
    options.applicationName = "VoixL";
    options.filenameSuffix = ".settings";
    options.folderName = "VoixL";
    options.osxLibrarySubFolder = "Application Support";
    proprietes = std::make_unique<PropertiesFile> (options);

    reglages = chargerReglages();
    moteur.setActif (true);

    // ---- interface ----
    bouton.onClick = [this] { basculerEffet(); };
    addAndMakeVisible (bouton);

    titreRaccourci.setText ("Raccourci on/off", dontSendNotification);
    titreRaccourci.setFont (police (14.0f));
    addAndMakeVisible (titreRaccourci);

    for (int i = 0; i < voixl::nombreDeTouches; ++i)
        choixTouche.addItem (fr (voixl::toutesLesTouches[i].nom), i + 1);
    indexTouche = jlimit (0, voixl::nombreDeTouches - 1, proprietes->getIntValue ("touche", voixl::toucheParDefaut));
    choixTouche.setSelectedItemIndex (indexTouche, dontSendNotification);
    choixTouche.onChange = [this] { indexTouche = jmax (0, choixTouche.getSelectedItemIndex()); sauvegarder(); };
    addAndMakeVisible (choixTouche);

    aideRaccourci.setText (voixl::raccourciGlobalDisponible() ? fr ("marche même en jeu")
                                                               : fr ("fenêtre active seulement"),
                           dontSendNotification);
    aideRaccourci.setFont (police (12.5f));
    aideRaccourci.setColour (Label::textColourId, couleurs::discret);
    addAndMakeVisible (aideRaccourci);

    addAndMakeVisible (vuMicro);
    addAndMakeVisible (vuSortie);

    for (auto* l : { &etiquetteMicro, &etiquetteSortie })
    {
        l->setFont (police (13.0f));
        l->setColour (Label::textColourId, couleurs::discret);
        addAndMakeVisible (l);
    }
    etiquetteMicro.setText ("Micro", dontSendNotification);
    etiquetteSortie.setText ("Sortie", dontSendNotification);

    for (auto* l : { &nomMicro, &nomSortie, &nomRetour })
    {
        l->setFont (police (13.5f));
        l->setMinimumHorizontalScale (0.7f);
        addAndMakeVisible (l);
    }

    alerte.setFont (police (12.5f));
    alerte.setJustificationType (Justification::topLeft);
    addAndMakeVisible (alerte);

    statut.setFont (police (12.0f));
    statut.setColour (Label::textColourId, couleurs::discret);
    statut.setJustificationType (Justification::centred);
    addAndMakeVisible (statut);

    changerSortie.onClick = [this] { ouvrirReglagesAppareils (gestionnaire, true, "Micro et sortie (Discord / jeu / OBS)"); };
    changerRetour.onClick = [this] { ouvrirReglagesAppareils (retour.getGestionnaire(), false, fr ("Retour casque")); };
    addAndMakeVisible (changerSortie);
    addAndMakeVisible (changerRetour);

    caseRetour.onClick = [this]
    {
        retour.setActif (caseRetour.getToggleState());
        mettreAJourInfos();
        sauvegarder();
    };
    addAndMakeVisible (caseRetour);

    boutonRec.setButtonText (fr ("●  Enregistrer"));
    boutonRec.onClick = [this] { demarrerOuArreterEnregistrement(); };
    boutonDossier.onClick = [this]
    {
        auto d = dossierEnregistrements();
        d.createDirectory();
        d.startAsProcess();
    };
    addAndMakeVisible (boutonRec);
    addAndMakeVisible (boutonDossier);

    setSize (440, 690);

    // ---- audio ----
    threadEcriture.startThread();

    auto etat = proprietes->getXmlValue ("etatPrincipal");
    const bool premierLancement = (etat == nullptr);
    gestionnaire.initialise (1, 2, etat.get(), true);

    bool retourActif = proprietes->getBoolValue ("retourActif", false);

    if (premierLancement)
    {
        // Premier lancement : si VB-CABLE est installé, on envoie directement la
        // voix dedans (pour Discord / Roblox / OBS) et on active le retour casque.
        if (auto* type = gestionnaire.getCurrentDeviceTypeObject())
        {
            auto setup = gestionnaire.getAudioDeviceSetup();
            bool change = false;

            for (auto& nom : type->getDeviceNames (false))
                if (nom.containsIgnoreCase ("CABLE Input"))
                {
                    setup.outputDeviceName = nom;
                    retourActif = change = true;
                    break;
                }

            if (setup.inputDeviceName.containsIgnoreCase ("CABLE"))   // jamais le câble comme micro
                for (auto& nom : type->getDeviceNames (true))
                    if (! nom.containsIgnoreCase ("CABLE"))
                    {
                        setup.inputDeviceName = nom;
                        change = true;
                        break;
                    }

            if (change)
                gestionnaire.setAudioDeviceSetup (setup, true);
        }
    }

    auto etatRetour = proprietes->getXmlValue ("etatRetour");
    retour.demarrer (etatRetour.get());
    retour.setActif (retourActif);
    caseRetour.setToggleState (retourActif, dontSendNotification);

    gestionnaire.addAudioCallback (this);
    gestionnaire.addChangeListener (this);
    retour.getGestionnaire().addChangeListener (this);

    mettreAJourInfos();
    sauvegarder();
    setWantsKeyboardFocus (true);
    startTimerHz (40);
}

ComposantVoixL::~ComposantVoixL()
{
    stopTimer();
    if (enregistreurActif.load() != nullptr)
        demarrerOuArreterEnregistrement();

    sauvegarder();
    gestionnaire.removeChangeListener (this);
    retour.getGestionnaire().removeChangeListener (this);
    gestionnaire.removeAudioCallback (this);
    gestionnaire.closeAudioDevice();
    threadEcriture.stopThread (2000);
    LookAndFeel::setDefaultLookAndFeel (nullptr);
    LocalisedStrings::setCurrentMappings (nullptr);
}

// -----------------------------------------------------------------------------
voixl::Reglages ComposantVoixL::chargerReglages()
{
    voixl::Reglages r;
    const File candidats[] = {
        File::getSpecialLocation (File::currentExecutableFile).getSiblingFile ("reglages_voixL.txt"),
        dossierEnregistrements().getChildFile ("reglages_voixL.txt"),
    };

    for (auto& f : candidats)
    {
        if (! f.existsAsFile())
            continue;

        StringArray lignes;
        lignes.addLines (f.loadFileAsString());
        int n = 0;
        for (auto& l : lignes)
            if (r.appliquerLigne (l.toStdString()))
                ++n;

        infoReglages = fr ("  ·  réglages perso : ") + String (n);
        break;
    }
    return r;
}

File ComposantVoixL::dossierEnregistrements() const
{
    return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Voix L");
}

// -----------------------------------------------------------------------------
//  Audio
// -----------------------------------------------------------------------------
void ComposantVoixL::audioDeviceAboutToStart (AudioIODevice* appareil)
{
    const double fs = appareil->getCurrentSampleRate();
    frequence.store (fs);
    mono.assign ((size_t) jmax (8192, appareil->getCurrentBufferSizeSamples() * 2), 0.0f);
    moteur.preparer (fs, reglages);
}

void ComposantVoixL::audioDeviceIOCallbackWithContext (const float* const* entrees, int nbEntrees,
                                                       float* const* sorties, int nbSorties, int n,
                                                       const AudioIODeviceCallbackContext&)
{
    if (mono.empty())
    {
        for (int c = 0; c < nbSorties; ++c)
            if (sorties[c] != nullptr) FloatVectorOperations::clear (sorties[c], n);
        return;
    }

    const bool boucle = boucleDetectee.load();
    const double fs = frequence.load();

    for (int fait = 0; fait < n;)
    {
        const int longueur = jmin (n - fait, (int) mono.size());
        float* m = mono.data();

        // micro -> mono
        FloatVectorOperations::clear (m, longueur);
        int nb = 0;
        for (int c = 0; c < nbEntrees; ++c)
            if (entrees[c] != nullptr) { FloatVectorOperations::add (m, entrees[c] + fait, longueur); ++nb; }
        if (nb > 1)
            FloatVectorOperations::multiply (m, 1.0f / (float) nb, longueur);

        moteur.traiter (m, m, longueur);

        if (boucle)   // micro = CABLE ET sortie = CABLE : on coupe pour éviter le larsen
            FloatVectorOperations::clear (m, longueur);

        for (int c = 0; c < nbSorties; ++c)
            if (sorties[c] != nullptr)
                FloatVectorOperations::copy (sorties[c] + fait, m, longueur);

        if (moteur.estActif())
            retour.pousser (m, longueur, fs);

        {
            const ScopedLock sl (verrouEnregistreur);
            if (auto* w = enregistreurActif.load())
            {
                const float* canaux[] = { m };
                w->write (canaux, longueur);
            }
        }

        fait += longueur;
    }
}

// -----------------------------------------------------------------------------
//  Interface
// -----------------------------------------------------------------------------
void ComposantVoixL::basculerEffet()
{
    moteur.setActif (! moteur.estActif());
    bouton.setActif (moteur.estActif());
    retour.bip (moteur.estActif());
}

void ComposantVoixL::timerCallback()
{
    if (voixl::raccourciGlobalDisponible())
    {
        const bool enfoncee = voixl::toucheEnfoncee (voixl::toutesLesTouches[indexTouche].codeWindows);
        if (enfoncee && ! toucheEtaitEnfoncee)
            basculerEffet();
        toucheEtaitEnfoncee = enfoncee;
    }

    vuMicro.pousser (moteur.lireCreteEntree());
    vuSortie.pousser (moteur.lireCreteSortie());

    if (enregistreurActif.load() != nullptr)
    {
        const auto secondes = (int) ((Time::getMillisecondCounter() - (uint32) debutEnregistrement) / 1000);
        boutonRec.setButtonText (fr ("■  Arrêter  ") + String (secondes / 60).paddedLeft ('0', 2)
                                 + ":" + String (secondes % 60).paddedLeft ('0', 2));
    }
}

bool ComposantVoixL::keyPressed (const KeyPress& touche)
{
    // Hors Windows (pas de raccourci global) : la touche marche quand la fenêtre est active.
    if (! voixl::raccourciGlobalDisponible() && indexTouche < 12
        && touche.getKeyCode() == KeyPress::F1Key + indexTouche)
    {
        basculerEffet();
        return true;
    }
    return false;
}

void ComposantVoixL::changeListenerCallback (ChangeBroadcaster*)
{
    mettreAJourInfos();
    sauvegarder();
}

void ComposantVoixL::mettreAJourInfos()
{
    auto* appareil = gestionnaire.getCurrentAudioDevice();
    const auto setup = gestionnaire.getAudioDeviceSetup();
    const String nomRetourActuel = retour.nomAppareil();

    nomMicro.setText (setup.inputDeviceName.isNotEmpty() ? setup.inputDeviceName : "(aucun)", dontSendNotification);
    nomSortie.setText (setup.outputDeviceName.isNotEmpty() ? setup.outputDeviceName : "(aucune)", dontSendNotification);
    nomRetour.setText (nomRetourActuel.isNotEmpty() ? nomRetourActuel : "(aucun)", dontSendNotification);
    nomRetour.setColour (Label::textColourId, caseRetour.getToggleState() ? couleurs::texte : couleurs::discret);

    const bool sortieCable = setup.outputDeviceName.containsIgnoreCase ("CABLE");
    const bool entreeCable = setup.inputDeviceName.containsIgnoreCase ("CABLE");
    boucleDetectee.store (sortieCable && entreeCable);

    String message;
    Colour couleur = couleurs::orange;

    if (appareil == nullptr)
        message = fr ("Aucune carte son ouverte : clique sur « Changer » à côté de Sortie.");
    else if (sortieCable && entreeCable)
    {
        message = fr ("Le micro est réglé sur CABLE : choisis ton vrai micro (sinon la voix tourne en boucle).");
        couleur = couleurs::rouge;
    }
    else if (caseRetour.getToggleState() && nomRetourActuel.containsIgnoreCase ("CABLE"))
        message = fr ("Le retour casque est réglé sur CABLE : choisis ton casque.");
    else if (caseRetour.getToggleState() && nomRetourActuel == setup.outputDeviceName)
        message = fr ("Retour casque = même appareil que la sortie : tu vas t'entendre en double.");
    else if (sortieCable && ! caseRetour.getToggleState())
        message = fr ("La voix part vers Discord / Roblox / OBS. Coche « Retour casque » pour t'entendre.");
    else if (! sortieCable)
    {
        message = fr ("Sortie ≠ VB-CABLE : tu t'entends, mais Discord / Roblox ne reçoivent pas la voix (voir le guide).");
        couleur = couleurs::discret;
    }
    else
    {
        message = fr ("Prêt : parle, Discord / Roblox / OBS entendent la voix de L.");
        couleur = couleurs::vert;
    }

    alerte.setText (message, dontSendNotification);
    alerte.setColour (Label::textColourId, couleur);

    String infos;
    if (appareil != nullptr)
    {
        const double fs = appareil->getCurrentSampleRate();
        const int latence = appareil->getInputLatencyInSamples() + appareil->getOutputLatencyInSamples() + moteur.getLatence();
        infos << fr ("Latence ≈ ") << roundToInt (1000.0 * latence / fs) << " ms  ·  "
              << String (fs / 1000.0, 1) << " kHz";
    }
    statut.setText (infos + infoReglages, dontSendNotification);
}

void ComposantVoixL::sauvegarder()
{
    if (auto xml = gestionnaire.createStateXml())
        proprietes->setValue ("etatPrincipal", xml.get());
    if (auto xml = retour.getGestionnaire().createStateXml())
        proprietes->setValue ("etatRetour", xml.get());
    proprietes->setValue ("retourActif", caseRetour.getToggleState());
    proprietes->setValue ("touche", indexTouche);
    proprietes->saveIfNeeded();
}

void ComposantVoixL::ouvrirReglagesAppareils (AudioDeviceManager& g, bool avecMicro, const String& titre)
{
    auto* selecteur = new AudioDeviceSelectorComponent (g, avecMicro ? 1 : 0, avecMicro ? 2 : 0, 1, 2,
                                                        false, false, false, false);
    selecteur->setSize (520, avecMicro ? 430 : 300);

    DialogWindow::LaunchOptions o;
    o.content.setOwned (selecteur);
    o.dialogTitle = titre;
    o.componentToCentreAround = this;
    o.dialogBackgroundColour = couleurs::fond;
    o.escapeKeyTriggersCloseButton = true;
    o.useNativeTitleBar = true;
    o.resizable = false;
    o.launchAsync();
}

void ComposantVoixL::demarrerOuArreterEnregistrement()
{
    if (enregistreurActif.load() != nullptr)
    {
        {
            const ScopedLock sl (verrouEnregistreur);
            enregistreurActif.store (nullptr);
        }
        enregistreur.reset();   // vide le tampon et ferme le fichier
        boutonRec.setButtonText (fr ("●  Enregistrer"));
        boutonRec.setToggleState (false, dontSendNotification);
        statut.setText (fr ("Enregistré : ") + fichierEnCours.getFileName(), dontSendNotification);
        return;
    }

    auto dossier = dossierEnregistrements();
    dossier.createDirectory();
    fichierEnCours = dossier.getNonexistentChildFile ("VoixL_" + Time::getCurrentTime().formatted ("%Y-%m-%d_%H-%M-%S"), ".wav");

    auto fichier = std::make_unique<FileOutputStream> (fichierEnCours);
    if (fichier->failedToOpen())
    {
        statut.setText (fr ("Impossible de créer le fichier dans Documents\\Voix L"), dontSendNotification);
        return;
    }

    std::unique_ptr<OutputStream> flux (fichier.release());
    WavAudioFormat wav;
    auto writer = wav.createWriterFor (flux, AudioFormatWriterOptions{}.withSampleRate (frequence.load())
                                                                         .withNumChannels (1)
                                                                         .withBitsPerSample (24));
    if (writer == nullptr)
        return;

    enregistreur = std::make_unique<AudioFormatWriter::ThreadedWriter> (writer.release(), threadEcriture, 32768);
    debutEnregistrement = (int64) Time::getMillisecondCounter();
    {
        const ScopedLock sl (verrouEnregistreur);
        enregistreurActif.store (enregistreur.get());
    }
    boutonRec.setToggleState (true, dontSendNotification);
}

// -----------------------------------------------------------------------------
//  Dessin et placement
// -----------------------------------------------------------------------------
void ComposantVoixL::paint (Graphics& g)
{
    g.fillAll (couleurs::fond);

    auto haut = getLocalBounds().reduced (20).removeFromTop (70);
    g.setColour (couleurs::texte);
    g.setFont (police (30.0f, true).withExtraKerningFactor (0.35f));
    g.drawText ("VOIX L", haut.removeFromTop (40), Justification::centred);
    g.setColour (couleurs::discret);
    g.setFont (police (13.0f));
    g.drawText (fr ("modificateur de voix en direct  ·  preset L (VF)"), haut.removeFromTop (22), Justification::centred);

    g.setColour (couleurs::carte);
    g.fillRoundedRectangle (zoneAppareils.toFloat(), 10.0f);
    g.setColour (couleurs::bordure);
    g.drawRoundedRectangle (zoneAppareils.toFloat().reduced (0.5f), 10.0f, 1.0f);
}

void ComposantVoixL::resized()
{
    auto r = getLocalBounds().reduced (20);
    r.removeFromTop (76);

    bouton.setBounds (r.removeFromTop (214).withSizeKeepingCentre (214, 214));
    r.removeFromTop (10);

    {
        auto ligne = r.removeFromTop (28);
        titreRaccourci.setBounds (ligne.removeFromLeft (122));
        choixTouche.setBounds (ligne.removeFromLeft (118));
        ligne.removeFromLeft (8);
        aideRaccourci.setBounds (ligne);
    }

    r.removeFromTop (14);
    vuMicro.setBounds (r.removeFromTop (22));
    r.removeFromTop (4);
    vuSortie.setBounds (r.removeFromTop (22));
    r.removeFromTop (16);

    zoneAppareils = r.removeFromTop (164);
    {
        auto c = zoneAppareils.reduced (14, 10);
        auto ligne = c.removeFromTop (30);
        etiquetteMicro.setBounds (ligne.removeFromLeft (62));
        nomMicro.setBounds (ligne);

        ligne = c.removeFromTop (30);
        etiquetteSortie.setBounds (ligne.removeFromLeft (62));
        changerSortie.setBounds (ligne.removeFromRight (84).reduced (0, 2));
        nomSortie.setBounds (ligne.withTrimmedRight (6));

        c.removeFromTop (4);
        ligne = c.removeFromTop (30);
        caseRetour.setBounds (ligne.removeFromLeft (132));
        changerRetour.setBounds (ligne.removeFromRight (84).reduced (0, 2));
        nomRetour.setBounds (ligne.withTrimmedRight (6));

        c.removeFromTop (6);
        alerte.setBounds (c);
    }

    r.removeFromTop (14);
    {
        auto bas = r.removeFromTop (38);
        boutonRec.setBounds (bas.removeFromLeft ((int) (bas.getWidth() * 0.64f)));
        bas.removeFromLeft (8);
        boutonDossier.setBounds (bas);
    }
    r.removeFromTop (8);
    statut.setBounds (r.removeFromTop (20));
}
