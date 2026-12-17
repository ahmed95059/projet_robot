#ifndef CONFIG_H
#define CONFIG_H

/* Couloir avec IR gauche A7 et suiveur A4 */
#define SL_GAUCHE_SOL 1014u
#define SL_GAUCHE_BLANC 50u
#define IR_OUVERTURE 200u
#define IR_CIBLE_GAUCHE 450u
#define IR_ZONE_MORTE 35u

#define PWM_AVANCE 13
#define PWM_VIRAGE 9
#define PWM_CORRECTION 2
#define GAUCHE_AVANT_HAUT 0
#define DROITE_AVANT_HAUT 1

#define COURSE_MAX_MS 60000u
#define PAUSE_FREIN_TROU_MS 120u
#define DEMI_TOUR_MS 750u  /* Essai sur sol plein, a calibrer */
#define TICKS_DEMI_TOUR 0u /* 0 = duree, sinon impulsions par roue */
#define PIVOT_MAX_MS 2500u
#define PAUSE_REPRISE_MS 80u

#if DEMI_TOUR_MS == 0 || DEMI_TOUR_MS >= PIVOT_MAX_MS
#error "Verifier la duree du demi-tour"
#endif
#endif
