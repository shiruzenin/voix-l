// =============================================================================
//  VOIX L - version plugin VST3 (pour REAPER)
//  Même moteur que l'application. Un seul paramètre : effet actif / coupé.
// =============================================================================
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Source/MoteurVoixL.h"

class ProcesseurVoixL : public juce::AudioProcessor
{
public:
    ProcesseurVoixL()
        : AudioProcessor (BusesProperties()
                              .withInput ("Entree", juce::AudioChannelSet::stereo(), true)
                              .withOutput ("Sortie", juce::AudioChannelSet::stereo(), true)),
          parametres (*this, nullptr, "VoixL",
                      { std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "actif", 1 }, "Effet actif", true) })
    {
        actif = parametres.getRawParameterValue ("actif");
    }

    const juce::String getName() const override { return "Voix L"; }

    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto entree = l.getMainInputChannelSet(), sortie = l.getMainOutputChannelSet();
        return entree == sortie && (sortie == juce::AudioChannelSet::mono() || sortie == juce::AudioChannelSet::stereo());
    }

    void prepareToPlay (double fs, int bloc) override
    {
        moteur.preparer (fs, voixl::Reglages {});
        mono.assign ((size_t) juce::jmax (bloc, 1024), 0.0f);
        setLatencySamples (moteur.getLatence());
    }

    void releaseResources() override {}

    void processBlock (juce::AudioBuffer<float>& tampon, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals pasDeDenormaux;
        moteur.setActif (actif->load() > 0.5f);

        const int n = tampon.getNumSamples();
        const int entrees = getTotalNumInputChannels(), sorties = getTotalNumOutputChannels();
        for (int c = entrees; c < sorties; ++c)
            tampon.clear (c, 0, n);
        if (mono.empty() || entrees == 0)
            return;

        for (int fait = 0; fait < n;)
        {
            const int longueur = juce::jmin (n - fait, (int) mono.size());
            float* m = mono.data();
            juce::FloatVectorOperations::copy (m, tampon.getReadPointer (0, fait), longueur);
            for (int c = 1; c < entrees; ++c)
                juce::FloatVectorOperations::add (m, tampon.getReadPointer (c, fait), longueur);
            if (entrees > 1)
                juce::FloatVectorOperations::multiply (m, 1.0f / (float) entrees, longueur);

            moteur.traiter (m, m, longueur);

            for (int c = 0; c < sorties; ++c)
                juce::FloatVectorOperations::copy (tampon.getWritePointer (c, fait), m, longueur);
            fait += longueur;
        }
    }

    juce::AudioProcessorEditor* createEditor() override { return new juce::GenericAudioProcessorEditor (*this); }
    bool hasEditor() const override                     { return true; }

    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }

    int getNumPrograms() override                         { return 1; }
    int getCurrentProgram() override                      { return 0; }
    void setCurrentProgram (int) override                 {}
    const juce::String getProgramName (int) override      { return "L (VF)"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& dest) override
    {
        if (auto xml = parametres.copyState().createXml())
            copyXmlToBinary (*xml, dest);
    }

    void setStateInformation (const void* data, int taille) override
    {
        if (auto xml = getXmlFromBinary (data, taille))
            if (xml->hasTagName (parametres.state.getType()))
                parametres.replaceState (juce::ValueTree::fromXml (*xml));
    }

private:
    juce::AudioProcessorValueTreeState parametres;
    std::atomic<float>* actif = nullptr;
    voixl::MoteurVoixL moteur;
    std::vector<float> mono;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ProcesseurVoixL)
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ProcesseurVoixL(); }
