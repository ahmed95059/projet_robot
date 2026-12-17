# Deux IR, suivi de couloir et demi-tour

## Montage et départ

- Hors tension, brancher IR gauche P1.7 et droit P1.6, retirer le cavalier de LED verte P1.6 si présent. Garder SL gauche P1.4, moteurs et codeurs. Aucun ultrason.
- Orienter les deux IR de façon symétrique, légèrement vers l'avant pour voir aussi les obstacles dans les deux faisceaux. Un obstacle frontal peut rester invisible. Essayer sur sol plein avec bande blanche, sans trou réel.
- Remplacer les six fichiers .c et .h dans CCS MSP430G2553. Clean, Build, Debug, Resume. Placer le robot droit au centre du couloir entre deux murs, avant dégagé. Attendre une seconde et appuyer une fois sur le bouton utilisateur P1.3. Les références sont enregistrées au départ. RESET pour un nouvel essai.
- Après Suspend dans CCS, regarder mesures.brut_g, mesures.brut_d, mesures.ir_gauche, mesures.ir_droit, mesures.mur_g, mesures.mur_d, reference_g, reference_d, ecart_ir, correction, cause_arret, nb_demi_tours et pivots_ir.

## Régler les IR dans config.h

Les seuils sont en points ADC de 0 à 1023. Relever avant S2 les valeurs filtrées avec puis sans mur à la limite souhaitée. Pour chaque côté, choisir le milieu entre la plus haute valeur sans mur et la plus basse avec mur si les plages sont séparées. Exemple 100 et 220 donnent 160. Si les plages se recouvrent, contrôler le branchement, l'angle et le capteur. Hors tension, permuter les deux capteurs pour voir si le défaut suit le capteur ou reste sur P1.6.

- IR_SEUIL_G et IR_SEUIL_D valent 160. Le mur disparaît sous 140. CALAGE_IR au départ si une référence sort de 160 à 903 ou si la conversion échoue. Vérifier les valeurs, puis RESET.
- IR_ZONE_MORTE vaut 20. Pour corriger plus tôt essayer 15, si le robot zigzague essayer 30. Les écarts aux références sont comparés. Correction positive vers la droite. Si un mur disparaît, le robot évite le côté restant quand il se rapproche. Si les deux disparaissent, il continue droit sans guidage.
- IR_PROCHE vaut 120 au-dessus de chaque référence. Pour réagir plus tôt essayer 90 après mesure. Ralentissement si un côté est proche. Si les deux sont proches, arrêt immédiat de la commande puis pivot si confirmé pendant 60 ms. Un couloir plus étroit peut aussi déclencher ce comportement. PASSAGE_BLOQUE si les deux côtés restent proches après le pivot.
- Bande blanche détectée à 532 ou moins. Pause 120 ms puis pivot gauche 1500 ms à PWM 9, reprise après 80 ms si dégagé. TROU si le blanc persiste en fin de rotation ou revient pendant la manœuvre. Durée à ajuster selon l'angle réel, durée suivante = durée actuelle × 180 / angle observé. TICKS_DEMI_TOUR positif permet de passer aux codeurs étalonnés.
- Arrêt à 60 s, pivots compris. Surveiller la distance d'arrêt et le dégagement pendant la rotation.
