#pragma once
// =============================================================================
//  VOIX L - moteur audio temps réel (C++ pur, sans JUCE)
//
//  Chaîne :  porte de bruit -> coupe-bas -> décaleur spectral (hauteur +
//            formants séparés, vocodeur de phase) -> EQ "ordinateur"
//            -> tube métallique -> modulation robot -> saturation
//            -> compresseur -> limiteur
//
//  Latence : N - N/8 échantillons (896 à 48 kHz = 18,7 ms).
//  Tout est alloué dans preparer() : traiter() n'alloue jamais (temps réel).
// =============================================================================
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <vector>

#include "ReglagesVoixL.h"

namespace voixl
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kDeuxPi = 2.0 * kPi;

inline double dbEnGain (double db) { return std::pow (10.0, db / 20.0); }

// -----------------------------------------------------------------------------
//  Filtre biquad (formules RBJ)
// -----------------------------------------------------------------------------
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    void reset() { z1 = z2 = 0; }

    inline float traiter (float x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }

    void passeHaut (double fs, double f, double q)  { calculer (0, fs, f, q, 0); }
    void passeBas  (double fs, double f, double q)  { calculer (1, fs, f, q, 0); }
    void cloche    (double fs, double f, double q, double db) { calculer (2, fs, f, q, db); }

private:
    void calculer (int type, double fs, double f, double q, double db)
    {
        f = std::clamp (f, 10.0, fs * 0.45);
        const double w = kDeuxPi * f / fs, cs = std::cos (w), sn = std::sin (w);
        const double alpha = sn / (2.0 * q);
        double nb0, nb1, nb2, a0, na1, na2;

        if (type == 0)      { nb0 = (1 + cs) / 2; nb1 = -(1 + cs); nb2 = (1 + cs) / 2; a0 = 1 + alpha; na1 = -2 * cs; na2 = 1 - alpha; }
        else if (type == 1) { nb0 = (1 - cs) / 2; nb1 = 1 - cs;    nb2 = (1 - cs) / 2; a0 = 1 + alpha; na1 = -2 * cs; na2 = 1 - alpha; }
        else
        {
            const double A = std::pow (10.0, db / 40.0);
            nb0 = 1 + alpha * A; nb1 = -2 * cs; nb2 = 1 - alpha * A;
            a0  = 1 + alpha / A; na1 = -2 * cs; na2 = 1 - alpha / A;
        }
        b0 = nb0 / a0; b1 = nb1 / a0; b2 = nb2 / a0; a1 = na1 / a0; a2 = na2 / a0;
    }
};

// -----------------------------------------------------------------------------
//  FFT complexe radix-2 (en place, non normalisée)
// -----------------------------------------------------------------------------
class FFT
{
public:
    void preparer (int taille)
    {
        n = taille;
        inversion.assign ((size_t) n, 0);
        int bits = 0;
        while ((1 << bits) < n) ++bits;
        for (int i = 0; i < n; ++i)
        {
            int r = 0;
            for (int b = 0; b < bits; ++b)
                if (i & (1 << b)) r |= 1 << (bits - 1 - b);
            inversion[(size_t) i] = r;
        }
        cosT.resize ((size_t) n / 2);
        sinT.resize ((size_t) n / 2);
        for (int k = 0; k < n / 2; ++k)
        {
            cosT[(size_t) k] = (float) std::cos (kDeuxPi * k / n);
            sinT[(size_t) k] = (float) std::sin (kDeuxPi * k / n);
        }
    }

    void transformer (float* re, float* im, bool inverse) const
    {
        for (int i = 0; i < n; ++i)
        {
            const int j = inversion[(size_t) i];
            if (i < j) { std::swap (re[i], re[j]); std::swap (im[i], im[j]); }
        }
        for (int longueur = 2; longueur <= n; longueur <<= 1)
        {
            const int moitie = longueur / 2, pas = n / longueur;
            for (int i = 0; i < n; i += longueur)
            {
                for (int k = 0; k < moitie; ++k)
                {
                    const float wr = cosT[(size_t) (k * pas)];
                    const float wi = inverse ? sinT[(size_t) (k * pas)] : -sinT[(size_t) (k * pas)];
                    const int a = i + k, b = a + moitie;
                    const float vr = re[b] * wr - im[b] * wi;
                    const float vi = re[b] * wi + im[b] * wr;
                    re[b] = re[a] - vr; im[b] = im[a] - vi;
                    re[a] += vr;        im[a] += vi;
                }
            }
        }
    }

private:
    int n = 0;
    std::vector<int> inversion;
    std::vector<float> cosT, sinT;
};

// -----------------------------------------------------------------------------
//  Décaleur spectral : change la hauteur ET la "taille" (formants) séparément.
//  Vocodeur de phase en flux continu, enveloppe spectrale par cepstre.
// -----------------------------------------------------------------------------
class DecaleurSpectral
{
public:
    void preparer (double frequence)
    {
        fs = frequence;
        N = fs > 70000.0 ? 2048 : 1024;
        surech = 8;
        saut = N / surech;
        latence = N - saut;
        moitie = N / 2;
        liftre = std::clamp ((int) std::lround (fs * 0.0011), 8, N / 4);

        fft.preparer (N);
        fenetre.resize ((size_t) N);
        for (int k = 0; k < N; ++k)
            fenetre[(size_t) k] = (float) (0.5 - 0.5 * std::cos (kDeuxPi * k / N));

        // Normalisation exacte : somme des fenêtres analyse*synthèse superposées
        double somme = 0.0;
        for (int k = 0; k < N; ++k) somme += (double) fenetre[(size_t) k] * fenetre[(size_t) k];
        normSortie = (float) (1.0 / (somme / saut));

        auto taille = [] (std::vector<float>& v, int n) { v.assign ((size_t) n, 0.0f); };
        taille (fifoEntree, N); taille (fifoSortie, N); taille (accumulateur, 2 * N);
        taille (re, N); taille (im, N); taille (cepRe, N); taille (cepIm, N);
        taille (phasePrec, moitie + 1); taille (phaseSomme, moitie + 1);
        taille (anaMag, moitie + 1); taille (anaFreq, moitie + 1);
        taille (enveloppe, moitie + 1); taille (plat, moitie + 1);
        taille (synMag, moitie + 1); taille (synFreq, moitie + 1);
        reset();
    }

    void reset()
    {
        for (auto* v : { &fifoEntree, &fifoSortie, &accumulateur, &phasePrec, &phaseSomme })
            std::fill (v->begin(), v->end(), 0.0f);
        curseur = latence;
    }

    void setRapports (double hauteur, double formants)
    {
        rapportHauteur = std::clamp (hauteur, 0.25, 4.0);
        rapportFormants = std::clamp (formants, 0.25, 4.0);
    }

    int getLatence() const { return latence; }

    inline float traiter (float x)
    {
        fifoEntree[(size_t) curseur] = x;
        const float y = fifoSortie[(size_t) (curseur - latence)];
        if (++curseur >= N)
        {
            curseur = latence;
            traiterTrame();
        }
        return y;
    }

private:
    void traiterTrame()
    {
        const double freqParBande = fs / N;
        const double attendu = kDeuxPi * saut / N;

        for (int k = 0; k < N; ++k)
        {
            re[(size_t) k] = fifoEntree[(size_t) k] * fenetre[(size_t) k];
            im[(size_t) k] = 0.0f;
        }
        fft.transformer (re.data(), im.data(), false);

        // --- Analyse : amplitude + vraie fréquence de chaque bande ---------------
        for (int k = 0; k <= moitie; ++k)
        {
            const double r = re[(size_t) k], i = im[(size_t) k];
            const double mag = std::sqrt (r * r + i * i);
            const double phase = std::atan2 (i, r);
            double d = phase - phasePrec[(size_t) k];
            phasePrec[(size_t) k] = (float) phase;
            d -= k * attendu;
            d -= kDeuxPi * std::round (d / kDeuxPi);
            anaMag[(size_t) k] = (float) mag;
            anaFreq[(size_t) k] = (float) ((k + d * surech / kDeuxPi) * freqParBande);
        }

        // --- Enveloppe spectrale (formants) par cepstre -------------------------
        for (int k = 0; k <= moitie; ++k)
            cepRe[(size_t) k] = std::log (anaMag[(size_t) k] + 1.0e-4f);
        for (int k = moitie + 1; k < N; ++k)
            cepRe[(size_t) k] = cepRe[(size_t) (N - k)];
        std::fill (cepIm.begin(), cepIm.end(), 0.0f);
        fft.transformer (cepRe.data(), cepIm.data(), false);
        for (int q = 0; q < N; ++q)
        {
            const int dist = q <= moitie ? q : N - q;
            float poids = 0.0f;
            if (dist < liftre) poids = 1.0f;
            else if (dist < liftre + 4) poids = 0.5f + 0.5f * (float) std::cos (kPi * (dist - liftre + 1) / 5.0);
            cepRe[(size_t) q] *= poids;
            cepIm[(size_t) q] *= poids;
        }
        fft.transformer (cepRe.data(), cepIm.data(), true);
        const float invN = 1.0f / (float) N;
        for (int k = 0; k <= moitie; ++k)
        {
            enveloppe[(size_t) k] = std::exp (cepRe[(size_t) k] * invN);
            plat[(size_t) k] = std::min (anaMag[(size_t) k] / (enveloppe[(size_t) k] + 1.0e-9f), 40.0f);
        }

        // --- Décalage : structure fine x hauteur, enveloppe x formants ---------
        for (int j = 0; j <= moitie; ++j)
        {
            const double src = j / rapportHauteur;
            const int k0 = (int) src;
            if (k0 >= moitie)
            {
                synMag[(size_t) j] = 0.0f;
                synFreq[(size_t) j] = (float) (j * freqParBande);
                continue;
            }
            const float fr = (float) (src - k0);
            const float m = plat[(size_t) k0] * (1.0f - fr) + plat[(size_t) k0 + 1] * fr;
            const float f = (fr < 0.5f ? anaFreq[(size_t) k0] : anaFreq[(size_t) k0 + 1]) * (float) rapportHauteur;

            const double srcEnv = std::min (j / rapportFormants, (double) moitie);
            const int e0 = std::min ((int) srcEnv, moitie - 1);
            const float fe = (float) (srcEnv - e0);
            const float e = enveloppe[(size_t) e0] * (1.0f - fe) + enveloppe[(size_t) e0 + 1] * fe;

            synMag[(size_t) j] = m * e;
            synFreq[(size_t) j] = f;
        }

        // --- Synthèse -----------------------------------------------------------
        for (int k = 0; k <= moitie; ++k)
        {
            double d = synFreq[(size_t) k] / freqParBande - k;
            d = kDeuxPi * d / surech + k * attendu;
            double p = phaseSomme[(size_t) k] + d;
            p -= kDeuxPi * std::floor (p / kDeuxPi);
            phaseSomme[(size_t) k] = (float) p;
            re[(size_t) k] = synMag[(size_t) k] * (float) std::cos (p);
            im[(size_t) k] = synMag[(size_t) k] * (float) std::sin (p);
        }
        // spectre hermitien -> signal réel
        for (int k = 1; k < moitie; ++k)
        {
            re[(size_t) (N - k)] = re[(size_t) k];
            im[(size_t) (N - k)] = -im[(size_t) k];
        }
        im[0] = 0.0f; im[(size_t) moitie] = 0.0f;
        fft.transformer (re.data(), im.data(), true);

        const float gain = normSortie * invN;
        for (int k = 0; k < N; ++k)
            accumulateur[(size_t) k] += fenetre[(size_t) k] * re[(size_t) k] * gain;

        std::memcpy (fifoSortie.data(), accumulateur.data(), sizeof (float) * (size_t) saut);
        std::memmove (accumulateur.data(), accumulateur.data() + saut, sizeof (float) * (size_t) N);
        std::fill (accumulateur.begin() + N, accumulateur.end(), 0.0f);
        std::memmove (fifoEntree.data(), fifoEntree.data() + saut, sizeof (float) * (size_t) latence);
    }

    double fs = 48000.0, rapportHauteur = 1.0, rapportFormants = 1.0;
    int N = 1024, surech = 8, saut = 128, latence = 896, moitie = 512, liftre = 50, curseur = 0;
    float normSortie = 1.0f;
    FFT fft;
    std::vector<float> fenetre, fifoEntree, fifoSortie, accumulateur, re, im, cepRe, cepIm;
    std::vector<float> phasePrec, phaseSomme, anaMag, anaFreq, enveloppe, plat, synMag, synFreq;
};

// -----------------------------------------------------------------------------
//  Moteur complet "voix de L"
// -----------------------------------------------------------------------------
class MoteurVoixL
{
public:
    void preparer (double frequence, const Reglages& r)
    {
        fs = frequence;
        reglages = r;
        reglages.borner();
        const Reglages& g = reglages;

        decaleur.preparer (fs);
        decaleur.setRapports (std::pow (2.0, g.demiTons / 12.0), std::pow (2.0, g.formantsDemiTons / 12.0));

        coupeBas1.passeHaut (fs, g.coupeBasHz, 0.707);
        coupeBas2.passeHaut (fs, g.coupeBasHz, 0.707);
        corps.cloche (fs, g.corpsHz, 0.8, g.corpsDb);
        presence.cloche (fs, g.presenceHz, 1.0, g.presenceDb);
        coupeHaut1.passeBas (fs, g.coupeHautHz, 0.707);
        coupeHaut2.passeBas (fs, g.coupeHautHz, 0.707);

        // porte de bruit
        porteSeuil = (float) dbEnGain (g.porteSeuilDb);
        porteMaintien = (int) (g.porteMaintienMs * 0.001 * fs);
        coefAttaqueEnv = (float) std::exp (-1.0 / (0.001 * fs));
        coefRelacheEnv = (float) std::exp (-1.0 / (0.050 * fs));
        coefOuverture = (float) (1.0 - std::exp (-1.0 / (0.002 * fs)));
        coefFermeture = (float) (1.0 - std::exp (-1.0 / (0.120 * fs)));
        plancherPorte = (float) dbEnGain (-40.0);

        // tube métallique
        retardMetal = std::max (1, (int) std::lround (g.metalMs * 0.001 * fs));
        tamponMetal.assign ((size_t) retardMetal + 1, 0.0f);
        posMetal = 0;
        amortiMetal = 0.0f;
        coefAmortiMetal = (float) (1.0 - std::exp (-kDeuxPi * 3500.0 / fs));

        // robot
        phaseRobot = 0.0;
        incRobot = kDeuxPi * g.robotHz / fs;

        // dynamique
        coefAttaqueComp = (float) std::exp (-1.0 / (0.005 * fs));
        coefRelacheComp = (float) std::exp (-1.0 / (0.150 * fs));
        coefRelacheLim = (float) std::exp (-1.0 / (0.080 * fs));
        plafond = (float) dbEnGain (g.plafondDb);
        gainSortie = (float) dbEnGain (g.sortieDb);

        coefFondu = (float) (1.0 - std::exp (-1.0 / (0.030 * fs)));
        reset();
    }

    void reset()
    {
        decaleur.reset();
        for (auto* f : { &coupeBas1, &coupeBas2, &corps, &presence, &coupeHaut1, &coupeHaut2 })
            f->reset();
        std::fill (tamponMetal.begin(), tamponMetal.end(), 0.0f);
        envPorte = 0.0f; gainPorte = 0.0f; compteurMaintien = 0;
        envComp = 0.0f; envLim = 0.0f;
        fondu = actif.load() ? 1.0f : 0.0f;
    }

    void setActif (bool a)           { actif.store (a); }
    bool estActif() const            { return actif.load(); }
    int getLatence() const           { return decaleur.getLatence(); }
    float lireCreteEntree()          { return creteEntree.exchange (0.0f); }
    float lireCreteSortie()          { return creteSortie.exchange (0.0f); }
    const Reglages& getReglages() const { return reglages; }

    // entree et sortie peuvent être le même tableau
    void traiter (const float* entree, float* sortie, int n)
    {
        const Reglages& g = reglages;
        const float cible = actif.load() ? 1.0f : 0.0f;
        const float metalMix = g.metalMix, metalRetour = g.metalRetour;
        const float robotMix = g.robotMix, sat = g.saturation;
        const float invSat = 1.0f / std::tanh (sat);
        const float seuilComp = g.compSeuilDb, pente = 1.0f - 1.0f / g.compRatio, gainComp = g.compGainDb;
        float crEntree = 0.0f, crSortie = 0.0f;

        for (int i = 0; i < n; ++i)
        {
            const float x = entree[i];
            const float ax = std::fabs (x);
            crEntree = std::max (crEntree, ax);

            // --- porte de bruit ---
            envPorte = ax > envPorte ? coefAttaqueEnv * envPorte + (1.0f - coefAttaqueEnv) * ax
                                     : coefRelacheEnv * envPorte + (1.0f - coefRelacheEnv) * ax;
            if (envPorte > porteSeuil) compteurMaintien = porteMaintien;
            else if (compteurMaintien > 0) --compteurMaintien;
            const float ciblePorte = compteurMaintien > 0 ? 1.0f : plancherPorte;
            gainPorte += (ciblePorte - gainPorte) * (ciblePorte > gainPorte ? coefOuverture : coefFermeture);

            // --- hauteur + formants ---
            float v = coupeBas2.traiter (coupeBas1.traiter (x * gainPorte));
            v = decaleur.traiter (v);

            // --- EQ "ordinateur" ---
            v = presence.traiter (corps.traiter (v));
            v = coupeHaut2.traiter (coupeHaut1.traiter (v));

            // --- tube métallique (filtre en peigne amorti) ---
            {
                const float retarde = tamponMetal[(size_t) posMetal];
                amortiMetal += (retarde - amortiMetal) * coefAmortiMetal;
                const float tube = v + metalRetour * amortiMetal;
                tamponMetal[(size_t) posMetal] = tube;
                if (++posMetal >= (int) tamponMetal.size()) posMetal = 0;
                v = v * (1.0f - metalMix) + tube * metalMix * (1.0f - metalRetour);
            }

            // --- modulation robot (anneau partiel) ---
            {
                const float porteuse = (float) std::sin (phaseRobot);
                phaseRobot += incRobot;
                if (phaseRobot >= kDeuxPi) phaseRobot -= kDeuxPi;
                v = v * (1.0f - robotMix) + v * porteuse * robotMix * 1.41f;
            }

            // --- saturation douce ---
            v = std::tanh (v * sat) * invSat;

            // --- compresseur ---
            const float av = std::fabs (v);
            envComp = av > envComp ? coefAttaqueComp * envComp + (1.0f - coefAttaqueComp) * av
                                   : coefRelacheComp * envComp + (1.0f - coefRelacheComp) * av;
            const float niveauDb = 20.0f * std::log10 (envComp + 1.0e-9f);
            const float depasse = niveauDb - seuilComp;
            const float reduction = depasse > 0.0f ? depasse * pente : 0.0f;
            v *= std::pow (10.0f, (gainComp - reduction) * 0.05f) * gainSortie;

            // --- limiteur ---
            const float apres = std::fabs (v);
            envLim = apres > envLim ? apres : coefRelacheLim * envLim + (1.0f - coefRelacheLim) * apres;
            if (envLim > plafond) v *= plafond / envLim;
            v = std::clamp (v, -plafond, plafond);

            // --- fondu effet / voix normale (sans clic) ---
            fondu += (cible - fondu) * coefFondu;
            const float s = v * fondu + x * (1.0f - fondu);
            crSortie = std::max (crSortie, std::fabs (s));
            sortie[i] = s;
        }

        majCrete (creteEntree, crEntree);
        majCrete (creteSortie, crSortie);
    }

private:
    static void majCrete (std::atomic<float>& a, float v)
    {
        float ancien = a.load();
        while (v > ancien && ! a.compare_exchange_weak (ancien, v)) {}
    }

    double fs = 48000.0;
    Reglages reglages;
    DecaleurSpectral decaleur;
    Biquad coupeBas1, coupeBas2, corps, presence, coupeHaut1, coupeHaut2;

    float porteSeuil = 0.003f, envPorte = 0.0f, gainPorte = 0.0f, plancherPorte = 0.01f;
    float coefAttaqueEnv = 0, coefRelacheEnv = 0, coefOuverture = 0, coefFermeture = 0;
    int porteMaintien = 0, compteurMaintien = 0;

    std::vector<float> tamponMetal;
    int retardMetal = 1, posMetal = 0;
    float amortiMetal = 0.0f, coefAmortiMetal = 0.3f;

    double phaseRobot = 0.0, incRobot = 0.0;

    float envComp = 0.0f, envLim = 0.0f, coefAttaqueComp = 0, coefRelacheComp = 0, coefRelacheLim = 0;
    float plafond = 0.89f, gainSortie = 1.0f;

    float fondu = 1.0f, coefFondu = 0.001f;
    std::atomic<bool> actif { true };
    std::atomic<float> creteEntree { 0.0f }, creteSortie { 0.0f };
};
} // namespace voixl
