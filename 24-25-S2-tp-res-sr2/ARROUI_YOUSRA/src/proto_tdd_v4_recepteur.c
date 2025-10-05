/*************************************************************
* proto_tdd_v4 -  récepteur                                   *
* TRANSFERT DE DONNEES  v4                                    *
*                                                            *
* Protocole Selective Repeat ARQ                             *
*                                                            *
**************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "application.h"
#include "couche_transport.h"
#include "services_reseau.h"

/* Taille de la fenêtre = moitié de l'espace des numéros de séquence */
#define TAILLE_FENETRE (SEQ_NUM_SIZE/2)

/* Variables globales */
static unsigned int rcv_base = 0;        // Base de la fenêtre de réception (plus petit numéro de séquence attendu)
static paquet_t buffer[TAILLE_FENETRE];  // Buffer circulaire pour stocker les paquets reçus hors séquence
static int received[TAILLE_FENETRE];     // Tableau pour marquer les paquets reçus (1=reçu, 0=non reçu)

/* Fonction de debug pour afficher l'état de la fenêtre de réception */
static void print_window_state() {
    printf("[DEBUG] État fenêtre réception: base=%d\n", rcv_base);
    printf("[DEBUG] Paquets reçus: ");
    for (int i = 0; i < TAILLE_FENETRE; i++) {
        if (received[i]) printf("%d ", (rcv_base + i) % SEQ_NUM_SIZE);
    }
    printf("\n");
}

/* =============================== */
/* Programme principal - récepteur */
/* =============================== */
int main(int argc, char* argv[])
{
    unsigned char message[MAX_INFO];  /* buffer pour stocker les données à remettre à l'application */
    paquet_t paquet;                 /* structure pour stocker le paquet reçu */
    paquet_t ack;                    /* structure pour l'acquittement à envoyer */
    int fin = 0;                     /* indique la fin de la transmission */
    int index;                       /* index dans le buffer circulaire */

    /* Initialisation de la couche réseau */
    init_reseau(RECEPTION);

    printf("[TRP] Initialisation reseau : OK.\n");
    printf("[TRP] Debut execution protocole transport.\n");

    /* Initialisation de la fenêtre de réception */
    rcv_base = 0;
    memset(received, 0, sizeof(received));  // Marque tous les slots comme vides

    /* Boucle principale de réception */
    while (!fin) {
        print_window_state();  // Affiche l'état pour debug

        /* Attente d'un paquet du réseau */
        de_reseau(&paquet);

        /* Vérification de l'intégrité du paquet reçu */
        if (verifier_ctrl(paquet)) {
            if (paquet.type == DATA) {
                printf("[TRP] Paquet %d reçu (taille=%d)\n", paquet.num_seq, paquet.lg_info);

                /* Vérifie si le paquet est dans la fenêtre de réception courante */
                if (dans_fenetre(rcv_base, paquet.num_seq, TAILLE_FENETRE)) {
                    printf("[DEBUG] Paquet %d dans la fenêtre (rcv_base=%d)\n", 
                           paquet.num_seq, rcv_base);
                    
                    index = paquet.num_seq % TAILLE_FENETRE;  // Calcul de la position dans le buffer

                    /* Traitement uniquement si le paquet n'a pas déjà été reçu */
                    if (!received[index]) {
                        /* Stockage du paquet dans le buffer */
                        buffer[index] = paquet;
                        received[index] = 1;

                        /* Si c'est le paquet attendu, on peut délivrer des paquets à l'application */
                        if (paquet.num_seq == rcv_base) {
                            printf("[DEBUG] Livraison des paquets à partir de %d\n", rcv_base);
                            
                            /* Délivre tous les paquets consécutifs reçus */
                            while (received[rcv_base % TAILLE_FENETRE]) {
                                index = rcv_base % TAILLE_FENETRE;
                                
                                /* Transfert des données vers l'application */
                                memcpy(message, buffer[index].info, buffer[index].lg_info);
                                fin = vers_application(message, buffer[index].lg_info);
                                
                                /* Libère l'emplacement dans le buffer */
                                received[index] = 0;
                                
                                /* Avance la fenêtre */
                                printf("[DEBUG] Avancement fenêtre de %d", rcv_base);
                                rcv_base = (rcv_base + 1) % SEQ_NUM_SIZE;
                                printf(" à %d\n", rcv_base);

                                if (fin) {
                                    printf("[DEBUG] Fin indiquée par l'application\n");
                                    break;
                                }
                            }
                        } else {
                            printf("[DEBUG] Paquet %d stocké (en attente de %d)\n", 
                                   paquet.num_seq, rcv_base);
                        }
                    } else {
                        printf("[DEBUG] Paquet %d déjà reçu\n", paquet.num_seq);
                    }

                    /* Envoi de l'acquittement pour le paquet reçu */
                    ack.type = ACK;
                    ack.num_seq = paquet.num_seq;
                    ack.lg_info = 0;
                    ack.somme_ctrl = generer_ctrl(ack);
                    vers_reseau(&ack);
                    printf("[TRP] ACK %d envoyé\n", ack.num_seq);
                }
                /* Gestion des paquets de la fenêtre précédente (retransmissions) */
                else if (dans_fenetre((rcv_base + SEQ_NUM_SIZE - TAILLE_FENETRE) % SEQ_NUM_SIZE,
                                    paquet.num_seq,
                                    TAILLE_FENETRE)) {
                    printf("[DEBUG] Paquet %d dans la fenêtre précédente\n", paquet.num_seq);
                    /* Renvoie l'ACK car l'émetteur n'a pas dû le recevoir */
                    ack.type = ACK;
                    ack.num_seq = paquet.num_seq;
                    ack.lg_info = 0;
                    ack.somme_ctrl = generer_ctrl(ack);
                    vers_reseau(&ack);
                    printf("[TRP] ACK %d renvoyé (ancien paquet)\n", ack.num_seq);
                } else {
                    printf("[DEBUG] Paquet %d hors fenêtre (rcv_base=%d)\n", 
                           paquet.num_seq, rcv_base);
                }

                /* Détection de la fin de transmission (paquet vide) */
                if (paquet.lg_info == 0) {
                    printf("[TRP] Fin de transmission détectée\n");
                    fin = 1;
                }
            }
        } else {
            printf("[TRP] Paquet reçu corrompu\n");
        }
    }

    printf("[TRP] Fin execution protocole transport.\n");
    return 0;
} 