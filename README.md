# Projet robot SAM · essais sur piste à 60 s

Dans le mode livré `ESSAI_COULOIR_IR_SL = 1`, le robot démarre en appuyant
une fois sur le bouton utilisateur et coupe la commande moteur à 60 s au
plus tard selon l'horloge du MSP430. Une détection de scotch ou d'arrivée
peut l'arrêter plus tôt. Le chrono continue pendant les pivots.

## Essais sur sol plein

| Essai | Préparation et résultat attendu |
|---|---|
| Couloir droit | IR gauche sur P1.7 et droit sur P1.6. Dans un couloir libre, le robot corrige son trajet entre les parois. |
| Scotch | Suiveur gauche sur P1.4. Posez le scotch sur un sol plein. Avec `DEMI_TOUR_TROU = 0`, le robot s'immobilise et `cause_arret` vaut `TROU`. |
| Gauche | Activez l'IR avant décrit ci-dessous. Avec l'avant fermé et un passage à gauche, le robot tourne de 90° vers la gauche, puis avance. |
| Droite | Fermez l'avant et la gauche. Le robot tourne de 90° vers le passage à droite. |
| Impasse | Fermez l'avant et les deux côtés, en gardant la place pour pivoter. Le robot fait demi-tour et repart. |
| Demi-tour au scotch | Sur sol plein, vérifiez l'espace de rotation. Réglez la cible codeurs de 180°, puis mettez `DEMI_TOUR_TROU = 1`. Le robot coupe ses moteurs, tourne et repart si le scotch est dégagé. |
| Temps limite | Sur un parcours continu fermé sans scotch qui peut être parcouru avec vos réglages, vérifiez au chronomètre la coupure de la commande et notez l'instant où le robot est immobile. `cause_arret` vaut `TEMPS`. Un essai avec les roues soulevées et le mode piste permet aussi de vérifier la temporisation. |

Pour les virages sans ultrason, branchez un **troisième GP2D120 à l'avant**.
Libérez P1.0 de sa LED, alimentez le capteur en 5 V avec une masse commune
et raccordez sa sortie à **P1.0/A0** après avoir vérifié sa plage de tension.
Renseignez le seuil ADC `IR_AVANT_SEUIL` correspondant à votre distance de
freinage, puis activez `IR_AVANT_ACTIF`. Renseignez également les trois
cibles codeurs `TICKS_*`. La gauche est prioritaire lorsque l'avant est
bloqué et que les deux sorties sont libres.

Le SL droit et la LDR s'activent dans `config.h` une fois étalonnés. La LDR
permet d'ajouter un essai d'arrêt dans la zone éclairée. Réinitialisez avant
chaque passage. Mesurez l'écart entre coupure et immobilisation et, si la
limite de 60 s s'applique à l'immobilisation, déduisez cet écart du délai
configuré.

Les sections suivantes décrivent le matériel et le mode avec SRF05,
disponible avec `ESSAI_COULOIR_IR_SL = 0`.

Programme C pour le **MSP430G2553 avec la SAM Board v3**. Le robot attend le
bouton utilisateur, avance en suivant le mur gauche et choisit ses virages.
Le bord du trou, la lumière d’arrivée (si réglée) et le chrono ont priorité sur
les déplacements. Un arrêt final est mémorisé jusqu’à la réinitialisation.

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
   l’arrêt dans la zone. La commande de déplacement est coupée à **58 s**
   dans la version d’essai. Mesurez au chronomètre l’immobilisation réelle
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
