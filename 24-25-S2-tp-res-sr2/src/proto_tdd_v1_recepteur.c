/*************************************************************
* proto_tdd_v1 -  récepteur                                   *
* TRANSFERT DE DONNEES  v1                                    *
*                                                            *
* Protocole stop-and-wait avec contrôle d'erreurs            *
* Gestion des acquittements positifs (ACK) et négatifs (NACK)*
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
    paquet_t paquet;                    /* paquet reçu */
    paquet_t acquittement;             /* paquet d'acquittement à envoyer */
    int fin = 0;                       /* indicateur de fin de transmission */

    /* Initialisation de la couche réseau */
    init_reseau(RECEPTION);

    printf("[TRP] Initialisation reseau : OK.\n");
    printf("[TRP] Debut execution protocole transport.\n");

    /* Boucle principale de réception */
    while(!fin) {
        /* Attente de la réception d'un paquet du réseau */
        de_reseau(&paquet);

        /* Vérification de l'intégrité du paquet reçu via la somme de contrôle */
        if (verifier_ctrl(paquet)) {
          /* Si le paquet est valide, on copie son contenu dans le buffer message */
          for(int i = 0; i<paquet.lg_info;i++){
            message[i] = paquet.info[i];
          }
          /* Transmission du message à la couche application */
          fin = vers_application(message, paquet.lg_info);
          /* Préparation d'un acquittement positif */
          acquittement.type = ACK;
        }
        else{
          /* Si le paquet est corrompu, préparation d'un acquittement négatif */
          acquittement.type = NACK;
        }
        /* Envoi de l'acquittement (positif ou négatif) */
        vers_reseau(&acquittement);
    }

    printf("[TRP] Fin execution protocole transport.\n");
    return 0;
}