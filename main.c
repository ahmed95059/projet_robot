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
static uint8_t course_lancee;
static uint16_t debut_course, debut_pivot, origine_gauche, origine_droite;
static uint16_t fin_pivot;
static uint8_t attendre_echo, us_deja_valide;
static uint8_t pivot_trou, scotch_initial;
static uint8_t gauche_autorisee = 1;
static uint8_t gauche_vue, droite_vue, avant_bloque;
static uint16_t gauche_depuis, droite_depuis, bloque_depuis, codeur_ouverture;

static void arret_final(Cause cause)
{
    arret_robot();
    etat = REPOS;
    cause_arret = cause;
}

static uint16_t cible_pivot(Etat direction)
{
    switch (direction) {
    case GAUCHE: return TICKS_GAUCHE_90;
    case DROITE: return TICKS_DROITE_90;
    case DEMI_TOUR: return TICKS_DEMI_TOUR;
    default: return 0;
    }
}

static void commencer_pivot(Etat direction, uint16_t maintenant)
{
    arret_robot();
    if (cible_pivot(direction) == 0) {
        arret_final(VIRAGE_NON_REGLE);
        return;
    }
    origine_gauche = codeur_gauche;
    origine_droite = codeur_droit;
    debut_pivot = maintenant;
    gauche_vue = droite_vue = avant_bloque = 0;
    if (direction == GAUCHE)
        gauche_autorisee = 0;
    etat = direction;
}

static void faire_pivot(uint16_t maintenant)
{
    uint16_t cible = cible_pivot(etat);
    uint8_t gauche_fini = (uint16_t)(codeur_gauche - origine_gauche) >= cible;
    uint8_t droit_fini = (uint16_t)(codeur_droit - origine_droite) >= cible;
    int sens = (etat == GAUCHE) ? -1 : 1;

    if (pivot_trou && (uint16_t)(maintenant - debut_pivot) < PAUSE_FREIN_TROU_MS)
        return;

    if (gauche_fini && droit_fini) {
        if (pivot_trou && mesures.trous) {
            arret_final(TROU);
            return;
        }
        pivot_trou = 0;
        arret_robot();
        fin_pivot = maintenant;
        attendre_echo = !ESSAI_COULOIR_IR_SL;
        etat = AVANCER;
    } else if ((uint16_t)(maintenant - debut_pivot) >= PIVOT_MAX_MS) {
        arret_final(VIRAGE_BLOQUE);
    } else {
        commande_moteurs(gauche_fini ? 0 : sens * PWM_VIRAGE,
                         droit_fini ? 0 : -sens * PWM_VIRAGE);
    }
}

static void traiter_scotch(uint16_t maintenant)
{
    if (!DEMI_TOUR_TROU || etat == DEMI_TOUR) {
        arret_final(TROU);
        return;
    }
    scotch_initial = mesures.trous;
    commencer_pivot(DEMI_TOUR, maintenant);
    if (etat == DEMI_TOUR)
        pivot_trou = 1;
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

static void centrer_dans_couloir(void)
{
    /* Pour les GP2D120, une valeur plus haute indique un mur plus proche
       dans la plage de mesure. Accelere la roue du cote du mur proche. */
    int ecart = (int)mesures.ir_gauche - (int)mesures.ir_droit;
    int correction = 0;

    if (ecart > (int)IR_ZONE_MORTE)
        correction = PWM_CORRECTION;
    else if (ecart < -(int)IR_ZONE_MORTE)
        correction = -PWM_CORRECTION;

    commande_moteurs(PWM_AVANCE + correction, PWM_AVANCE - correction);
}

static void naviguer(uint16_t maintenant)
{
    uint8_t gauche_ouverte, droite_ouverte, axe_aligne;
    uint16_t age_tir = (uint16_t)(maintenant - mesures.date_us);
    uint16_t distance_alignement = TICKS_ALIGNER_GAUCHE;
    uint16_t seuil_ir_avant = IR_AVANT_SEUIL;
    uint8_t obstacle_avant = ESSAI_COULOIR_IR_SL ?
                             mesures.ir_avant >= seuil_ir_avant :
                             mesures.etat_us == US_DISTANCE &&
                             mesures.distance_cm <= US_OBSTACLE_CM;

    if (attendre_echo && age_tir >= (uint16_t)(maintenant - fin_pivot)) {
        arret_robot();
        return;
    }
    attendre_echo = 0;

    if (mesures.ir_gauche >= IR_OUVERTURE) {
        gauche_vue = 0;
        gauche_autorisee = 1;
    } else if (!gauche_vue && gauche_autorisee) {
        gauche_vue = 1;
        gauche_depuis = maintenant;
        codeur_ouverture = codeur_gauche;
    }
    if (mesures.ir_droit >= IR_OUVERTURE) {
        droite_vue = 0;
    } else if (!droite_vue) {
        droite_vue = 1;
        droite_depuis = maintenant;
    }

    gauche_ouverte = gauche_vue && (uint16_t)(maintenant - gauche_depuis) >=
                                    OUVERTURE_CONFIRMATION_MS;
    droite_ouverte = droite_vue && (uint16_t)(maintenant - droite_depuis) >=
                                    OUVERTURE_CONFIRMATION_MS;
    axe_aligne = (uint16_t)(codeur_gauche - codeur_ouverture) >= distance_alignement;

    if (!ESSAI_COULOIR_IR_SL && gauche_ouverte && axe_aligne &&
        cible_pivot(GAUCHE) != 0) {
        commencer_pivot(GAUCHE, maintenant);
    } else if (obstacle_avant) {
        arret_robot();
        if (!avant_bloque) {
            avant_bloque = 1;
            bloque_depuis = maintenant;
        } else if ((uint16_t)(maintenant - bloque_depuis) >= ATTENTE_OBSTACLE_MS) {
            if (gauche_ouverte && (ESSAI_COULOIR_IR_SL || axe_aligne))
                commencer_pivot(GAUCHE, maintenant);
            else
                commencer_pivot(droite_ouverte ? DROITE : DEMI_TOUR, maintenant);
        }
    } else {
        avant_bloque = 0;
        if (ESSAI_COULOIR_IR_SL)
            centrer_dans_couloir();
        else if (gauche_vue || (mesures.etat_us == US_DISTANCE &&
                               mesures.distance_cm <= US_RALENTIR_CM))
            suivre_mur_gauche(PWM_APPROCHE);
        else
            suivre_mur_gauche(PWM_AVANCE);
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

static void traiter_course(uint16_t maintenant)
{
    uint16_t duree_course = (uint16_t)(maintenant - debut_course);
    uint8_t us_valide = (mesures.etat_us == US_DISTANCE ||
                        mesures.etat_us == US_SANS_ECHO) &&
                        (uint16_t)(maintenant - mesures.date_us) < 125u;

    if (ESSAI_MOTEURS_SEUL) {
        if (duree_course >= 1000u)
            arret_final(FIN_ESSAI);
        else
            avance_robot();
        return;
    }

    if (us_valide)
        us_deja_valide = 1;

    if (duree_course >= COURSE_MAX_MS) {
        arret_final(TEMPS);
    } else if (!mesures.adc_ok) {
        arret_final(CAPTEUR);
    } else if (mesures.trous && !pivot_trou) {
        traiter_scotch(maintenant);
    } else if (mesures.arrivee) {
        arret_final(ARRIVEE);
    } else if (!ESSAI_COULOIR_IR_SL && !us_valide) {
        /* Au depart les roues attendent le premier retour valide du SRF05. */
        if (us_deja_valide || duree_course >= 250u)
            arret_final(CAPTEUR);
        else
            arret_robot();
    } else if (pivot_trou) {
        if (mesures.trous & ~scotch_initial)
            arret_final(TROU);
        else {
            scotch_initial &= mesures.trous;
            faire_pivot(maintenant);
        }
    } else if (ESSAI_COULOIR_IR_SL && !IR_AVANT_ACTIF && etat == AVANCER) {
        centrer_dans_couloir();
    } else {
        switch (etat) {
        case REPOS:
            arret_robot();
            break;
        case AVANCER:
            naviguer(maintenant);
            break;
        case GAUCHE:
        case DROITE:
        case DEMI_TOUR:
            faire_pivot(maintenant);
            break;
        }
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
    if (!ESSAI_MOTEURS_SEUL) {
        capteurs_init();
        __delay_cycles(120000UL); /* Laisser les IR se stabiliser. */
    }
    initialiser_temps_et_bouton();
    __enable_interrupt();

    for (;;) {
        maintenant = millisecondes;
        if ((uint16_t)(maintenant - dernier_cycle) < 5u)
            continue;
        dernier_cycle = maintenant;
        if (!ESSAI_MOTEURS_SEUL)
            capteurs_actualiser(maintenant);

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
