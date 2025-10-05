/*************************************************************
* proto_tdd_v2 -  émetteur                                    *
* TRANSFERT DE DONNEES  v2                                    *
*                                                            *
* Protocole Stop-and-Wait ARQ avec gestion des pertes        *
*                                                            *
**************************************************************/

#include <stdio.h>
#include "application.h"
#include "couche_transport.h"
#include "services_reseau.h"

/* =============================== */
/* Programme principal - émetteur  */
/* =============================== */
int main(int argc, char* argv[]) {
    unsigned char message[MAX_INFO];    /* message de l'application */
    int taille_msg;                     /* taille du message */
    paquet_t paquet;                    /* paquet à envoyer */
    paquet_t acquittement;             /* paquet d'acquittement reçu */
    uint8_t prochain_paquet = 0;       /* numéro de séquence du prochain paquet */
    int evenement = 0;                 /* événement pour le timeout */

    /* Initialisation de la couche réseau */
    init_reseau(EMISSION);

    printf("[TRP] Initialisation reseau : OK.\n");
    printf("[TRP] Debut execution protocole transport.\n");

    /* Première lecture des données de la couche application */
    de_application(message, &taille_msg);

    /* Boucle principale: envoi des données tant qu'il y en a à envoyer */
    while (taille_msg != 0) {
        /* Construction du paquet avec les données applicatives */
        for (int i = 0; i < taille_msg; i++) {
            paquet.info[i] = message[i];
        }
        paquet.lg_info = taille_msg;
        paquet.type = DATA;
        paquet.num_seq = prochain_paquet;
        
        /* Ajout de la somme de contrôle pour détecter les erreurs */
        paquet.somme_ctrl = generer_ctrl(paquet);

        /* Envoi du paquet et démarrage du timer */
        vers_reseau(&paquet);
        depart_temporisateur(100);

        /* Attente d'un événement (réception ACK ou timeout) */
        evenement = attendre();

        /* Retransmission du paquet tant qu'on ne reçoit pas d'ACK */
        while(evenement != PAQUET_RECU) {
            vers_reseau(&paquet);
            depart_temporisateur(100);
            evenement = attendre();
        }

        /* Réception de l'acquittement et arrêt du timer */
        de_reseau(&acquittement);
        arret_temporisateur();

        /* Préparation pour le prochain paquet */
        prochain_paquet = (prochain_paquet + 1) % 2;

        /* Lecture du prochain bloc de données de la couche application */
        de_application(message, &taille_msg);
    }

    printf("[TRP] Fin execution protocole transfert de donnees (TDD).\n");
    return 0;
} 