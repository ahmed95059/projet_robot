#include <msp430.h>
#include "capteurs.h"
#include "config.h"

#define TRIG BIT0
#define ECHO BIT2
#define ENTREES_ADC (BIT7 | BIT6 | BIT4 | (SL_DROIT_ACTIF ? BIT5 : 0) | \
                     (LUMIERE_ACTIVE ? BIT1 : 0) | \
                     ((ESSAI_COULOIR_IR_SL && IR_AVANT_ACTIF) ? BIT0 : 0))
#define PERIODE_US_MS 60u
#define ATTENTE_ECHO_MS 40u

volatile Mesures mesures;
static volatile uint16_t debut_echo, duree_echo;
static volatile uint8_t echo_pret;
static uint16_t dernier_tir;
static uint8_t tir_en_cours;
#if LUMIERE_ACTIVE
static uint8_t lectures_lumiere;
#endif

void capteurs_init(void)
{
    P1SEL &= ~(ENTREES_ADC | TRIG | ECHO);
    P1SEL2 &= ~(ENTREES_ADC | TRIG | ECHO);
    P1DIR &= ~(ENTREES_ADC | TRIG | ECHO);
    P1REN &= ~(ENTREES_ADC | TRIG | ECHO);
    ADC10AE0 = ENTREES_ADC;
    ADC10CTL0 = SREF_0 | ADC10SHT_3 | ADC10ON;

    if (!ESSAI_COULOIR_IR_SL) {
        P1OUT &= ~TRIG;
        P1DIR |= TRIG;
        P1SEL |= ECHO;         /* P1.2 = TA0.CCI1A */
        dernier_tir = (uint16_t)(0u - PERIODE_US_MS);
    }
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

static void publier_echo(void)
{
    uint16_t duree = duree_echo;

    mesures.date_us = dernier_tir;
    mesures.distance_cm = 0;
    if (duree >= 26000u && duree <= 34000u) {
        mesures.etat_us = US_SANS_ECHO;  /* Fin d'impulsion sans retour */
    } else if (duree >= 116u && duree <= 23200u) {
        mesures.distance_cm = duree / 58u;
        mesures.etat_us = US_DISTANCE;
    } else {
        mesures.etat_us = US_DEFAUT;
    }
}

static void actualiser_ultrason(uint16_t maintenant)
{
    uint16_t delai = (uint16_t)(maintenant - dernier_tir);

    if (echo_pret) {
        echo_pret = 0;
        tir_en_cours = 0;
        publier_echo();
    } else if (tir_en_cours && delai >= ATTENTE_ECHO_MS) {
        TA0CCTL1 = 0;
        echo_pret = 0;
        tir_en_cours = 0;
        mesures.etat_us = US_DEFAUT;
    }

    if (delai >= PERIODE_US_MS) {
        dernier_tir = maintenant;
        if (P1IN & ECHO) {
            mesures.etat_us = US_DEFAUT;
            return;
        }
        tir_en_cours = 1;
        TA0CCTL1 = CM_1 | CCIS_0 | SCS | CAP | CCIE;
        P1OUT |= TRIG;
        __delay_cycles(10);
        P1OUT &= ~TRIG;
    }
}

void capteurs_actualiser(uint16_t maintenant)
{
    mesures.adc_ok = lire_adc(INCH_7, &mesures.ir_gauche) &&
                     lire_adc(INCH_6, &mesures.ir_droit) &&
                     lire_adc(INCH_4, &mesures.sl_gauche);
#if SL_DROIT_ACTIF
    mesures.adc_ok = mesures.adc_ok && lire_adc(INCH_5, &mesures.sl_droit);
#endif
#if LUMIERE_ACTIVE
    mesures.adc_ok = mesures.adc_ok && lire_adc(INCH_1, &mesures.lumiere);
#endif
#if ESSAI_COULOIR_IR_SL && IR_AVANT_ACTIF
    mesures.adc_ok = mesures.adc_ok && lire_adc(INCH_0, &mesures.ir_avant);
#endif
    mesures.trous = blanc_detecte(mesures.sl_gauche, SL_GAUCHE_SOL, SL_GAUCHE_BLANC);
#if SL_DROIT_ACTIF
    if (blanc_detecte(mesures.sl_droit, SL_DROIT_SOL, SL_DROIT_BLANC))
        mesures.trous |= 2u;
#endif
#if LUMIERE_ACTIVE
    if (mesures.adc_ok && (LUMIERE_BLANC_PLUS_HAUT ?
        mesures.lumiere >= LUMIERE_SEUIL : mesures.lumiere <= LUMIERE_SEUIL)) {
        if (lectures_lumiere < 16u)
            lectures_lumiere++;
    } else {
        lectures_lumiere = 0;
    }
    mesures.arrivee = (lectures_lumiere >= 16u);
#endif
    if (!ESSAI_COULOIR_IR_SL)
        actualiser_ultrason(maintenant);
}

#pragma vector=TIMER0_A1_VECTOR
__interrupt void interruption_ultrason(void)
{
    unsigned int interruption = TA0IV;
    uint16_t capture = TA0CCR1;

    if (interruption != 2u)
        return;

    if (TA0CCTL1 & COV) {
        duree_echo = 0;
    } else if ((TA0CCTL1 & CM_3) == CM_1) {
        debut_echo = capture;
        TA0CCTL1 = CM_2 | CCIS_0 | SCS | CAP | CCIE;
        return;
    } else {
        duree_echo = (uint16_t)(capture - debut_echo);
    }

    TA0CCTL1 = 0;
    echo_pret = 1;
}
