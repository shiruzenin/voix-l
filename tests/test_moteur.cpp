// =============================================================================
//  VOIX L - tests du moteur audio (C++ pur, sans JUCE)
//
//  test_moteur                       -> tests automatiques (code retour 0 = OK)
//  test_moteur <fs> <entree.f32> <sortie.f32> [demiTons formants]
//                                     -> traite un fichier brut float32 mono
// =============================================================================
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>

#include "../Source/MoteurVoixL.h"

using namespace voixl;

static int echecs = 0;
#define VERIFIER(cond, msg) do { if (cond) std::printf ("  OK    %s\n", msg); \
                                 else { std::printf ("  ECHEC %s\n", msg); ++echecs; } } while (0)

// Fréquence fondamentale par autocorrélation (signal voisé)
static double estimerF0 (const std::vector<float>& s, int debut, int longueur, double fs)
{
    const int minLag = (int) (fs / 500.0), maxLag = (int) (fs / 50.0);
    std::vector<double> r ((size_t) maxLag + 2, 0.0);
    double meilleur = -1.0;
    for (int L = minLag; L <= maxLag + 1; ++L)
    {
        double c = 0.0, e1 = 0.0, e2 = 0.0;
        for (int i = 0; i < longueur; ++i)
        {
            const double a = s[(size_t) (debut + i)], b = s[(size_t) (debut + i + L)];
            c += a * b; e1 += a * a; e2 += b * b;
        }
        r[(size_t) L] = c / std::sqrt (e1 * e2 + 1e-20);
        if (L <= maxLag) meilleur = std::max (meilleur, r[(size_t) L]);
    }
    // premier pic proche du maximum (évite les erreurs d'octave)
    for (int L = minLag + 1; L <= maxLag; ++L)
        if (r[(size_t) L] >= 0.9 * meilleur && r[(size_t) L] >= r[(size_t) L - 1] && r[(size_t) L] >= r[(size_t) L + 1])
        {
            const double a = r[(size_t) L - 1], b = r[(size_t) L], c = r[(size_t) L + 1];
            const double dec = 0.5 * (a - c) / (a - 2 * b + c + 1e-20);
            return fs / (L + dec);
        }
    return 0.0;
}

// Voix synthétique : impulsions glottiques à f0 filtrées par 3 formants
static std::vector<float> voixSynthetique (double fs, double f0, double secondes)
{
    const int n = (int) (fs * secondes);
    std::vector<float> s ((size_t) n, 0.0f);
    double phase = 0.0;
    for (int i = 0; i < n; ++i)
    {
        phase += f0 / fs;
        if (phase >= 1.0) { phase -= 1.0; s[(size_t) i] = 1.0f; }
    }
    Biquad f1, f2, f3;
    f1.cloche (fs, 700, 4, 18); f2.cloche (fs, 1200, 5, 14); f3.cloche (fs, 2600, 6, 10);
    for (auto& v : s) v = 0.05f * f3.traiter (f2.traiter (f1.traiter (v)));
    return s;
}

static int lancerTests()
{
    std::printf ("Tests du moteur VOIX L\n");
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        std::printf ("-- %.0f Hz\n", fs);

        // 1) le décaleur seul, rapport 1 : doit restituer le signal (gain ~1)
        {
            DecaleurSpectral d;
            d.preparer (fs);
            d.setRapports (1.0, 1.0);
            const int lat = d.getLatence();
            std::vector<float> in = voixSynthetique (fs, 140.0, 1.0), out (in.size());
            for (size_t i = 0; i < in.size(); ++i) out[i] = d.traiter (in[i]);
            double eIn = 0, eOut = 0;
            for (size_t i = (size_t) fs / 4; i < in.size() - (size_t) lat; ++i)
            { eIn += in[i] * in[i]; eOut += out[i + (size_t) lat] * out[i + (size_t) lat]; }
            const double gainDb = 10.0 * std::log10 (eOut / eIn);
            char msg[128]; std::snprintf (msg, sizeof msg, "decaleur neutre : gain %.2f dB (latence %d ech. = %.1f ms)", gainDb, lat, 1000.0 * lat / fs);
            VERIFIER (std::fabs (gainDb) < 1.0, msg);
        }

        // 2) hauteur : 150 Hz -> -5 demi-tons = 112.4 Hz
        {
            DecaleurSpectral d;
            d.preparer (fs);
            d.setRapports (std::pow (2.0, -5.0 / 12.0), std::pow (2.0, -3.0 / 12.0));
            std::vector<float> in = voixSynthetique (fs, 150.0, 1.0), out (in.size());
            for (size_t i = 0; i < in.size(); ++i) out[i] = d.traiter (in[i]);
            const double f0In = estimerF0 (in, (int) (fs * 0.5), (int) (fs * 0.1), fs);
            const double f0Out = estimerF0 (out, (int) (fs * 0.5), (int) (fs * 0.1), fs);
            const double dt = 12.0 * std::log2 (f0Out / f0In);
            char msg[128]; std::snprintf (msg, sizeof msg, "hauteur : %.1f Hz -> %.1f Hz (%.2f demi-tons, attendu -5)", f0In, f0Out, dt);
            VERIFIER (std::fabs (dt + 5.0) < 0.35, msg);
        }

        // 3) moteur complet : pas de NaN, plafond respecté, silence -> silence
        {
            MoteurVoixL m;
            Reglages r;
            m.preparer (fs, r);
            std::vector<float> in = voixSynthetique (fs, 130.0, 2.0);
            for (size_t i = 0; i < in.size(); ++i) in[i] *= 8.0f;   // très fort exprès
            std::vector<float> out (in.size());
            m.traiter (in.data(), out.data(), (int) in.size());
            bool fini = true; float crete = 0.0f;
            for (float v : out) { if (! std::isfinite (v)) fini = false; crete = std::max (crete, std::fabs (v)); }
            VERIFIER (fini, "aucune valeur invalide (NaN/inf)");
            char msg[128]; std::snprintf (msg, sizeof msg, "crete de sortie %.3f <= plafond %.3f", crete, (float) dbEnGain (r.plafondDb));
            VERIFIER (crete <= (float) dbEnGain (r.plafondDb) + 1e-4f, msg);

            std::vector<float> zero ((size_t) fs, 0.0f), outZ ((size_t) fs);
            m.traiter (zero.data(), outZ.data(), (int) zero.size());
            float cz = 0.0f; for (size_t i = (size_t) fs / 2; i < outZ.size(); ++i) cz = std::max (cz, std::fabs (outZ[i]));
            std::snprintf (msg, sizeof msg, "silence -> silence (crete %.6f)", cz);
            VERIFIER (cz < 1e-3f, msg);
        }

        // 4) on/off : effet coupé = voix d'origine
        {
            MoteurVoixL m;
            m.preparer (fs, Reglages());
            m.setActif (false);
            m.reset();
            std::vector<float> in = voixSynthetique (fs, 130.0, 0.5), out (in.size());
            m.traiter (in.data(), out.data(), (int) in.size());
            double diff = 0.0; for (size_t i = 0; i < in.size(); ++i) diff = std::max (diff, (double) std::fabs (in[i] - out[i]));
            VERIFIER (diff < 1e-6, "effet coupe = voix normale intacte");
        }

        // 5) temps de calcul
        {
            MoteurVoixL m;
            m.preparer (fs, Reglages());
            std::vector<float> in = voixSynthetique (fs, 130.0, 10.0), out (in.size());
            const auto t0 = std::chrono::steady_clock::now();
            for (size_t i = 0; i < in.size(); i += 256)
                m.traiter (in.data() + i, out.data() + i, (int) std::min<size_t> (256, in.size() - i));
            const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
            char msg[128]; std::snprintf (msg, sizeof msg, "processeur : %.2f %% d'un coeur", 100.0 * ms / 10000.0);
            VERIFIER (ms < 10000.0 * 0.25, msg);
        }
    }
    std::printf (echecs == 0 ? "TOUS LES TESTS SONT OK\n" : "%d TEST(S) EN ECHEC\n", echecs);
    return echecs == 0 ? 0 : 1;
}

int main (int argc, char** argv)
{
    if (argc < 4)
        return lancerTests();

    const double fs = std::atof (argv[1]);
    std::ifstream f (argv[2], std::ios::binary | std::ios::ate);
    const auto taille = (size_t) f.tellg();
    f.seekg (0);
    std::vector<float> s (taille / sizeof (float));
    f.read (reinterpret_cast<char*> (s.data()), (std::streamsize) (s.size() * sizeof (float)));

    Reglages r;
    if (argc >= 6) { r.demiTons = (float) std::atof (argv[4]); r.formantsDemiTons = (float) std::atof (argv[5]); }
    for (int a = 6; a < argc; ++a) r.appliquerLigne (argv[a]);

    MoteurVoixL m;
    m.preparer (fs, r);
    std::vector<float> out (s.size());
    for (size_t i = 0; i < s.size(); i += 256)
        m.traiter (s.data() + i, out.data() + i, (int) std::min<size_t> (256, s.size() - i));
    std::ofstream o (argv[3], std::ios::binary);
    o.write (reinterpret_cast<const char*> (out.data()), (std::streamsize) (out.size() * sizeof (float)));
    std::printf ("%zu echantillons traites (latence %d)\n", out.size(), m.getLatence());
    return 0;
}
