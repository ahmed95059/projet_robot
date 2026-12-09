#include <msp430.h>

// Variables globales pour mémoriser les rapports cycliques
int m1 = 12;
int m2 = 12;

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

    // Rapport cyclique initial
    TA1CCR1 = m1;
    TA1CCR2 = m2;

    // Démarrage Timer1_A
    TA1CTL = TASSEL_2 | ID_2 | MC_1 | TACLR;
}

void init_sens_robot()
{
    P2DIR |= BIT1 | BIT5;
    P2OUT |= BIT1 | BIT5;
}

void avance_robot()
{
    P2OUT &= ~BIT1;
    P2OUT |=  BIT5;

    TA1CCR1 = m1*4;
    TA1CCR2 = m2*4;
}

void tourne_gauche_robot()
{
    P2OUT &= ~ BIT1;
    P2OUT |= BIT5;

    TA1CCR1 = 0;
    TA1CCR2 = m2*4;

}

void tourne_droite_robot()
{
    P2OUT &= ~ BIT1;
    P2OUT |= BIT5;

    TA1CCR1 = m1*4;
    TA1CCR2 = 0;
}

void demi_tour_robot()
{
    P2OUT |= BIT1;
    P2OUT |= BIT5;

    TA1CCR1 = m1*4;
    TA1CCR2 = m2*4;
}

void arret_robot()
{
    // Arrêt temporaire sans modifier les valeurs mémorisées
    TA1CCR1 = 0;
    TA1CCR2 = 0;
}

