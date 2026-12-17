#ifndef CAPTEURS_H
#define CAPTEURS_H

#include <stdint.h>

typedef struct {
    uint16_t ir_gauche, ir_droit, sl_gauche;
    uint16_t brut_g, brut_d;
    uint8_t mur_g, mur_d;
    uint8_t adc_ok, trous;
} Mesures;

extern volatile Mesures mesures;

void capteurs_init(void);
void capteurs_actualiser(void);
int blanc_detecte(uint16_t valeur, uint16_t sol, uint16_t blanc);

#endif
