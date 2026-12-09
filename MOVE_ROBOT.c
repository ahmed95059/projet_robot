#include <msp430.h>

void confog_pwm_moteur()
{
    // Configuration de l'horloge à 1 MHz
    BCSCTL1 = CALBC1_1MHZ;
    DCOCTL = CALDCO_1MHZ;

    // Configuration des sorties PWM
    P2DIR |= BIT2 | BIT4;
    P2SEL |= BIT2 | BIT4;
    P2SEL2 &= ~(BIT2 | BIT4);

    // Configuration Timer1_A
    TA1CCR0 = 24;

    // PWM sur TA1.1 et TA1.2
    TA1CCTL1 = OUTMOD_7;
    TA1CCTL2 = OUTMOD_7;

    // Rapport cyclique initial : environ 50 %
    TA1CCR1 = 12;
    TA1CCR2 = 12;

    // Démarrage Timer1_A
    TA1CTL = TASSEL_2 | ID_2 | MC_1 | TACLR;
}

void init_sens_robot()
{
    // Configuration des broches de direction
    P2DIR |= BIT1 | BIT5;

    // Sens initial des moteurs
    P2OUT |= BIT1 | BIT5;
}

void avance_robot()
{
    P2OUT |= BIT1;
    P2OUT &= ~BIT5;

    TA1CCR1 = TA1CCR1*2;
    TA1CCR2 = TA1CCR2*2;
}

void tourne_gauche_robot()
{
    P2OUT |= BIT1;
    P2OUT &= ~BIT5;

    TA1CCR1 = TA1CCR1*2;
    TA1CCR2 = 0;


}

void tourne_droite_robot()
{
    P2OUT |= BIT1;
    P2OUT &= ~BIT5;

    TA1CCR1 = 0;
    TA1CCR2 = 12*2;
}

void demi_tour_robot()
{
    // Moteur A : marche avant
    P2OUT |= BIT1;

    // Moteur B : marche arrière
    P2OUT |= BIT5;

    // Les deux moteurs à pleine puissance
    TA1CCR1 = 12*2;
    TA1CCR2 = TA1CCR2*2;
}

void arret_robot()
{
    TA1CCR1 = 0;
    TA1CCR2 = 0;
}

