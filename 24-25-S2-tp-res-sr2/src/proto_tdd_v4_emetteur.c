/*************************************************************
* proto_tdd_v4 -  émetteur                                    *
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

/* Taille de la fenêtre d'émission = moitié de l'espace des numéros de séquence */
#define TAILLE_FENETRE (SEQ_NUM_SIZE/2)

/* Variables globales pour la gestion de la fenêtre d'émission */
static paquet_t window[TAILLE_FENETRE];  // Buffer circulaire stockant les paquets de la fenêtre
static int timers_on[TAILLE_FENETRE];    // Tableau indiquant l'état des temporisateurs pour chaque position
static int window_base = 0;              // Numéro de séquence du premier paquet de la fenêtre
static int next_seq_num = 0;             // Prochain numéro de séquence à utiliser
static int window_size = 0;              // Nombre de paquets actuellement dans la fenêtre

/* Fonction de debug pour afficher l'état courant de la fenêtre d'émission */
static void print_window_state() {
    printf("[DEBUG] État fenêtre: base=%d, next=%d, size=%d\n", 
           window_base, next_seq_num, window_size);
    printf("[DEBUG] Timers actifs: ");
    for (int i = 0; i < TAILLE_FENETRE; i++) {
        if (timers_on[i]) printf("%d ", (window_base + i) % SEQ_NUM_SIZE);
    }
    printf("\n");
}

/* =============================== */
/* Programme principal - émetteur  */
/* =============================== */
int main(int argc, char* argv[])
{
    unsigned char message[MAX_INFO];    /* Buffer pour les données de l'application */
    int taille_msg;                     /* Taille des données lues */
    paquet_t paquet;                    /* Structure pour construire les paquets */
    paquet_t ack;                       /* Structure pour recevoir les ACKs */
    int fin = 0;                        /* Flag indiquant la fin des données */
    int fin_envoyee = 0;               /* Flag indiquant si le paquet de fin a été envoyé */
    int index;                          /* Index dans le buffer circulaire */

    /* Initialisation de la couche réseau */
    init_reseau(EMISSION);

    printf("[TRP] Initialisation reseau : OK.\n");
    printf("[TRP] Debut execution protocole transport.\n");

    /* Initialisation des variables de la fenêtre */
    window_base = 0;
    next_seq_num = 0;
    window_size = 0;
    memset(timers_on, 0, sizeof(timers_on));

    /* Première lecture des données */
    de_application(message, &taille_msg);

    /* Boucle principale : continue tant qu'il y a des données à envoyer ou des ACKs à recevoir */
    while (!fin || window_size > 0) {
        print_window_state();

        /* Vérification des conditions pour envoyer un nouveau paquet */
        if (!fin && window_size < TAILLE_FENETRE && 
            ((next_seq_num - window_base + SEQ_NUM_SIZE) % SEQ_NUM_SIZE) < TAILLE_FENETRE) {
            
            printf("[DEBUG] Condition d'envoi satisfaite: window_size=%d, diff_seq=%d\n",
                   window_size, ((next_seq_num - window_base + SEQ_NUM_SIZE) % SEQ_NUM_SIZE));

            /* Construction du paquet à envoyer */
            paquet.type = DATA;
            paquet.num_seq = next_seq_num % SEQ_NUM_SIZE;
            
            /* Remplissage du paquet avec les données ou marquage comme paquet de fin */
            if (taille_msg > 0) {
                paquet.lg_info = taille_msg;
                memcpy(paquet.info, message, taille_msg);
            } else if (!fin_envoyee) {
                /* Création du paquet de fin (paquet vide) */
                paquet.lg_info = 0;
                fin_envoyee = 1;
                fin = 1;
                printf("[TRP] Envoi du paquet de fin\n");
            } else {
                continue;  // Évite d'envoyer des paquets après le paquet de fin
            }

            /* Calcul du checksum */
            paquet.somme_ctrl = generer_ctrl(paquet);

            /* Stockage du paquet dans la fenêtre et mise à jour des compteurs */
            index = next_seq_num % TAILLE_FENETRE;
            window[index] = paquet;
            window_size++;

            /* Envoi du paquet et démarrage de son timer */
            vers_reseau(&paquet);
            depart_temporisateur_num(index, 100);
            timers_on[index] = 1;
            printf("[TRP] Paquet %d envoyé (taille=%d)\n", paquet.num_seq, paquet.lg_info);

            next_seq_num = (next_seq_num + 1) % SEQ_NUM_SIZE;

            /* Lecture du prochain message si on n'a pas encore envoyé la fin */
            if (!fin_envoyee) {
                de_application(message, &taille_msg);
                if (taille_msg == 0) {
                    printf("[DEBUG] Plus de données à lire\n");
                }
            }
        } else {
            printf("[DEBUG] Envoi impossible: fin=%d, window_size=%d, diff_seq=%d\n",
                   fin, window_size, ((next_seq_num - window_base + SEQ_NUM_SIZE) % SEQ_NUM_SIZE));
        }

        /* Attente d'événements : réception d'ACK ou timeout */
        int evt = attendre();

        if (evt == PAQUET_RECU) {  // Réception d'un ACK
            de_reseau(&ack);
            if (ack.type == ACK && verifier_ctrl(ack)) {
                printf("[DEBUG] ACK reçu pour paquet %d (window_base=%d)\n", 
                       ack.num_seq, window_base);
                
                /* Vérification que l'ACK correspond à un paquet dans la fenêtre */
                if (dans_fenetre(window_base, ack.num_seq, TAILLE_FENETRE)) {
                    index = ack.num_seq % TAILLE_FENETRE;
                    if (timers_on[index]) {  // ACK pour un paquet non encore acquitté
                        arret_temporisateur_num(index);
                        timers_on[index] = 0;
                        window_size--;
                        printf("[TRP] ACK %d reçu\n", ack.num_seq);

                        /* Avancement de la fenêtre jusqu'au premier paquet non acquitté */
                        printf("[DEBUG] Avancement fenêtre depuis %d", window_base);
                        while (!timers_on[window_base % TAILLE_FENETRE]) {
                            window_base = (window_base + 1) % SEQ_NUM_SIZE;
                            if (window_base == next_seq_num) break;
                        }
                        printf(" jusqu'à %d\n", window_base);

                        /* Vérification si c'est l'ACK du paquet de fin */
                        if (ack.num_seq == (next_seq_num - 1 + SEQ_NUM_SIZE) % SEQ_NUM_SIZE) {
                            index = ack.num_seq % TAILLE_FENETRE;
                            if (window[index].lg_info == 0) {
                                window_size = 0;  // Force la terminaison
                                printf("[DEBUG] Paquet de fin acquitté, terminaison\n");
                            }
                        }
                    }
                } else {
                    printf("[DEBUG] ACK %d hors fenêtre (window_base=%d)\n", 
                           ack.num_seq, window_base);
                }
            }
        } else if (evt >= 0) {  // Timeout d'un paquet
            /* Réémission du paquet dont le timer a expiré */
            vers_reseau(&window[evt]);
            depart_temporisateur_num(evt, 100);
            printf("[TRP] Timeout: Retransmission paquet %d\n", window[evt].num_seq);

            /* Gestion spéciale pour le paquet de fin : terminaison forcée après 5 tentatives */
            if (window[evt].lg_info == 0) {
                static int retry_count = 0;
                retry_count++;
                if (retry_count >= 5) {
                    printf("[DEBUG] Trop de tentatives pour le paquet de fin, terminaison forcée\n");
                    window_size = 0;
                    fin = 1;
                }
            }
        }
    }

    printf("[TRP] Fin execution protocole transfert de donnees (TDD).\n");
    return 0;
}