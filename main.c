#include <msp430.h>
#include <stdint.h>
#include "MOVE_ROBOT.h"
#include "capteurs.h"
#include "config.h"

typedef enum { REPOS, AVANCER, GAUCHE, DROITE, DEMI_TOUR } Etat;
typedef enum {
    AUCUN, TROU, ARRIVEE, TEMPS, CAPTEUR, VIRAGE_NON_REGLE,
    VIRAGE_BLOQUE, FIN_ESSAI, HORLOGE, PASSAGE_BLOQUE, CALAGE_IR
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

volatile int reference_g, reference_d, ecart_ir, correction;
volatile uint16_t pivots_ir;
static uint8_t confirmation, verrou_ir;
static uint16_t debut_confirmation;

static void lancer_pivot(uint16_t maintenant)
{
    arret_robot();
    confirmation = 0;
    debut_pivot = maintenant;
    pivot_en_cours = bande_quittee = 0;
    etat = DEMI_TOUR;
}

static void centrer(uint16_t maintenant)
{
    int g = (int)mesures.ir_gauche - reference_g;
    int d = (int)mesures.ir_droit - reference_d;
    int amplitude;
    int vitesse = PWM_AVANCE;

    /* Avec deux IR obliques, les deux murs proches peuvent aussi
       indiquer un obstacle commun. Couper avant de confirmer. */
    if (g >= IR_PROCHE && d >= IR_PROCHE) {
        arret_robot();
        if (verrou_ir) {
            arret_final(PASSAGE_BLOQUE);
            return;
        }
        if (!confirmation) {
            confirmation = 1;
            debut_confirmation = maintenant;
        } else if ((uint16_t)(maintenant - debut_confirmation) >= CONFIRMATION_MS) {
            verrou_ir = 1;
            pivots_ir++;
            lancer_pivot(maintenant);
        }
        return;
    }
    confirmation = 0;
    if (g < IR_PROCHE - IR_HYST && d < IR_PROCHE - IR_HYST)
        verrou_ir = 0;

    /* Une ouverture ne doit pas attirer le robot vers le vide. */
    if (mesures.mur_g && mesures.mur_d)
        ecart_ir = g - d;
    else if (mesures.mur_g && g > 0)
        ecart_ir = g;
    else if (mesures.mur_d && d > 0)
        ecart_ir = -d;
    else
        ecart_ir = 0;

    amplitude = ecart_ir < 0 ? -ecart_ir : ecart_ir;
    correction = 0;
    if (amplitude > IR_ZONE_MORTE) {
        correction = 1 + (amplitude - IR_ZONE_MORTE) / 35;
        if (correction > PWM_CORRECTION)
            correction = PWM_CORRECTION;
        if (ecart_ir < 0)
            correction = -correction;
    }
    if (g >= IR_PROCHE || d >= IR_PROCHE)
        vitesse = 10;
    commande_moteurs(vitesse + correction, vitesse - correction);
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
        /* Depart centre entre deux murs. */
        reference_g = mesures.ir_gauche;
        reference_d = mesures.ir_droit;
        if (!mesures.adc_ok || reference_g < IR_SEUIL_G ||
            reference_d < IR_SEUIL_D || reference_g > 1023 - IR_PROCHE ||
            reference_d > 1023 - IR_PROCHE) {
            arret_final(CALAGE_IR);
            return;
        }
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

static void executer_pivot(uint16_t maintenant)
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
        executer_pivot(maintenant);
    } else if (pause_reprise) {
        if (mesures.trous)
            arret_final(TROU);
        else if ((uint16_t)(maintenant - fin_pivot) >= PAUSE_REPRISE_MS)
            pause_reprise = 0;
    } else if (mesures.trous) {
        lancer_pivot(maintenant);
    } else {
        centrer(maintenant);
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
