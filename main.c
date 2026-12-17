#include <msp430.h>
#include <stdint.h>
#include "MOVE_ROBOT.h"
#include "capteurs.h"
#include "config.h"

typedef enum { REPOS, AVANCER, GAUCHE, DROITE, DEMI_TOUR } Etat;
typedef enum {
    AUCUN, TROU, ARRIVEE, TEMPS, CAPTEUR, VIRAGE_NON_REGLE,
    VIRAGE_BLOQUE, FIN_ESSAI, HORLOGE
} Cause;

volatile Etat etat = REPOS;
volatile Cause cause_arret = AUCUN;
volatile uint16_t millisecondes;

static volatile uint16_t date_appui;
static volatile uint8_t appui;
static volatile uint8_t course_lancee;
static uint16_t debut_course, debut_pivot, origine_gauche, origine_droite;
static uint8_t pivot_en_cours, bande_quittee, pause_reprise;
static uint16_t fin_pivot;
volatile uint16_t nb_demi_tours;

static void arret_final(Cause cause)
{
    arret_robot();
    etat = REPOS;
    cause_arret = cause;
}

static void suivre_mur_gauche(int vitesse)
{
    uint16_t mesure = mesures.ir_gauche;

    if (mesure < IR_OUVERTURE) {
        commande_moteurs(vitesse, vitesse);
    } else if (mesure > IR_CIBLE_GAUCHE + IR_ZONE_MORTE) {
        commande_moteurs(vitesse + PWM_CORRECTION, vitesse - PWM_CORRECTION);
    } else if (mesure < IR_CIBLE_GAUCHE - IR_ZONE_MORTE) {
        commande_moteurs(vitesse - PWM_CORRECTION, vitesse + PWM_CORRECTION);
    } else {
        commande_moteurs(vitesse, vitesse);
    }
}

static void traiter_depart(uint16_t maintenant)
{
    if (!appui || course_lancee || (uint16_t)(maintenant - date_appui) < 20u)
        return;

    appui = 0;
    if ((P1IN & BIT3) == 0) {
        P1IE &= ~BIT3;
        course_lancee = 1;
        debut_course = maintenant;
        etat = AVANCER;
    }
}

static void initialiser_temps_et_bouton(void)
{
    P1SEL &= ~BIT3;
    P1SEL2 &= ~BIT3;
    P1DIR &= ~BIT3;
    P1OUT |= BIT3;
    P1REN |= BIT3;
    P1IES |= BIT3;
    P1IFG &= ~BIT3;
    P1IE |= BIT3;

    TA0CCR0 = 1000;
    TA0CCTL0 = CCIE;
    TA0CTL = TASSEL_2 | MC_2 | TACLR;
}

static void demi_tour_bande(uint16_t maintenant)
{
    uint16_t duree;
    uint16_t cible = TICKS_DEMI_TOUR;
    uint8_t fini_g, fini_d;

    /* Ne pas redemarrer un pivot tant que la meme bande reste visible. */
    if (!mesures.trous)
        bande_quittee = 1;
    else if (bande_quittee) {
        arret_final(TROU);
        return;
    }

    if (!pivot_en_cours) {
        if ((uint16_t)(maintenant - debut_pivot) < PAUSE_FREIN_TROU_MS)
            return;
        pivot_en_cours = 1;
        debut_pivot = maintenant;
        origine_gauche = codeur_gauche;
        origine_droite = codeur_droit;
    }
    duree = (uint16_t)(maintenant - debut_pivot);
    if (duree >= PIVOT_MAX_MS) {
        arret_final(VIRAGE_BLOQUE);
        return;
    }

    if (cible) {
        fini_g = (uint16_t)(codeur_gauche - origine_gauche) >= cible;
        fini_d = (uint16_t)(codeur_droit - origine_droite) >= cible;
    } else {
        fini_g = fini_d = (duree >= DEMI_TOUR_MS);
    }

    if (fini_g && fini_d) {
        arret_robot();
        if (mesures.trous) {
            arret_final(TROU);
            return;
        }
        nb_demi_tours++;
        fin_pivot = maintenant;
        pause_reprise = 1;
        etat = AVANCER;
    } else {
        /* Pivot gauche sur place, le SL avant gauche s'eloigne de la bande. */
        commande_moteurs(fini_g ? 0 : -PWM_VIRAGE, fini_d ? 0 : PWM_VIRAGE);
    }
}

static void traiter_course(uint16_t maintenant)
{
    if ((uint16_t)(maintenant - debut_course) >= COURSE_MAX_MS) {
        arret_final(TEMPS);
    } else if (!mesures.adc_ok) {
        arret_final(CAPTEUR);
    } else if (etat == DEMI_TOUR) {
        demi_tour_bande(maintenant);
    } else if (pause_reprise) {
        if (mesures.trous)
            arret_final(TROU);
        else if ((uint16_t)(maintenant - fin_pivot) >= PAUSE_REPRISE_MS)
            pause_reprise = 0;
    } else if (mesures.trous) {
        arret_robot();
        debut_pivot = maintenant;
        pivot_en_cours = bande_quittee = 0;
        etat = DEMI_TOUR;
    } else {
        suivre_mur_gauche(PWM_AVANCE);
    }
}

int main(void)
{
    uint16_t dernier_cycle = 0;
    uint16_t maintenant;

    WDTCTL = WDTPW | WDTHOLD;
    init_sens_robot();
    if (CALBC1_1MHZ == 0xff || CALDCO_1MHZ == 0xff) {
        arret_final(HORLOGE);
        for (;;) { }
    }
    DCOCTL = 0;
    BCSCTL1 = CALBC1_1MHZ;
    DCOCTL = CALDCO_1MHZ;
    BCSCTL2 = 0;

    config_pwm_moteur();
    init_codeurs();
    capteurs_init();
    __delay_cycles(120000UL);
    initialiser_temps_et_bouton();
    __enable_interrupt();

    for (;;) {
        maintenant = millisecondes;
        if ((uint16_t)(maintenant - dernier_cycle) < 5u)
            continue;
        dernier_cycle = maintenant;
        capteurs_actualiser();

        traiter_depart(maintenant);
        if (etat == REPOS)
            continue;

        traiter_course(maintenant);
    }
}

#pragma vector=TIMER0_A0_VECTOR
__interrupt void interruption_temps(void)
{
    TA0CCR0 += 1000u;
    millisecondes++;
}

#pragma vector=PORT1_VECTOR
__interrupt void interruption_depart(void)
{
    P1IFG &= ~BIT3;
    date_appui = millisecondes;
    appui = 1;
}
