# Projet 3 : Système de gestion de réservations de salles (C)

Programme en langage C, en console, pour gérer les réservations de salles : vérification de disponibilité et de capacité, calcul automatique du coût, factures, statistiques et sauvegarde des données dans des fichiers.

Les données sont stockées en mémoire dans des **listes simplement chaînées** (allocation dynamique avec `malloc`, libération avec `free`), puis sauvegardées dans des fichiers texte.

**Auteur :** [khaterchi Mariem] — ENSI, cycle II.1 — Programmation C avancée 2025-2026

## Compilation et exécution

Un seul fichier source : `main.c`.

```
gcc -Wall -o reservation main.c
./reservation
```

Avec Code::Blocks : créer un projet console en **C**, y ajouter `main.c`, puis *Build and run* (F9).

## Utilisation

Le programme affiche un menu :

| Choix | Action |
|---|---|
| 1 | Nouvelle réservation |
| 2 | Afficher les réservations |
| 3 | Annuler une réservation |
| 4 | Afficher les salles |
| 5 | Modifier le tarif d'une salle |
| 6 | Statistiques |
| 7 | Rétablir la dernière annulation |
| 0 | Quitter |

Règles de saisie : pas d'espaces dans les noms (utiliser `_`, par exemple `Ali_Ben_Salah`), date au format `AAAA-MM-JJ`, heures entières (9 et 11 pour 9h-11h).

Trois salles sont créées au premier lancement :

| Salle | Capacité | Tarif horaire | Équipements |
|---|---|---|---|
| Salle_A | 10 | 20 DT | projecteur, wifi |
| Salle_B | 30 | 45 DT | projecteur, sono, wifi |
| Salle_C | 100 | 120 DT | scène, sono, climatisation |

## Tâches réalisées

1. **Modèle de données complet** : structures `salle` (nom, capacité, tarif horaire, équipements) et `reservation` (id, nom du client, salle, date, heure de début, heure de fin, nombre de personnes, tarif, statut), avec les fonctions de listes chaînées (ajout en tête, ajout en fin, recherche, affichage, libération).
2. **Système de réservation** : vérification de la capacité, puis de la disponibilité. Un chevauchement est détecté quand `debut < heure_fin_existante && heure_debut_existante < fin`. Les créneaux collés (9h-11h puis 11h-13h) sont acceptés.
3. **Gestion des tarifs** : un tarif par salle, coût = `tarif_horaire × durée`, tarifs sauvegardés dans `salles.cfg` et modifiables depuis le menu.
4. **Génération de factures** : un fichier `facture_ID.txt` par réservation (client, salle, date, durée, montant).
5. **Module de statistiques** : chiffre d'affaires par salle, nombre de réservations par mois, classement des salles les plus populaires.
6. **Persistance des données** : chargement de `salles.cfg` et `reservations.txt` au démarrage, sauvegarde automatique après chaque modification.
7. **Tâche supplémentaire, pile d'annulations** : chaque annulation est empilée (LIFO). L'option 7 dépile la dernière annulation et remet la réservation en `confirmee`, si le créneau est encore libre.

## Fichiers générés

| Fichier | Contenu |
|---|---|
| `salles.cfg` | salles et tarifs (`nom capacité tarif équipements`) |
| `reservations.txt` | une ligne par réservation |
| `facture_ID.txt` | facture de la réservation `ID` |

Ces fichiers sont créés dans le dossier d'exécution du programme.

## Choix techniques

- Une annulation ne supprime pas la réservation : son statut passe à `annulee`, et le créneau redevient libre.
- La saisie est lue avec `fgets` puis analysée avec `sscanf`, ce qui évite qu'une saisie invalide (par exemple `n3` au lieu de `3`) bloque le programme.

## Limites connues

- Pas d'espaces dans les noms et les équipements.
- Validation de date simple (format, mois de 1 à 12, jour de 1 à 31).
- Les statistiques par mois regroupent toutes les années.
