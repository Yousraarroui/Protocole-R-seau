/*************************************************************
* proto_tdd_v3_2 -  émetteur                                  *
* TRANSFERT DE DONNEES  v3.2                                  *
*                                                            *
* Protocole Go-Back-N avec Fast Retransmit                   *
*                                                            *
**************************************************************/

#include <stdio.h>
#include "application.h"
#include "couche_transport.h"
#include "services_reseau.h"

/* Seuil de détection des ACKs dupliqués pour le Fast Retransmit */
#define SEUIL_DUPLICATE 3

/* =============================== */
/* Programme principal - émetteur  */
/* =============================== */
int main(int argc, char* argv[]) {
    unsigned char message[MAX_INFO];    /* message de l'application */
    int taille_msg;                     /* taille du message */
    paquet_t tab_paquet[8];            /* tableau stockant les paquets de la fenêtre */
    paquet_t acquittement;             /* paquet d'acquittement reçu */
    int evenement = 0;                 /* type d'événement reçu (timeout ou paquet) */
    int curseur = 0;                   /* position d'insertion du prochain paquet */
    int borne_inferieure = 0;          /* début de la fenêtre d'envoi */
    int taille_fenetre = 4;           /* taille de la fenêtre d'envoi */
    uint8_t dernier_ack = -1;          /* numéro du dernier ACK reçu */
    int compteur_duplicate = 0;       /* nombre d'ACKs dupliqués consécutifs reçus */

    /* Initialisation de la couche réseau */
    init_reseau(EMISSION);

    printf("[TRP] Initialisation reseau : OK.\n");
    printf("[TRP] Debut execution protocole transport.\n");

    /* Première lecture des données de la couche application */
    de_application(message, &taille_msg);

    /* Boucle principale: continue tant qu'il y a des données à envoyer ou des ACKs à recevoir */
    while (taille_msg != 0 || borne_inferieure != curseur) {
        /* Si la fenêtre n'est pas pleine et qu'il y a des données à envoyer */
        if(dans_fenetre(borne_inferieure, curseur, taille_fenetre) && taille_msg > 0) {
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
            if(borne_inferieure == curseur) {
                depart_temporisateur_num(curseur,210);
            }

            /* Avancement du curseur d'insertion */
            curseur = (curseur + 1) % 8;

            /* Lecture du prochain message à envoyer */
            de_application(message, &taille_msg);
        }
        else {
            /* Attente d'un événement (timeout ou réception d'ACK) */
            evenement = attendre();

            if(evenement == PAQUET_RECU) {
                /* Réception et vérification d'un ACK */
                de_reseau(&acquittement);;

                if(verifier_ctrl(acquittement)) {
                    /* Gestion des ACKs dupliqués pour le Fast Retransmit */
                    if(acquittement.num_seq == dernier_ack) {
                        compteur_duplicate++;
                    }
                    else {
                        dernier_ack = acquittement.num_seq;
                        compteur_duplicate = 1;
                    }
                    /* Si seuil d'ACKs dupliqués atteint: retransmission rapide */
                    if(compteur_duplicate >= SEUIL_DUPLICATE) {
                        vers_reseau(&tab_paquet[dernier_ack]);
                        depart_temporisateur_num(curseur,210);
                        compteur_duplicate = 0;
                    }
                    /* Sinon si ACK valide: avancement de la fenêtre */
                    else if(dans_fenetre(borne_inferieure, acquittement.num_seq, taille_fenetre)) {
                        borne_inferieure = (acquittement.num_seq + 1) % 8;
                    }
                }
            }
            /* Sur timeout: retransmission de toute la fenêtre */
            else if(evenement != -1) {
                uint8_t i = borne_inferieure;
                depart_temporisateur_num(curseur,100);
                while(i != curseur) {
                    vers_reseau(&tab_paquet[i]);
                    i = (i + 1) % 8;
                }
            }
        }
        
    }
    printf("[TRP] Fin execution protocole transfert de donnees (TDD).\n");
    return 0;
} 