# Couloir 60 s sans ultrason

Dans CCS pour MSP430G2553, remplacer les trois .c et les trois .h, puis Build, Debug et Resume. Un seul appui sur le bouton utilisateur P1.3 démarre le robot. RESET avant un autre départ.

- IR gauche P1.7 et droit P1.6. Retirer le cavalier LED de P1.6 si présent. Le robot corrige son cap d'après la différence des deux mesures.
- Suiveur gauche P1.4 orienté vers le sol. Arrêt si la mesure descend à 532 ou moins (sol 1014, blanc 50). Ce test suppose du ruban blanc avant le trou. Il ne garantit pas la détection du vide.
- Moteurs et codeurs inchangés. PWM de base 13/25, correction de 2. Vérifier le sens roues levées.
- Aucun ultrason, IR frontal, SL droit ou capteur de lumière requis. L'état US est ignoré.

Tester sur sol plein entre deux murs avec une bande blanche transversale avant la sortie. Aucun freinage devant un obstacle frontal. Garder la coupure accessible. Arrêt définitif de la commande sur bande blanche, erreur ADC ou après 60 s. Pas de demi-tour automatique.

Dans Expressions après Suspend, lire etat, cause_arret, mesures.ir_gauche, mesures.ir_droit, mesures.sl_gauche et mesures.trous.
