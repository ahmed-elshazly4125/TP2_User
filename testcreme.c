#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "creme.h"

int main(int N, char *P[])
{
    static pid_t serveur_pid = -1;

    if (N < 2) {
        fprintf(stderr, "Utilisation : %s start pseudo | %s stop pid\n", P[0], P[0]);
        return 1;
    }

    if (strcmp(P[1], "start") == 0) {
        if (N != 3) {
            fprintf(stderr, "Utilisation : %s start pseudo\n", P[0]);
            return 1;
        }

        serveur_pid = beuip_start(P[2]);
        if (serveur_pid == -1) {
            fprintf(stderr, "Echec du lancement du serveur.\n");
            return 2;
        }

        printf("Serveur lance avec PID %d\n", serveur_pid);
        sleep(2);
        return 0;
    }

    if (strcmp(P[1], "stop") == 0) {
        if (N != 3) {
            fprintf(stderr, "Utilisation : %s stop pid\n", P[0]);
            return 1;
        }

        serveur_pid = (pid_t)atoi(P[2]);

        if (beuip_stop(serveur_pid) == -1) {
            fprintf(stderr, "Echec de l'arret du serveur.\n");
            return 3;
        }

        printf("Signal d'arret envoye au PID %d\n", serveur_pid);
        return 0;
    }

    fprintf(stderr, "Commande inconnue : %s\n", P[1]);
    return 1;
}