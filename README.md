# Projet robot SAM · version complète 60 s

Le mode livré utilise **deux IR latéraux, l’ultrason SRF05 frontal, les
codeurs et le suiveur de ligne gauche**. La polarité d’avance des deux roues
est inversée d’après l’essai sur le robot. Le départ se fait sur un seul
appui et la commande moteur se coupe à **60 s** selon l’horloge du MSP430.

Le PWM d’avance passe de **10 à 13 sur 25** (40 % à 52 %). Le robot ralentit
vers un obstacle à **35 cm** et coupe l’avance vers **22 cm**. Il ralentit
aussi quand il aborde une ouverture gauche. Ce sont des réglages de départ
à vérifier à la vitesse réelle sur votre piste.

## Avant de lancer le parcours

1. Rebranchez le **SRF05 en mode 1**. Trigger va sur **P1.0**, Echo sur
   **P1.2 via adaptation de niveau**. Débranchez tout IR qui occupait P1.0.
   Gardez les IR latéraux sur P1.7 et P1.6. Dans CCS, le frontal doit donner
   `mesures.etat_us = US_DISTANCE` face à une cible dans sa plage.
2. Vérifiez le nouveau sens roues levées. En mode piste, un écho manquant
   ou périmé déclenche l’arrêt `CAPTEUR`. Le retour de fin de mesure du
   SRF05 sans cible donne `US_SANS_ECHO`.
3. Réglez les cibles codeurs `TICKS_*` avant les virages. Vérifiez que le
   robot s’arrête devant un obstacle et sur du ruban posé sur un sol plein
   à la nouvelle vitesse. Activez `DEMI_TOUR_TROU` après validation du
   dégagement sur le même sol plein, si vous voulez reprendre après le pivot.
4. Le SL droit et la LDR fournissent leurs valeurs brutes dans
   `mesures.sl_droit` et `mesures.lumiere` dès qu’ils sont raccordés.
   Entrez vos références dans `config.h`, puis activez `SL_DROIT_ACTIF`
   et `LUMIERE_ACTIVE` pour qu’ils interviennent dans les décisions.
5. Mesurez au chronomètre la coupure de la commande et l’immobilisation
   réelle. Si les roues doivent être déjà immobiles à 60 s, ajustez
   `COURSE_MAX_MS` en fonction du délai mesuré.

## Si le robot s’arrête dès le départ

Dans CCS, ajoutez `etat`, `cause_arret`, `mesures.adc_ok`,
`mesures.etat_us` et `mesures.distance_cm` à **Expressions**.
Après le symptôme, utilisez **Suspend** et relevez ces valeurs.

| Valeur | Action |
|---|---|
| `REPOS`, `AUCUN` | Vérifiez que le programme tourne et appuyez sur le bouton utilisateur après l’initialisation. |
| `CAPTEUR` | Si `adc_ok` vaut 0, lisez les mesures ADC. Si l’ADC est valide, vérifiez le SRF05 et son Echo. Les roues attendent jusqu’à 250 ms au départ pour le premier retour valide. |
| `VIRAGE_NON_REGLE` | Renseignez la cible codeurs du virage demandé. Avec l’avant libre, une ouverture gauche laisse avancer le robot tant que son pivot gauche est à zéro. |
| `TROU` | Comparez le niveau brut du suiveur sur le sol et le scotch, puis vérifiez les références correspondantes. |

Sur le banc, `ESSAI_MOTEURS_SEUL = 1` commande les roues soulevées
pendant une seconde après S2. Repassez ensuite à 0 pour l’essai sur piste.

## Charger dans Code Composer Studio

Créez un projet vide pour **MSP430G2553** avec le compilateur TI MSP430.
Copiez les trois fichiers C et les trois en-têtes dans le projet. Si CCS a
créé un `main.c`, remplacez son contenu par celui du dépôt. Gardez un seul
`main` dans le projet. Chargez avec **Debug**, puis **Resume**.

| Fichier | Responsabilité |
|---|---|
| `main.c` | Départ sur interruption, chrono, machine à cinq états |
| `MOVE_ROBOT.c/.h` | Direction, deux PWM, arrêt et interruptions des codeurs |
| `capteurs.c/.h` | Lectures ADC, capture Echo et détection du blanc |
| `config.h` | Seuils, vitesses et cibles codeurs à régler sur la piste |

## Câbler

Alimentation coupée, vérifiez les marquages du bornier et la masse commune.
Branchez l’USB de programmation à la **LaunchPad**. Ce brochage utilise
P1.4/P1.5/P1.7 sans l’afficheur SAM. Libérez les liaisons LED sur P1.0/P1.6
et les cavaliers série RXD/TXD sur P1.1/P1.2 lorsqu’ils sont montés.

| Signal | Broche et fonction |
|---|---|
| Poussoir utilisateur | P1.3, front descendant. Le marquage est S2 dans les TP et S1 sur la G2ET. |
| IR gauche / droit GP2D120 | P1.7/A7 et P1.6/A6. Alimentation 5 V, sortie analogique vérifiée dans la plage 0–3,3 V. |
| SL gauche / droit, version analogique | P1.4/A4 et P1.5/A5. Module compatible 3,3 V, face optique vers le sol. |
| LDR | P1.1/A1 avec pont diviseur référencé au 3,3 V. |
| SRF05 frontal | P1.0 Trigger, P1.2 Echo, 5 V, GND. Laissez MODE ouvert pour le mode 1. |
| Moteurs gauche / droit | Direction P2.1 / P2.5. PWM P2.2 / P2.4 via Timer1_A. |
| Codeurs gauche / droit | P2.0 / P2.3. Vérifiez JP2 sur la SAM Board v3. |

Pour **Echo**, intercalez un adaptateur de niveau. Si la sortie monte à 5 V,
un pont 10 kΩ entre Echo et le point de mesure, puis 15 kΩ de ce point vers
GND, donne environ 3 V. Branchez P1.2 au point de mesure après vérification.
Vérifiez aussi que le SRF05 réagit à votre Trigger 3,3 V.

Le chrono utilise `Timer0_A CCR0` à 1 ms et le SRF05 utilise le même compteur
avec `CCR1` en capture. La boucle lit les capteurs de sol toutes les 5 ms
environ. Pour les relevés, ajoutez `mesures`, `etat`, `cause_arret`,
`codeur_gauche` et `codeur_droit` dans **Expressions** dans CCS.
Faites **Resume → Suspend** pour observer les valeurs pendant les essais à l’arrêt.

## Essais à faire dans cet ordre

1. **Roues soulevées.** Mettez `ESSAI_MOTEURS_SEUL = 1` dans `config.h`.
   Après un appui sur le bouton utilisateur, les roues avancent une seconde
   et s’arrêtent. Si une roue part dans le mauvais sens, inversez
   `GAUCHE_AVANT_HAUT` ou `DROITE_AVANT_HAUT`. Si une roue ne démarre pas, augmentez
   progressivement `PWM_AVANCE`. Remettez ensuite `ESSAI_MOTEURS_SEUL = 0` et rechargez.
2. **Sol et bord simulé.** Les références gauche `1014` (sol) et `50` (blanc)
   viennent du test dans le dépôt. Vérifiez-les sur votre piste. Pour le second
   capteur, renseignez `SL_DROIT_SOL` et `SL_DROIT_BLANC`, puis activez
   `SL_DROIT_ACTIF`. Rechargez et vérifiez les deux côtés. À basse vitesse,
   utilisez du scotch posé sur un sol plein. Le robot doit s’immobiliser avant
   le bord simulé. Le premier déclenchement termine la course.
3. **Distances et ligne droite.** Sans moteur, vérifiez `mesures.distance_cm`
   à 10, 20 puis 30 cm et observez `mesures.etat_us` sans cible. Relevez les IR
   avec un mur à la distance de suivi, puis à une ouverture. Réglez
   `IR_CIBLE_GAUCHE` et `IR_OUVERTURE`. Dans un couloir de 20 cm, laissez les
   optiques à plus de 4 cm des parois dans la zone de mesure (recul depuis le
   bord du châssis si nécessaire). Testez l’arrêt devant un obstacle avant
   d’activer les virages. Ajustez `US_OBSTACLE_CM` à la distance de freinage.
4. **Virages.** Sans appui sur le bouton et avec JP2 en place, relevez les
   compteurs avant/après un pivot manuel de 90° sur le sol, puis de 180°.
   Entrez un delta par roue représentatif dans `TICKS_GAUCHE_90`,
   `TICKS_DROITE_90` et `TICKS_DEMI_TOUR`. Mesurez `TICKS_ALIGNER_GAUCHE`
   en faisant rouler le robot du moment où l’IR voit le début de l’ouverture
   jusqu’au moment où l’axe des roues arrive au niveau de ce bord.
   Vérifiez les angles à faible PWM et corrigez les valeurs par essais.
   Une cible de pivot à zéro entraîne `VIRAGE_NON_REGLE` et l’arrêt.
5. **Arrivée et chrono.** Relevez la LDR dans et hors de la zone éclairée,
   réglez `LUMIERE_SEUIL` et sa polarité, puis activez `LUMIERE_ACTIVE`. Vérifiez
   l’arrêt dans la zone. La commande de déplacement est coupée à **60 s**
   selon l’horloge du MSP430. Mesurez au chronomètre l’immobilisation réelle
   (limite du concours **60 s**).
6. **Piste courte.** Essayez un couloir, une ouverture à gauche, un virage à
   droite, puis une impasse avec de la place pour pivoter. Testez séparément
   l’arrêt au scotch, sous la lumière et à la fin du temps. Le deuxième SL et
   la LDR sont désactivés dans les réglages livrés en attendant vos relevés.

## Machine à états

| État | Condition de transition |
|---|---|
| REPOS | Premier appui validé sur P1.3 → AVANCER. Après un arrêt final, réinitialisez pour un nouvel essai. |
| AVANCER | Ouverture à gauche confirmée et axe aligné → GAUCHE. Sinon suivi de paroi et arrêt devant un obstacle. Après une courte attente, passage droit confirmé → DROITE, sinon DEMI_TOUR. |
| GAUCHE / DROITE / DEMI_TOUR | Les deux codeurs atteignent la cible → AVANCER après réception d’une nouvelle mesure frontale. Un pivot immobile ou trop long finit à REPOS. |
| Tous les états de course | Scotch, arrivée confirmée, temps limite ou défaut capteur → REPOS. |

Les pivots peuvent inverser une roue. Le robot avance et tourne sur place
pendant la course. Les seuils de départ sont à vérifier sur votre montage
et l’essai sur bord simulé doit précéder une piste avec un vrai trou.
