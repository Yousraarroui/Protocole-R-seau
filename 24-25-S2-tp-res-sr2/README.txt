Résumé de l'implémentation des protocoles de transfert fiable de données
=====================================================================

1. Implémentation de la version 1 (Stop-and-Wait simple)
----------------------------------------------------
- Protocole de base avec envoi d'un paquet à la fois
- Attente d'acquittement avant envoi du paquet suivant
- Gestion des timeouts pour la retransmission
- Pas de numéros de séquence
- Détection d'erreurs par checksum

2. Implémentation de la version 2 (Stop-and-Wait avec numéros de séquence)
----------------------------------------------------------------------
- Ajout des numéros de séquence alternés (0/1)
- Protection contre les duplicatas
- Gestion des acquittements perdus
- Retransmission sur timeout
- Amélioration de la fiabilité

3. Implémentation de la version 3.1 (Go-Back-N)
---------------------------------------------
En m'aidant du corrigé sur Moodle, j'ai implémenté :
- Une fenêtre d'émission glissante de taille N
- La gestion des numéros de séquence avec modulo
- Le renvoi de tous les paquets non acquittés en cas de timeout
- La réception cumulative côté récepteur (rejet des paquets hors séquence)
- L'envoi d'ACK cumulatifs par le récepteur

4. Implémentation de la version 3.2 (Stop-and-Wait pipeliné) 
---------------------------------------------------------
Toujours avec l'aide du corrigé, j'ai réalisé :
- Une fenêtre d'émission de taille fixe
- Un timer par paquet dans la fenêtre
- La gestion des acquittements individuels
- Le renvoi sélectif des paquets en timeout
- Une fenêtre de réception de taille 1

5. Implémentation de la version 4 (Selective Repeat)
------------------------------------------------
a) Structure générale :
   - Création des fichiers émetteur et récepteur
   - Variables globales pour la gestion des fenêtres
   - Fonctions de debug pour le suivi

b) Émetteur :
   - Buffer circulaire pour la fenêtre d'émission
   - Timer individuel par paquet
   - Réémission sélective sur timeout
   - Gestion spéciale du paquet de fin

c) Récepteur :
   - Buffer pour les paquets hors séquence
   - Marquage des paquets reçus
   - Délivrance ordonnée à l'application
   - Gestion des acquittements

6. Points clés techniques
-----------------------
a) Gestion des fenêtres :
   - Calculs en modulo pour les séquences
   - Positionnement dans les buffers
   - Avancement optimisé

b) Gestion des erreurs :
   - Vérification des checksums
   - Système de timeouts
   - Réémission sélective

7. Difficultés et solutions
-------------------------
a) Problèmes rencontrés :
   - Synchronisation émetteur-récepteur
   - Gestion de la fin de transmission
   - Fenêtres glissantes complexes

b) Solutions :
   - Logs de debug détaillés
   - Timeout spécial fin de transmission
   - Tests approfondis des conditions limites

8. Optimisations
--------------
- Minimisation des copies de données
- Gestion efficace des buffers circulaires
- Traitement optimisé des timeouts
- Réutilisation des structures

9. Conclusion
-----------
L'implémentation progressive des différentes versions (1, 2, 3.1, 3.2 puis 4) m'a permis de :
- Comprendre en détail chaque mécanisme
- Réutiliser les parties communes
- Améliorer progressivement le code
- Obtenir un protocole fiable et performant

Les cinq versions fonctionnent correctement avec tous les fichiers de test, même si le transfert peut prendre du temps avec de grands fichiers en présence d'erreurs.