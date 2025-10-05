/*************************************************************
* proto_tdd_v3_1 -  émetteur                                  *
* TRANSFERT DE DONNEES  v3.1                                  *
*                                                            *
* Protocole Go-Back-N ARQ                                     *
*                                                            *
**************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include "application.h"
#include "couche_transport.h"
#include "services_reseau.h"

/* =============================== */
/* Programme principal - émetteur  */
/* =============================== */
int main(int argc, char* argv[]) {
    unsigned char message[MAX_INFO];    /* message de l'application */
    int taille_msg;                     /* taille du message */
    paquet_t tab_paquet[8];            /* tableau stockant les paquets de la fenêtre */
    paquet_t acquittement;             /* paquet d'acquittement reçu */
    int evenement;                      /* type d'événement reçu (timeout ou ACK) */
    int borne_inferieure = 0;          /* début de la fenêtre d'envoi */
    int curseur = 0;                   /* position d'insertion du prochain paquet */
    int taille_fenetre = 4;            /* taille de la fenêtre d'envoi */

    /* Vérification et lecture du paramètre de taille de fenêtre en argument */
    if (argc > 1) {
        taille_fenetre = atoi(argv[1]);
        if (taille_fenetre <= 0 || taille_fenetre > 16) {
            fprintf(stderr, "Erreur: la taille de la fenêtre doit être supérieure à 0 et inférieure à 16\n");
            return 1;
        }
    }

    /* Initialisation de la couche réseau en mode émission */
    init_reseau(EMISSION);

    printf("[TRP] Initialisation reseau : OK.\n");
    printf("[TRP] Debut execution protocole transport.\n");
    printf("[TRP] Taille de la fenêtre : %d\n", taille_fenetre);

    /* Première lecture des données de la couche application */
    de_application(message, &taille_msg);

    /* Boucle principale: continue tant qu'il y a des données à envoyer ou des ACKs à recevoir */
    while (taille_msg != 0 || borne_inferieure != curseur) {
        /* Si la fenêtre n'est pas pleine et qu'il y a des données à envoyer */
        if (dans_fenetre(borne_inferieure, curseur , taille_fenetre) && taille_msg > 0) {
            /* Construction du nouveau paquet à envoyer */
            for (int i = 0; i < taille_msg; i++) {
                tab_paquet[curseur].info[i] = message[i];
            }
            tab_paquet[curseur].lg_info = taille_msg;
            tab_paquet[curseur].type = DATA;
            tab_paquet[curseur].num_seq = curseur;
            tab_paquet[curseur].somme_ctrl = generer_ctrl(tab_paquet[curseur]);

            /* Envoi du paquet sur le réseau */
            vers_reseau(&tab_paquet[curseur]);

            /* Démarrage du timer si c'est le premier paquet de la fenêtre */
            if(borne_inferieure == curseur){
                depart_temporisateur_num(curseur,210);
            }
            /* Avancement du curseur d'insertion */
            curseur = (curseur + 1) % 8;

            /* Lecture du prochain message à envoyer */
            de_application(message, &taille_msg);
        }else{
            /* Attente d'un événement (timeout ou réception d'ACK) */
            evenement = attendre();

            if (evenement == PAQUET_RECU) {
                /* Réception et vérification d'un ACK */
                de_reseau(&acquittement);
                
                /* Si l'ACK est valide et dans la fenêtre: avancement de la fenêtre */
                if(verifier_ctrl(acquittement) && dans_fenetre(borne_inferieure, acquittement.num_seq, taille_fenetre)){
                    borne_inferieure = (acquittement.num_seq + 1) % 8;
                }
            }else{
                /* Sur timeout: retransmission de toute la fenêtre */
                uint8_t i = borne_inferieure;
                while(i != curseur){
                    vers_reseau(&tab_paquet[i]);
                    i = (i + 1) % 8;
                }
                depart_temporisateur_num(curseur,210);
            }
        }
    }
    printf("[TRP] Fin execution protocole transfert de donnees (TDD).\n");
    return 0;
} 