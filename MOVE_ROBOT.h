#ifndef MOVE_ROBOT_H
#define MOVE_ROBOT_H

#include <stdint.h>

extern volatile uint16_t codeur_gauche;
extern volatile uint16_t codeur_droit;

void init_sens_robot(void);
void config_pwm_moteur(void);
void init_codeurs(void);
void commande_moteurs(int gauche, int droite);
void avance_robot(void);
void tourne_gauche_robot(void);
void tourne_droite_robot(void);
void demi_tour_robot(void);
void arret_robot(void);

#endif
