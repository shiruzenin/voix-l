# VOIX L

Modificateur de voix **en direct** pour Windows : ta voix devient celle de L quand il parle à travers
l'ordinateur (Death Note, VF). Elle est très grave, synthétique et un peu métallique.

- Application **Voix L.exe** : micro → voix de L → Discord / Roblox / OBS (via VB-CABLE)
- **Retour casque** sur une 2e sortie, **raccourci on/off global** (F8 par défaut) avec bip,
  **enregistrement WAV**
- Version **VST3** pour REAPER

Compilation : automatique par GitHub Actions à chaque push sur `main`. Le ZIP prêt à l'emploi
arrive sur la branche **`windows-build`** (`VoixL-Windows-x64.zip`).

Installation et réglages : voir [docs/GUIDE.md](docs/GUIDE.md).

| Dossier | Contenu |
|---|---|
| `Source/MoteurVoixL.h` | moteur audio (porte de bruit, vocodeur de phase hauteur + formants, EQ, tube métallique, robot, compresseur, limiteur) |
| `Source/ReglagesVoixL.h` | toutes les valeurs du preset « L (VF) » |
| `Source/ComposantVoixL.*` | interface + audio de l'application |
| `Source/RetourCasque.h` | 2e carte son pour le retour casque (rééchantillonnage avec correction de dérive) |
| `Plugin/PluginVoixL.cpp` | version VST3 |
| `tests/test_moteur.cpp` | tests automatiques du moteur |
