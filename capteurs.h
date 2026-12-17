#ifndef CAPTEURS_H
#define CAPTEURS_H

#include <stdint.h>

typedef struct {
    uint16_t ir_gauche, sl_gauche;
    uint8_t adc_ok, trous;
} Mesures;

extern volatile Mesures mesures;

void capteurs_init(void);
void capteurs_actualiser(void);
int blanc_detecte(uint16_t valeur, uint16_t sol, uint16_t blanc);

#endif
