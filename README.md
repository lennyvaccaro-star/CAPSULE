# CAPSULE — by LE2NY

Modélisation de micros **sans latence** (VST3 / AU), pour usage personnel.
Tu dis à CAPSULE quel micro tu utilises vraiment (**MY MIC**), tu choisis le micro que tu veux entendre dans le carrousel, et il transforme l'un en l'autre.

## Ce qu'il fait
- **33 micros cibles** en 4 familles (TUBE, STUDIO, DYNAMIC, RIBBON) et **16 micros sources** (Prodipe ST1 MK2, Rode NT1, TLM 103, SM7B, Aston, AT2020…).
- **Retrait exact** de la couleur de ton micro, puis application de celle du micro cible.
- **Proximité + directivité** : effet de proximité physique (cardio / omni / figure en 8) selon la distance.
  - `simple` : un bouton DISTANCE (ta prise est supposée à 15 cm).
  - `pro` : YOUR DIST (où tu as chanté) + MIC DIST (où serait le micro cible).
- **Préampli** : clean, tube, brit (transfo), US (punch) + DRIVE. Saturations anti-aliasées par ADAA, sans sur-échantillonnage.
- Petite couleur de lampe interne sur les micros à lampe.
- **A/B à volume égal** : B = ton micro brut, recalé en continu au même volume perçu.
- Volume normalisé quand tu changes de micro, courbe de tonalité affichée.
- **0 échantillon de latence** (uniquement des filtres IIR à phase minimale).

> Les courbes sont des approximations construites à partir des réponses en fréquence publiées, pas des mesures d'exemplaires réels.

## Télécharger
Onglet **Actions** → dernier build réussi → artefacts **CAPSULE-Mac** et **CAPSULE-Windows**.
Pour une version publique : crée un tag `v1.0.0`, la release se crée toute seule.

## Compiler soi-même
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
Tests du moteur : `g++ -O2 -std=c++17 -ISource Tests/DspTest.cpp -o dsptest && ./dsptest`

Polices : Permanent Marker (Apache 2.0), Patrick Hand (OFL). Framework : JUCE 8.
