/*************************************************************
* proto_tdd_v2 -  récepteur                                   *
* TRANSFERT DE DONNEES  v2                                    *
*                                                            *
* Protocole Stop-and-Wait ARQ avec gestion des pertes        *
* Ce protocole implémente un mécanisme de contrôle d'erreur  *
* et de reprise sur erreur avec acquittements.               *
*                                                            *
**************************************************************/

#include <stdio.h>
#include "application.h"
#include "couche_transport.h"
#include "services_reseau.h"

/* =============================== */
/* Programme principal - récepteur */
/* =============================== */
int main(int argc, char* argv[]) {
    unsigned char message[MAX_INFO];    /* message pour l'application */
    paquet_t paquet;                   /* paquet reçu */
    paquet_t acquittement;            /* paquet d'acquittement à envoyer */
    uint8_t paquet_attendu = 0;      /* numéro de séquence du prochain paquet attendu */
    int fin = 0;                    /* indicateur de fin de transmission */

    /* Initialisation de la couche réseau en mode réception */
    init_reseau(RECEPTION);

    printf("[TRP] Initialisation reseau : OK.\n");
    printf("[TRP] Debut execution protocole transport.\n");

    /* Boucle principale de réception */
    while(!fin) {
        /* Attente de la réception d'un paquet */
        de_reseau(&paquet);

        /* Vérification de l'intégrité du paquet reçu via la somme de contrôle */
        if (verifier_ctrl(paquet)) {
            /* Si le numéro de séquence correspond à celui attendu */
            if (paquet.num_seq == paquet_attendu) {
                /* Copie des données reçues dans le buffer de l'application */
                for (int i=0; i<paquet.lg_info; i++) {
                    message[i] = paquet.info[i];
                }
                /* Transmission des données à la couche application */
                fin = vers_application(message, paquet.lg_info);
                /* Préparation pour le prochain paquet attendu */
                paquet_attendu = (paquet_attendu + 1) % 2;
                /* Préparation d'un ACK pour acquitter la bonne réception */
                acquittement.type = ACK;
                vers_reseau(&acquittement);
            }
        }
    }

    printf("[TRP] Fin execution protocole transfert de donnees (TDD).\n");
    return 0;
} 