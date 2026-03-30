#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include "creme.h"

#define PORT 9998
#define LBUF 512

participant_t table[MAX_USERS];
int nb_participants = 0;

char *addrip(unsigned long A)
{
    static char b[16];
    sprintf(b, "%u.%u.%u.%u",
            (unsigned int)((A >> 24) & 0xFF),
            (unsigned int)((A >> 16) & 0xFF),
            (unsigned int)((A >> 8) & 0xFF),
            (unsigned int)(A & 0xFF));
    return b;
}

int message_beuip_valide(const char *msg, int n)
{
    if (n < 6)
        return 0;

    if (strncmp(msg + 1, "BEUIP", 5) != 0)
        return 0;

    return 1;
}

int deja_present(unsigned long ip, const char *pseudo)
{
    int i;

    for (i = 0; i < nb_participants; i++) {
        if (table[i].ip == ip && strcmp(table[i].pseudo, pseudo) == 0)
            return 1;
    }

    return 0;
}

void ajouter_participant(unsigned long ip, const char *pseudo)
{
    if (deja_present(ip, pseudo))
        return;

    if (nb_participants >= MAX_USERS) {
        fprintf(stderr, "Table pleine, impossible d'ajouter %s (%s)\n",
                pseudo, addrip(ip));
        return;
    }

    table[nb_participants].ip = ip;
    strncpy(table[nb_participants].pseudo, pseudo,
            sizeof(table[nb_participants].pseudo) - 1);
    table[nb_participants].pseudo[sizeof(table[nb_participants].pseudo) - 1] = '\0';
    nb_participants++;
}

void supprimer_participant(unsigned long ip, const char *pseudo)
{
    int i;

    for (i = 0; i < nb_participants; i++) {
        if (table[i].ip == ip && strcmp(table[i].pseudo, pseudo) == 0) {
            int j;
            for (j = i; j < nb_participants - 1; j++) {
                table[j] = table[j + 1];
            }
            nb_participants--;
            return;
        }
    }
}

void afficher_table(void)
{
    int i;

    printf("---- Table des participants ----\n");
    for (i = 0; i < nb_participants; i++) {
        printf("%2d : %s - %s\n",
               i + 1,
               addrip(table[i].ip),
               table[i].pseudo);
    }
    printf("-------------------------------\n");
}

void construire_message(char *dest, char code, const char *pseudo)
{
    dest[0] = code;
    strcpy(dest + 1, "BEUIP");
    strcpy(dest + 6, pseudo);
}

int taille_message_beuip(const char *pseudo)
{
    return 6 + strlen(pseudo) + 1;
}

int chercher_ip_par_pseudo(const char *pseudo, unsigned long *ip)
{
    int i;

    for (i = 0; i < nb_participants; i++) {
        if (strcmp(table[i].pseudo, pseudo) == 0) {
            *ip = table[i].ip;
            return 1;
        }
    }

    return 0;
}

char *chercher_pseudo_par_ip(unsigned long ip)
{
    int i;

    for (i = 0; i < nb_participants; i++) {
        if (table[i].ip == ip)
            return table[i].pseudo;
    }

    return NULL;
}

pid_t beuip_start(const char *pseudo)
{
    pid_t pid;

    pid = fork();

    if (pid < 0) {
        perror("fork");
        return -1;
    }

    if (pid == 0) {
        execl("./servbeuip", "servbeuip", pseudo, (char *)NULL);
        perror("execl");
        _exit(1);
    }

    return pid;
}

int beuip_stop(pid_t pid)
{
    if (pid <= 0)
        return -1;

    if (kill(pid, SIGINT) == -1) {
        perror("kill");
        return -1;
    }

    return 0;
}

int mess_liste(void)
{
    int sid;
    struct sockaddr_in Sock;
    char message[LBUF + 1];

    if ((sid = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        perror("socket");
        return -1;
    }

    memset(&Sock, 0, sizeof(Sock));
    Sock.sin_family = AF_INET;
    Sock.sin_port = htons(PORT);
    Sock.sin_addr.s_addr = inet_addr("127.0.0.1");

    message[0] = '3';
    strcpy(message + 1, "BEUIP");
    message[6] = '\0';

    if (sendto(sid, message, 7, 0,
               (struct sockaddr *)&Sock, sizeof(Sock)) == -1) {
        perror("sendto");
        close(sid);
        return -1;
    }

    close(sid);
    return 0;
}

int mess_msg(const char *pseudo, const char *texte)
{
    int sid;
    struct sockaddr_in Sock;
    char message[LBUF + 1];
    int taille;

    if ((sid = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        perror("socket");
        return -1;
    }

    memset(&Sock, 0, sizeof(Sock));
    Sock.sin_family = AF_INET;
    Sock.sin_port = htons(PORT);
    Sock.sin_addr.s_addr = inet_addr("127.0.0.1");

    message[0] = '4';
    strcpy(message + 1, "BEUIP");
    strcpy(message + 6, pseudo);
    strcpy(message + 6 + strlen(pseudo) + 1, texte);

    taille = 6 + strlen(pseudo) + 1 + strlen(texte) + 1;

    if (sendto(sid, message, taille, 0,
               (struct sockaddr *)&Sock, sizeof(Sock)) == -1) {
        perror("sendto");
        close(sid);
        return -1;
    }

    close(sid);
    return 0;
}

int mess_all(const char *texte)
{
    int sid;
    struct sockaddr_in Sock;
    char message[LBUF + 1];
    int taille;

    if ((sid = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        perror("socket");
        return -1;
    }

    memset(&Sock, 0, sizeof(Sock));
    Sock.sin_family = AF_INET;
    Sock.sin_port = htons(PORT);
    Sock.sin_addr.s_addr = inet_addr("127.0.0.1");

    message[0] = '5';
    strcpy(message + 1, "BEUIP");
    strcpy(message + 6, texte);

    taille = 6 + strlen(texte) + 1;

    if (sendto(sid, message, taille, 0,
               (struct sockaddr *)&Sock, sizeof(Sock)) == -1) {
        perror("sendto");
        close(sid);
        return -1;
    }

    close(sid);
    return 0;
}