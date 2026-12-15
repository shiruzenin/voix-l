#pragma once
// =============================================================================
//  VOIX L - raccourci clavier global (marche même quand le jeu a le focus)
//  Windows : GetAsyncKeyState, lu ~50 fois par seconde. Aucun hook clavier.
// =============================================================================
namespace voixl
{
struct ToucheRaccourci
{
    const char* nom;
    int codeWindows;   // code "virtual-key" Windows
};

inline const ToucheRaccourci toutesLesTouches[] = {
    { "F1", 0x70 }, { "F2", 0x71 }, { "F3", 0x72 }, { "F4", 0x73 },
    { "F5", 0x74 }, { "F6", 0x75 }, { "F7", 0x76 }, { "F8", 0x77 },
    { "F9", 0x78 }, { "F10", 0x79 }, { "F11", 0x7A }, { "F12", 0x7B },
    { "Pause", 0x13 }, { "Inser", 0x2D }, { "Arret defil", 0x91 },
    { "Pave num 0", 0x60 }, { "Pave num 5", 0x65 },
};
inline constexpr int nombreDeTouches = (int) (sizeof (toutesLesTouches) / sizeof (toutesLesTouches[0]));
inline constexpr int toucheParDefaut = 7; // F8

bool raccourciGlobalDisponible();
bool toucheEnfoncee (int codeWindows);
} // namespace voixl
