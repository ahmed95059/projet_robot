#ifndef CAPTEURS_H
#define CAPTEURS_H

#include <stdint.h>

typedef enum {
    US_INCONNU, US_DISTANCE, US_SANS_ECHO, US_DEFAUT
} EtatUltrason;

typedef struct {
    uint16_t ir_gauche, ir_droit, ir_avant;
    uint16_t sl_gauche, sl_droit, lumiere;
    uint16_t distance_cm, date_us;
    EtatUltrason etat_us;
    uint8_t adc_ok, trous, arrivee;
} Mesures;

extern volatile Mesures mesures;

void capteurs_init(void);
void capteurs_actualiser(uint16_t maintenant);
int blanc_detecte(uint16_t valeur, uint16_t sol, uint16_t blanc);

#endif
