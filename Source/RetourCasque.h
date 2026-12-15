#pragma once
// =============================================================================
//  VOIX L - retour casque
//
//  Deuxième carte son (ton casque) qui joue la voix transformée pendant que la
//  sortie principale part vers Discord / Roblox / OBS (VB-CABLE).
//  Les deux appareils n'ont pas la même horloge : on passe par une file
//  sans verrou + un rééchantillonneur dont la vitesse se corrige toute seule.
// =============================================================================
#include <juce_audio_devices/juce_audio_devices.h>
#include <atomic>
#include <cstring>
#include <cmath>
#include <vector>

class RetourCasque : private juce::AudioIODeviceCallback
{
public:
    RetourCasque()
    {
        tampon.assign ((size_t) fifo.getTotalSize(), 0.0f);
        temp.assign (16384, 0.0f);
        sortieTemp.assign (8192, 0.0f);
    }

    ~RetourCasque() override
    {
        gestionnaire.removeAudioCallback (this);
        gestionnaire.closeAudioDevice();
    }

    juce::AudioDeviceManager& getGestionnaire() { return gestionnaire; }

    juce::String demarrer (const juce::XmlElement* etat)
    {
        auto erreur = gestionnaire.initialise (0, 2, etat, true);
        gestionnaire.addAudioCallback (this);
        return erreur;
    }

    void setActif (bool a)  { actif.store (a); }
    bool estActif() const   { return actif.load(); }

    juce::String nomAppareil()
    {
        if (auto* d = gestionnaire.getCurrentAudioDevice())
            return d->getName();
        return {};
    }

    // ---- appelé depuis le thread audio principal --------------------------
    void pousser (const float* donnees, int n, double frequenceSource)
    {
        fsSource.store (frequenceSource);
        dernierBloc.store (n);
        if (! actif.load())
            return;

        int d1, t1, d2, t2;
        fifo.prepareToWrite (n, d1, t1, d2, t2);
        if (t1 > 0) std::memcpy (tampon.data() + d1, donnees, sizeof (float) * (size_t) t1);
        if (t2 > 0) std::memcpy (tampon.data() + d2, donnees + t1, sizeof (float) * (size_t) t2);
        fifo.finishedWrite (t1 + t2);   // si la file est pleine, le surplus est jeté
    }

    // petit "bip" dans le casque quand on active / coupe l'effet
    void bip (bool montant) { bipDemande.store (montant ? 1 : 2); }

private:
    void audioDeviceAboutToStart (juce::AudioIODevice* d) override
    {
        fsSortie = d->getCurrentSampleRate();
        amorce = false;
        interp.reset();
    }

    void audioDeviceStopped() override {}

    void audioDeviceIOCallbackWithContext (const float* const*, int,
                                           float* const* sorties, int nbSorties, int n,
                                           const juce::AudioIODeviceCallbackContext&) override
    {
        for (int c = 0; c < nbSorties; ++c)
            if (sorties[c] != nullptr)
                juce::FloatVectorOperations::clear (sorties[c], n);

        if (n > (int) sortieTemp.size())
            return;

        std::fill (sortieTemp.begin(), sortieTemp.begin() + n, 0.0f);
        bool aDuSon = false;

        if (! actif.load())
        {
            jeterTout();
        }
        else
        {
            const double rapport = fsSource.load() / fsSortie;
            const int pret = fifo.getNumReady();
            const double cible = 0.012 * fsSource.load() + 2.0 * dernierBloc.load() + n * rapport;

            if (! amorce && pret >= (int) cible)
            {
                amorce = true;
                interp.reset();
            }

            if (amorce)
            {
                // corrige doucement la dérive entre les deux horloges (+-0,3 %)
                const double ecart = juce::jlimit (-1.0, 1.0, (pret - cible) / cible);
                const double vitesse = rapport * (1.0 + 0.003 * ecart);
                const int besoin = (int) std::ceil (n * vitesse) + 4;

                if (pret < besoin || besoin > (int) temp.size())
                {
                    amorce = false;   // plus rien à jouer (effet coupé ou retard) : silence
                }
                else
                {
                    int d1, t1, d2, t2;
                    fifo.prepareToRead (besoin, d1, t1, d2, t2);
                    if (t1 > 0) std::memcpy (temp.data(), tampon.data() + d1, sizeof (float) * (size_t) t1);
                    if (t2 > 0) std::memcpy (temp.data() + t1, tampon.data() + d2, sizeof (float) * (size_t) t2);

                    const int utilises = interp.process (vitesse, temp.data(), sortieTemp.data(), n, t1 + t2, 0);
                    fifo.finishedRead (juce::jmin (utilises, t1 + t2));
                    aDuSon = true;

                    const int reste = fifo.getNumReady();
                    if (reste > (int) (4.0 * cible))
                        fifo.finishedRead (reste - (int) cible);   // trop de retard : on rattrape
                }
            }
        }

        // bip de confirmation
        if (const int demande = bipDemande.exchange (0); demande != 0)
        {
            bipMontant = demande == 1;
            bipPos = 0;
            bipLongueur = (int) (0.16 * fsSortie);
        }
        if (bipPos < bipLongueur)
        {
            for (int i = 0; i < n && bipPos < bipLongueur; ++i, ++bipPos)
            {
                const bool premiereMoitie = bipPos < bipLongueur / 2;
                const double f = (premiereMoitie == bipMontant) ? 660.0 : 990.0;
                bipPhase += juce::MathConstants<double>::twoPi * f / fsSortie;
                const double pos = std::fmod ((double) bipPos, bipLongueur / 2.0) / (bipLongueur / 2.0);
                const double env = std::sin (juce::MathConstants<double>::pi * pos);
                sortieTemp[(size_t) i] += (float) (0.12 * env * std::sin (bipPhase));
            }
            aDuSon = true;
        }

        if (aDuSon)
            for (int c = 0; c < nbSorties; ++c)
                if (sorties[c] != nullptr)
                    juce::FloatVectorOperations::copy (sorties[c], sortieTemp.data(), n);
    }

    void jeterTout()
    {
        if (const int pret = fifo.getNumReady(); pret > 0)
            fifo.finishedRead (pret);
        amorce = false;
    }

    juce::AudioDeviceManager gestionnaire;
    juce::AbstractFifo fifo { 1 << 17 };
    std::vector<float> tampon, temp, sortieTemp;
    juce::LagrangeInterpolator interp;
    std::atomic<double> fsSource { 48000.0 };
    std::atomic<int> dernierBloc { 512 };
    std::atomic<bool> actif { false };
    double fsSortie = 48000.0;
    bool amorce = false;

    std::atomic<int> bipDemande { 0 };
    int bipPos = 0, bipLongueur = 0;
    bool bipMontant = true;
    double bipPhase = 0.0;
};
