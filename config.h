#ifndef CONFIG_H
#define CONFIG_H

/* Couloir avec IR A7 et A6 et suiveur A4 */
#define SL_GAUCHE_SOL 1014u
#define SL_GAUCHE_BLANC 50u
/* Niveaux ADC, a ajuster sur la piste */
#define IR_SEUIL_G 160
#define IR_SEUIL_D 160
#define IR_HYST 20
#define IR_ZONE_MORTE 20
#define IR_PROCHE 120
#define CONFIRMATION_MS 60u

#define PWM_AVANCE 13
#define PWM_VIRAGE 9
#define PWM_CORRECTION 4
#define GAUCHE_AVANT_HAUT 0
#define DROITE_AVANT_HAUT 1

#define COURSE_MAX_MS 60000u
#define PAUSE_FREIN_TROU_MS 120u
#define DEMI_TOUR_MS 1500u  /* Essai sur sol plein, a calibrer */
#define TICKS_DEMI_TOUR 0u /* 0 = duree, sinon impulsions par roue */
#define PIVOT_MAX_MS 2500u
#define PAUSE_REPRISE_MS 80u

#if DEMI_TOUR_MS == 0 || DEMI_TOUR_MS >= PIVOT_MAX_MS
#error "Verifier la duree du demi-tour"
#endif
#endif
