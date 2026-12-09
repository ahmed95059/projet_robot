#include <msp430.h>
#include "MOVE_ROBOT.h"
#include "config.h"

#define PWM_PINS (BIT2 | BIT4)
#define DIR_PINS (BIT1 | BIT5)
#define CODEURS (BIT0 | BIT3)

volatile uint16_t codeur_gauche;
volatile uint16_t codeur_droit;

void init_sens_robot(void)
{
    P2SEL &= ~(PWM_PINS | DIR_PINS);
    P2SEL2 &= ~(PWM_PINS | DIR_PINS);
    P2OUT &= ~(PWM_PINS | DIR_PINS);
    P2DIR |= PWM_PINS | DIR_PINS;
}

void config_pwm_moteur(void)
{
    TA1CCR0 = 24;
    arret_robot();
    TA1CTL = TASSEL_2 | ID_2 | MC_1 | TACLR;
    P2SEL |= PWM_PINS;
}

void init_codeurs(void)
{
    P2SEL &= ~CODEURS;
    P2SEL2 &= ~CODEURS;
    P2DIR &= ~CODEURS;
    P2REN &= ~CODEURS;
    P2IES &= ~CODEURS;        /* Un front montant par impulsion */
    P2IFG &= ~CODEURS;
    P2IE |= CODEURS;
}

void commande_moteurs(int gauche, int droite)
{
    if (gauche != 0) {
        if ((gauche > 0) == GAUCHE_AVANT_HAUT)
            P2OUT |= BIT1;
        else
            P2OUT &= ~BIT1;
    }
    if (droite != 0) {
        if ((droite > 0) == DROITE_AVANT_HAUT)
            P2OUT |= BIT5;
        else
            P2OUT &= ~BIT5;
    }

    TA1CCR1 = (gauche < 0) ? (unsigned int)-gauche : (unsigned int)gauche;
    TA1CCR2 = (droite < 0) ? (unsigned int)-droite : (unsigned int)droite;
    TA1CCTL1 = gauche ? OUTMOD_7 : OUTMOD_0;
    TA1CCTL2 = droite ? OUTMOD_7 : OUTMOD_0;
}

void avance_robot(void)
{
    commande_moteurs(PWM_AVANCE, PWM_AVANCE);
}

void tourne_gauche_robot(void)
{
    commande_moteurs(-PWM_VIRAGE, PWM_VIRAGE);
}

void tourne_droite_robot(void)
{
    commande_moteurs(PWM_VIRAGE, -PWM_VIRAGE);
}

void demi_tour_robot(void)
{
    tourne_droite_robot();
}

void arret_robot(void)
{
    commande_moteurs(0, 0);
}

#pragma vector=PORT2_VECTOR
__interrupt void interruption_codeurs(void)
{
    unsigned char fronts = P2IFG & CODEURS;
    P2IFG &= ~fronts;
    if (fronts & BIT0)
        codeur_gauche++;
    if (fronts & BIT3)
        codeur_droit++;
}
