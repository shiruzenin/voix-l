# VOIX L : guide d'installation

Voix L transforme ta voix **en direct** en voix de L à travers l'ordinateur (Death Note, VF) :
très grave, synthétique et un peu métallique. Elle marche sur Discord, en jeu (Roblox…), dans OBS,
et tu peux aussi juste t'écouter ou t'enregistrer.

---

## 1. Installer VB-CABLE (une seule fois, gratuit)

VB-CABLE est un « câble audio virtuel » : Voix L envoie ta voix transformée dedans, et Discord,
Roblox ou OBS la récupèrent comme si c'était un micro.

1. Télécharge **VB-CABLE Driver Pack** sur le site officiel : https://vb-audio.com/Cable/
2. Dézippe, fais un clic droit sur `VBCABLE_Setup_x64.exe` puis **Exécuter en tant qu'administrateur**, puis *Install Driver*.
3. **Redémarre le PC** (obligatoire).
4. Vérifie que Windows n'a pas mis le câble par défaut : *Paramètres > Système > Son > Sortie*
   doit toujours être **ton casque / tes haut-parleurs** (et pas « CABLE Input »).

## 2. Lancer Voix L

1. Dézippe `VoixL-Windows-x64.zip` où tu veux (ex. `Documents\Voix L`).
2. Double-clique sur **Voix L.exe**.
   - Si Windows affiche « Windows a protégé votre ordinateur » : clique sur
     **Informations complémentaires**, puis **Exécuter quand même**. Ça arrive parce que l'appli
     n'est pas signée par un éditeur payant.
   - Si le vu-mètre « Micro » ne bouge pas : *Paramètres > Confidentialité et sécurité > Microphone*,
     puis active **Autoriser les applications de bureau à accéder au microphone**.
3. Au premier lancement, si VB-CABLE est installé, l'appli se règle toute seule :
   - **Sortie** = `CABLE Input` (la voix part vers Discord / Roblox / OBS)
   - **Retour casque** coché (tu t'entends avec la voix de L)
4. Vérifie la ligne **Micro** : ça doit être ton vrai micro. Sinon, clique sur **Changer** à côté de
   *Sortie*. Le micro et la sortie se choisissent dans la même fenêtre.
5. Vérifie **Retour casque** : ça doit être ton casque. Sinon, clique sur le **Changer** de cette ligne.

> ⚠️ Avec le retour casque, mets un **casque**, pas des haut-parleurs. Sinon ton micro reprend le son
> et tu as de l'écho.

## 3. Discord

*Paramètres utilisateur > Voix et vidéo* :

- **Périphérique d'entrée** : `CABLE Output (VB-Audio Virtual Cable)`
- **Suppression du bruit** : *Aucune* (sinon Krisp écrase l'effet robot)
- **Annulation de l'écho** : désactivée
- Mode de saisie : *Détection de la voix* ou *Appuyer pour parler*, comme tu préfères

## 4. Roblox (chat vocal)

Dans un jeu avec le chat vocal : **Échap > Paramètres > Périphérique d'entrée**, puis choisis
`CABLE Output (VB-Audio Virtual Cable)`.

Si Roblox ne propose pas le choix : *Paramètres Windows > Système > Son > Entrée*, puis mets
`CABLE Output` comme périphérique par défaut. Remets ton micro par défaut quand tu as fini.

## 5. OBS (stream / vidéo)

Dans les **Sources** : **+ > Capture audio en entrée > Créer**, puis choisis l'appareil
`CABLE Output (VB-Audio Virtual Cable)`. Coupe ta source micro habituelle pour ne pas avoir
les deux voix en même temps.

## 6. Pendant que tu joues

| Action | Comment |
|---|---|
| Activer / couper la voix de L | Gros bouton rond, ou la touche **F8** (à changer dans « Raccourci on/off ») |
| Savoir si c'est actif sans regarder | Avec le retour casque, un **bip montant** = actif, **bip descendant** = coupé |
| Effet coupé | Ta voix normale passe (pas de silence) |
| S'enregistrer | **● Enregistrer**. Le fichier WAV va dans `Documents\Voix L` (bouton **Dossier**) |

Le raccourci marche **même quand le jeu est au premier plan**. L'appli ne fait que lire l'état de
la touche : aucun programme espion ni « hook » clavier.

Voix L retient tes réglages (micro, sortie, casque, touche) pour la prochaine fois.

## 7. Ajuster le son de L (sans recompiler)

Le preset est réglé pour coller à la voix de L sur l'ordi de Watari en VF. Pour le retoucher :

1. Renomme `reglages_voixL_exemple.txt` en **`reglages_voixL.txt`** et laisse-le à côté de `Voix L.exe`.
2. Enlève le `#` devant les lignes à changer (ex. `demiTons = -6`).
3. Relance Voix L. En bas de la fenêtre, tu dois voir « réglages perso : N ».

Repères rapides :
- **Plus grave** : `demiTons = -6` ou `-7`
- **Voix plus « grosse »** : `formantsDemiTons = -4`
- **Plus métallique** : `metalMix = 0.45`
- **Plus robot** : `robotMix = 0.2`
- **Plus « haut-parleur d'ordi »** : `coupeHautHz = 4200`

## 8. Version VST3 (REAPER)

Copie le dossier **`Voix L.vst3`** dans `C:\Program Files\Common Files\VST3`, puis dans REAPER fais
*Options > Preferences > Plug-ins > VST > Re-scan*. Le plugin a un seul réglage : **Effet actif**.

## Problèmes fréquents

| Problème | Solution |
|---|---|
| Mes amis n'entendent rien sur Discord | Entrée Discord = `CABLE Output`, et dans Voix L, Sortie = `CABLE Input` |
| Je ne m'entends pas | Coche **Retour casque** et choisis ton casque |
| Plus aucun son sur le PC après VB-CABLE | *Paramètres > Son > Sortie* : remets ton casque par défaut |
| Message rouge « le micro est réglé sur CABLE » | Choisis ton vrai micro (sinon la voix tourne en boucle) |
| Le début des phrases est coupé | Fichier de réglages : `porteSeuilDb = -60` |
| Le bruit de fond passe | Fichier de réglages : `porteSeuilDb = -40` |
| Ça grésille / ça saute | *Changer* (Sortie) : monte la **taille du tampon** (ex. 480 ou 960) |
