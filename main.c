/*
 * PROJET 3 : Systeme de Gestion de Reservations de salles
 * Fichier unique : main.c  (pas de .h)
 *
 * Plan du fichier (dans l'ordre des taches) :
 *   Tache 1 : Modele de donnees (structures + outils listes chainees)
 *   Tache 2 : Systeme de reservation
 *   Tache 3 : Gestion des tarifs
 *   Tache 4 : Generation de factures
 *   Tache 5 : Module de statistiques
 *   Tache 6 : Persistance des donnees
 *   Tache 7 : Supplementaire (pile : retablir la derniere annulation)
 *   Menu principal
 *
 * Compilation :  gcc -Wall -o reservation main.c
 * Execution   :  ./reservation
 *
 * Saisie : pas d'espaces (utiliser _ ou -). Date : 2026-12-20 ; heures : 9 et 11
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FICHIER_SALLES "salles.cfg"
#define FICHIER_RESA   "reservations.txt"

/* ---------- Lecture securisee au clavier ----------
 * On lit toute la ligne avec fgets, puis on analyse avec sscanf.
 * Ainsi une saisie fausse (ex: "n3" au lieu de "3") ne bloque plus le programme. */
int lireEntier(void)
{
    char ligne[100];
    int n;
    if (fgets(ligne, sizeof(ligne), stdin) == NULL) return 0;   /* fin de saisie */
    if (sscanf(ligne, "%d", &n) != 1) return -1;                /* saisie invalide */
    return n;
}

float lireReel(void)
{
    char ligne[100];
    float x;
    if (fgets(ligne, sizeof(ligne), stdin) == NULL) return -1;
    if (sscanf(ligne, "%f", &x) != 1) return -1;
    return x;
}

void lireMot(char *dest, int taille)
{
    char ligne[200], mot[200];
    dest[0] = '\0';
    if (fgets(ligne, sizeof(ligne), stdin) == NULL) return;
    if (sscanf(ligne, "%199s", mot) == 1) {
        strncpy(dest, mot, taille - 1);
        dest[taille - 1] = '\0';
    }
}

/* ============================================================
 *  TACHE 1 : MODELE DE DONNEES COMPLET
 * ============================================================ */

typedef struct salle {
    char nom[50];
    int capacite;
    float tarif_horaire;
    char equipements[100];
    int nb_resa;              /* utilise seulement pour les statistiques */
    struct salle *suivant;
} salle;

typedef struct reservation {
    int id;
    char nom_client[50];
    char nom_salle[50];
    char date[11];            /* format AAAA-MM-JJ */
    int heure_debut;
    int heure_fin;
    int nombre_personnes;
    float tarif;
    char statut[15];          /* "confirmee" ou "annulee" */
    struct reservation *suivant;
} reservation;

/* Listes globales */
salle *listeSalles = NULL;
reservation *listeResa = NULL;
int prochainId = 1;

/* Prototypes : fonctions des taches suivantes utilisees plus haut */
float calculerTarif(salle *s, int debut, int fin);
void genererFacture(reservation *r);
void sauvegarderSalles(void);
void sauvegarderResa(void);
void empilerAnnulation(int id);   /* tache 7 */

/* Ajouter une salle en tete (comme ajouterDebut du cours) */
salle *ajouterSalleDebut(salle *liste, char *nom, int cap, float tarif, char *equip)
{
    salle *nouveau = malloc(sizeof(salle));
    if (nouveau == NULL) return liste;
    strcpy(nouveau->nom, nom);
    nouveau->capacite = cap;
    nouveau->tarif_horaire = tarif;
    strcpy(nouveau->equipements, equip);
    nouveau->nb_resa = 0;
    nouveau->suivant = liste;
    return nouveau;
}

/* Ajouter une reservation en fin de liste (comme ajouterFin du cours) */
reservation *ajouterResaFin(reservation *liste, reservation r)
{
    reservation *nouveau = malloc(sizeof(reservation));
    if (nouveau == NULL) return liste;
    *nouveau = r;
    nouveau->suivant = NULL;
    if (liste == NULL)
        return nouveau;
    reservation *tempo = liste;
    while (tempo->suivant != NULL)
        tempo = tempo->suivant;
    tempo->suivant = nouveau;
    return liste;
}

salle *trouverSalle(salle *liste, char *nom)
{
    while (liste != NULL) {
        if (strcmp(liste->nom, nom) == 0)
            return liste;
        liste = liste->suivant;
    }
    return NULL;
}

reservation *trouverResa(reservation *liste, int id)
{
    while (liste != NULL) {
        if (liste->id == id)
            return liste;
        liste = liste->suivant;
    }
    return NULL;
}

void afficherSalles(void)
{
    salle *s = listeSalles;
    while (s != NULL) {
        printf("%-9s capacite=%-4d tarif=%.2f DT/h  equipements=%s\n",
               s->nom, s->capacite, s->tarif_horaire, s->equipements);
        s = s->suivant;
    }
}

void afficherReservations(void)
{
    if (listeResa == NULL) { printf("Aucune reservation.\n"); return; }
    reservation *r = listeResa;
    printf("\nID  Client          Salle     Date        Horaire  Pers  Montant   Statut\n");
    while (r != NULL) {
        printf("%-3d %-15s %-9s %s  %2dh-%2dh  %4d  %8.2f  %s\n",
               r->id, r->nom_client, r->nom_salle, r->date,
               r->heure_debut, r->heure_fin, r->nombre_personnes,
               r->tarif, r->statut);
        r = r->suivant;
    }
}

void libererSalles(salle *liste)
{
    while (liste != NULL) {
        salle *suivant = liste->suivant;
        free(liste);
        liste = suivant;
    }
}

void libererResa(reservation *liste)
{
    while (liste != NULL) {
        reservation *suivant = liste->suivant;
        free(liste);
        liste = suivant;
    }
}

/* ============================================================
 *  TACHE 2 : SYSTEME DE RESERVATION
 *    - verifier la disponibilite
 *    - verifier la capacite
 *    - empecher les chevauchements
 *    - calcul automatique du tarif (voir tache 3)
 * ============================================================ */

/* Verifie le format AAAA-MM-JJ (verification simple) */
int dateValide(char *date)
{
    int a, m, j;
    if (strlen(date) != 10) return 0;
    if (sscanf(date, "%4d-%2d-%2d", &a, &m, &j) != 3) return 0;
    return (a >= 2000 && m >= 1 && m <= 12 && j >= 1 && j <= 31);
}

/* Retourne 1 si la salle est libre, 0 si chevauchement.
   Deux creneaux [d1,f1[ et [d2,f2[ se chevauchent si d1 < f2 ET d2 < f1 */
int estDisponible(char *nomSalle, char *date, int debut, int fin)
{
    reservation *r = listeResa;
    while (r != NULL) {
        if (strcmp(r->nom_salle, nomSalle) == 0 &&
            strcmp(r->date, date) == 0 &&
            strcmp(r->statut, "confirmee") == 0) {
            if (debut < r->heure_fin && r->heure_debut < fin)
                return 0;
        }
        r = r->suivant;
    }
    return 1;
}

void nouvelleReservation(void)
{
    reservation r;
    char nom[50];

    printf("Nom du client (sans espace) : ");
    lireMot(r.nom_client, 50);

    printf("Salles disponibles :\n");
    afficherSalles();
    printf("Nom de la salle : ");
    lireMot(nom, 50);
    salle *choix = trouverSalle(listeSalles, nom);
    if (choix == NULL) { printf("Salle inconnue.\n"); return; }
    strcpy(r.nom_salle, choix->nom);

    printf("Date (AAAA-MM-JJ) : ");
    lireMot(r.date, 11);
    if (!dateValide(r.date)) { printf("Date invalide.\n"); return; }

    printf("Heure de debut (0-23) : ");
    r.heure_debut = lireEntier();
    printf("Heure de fin (1-24) : ");
    r.heure_fin = lireEntier();
    if (r.heure_debut < 0 || r.heure_fin > 24 || r.heure_debut >= r.heure_fin) {
        printf("Heures invalides.\n");
        return;
    }

    printf("Nombre de personnes : ");
    r.nombre_personnes = lireEntier();

    /* Verification 1 : capacite suffisante */
    if (r.nombre_personnes <= 0 || r.nombre_personnes > choix->capacite) {
        printf("Refuse : capacite insuffisante (max %d).\n", choix->capacite);
        return;
    }
    /* Verification 2 : disponibilite / pas de chevauchement */
    if (!estDisponible(r.nom_salle, r.date, r.heure_debut, r.heure_fin)) {
        printf("Refuse : la salle est deja reservee sur ce creneau.\n");
        return;
    }

    /* Calcul automatique du tarif (tache 3) */
    r.tarif = calculerTarif(choix, r.heure_debut, r.heure_fin);
    r.id = prochainId++;
    strcpy(r.statut, "confirmee");

    listeResa = ajouterResaFin(listeResa, r);
    sauvegarderResa();                       /* tache 6 : sauvegarde auto */
    printf("Reservation n%d confirmee. Cout total : %.2f DT\n", r.id, r.tarif);
    genererFacture(&r);                      /* tache 4 */
}

void annulerReservation(void)
{
    int id;
    printf("Numero de la reservation a annuler : ");
    id = lireEntier();
    reservation *r = trouverResa(listeResa, id);
    if (r == NULL) { printf("Reservation introuvable.\n"); return; }
    if (strcmp(r->statut, "annulee") == 0) { printf("Deja annulee.\n"); return; }
    strcpy(r->statut, "annulee");
    empilerAnnulation(id);                   /* tache 7 */
    sauvegarderResa();                       /* tache 6 : sauvegarde auto */
    printf("Reservation %d annulee.\n", id);
}

/* ============================================================
 *  TACHE 3 : GESTION DES TARIFS
 *    - tarifs differents selon les salles
 *    - cout total calcule automatiquement
 *    - tarifs sauvegardes dans un fichier de configuration
 * ============================================================ */

/* Cout total = tarif_horaire x duree */
float calculerTarif(salle *s, int debut, int fin)
{
    return s->tarif_horaire * (fin - debut);
}

/* Sauvegarde des tarifs dans salles.cfg */
void sauvegarderSalles(void)
{
    FILE *f = fopen(FICHIER_SALLES, "w");
    if (f == NULL) { printf("Erreur : impossible d'ecrire %s\n", FICHIER_SALLES); return; }
    salle *s = listeSalles;
    while (s != NULL) {
        fprintf(f, "%s %d %.2f %s\n", s->nom, s->capacite, s->tarif_horaire, s->equipements);
        s = s->suivant;
    }
    fclose(f);
}

void chargerSalles(void)
{
    FILE *f = fopen(FICHIER_SALLES, "r");
    char nom[50], equip[100];
    int cap;
    float tarif;

    if (f == NULL) {
        /* Premier lancement : 3 salles par defaut, chacune avec son tarif */
        listeSalles = ajouterSalleDebut(listeSalles, "Salle_A", 10, 20.0, "projecteur,wifi");
        listeSalles = ajouterSalleDebut(listeSalles, "Salle_B", 30, 45.0, "projecteur,sono,wifi");
        listeSalles = ajouterSalleDebut(listeSalles, "Salle_C", 100, 120.0, "scene,sono,climatisation");
        sauvegarderSalles();
        return;
    }
    while (fscanf(f, "%49s %d %f %99s", nom, &cap, &tarif, equip) == 4)
        listeSalles = ajouterSalleDebut(listeSalles, nom, cap, tarif, equip);
    fclose(f);
}

void modifierTarif(void)
{
    char nom[50];
    float t;
    printf("Nom de la salle : ");
    lireMot(nom, 50);
    salle *s = trouverSalle(listeSalles, nom);
    if (s == NULL) { printf("Salle inconnue.\n"); return; }
    printf("Nouveau tarif horaire (DT) : ");
    t = lireReel();
    if (t <= 0) { printf("Tarif invalide.\n"); return; }
    s->tarif_horaire = t;
    sauvegarderSalles();
    printf("Tarif mis a jour.\n");
}

/* ============================================================
 *  TACHE 4 : GENERATION DE FACTURES
 *    - format simple : client, salle, date, duree, montant
 *    - une facture = un fichier dedie
 * ============================================================ */

void genererFacture(reservation *r)
{
    char nomFichier[40];
    sprintf(nomFichier, "facture_%d.txt", r->id);
    FILE *f = fopen(nomFichier, "w");
    if (f == NULL) { printf("Erreur : facture non creee.\n"); return; }
    fprintf(f, "========== FACTURE N %d ==========\n", r->id);
    fprintf(f, "Client  : %s\n", r->nom_client);
    fprintf(f, "Salle   : %s\n", r->nom_salle);
    fprintf(f, "Date    : %s\n", r->date);
    fprintf(f, "Duree   : %d h (de %dh a %dh)\n", r->heure_fin - r->heure_debut,
            r->heure_debut, r->heure_fin);
    fprintf(f, "Montant : %.2f DT\n", r->tarif);
    fprintf(f, "==================================\n");
    fclose(f);
    printf("Facture enregistree dans %s\n", nomFichier);
}

/* ============================================================
 *  TACHE 5 : MODULE DE STATISTIQUES
 *    - chiffre d'affaires par salle
 *    - nombre de reservations par mois
 *    - salles les plus populaires
 * ============================================================ */

void afficherStatistiques(void)
{
    float caSalle;
    int parMois[13] = {0};
    reservation *r;
    salle *s;

    printf("\n--- Chiffre d'affaires par salle ---\n");
    for (s = listeSalles; s != NULL; s = s->suivant) {
        caSalle = 0;
        s->nb_resa = 0;
        for (r = listeResa; r != NULL; r = r->suivant) {
            if (strcmp(r->nom_salle, s->nom) == 0 && strcmp(r->statut, "confirmee") == 0) {
                caSalle += r->tarif;
                s->nb_resa++;
            }
        }
        printf("%-9s : %8.2f DT (%d reservation(s))\n", s->nom, caSalle, s->nb_resa);
    }

    for (r = listeResa; r != NULL; r = r->suivant) {
        if (strcmp(r->statut, "confirmee") == 0) {
            int mois = atoi(r->date + 5);    /* saute "AAAA-" */
            if (mois >= 1 && mois <= 12)
                parMois[mois]++;
        }
    }
    printf("\n--- Reservations par mois ---\n");
    for (int m = 1; m <= 12; m++)
        if (parMois[m] > 0)
            printf("Mois %02d : %d reservation(s)\n", m, parMois[m]);

    printf("\n--- Salles les plus populaires ---\n");
    int rang = 1;
    while (1) {
        salle *max = NULL;
        for (s = listeSalles; s != NULL; s = s->suivant)
            if (s->nb_resa >= 0 && (max == NULL || s->nb_resa > max->nb_resa))
                max = s;
        if (max == NULL) break;
        printf("%d. %s (%d reservation(s))\n", rang++, max->nom, max->nb_resa);
        max->nb_resa = -1;   /* marquee comme deja affichee */
    }
}

/* ============================================================
 *  TACHE 6 : PERSISTANCE DES DONNEES
 *    - sauvegarder toutes les reservations dans un fichier
 *    - charger les donnees au demarrage
 *    - sauvegarde automatique apres chaque modification
 * ============================================================ */

void sauvegarderResa(void)
{
    FILE *f = fopen(FICHIER_RESA, "w");
    if (f == NULL) { printf("Erreur : impossible d'ecrire %s\n", FICHIER_RESA); return; }
    reservation *r = listeResa;
    while (r != NULL) {
        fprintf(f, "%d %s %s %s %d %d %d %.2f %s\n",
                r->id, r->nom_client, r->nom_salle, r->date,
                r->heure_debut, r->heure_fin, r->nombre_personnes,
                r->tarif, r->statut);
        r = r->suivant;
    }
    fclose(f);
}

void chargerResa(void)
{
    FILE *f = fopen(FICHIER_RESA, "r");
    if (f == NULL) return;   /* pas encore de fichier : liste vide */
    reservation r;
    while (fscanf(f, "%d %49s %49s %10s %d %d %d %f %14s",
                  &r.id, r.nom_client, r.nom_salle, r.date,
                  &r.heure_debut, &r.heure_fin, &r.nombre_personnes,
                  &r.tarif, r.statut) == 9) {
        listeResa = ajouterResaFin(listeResa, r);
        if (r.id >= prochainId)
            prochainId = r.id + 1;
    }
    fclose(f);
}

/* ============================================================
 *  TACHE 7 (SUPPLEMENTAIRE) : PILE D'ANNULATIONS
 *  Chaque annulation est empilee (LIFO, comme push du cours).
 *  "Retablir" depile la derniere annulation (pop) et remet la
 *  reservation en "confirmee" si le creneau est encore libre.
 * ============================================================ */

typedef struct pileElem {
    int id;
    struct pileElem *suivant;
} pileElem;

pileElem *pileAnnulations = NULL;

/* push : on empile en tete de liste */
void empilerAnnulation(int id)
{
    pileElem *e = malloc(sizeof(pileElem));
    if (e == NULL) return;
    e->id = id;
    e->suivant = pileAnnulations;
    pileAnnulations = e;
}

/* pop : on depile depuis la tete ; retourne -1 si la pile est vide */
int depilerAnnulation(void)
{
    if (pileAnnulations == NULL) return -1;
    pileElem *e = pileAnnulations;
    int id = e->id;
    pileAnnulations = e->suivant;
    free(e);
    return id;
}

void retablirDerniereAnnulation(void)
{
    int id = depilerAnnulation();
    if (id == -1) { printf("Aucune annulation a retablir.\n"); return; }
    reservation *r = trouverResa(listeResa, id);
    if (r == NULL) return;
    if (!estDisponible(r->nom_salle, r->date, r->heure_debut, r->heure_fin)) {
        printf("Impossible : le creneau a ete reserve entre-temps.\n");
        return;
    }
    strcpy(r->statut, "confirmee");
    sauvegarderResa();
    printf("Reservation %d retablie.\n", id);
}

void libererPile(void)
{
    while (depilerAnnulation() != -1)
        ;
}

/* ============================================================
 *  MENU PRINCIPAL
 * ============================================================ */

int main(void)
{
    int choix;

    chargerSalles();      /* tache 3 */
    chargerResa();        /* tache 6 */

    do {
        printf("\n===== GESTION DES RESERVATIONS =====\n");
        printf("1. Nouvelle reservation            (taches 2, 3, 4)\n");
        printf("2. Afficher les reservations\n");
        printf("3. Annuler une reservation\n");
        printf("4. Afficher les salles\n");
        printf("5. Modifier le tarif d'une salle   (tache 3)\n");
        printf("6. Statistiques                    (tache 5)\n");
        printf("7. Retablir la derniere annulation (tache 7)\n");
        printf("0. Quitter\n");
        printf("Votre choix : ");
        choix = lireEntier();

        switch (choix) {
            case 1: nouvelleReservation();          break;
            case 2: afficherReservations();         break;
            case 3: annulerReservation();           break;
            case 4: afficherSalles();               break;
            case 5: modifierTarif();                break;
            case 6: afficherStatistiques();         break;
            case 7: retablirDerniereAnnulation();   break;
            case 0: printf("Au revoir !\n");        break;
            default: printf("Choix invalide.\n");
        }
    } while (choix != 0);

    libererSalles(listeSalles);
    libererResa(listeResa);
    libererPile();
    return 0;
}
