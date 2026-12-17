#include <msp430.h>
#include "capteurs.h"
#include "config.h"

#define ENTREES_ADC (BIT7 | BIT4)
volatile Mesures mesures;

void capteurs_init(void)
{
    P1SEL &= ~ENTREES_ADC;
    P1SEL2 &= ~ENTREES_ADC;
    P1DIR &= ~ENTREES_ADC;
    P1REN &= ~ENTREES_ADC;
    ADC10AE0 = ENTREES_ADC;
    ADC10CTL0 = SREF_0 | ADC10SHT_3 | ADC10ON;
}

static int lire_adc(unsigned int canal, volatile uint16_t *valeur)
{
    uint16_t debut = TA0R;

    ADC10CTL0 &= ~(ENC | ADC10IFG);
    ADC10CTL1 = canal;
    ADC10CTL0 |= ENC | ADC10SC;
    while ((ADC10CTL0 & ADC10IFG) == 0) {
        if ((uint16_t)(TA0R - debut) >= 100u)
            return 0;
    }
    *valeur = ADC10MEM;
    return 1;
}

int blanc_detecte(uint16_t valeur, uint16_t sol, uint16_t blanc)
{
    uint16_t seuil = (sol + blanc) / 2u;

    if (sol == blanc)
        return 0;
    return (blanc < sol) ? (valeur <= seuil) : (valeur >= seuil);
}

void capteurs_actualiser(void)
{
    mesures.adc_ok = lire_adc(INCH_4, &mesures.sl_gauche) &&
                     lire_adc(INCH_7, &mesures.ir_gauche);
    mesures.trous = blanc_detecte(mesures.sl_gauche, SL_GAUCHE_SOL, SL_GAUCHE_BLANC);
}
