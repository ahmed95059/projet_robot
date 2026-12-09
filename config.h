#ifndef CONFIG_H
#define CONFIG_H

/* Reglages de piste. Les seuils IR et US sont des points de depart. */
#define ESSAI_MOTEURS_SEUL 0     /* 1 = avance 1 s, roues soulevees */
#define ESSAI_COULOIR_IR_SL 0   /* 1 = piste IR et SL sans ultrason */
#define IR_AVANT_ACTIF 0         /* 1 = troisieme IR sur P1.0, virages sans US */
#define IR_AVANT_SEUIL 0u        /* Mesurer a la distance de freinage */
#define DEMI_TOUR_TROU 0         /* Activer apres un essai d'arret au scotch */
#define PAUSE_FREIN_TROU_MS 120u
#define SL_DROIT_ACTIF 0
#define LUMIERE_ACTIVE 0

#define SL_GAUCHE_SOL 1014u      /* Valeurs relevees dans le depot */
#define SL_GAUCHE_BLANC 50u
#define SL_DROIT_SOL 0u         /* Mesurer avant d'activer le deuxieme SL */
#define SL_DROIT_BLANC 0u
#define LUMIERE_SEUIL 0u         /* Mesurer la LDR dans la zone d'arrivee */
#define LUMIERE_BLANC_PLUS_HAUT 1

#define IR_OUVERTURE 200u        /* En dessous : ouverture possible */
#define IR_CIBLE_GAUCHE 450u     /* Valeur a la distance de suivi souhaitee */
#define IR_ZONE_MORTE 35u
#define US_OBSTACLE_CM 22u     /* Valeur de depart a verifier sur piste */
#define US_RALENTIR_CM 35u

/* PWM sur 25 pas. Ajuster apres un essai roues soulevees. */
#define PWM_AVANCE 13
#define PWM_APPROCHE 10
#define PWM_VIRAGE 9
#define PWM_CORRECTION 2
#define GAUCHE_AVANT_HAUT 0
#define DROITE_AVANT_HAUT 1

/* Mesurer le delta des codeurs a la main puis verifier au sol.
 * Une cible de virage a 0 interdit cette manoeuvre. */
#define TICKS_GAUCHE_90 0u
#define TICKS_DROITE_90 0u
#define TICKS_DEMI_TOUR 0u
#define TICKS_ALIGNER_GAUCHE 0u  /* Avance du capteur jusqu'a l'axe des roues */
#define ATTENTE_OBSTACLE_MS 250u
#define OUVERTURE_CONFIRMATION_MS 90u
#define PIVOT_MAX_MS 1800u
#define COURSE_MAX_MS 60000u

#if IR_AVANT_ACTIF && (IR_AVANT_SEUIL == 0 || IR_AVANT_SEUIL >= 1023)
#error "Mesurer le seuil de l'IR avant avant de l'activer"
#endif

#if SL_DROIT_ACTIF && (SL_DROIT_SOL == SL_DROIT_BLANC)
#error "Mesurer les references du SL droit avant de l'activer"
#endif
#if LUMIERE_ACTIVE && (LUMIERE_SEUIL == 0 || LUMIERE_SEUIL >= 1023)
#error "Mesurer le seuil de lumiere avant de l'activer"
#endif

#endif
