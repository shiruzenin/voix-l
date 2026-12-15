#pragma once
// =============================================================================
//  VOIX L - réglages du preset "L (Death Note VF)"
//
//  Toutes les valeurs du son sont ici. Elles peuvent aussi être remplacées SANS
//  recompiler : mets un fichier "reglages_voixL.txt" à côté de "Voix L.exe"
//  (une ligne par réglage, ex :  demiTons = -6 ). Les lignes qui commencent
//  par # sont ignorées.
// =============================================================================
#include <cstdlib>
#include <cstring>
#include <string>

namespace voixl
{
struct Reglages
{
    // --- Hauteur et timbre --------------------------------------------------
    float demiTons        = -5.0f;   // hauteur de la voix (négatif = plus grave)
    float formantsDemiTons = -3.0f;  // "taille" de la voix (négatif = plus gros, plus sombre)

    // --- Porte de bruit (coupe le souffle du micro entre les phrases) --------
    float porteSeuilDb    = -50.0f;  // plus haut = coupe plus fort
    float porteMaintienMs = 140.0f;

    // --- Égalisation "voix à travers l'ordinateur" ---------------------------
    float coupeBasHz      = 85.0f;
    float corpsHz         = 160.0f;  // bosse dans le bas-médium (voix pleine)
    float corpsDb         = 4.0f;
    float presenceHz      = 1700.0f; // intelligibilité
    float presenceDb      = 2.5f;
    float coupeHautHz     = 5200.0f; // haut-parleur d'ordi : pas d'aigus

    // --- Côté synthétique / métallique ---------------------------------------
    float metalMix        = 0.30f;   // 0 = aucun, 1 = maximum
    float metalMs         = 4.3f;    // longueur du "tube" métallique
    float metalRetour     = 0.55f;   // résonance (0 à 0.9)
    float robotMix        = 0.10f;   // modulation robotique (0 à 1)
    float robotHz         = 48.0f;   // fréquence de la modulation robot

    // --- Dynamique ------------------------------------------------------------
    float saturation      = 1.6f;    // grain numérique (1 = propre)
    float compSeuilDb     = -26.0f;
    float compRatio       = 4.0f;
    float compGainDb      = 9.0f;    // gain de compensation
    float sortieDb        = 0.0f;    // volume final
    float plafondDb       = -1.0f;   // limiteur (jamais au-dessus)

    // Lit "nom = valeur" (une ligne). Renvoie true si le nom est connu.
    bool appliquerLigne (const std::string& ligneBrute)
    {
        std::string ligne = ligneBrute;
        if (auto diese = ligne.find ('#'); diese != std::string::npos)
            ligne = ligne.substr (0, diese);

        auto egal = ligne.find ('=');
        if (egal == std::string::npos)
            return false;

        auto nettoyer = [] (std::string s)
        {
            const char* blancs = " \t\r\n";
            auto debut = s.find_first_not_of (blancs);
            if (debut == std::string::npos) return std::string();
            auto fin = s.find_last_not_of (blancs);
            return s.substr (debut, fin - debut + 1);
        };

        const std::string nom = nettoyer (ligne.substr (0, egal));
        std::string texteValeur = nettoyer (ligne.substr (egal + 1));
        for (auto& c : texteValeur) if (c == ',') c = '.';   // accepte "4,5"
        if (nom.empty() || texteValeur.empty())
            return false;

        char* finLue = nullptr;
        const float v = std::strtof (texteValeur.c_str(), &finLue);
        if (finLue == texteValeur.c_str())
            return false;

        struct Champ { const char* nom; float Reglages::* membre; };
        static const Champ champs[] = {
            { "demiTons", &Reglages::demiTons },          { "formantsDemiTons", &Reglages::formantsDemiTons },
            { "porteSeuilDb", &Reglages::porteSeuilDb },  { "porteMaintienMs", &Reglages::porteMaintienMs },
            { "coupeBasHz", &Reglages::coupeBasHz },      { "corpsHz", &Reglages::corpsHz },
            { "corpsDb", &Reglages::corpsDb },            { "presenceHz", &Reglages::presenceHz },
            { "presenceDb", &Reglages::presenceDb },      { "coupeHautHz", &Reglages::coupeHautHz },
            { "metalMix", &Reglages::metalMix },          { "metalMs", &Reglages::metalMs },
            { "metalRetour", &Reglages::metalRetour },    { "robotMix", &Reglages::robotMix },
            { "robotHz", &Reglages::robotHz },            { "saturation", &Reglages::saturation },
            { "compSeuilDb", &Reglages::compSeuilDb },    { "compRatio", &Reglages::compRatio },
            { "compGainDb", &Reglages::compGainDb },      { "sortieDb", &Reglages::sortieDb },
            { "plafondDb", &Reglages::plafondDb },
        };

        for (const auto& champ : champs)
        {
            if (nom == champ.nom)
            {
                this->*(champ.membre) = v;
                borner();
                return true;
            }
        }
        return false;
    }

    // Garde toutes les valeurs dans des limites sûres.
    void borner()
    {
        auto b = [] (float& v, float lo, float hi) { v = v < lo ? lo : (v > hi ? hi : v); };
        b (demiTons, -12.0f, 12.0f);      b (formantsDemiTons, -12.0f, 12.0f);
        b (porteSeuilDb, -90.0f, -10.0f); b (porteMaintienMs, 0.0f, 1000.0f);
        b (coupeBasHz, 20.0f, 400.0f);    b (corpsHz, 60.0f, 600.0f);   b (corpsDb, -12.0f, 12.0f);
        b (presenceHz, 500.0f, 6000.0f);  b (presenceDb, -12.0f, 12.0f);
        b (coupeHautHz, 1500.0f, 20000.0f);
        b (metalMix, 0.0f, 1.0f);         b (metalMs, 0.5f, 20.0f);     b (metalRetour, 0.0f, 0.9f);
        b (robotMix, 0.0f, 1.0f);         b (robotHz, 5.0f, 400.0f);
        b (saturation, 1.0f, 6.0f);
        b (compSeuilDb, -60.0f, 0.0f);    b (compRatio, 1.0f, 20.0f);   b (compGainDb, -12.0f, 24.0f);
        b (sortieDb, -24.0f, 12.0f);      b (plafondDb, -12.0f, 0.0f);
    }
};
} // namespace voixl
