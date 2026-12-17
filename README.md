# Test couloir avec un IR gauche et un suiveur

Dans CCS MSP430G2553, remplacer les six fichiers .c et .h de la version précédente. Clean, Build, Debug, Resume. Un appui sur le bouton utilisateur P1.3 lance les 60 s, pivots compris. RESET pour une nouvelle course.

Hors tension, garder les moteurs, les codeurs, l'IR gauche P1.7 et le suiveur gauche P1.4. Débrancher l'IR droit. Aucun ultrason ni détection avant ou droite. Utiliser un couloir dégagé, avec un mur à gauche dans chaque sens.

## Essai sur sol plein

- Vérifier le sens roues levées. PWM 13/25, correction de deux pas. La mesure IR brute cible vaut 450. À la distance souhaitée, relever mesures.ir_gauche et adapter IR_CIBLE_GAUCHE dans config.h. Au-dessus de 485, le robot s'écarte. De 200 à 414, il se rapproche. Sous 200, il roule droit.
- Poser une bande blanche transversale sur sol plein. Le SL détecte le blanc à 532 ou moins. Ce repère représente le trou. Le vide lui-même n'est pas détecté.
- À la bande, pause de 120 ms puis pivot gauche sur place à 9/25 et reprise après environ 80 ms si le sol est dégagé. Si le blanc persiste à la fin ou réapparaît pendant la manœuvre après avoir disparu, arrêt TROU. Une nouvelle bande en marche déclenche un nouveau pivot.
- Chronométrage par défaut de 750 ms de rotation. Mesurer l'angle réel avec un repère sur le châssis. Nouvelle durée approximative = durée actuelle × 180 / angle mesuré en degrés. Si aucune rotation, vérifier les roues et le PWM. Tester plusieurs fois avant toute utilisation près d'un bord. Aucun contrôle de l'angle en mode temporisé.
- Pour utiliser les codeurs, régler TICKS_DEMI_TOUR à une valeur positive mesurée par roue pendant un demi-tour sur place. Chaque roue s'arrête à sa cible. Limite de rotation 2500 ms, sinon VIRAGE_BLOQUE.
- Dans Expressions après Suspend, lire etat, cause_arret, mesures.ir_gauche, mesures.sl_gauche, mesures.trous et nb_demi_tours. Le compteur indique les manœuvres terminées, sans mesure de l'angle.
