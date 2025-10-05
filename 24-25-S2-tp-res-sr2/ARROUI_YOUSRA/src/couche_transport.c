#include <stdio.h>
#include "couche_transport.h"
#include "services_reseau.h"
#include "application.h"

/* ************************************************************************** */
/* *************** Fonctions utilitaires couche transport ******************* */
/* ************************************************************************** */

/*--------------------------------------*/
/* Calcul de la somme de contrôle      */
/*--------------------------------------*/
uint8_t generer_ctrl(paquet_t pdata) {
    uint8_t somme = 0;
    somme ^= pdata.type;
    somme ^= pdata.num_seq;
    somme ^= pdata.lg_info;
    for (int i = 0; i < pdata.lg_info; i++) {
        somme ^= (uint8_t)pdata.info[i];
    }
    return somme;
}

/*--------------------------------------*/
/* Verification de la somme de contrôle */
/*--------------------------------------*/
int verifier_ctrl(paquet_t pdata) {
    return (pdata.somme_ctrl == generer_ctrl(pdata));
}

/*--------------------------------------*/
/* Fonction d'inclusion dans la fenetre */
/*--------------------------------------*/
int dans_fenetre(unsigned int inf, unsigned int pointeur, int taille) {

    unsigned int sup = (inf+taille-1) % SEQ_NUM_SIZE;

    return
        /* inf <= pointeur <= sup */
        ( inf <= sup && pointeur >= inf && pointeur <= sup ) ||
        /* sup < inf <= pointeur */
        ( sup < inf && pointeur >= inf) ||
        /* pointeur <= sup < inf */
        ( sup < inf && pointeur <= sup);
}
