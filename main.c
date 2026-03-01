#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>    // Pour getch() (Windows uniquement)
#include "sqlite3.h"

#define PASSWORD "groupe6"  // Mot de passe défini

sqlite3 *db;
char *err_msg = 0;

/* INITIALISATION DE LA BASE DE DONNEES */
void initDB() {
    int rc = sqlite3_open("bibliotheque.db", &db);
    if (rc != SQLITE_OK) {
        printf("Erreur ouverture base: %s\n", sqlite3_errmsg(db));
        exit(1);
    }

    char *sql1 = "CREATE TABLE IF NOT EXISTS livres ("
                 "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                 "titre TEXT NOT NULL,"
                 "auteur TEXT NOT NULL,"
                 "genre TEXT,"
                 "description TEXT,"
                 "disponible INTEGER DEFAULT 1);";

    rc = sqlite3_exec(db, sql1, 0, 0, &err_msg);
    if (rc != SQLITE_OK) {
        printf("Erreur création table livres: %s\n", err_msg);
        sqlite3_free(err_msg);
        exit(1);
    }

    char *sql2 = "CREATE TABLE IF NOT EXISTS historique ("
                 "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                 "livre_id INTEGER,"
                 "action TEXT,"
                 "date_action DATETIME DEFAULT CURRENT_TIMESTAMP);";

    rc = sqlite3_exec(db, sql2, 0, 0, &err_msg);
    if (rc != SQLITE_OK) {
        printf("Erreur création table historique: %s\n", err_msg);
        sqlite3_free(err_msg);
        exit(1);
    }

    printf("Base initialisée avec succès.\n");
}

/* FONCTION POUR SAISIR MOT DE PASSE MASQUÉ */
void saisirMotDePasse(char *pass) {
    int i = 0;
    char ch;
    while ((ch = getch()) != 13) {  // Entrée = 13
        if (ch == 8 && i > 0) {     // Backspace
            i--;
            printf("\b \b");
        } else if (i < 50 && ch != 0) {  // Limite taille mot de passe
            pass[i++] = ch;
            printf("*");
        }
    }
    pass[i] = '\0';
}

/* AJOUT LIVRE */
void ajouterLivre() {
    int n, i;
    char titre[100], auteur[100], genre[50], description[200];

    printf("Combien de livres voulez-vous ajouter ? ");
    scanf("%d", &n);
    getchar();

    for(i = 0; i < n; i++) {
        printf("\n--- Livre %d ---\n", i+1);

        printf("Titre: ");
        fgets(titre, sizeof(titre), stdin);
        titre[strcspn(titre, "\n")] = 0;

        printf("Auteur: ");
        fgets(auteur, sizeof(auteur), stdin);
        auteur[strcspn(auteur, "\n")] = 0;

        printf("Genre: ");
        fgets(genre, sizeof(genre), stdin);
        genre[strcspn(genre, "\n")] = 0;

        printf("Description: ");
        fgets(description, sizeof(description), stdin);
        description[strcspn(description, "\n")] = 0;

        char *sql = sqlite3_mprintf(
            "INSERT INTO livres (titre, auteur, genre, description) VALUES ('%q','%q','%q','%q');",
            titre, auteur, genre, description
        );

        if (sqlite3_exec(db, sql, 0, 0, &err_msg) != SQLITE_OK) {
            printf("Erreur ajout: %s\n", err_msg);
            sqlite3_free(err_msg);
        } else {
            printf("Livre ajouté avec succès.\n");
        }
        sqlite3_free(sql);
    }
}

/* CALLBACK AFFICHAGE LIVRES */
int callbackAfficher(void *NotUsed, int argc, char **argv, char **azColName){
    printf("ID:%s | Titre:%s | Auteur:%s | Genre:%s | Description:%s |Statut:%s\n",
           argv[0], argv[1], argv[2],
           argv[3], argv[4],
           atoi(argv[5]) ? "Disponible" : "Emprunte");
    return 0;
}

/* AFFICHAGE LIVRES */
void afficherLivres() {
    printf("\n--- Liste des livres ---\n");
    sqlite3_exec(db, "SELECT * FROM livres;", callbackAfficher, 0, &err_msg);
    if(err_msg) { printf("Erreur affichage: %s\n", err_msg); sqlite3_free(err_msg); }
}

/* EMPRUNT */
void emprunterLivre() {
    int id;
    afficherLivres();
    printf("ID du livre a emprunter: ");
    scanf("%d", &id);
    getchar();

    char sql[256];
    sprintf(sql, "UPDATE livres SET disponible=0 WHERE id=%d AND disponible=1;", id);

    if (sqlite3_exec(db, sql, 0, 0, &err_msg) == SQLITE_OK && sqlite3_changes(db) > 0) {
        printf("Livre emprunte avec succes.\n");
        char hist[256];
        sprintf(hist, "INSERT INTO historique (livre_id, action) VALUES (%d,'emprunt');", id);
        sqlite3_exec(db, hist, 0, 0, &err_msg);
    } else {
        printf("Livre indisponible ou ID invalide.\n");
    }
}

/* RETOUR */
void retournerLivre() {
    int id;
    afficherLivres();
    printf("ID du livre a retourner: ");
    scanf("%d", &id);
    getchar();

    char sql[256];
    sprintf(sql, "UPDATE livres SET disponible=1 WHERE id=%d AND disponible=0;", id);

    if (sqlite3_exec(db, sql, 0, 0, &err_msg) == SQLITE_OK && sqlite3_changes(db) > 0) {
        printf("Livre retourné avec succès.\n");
        char hist[256];
        sprintf(hist, "INSERT INTO historique (livre_id, action) VALUES (%d,'retour');", id);
        sqlite3_exec(db, hist, 0, 0, &err_msg);
    } else {
        printf("Livre déjà disponible ou ID invalide.\n");
    }
}

/* CALLBACK HISTORIQUE */
int callbackHistorique(void *NotUsed, int argc, char **argv, char **azColName){
    printf("HistID:%s | LivreID:%s | %s | Date:%s\n",
           argv[0], argv[1], argv[2], argv[3]);
    return 0;
}

/* AFFICHAGE HISTORIQUE */
void afficherHistorique() {
    printf("\n--- Historique ---\n");
    sqlite3_exec(db, "SELECT * FROM historique;", callbackHistorique, 0, &err_msg);
    if(err_msg) { printf("Erreur affichage: %s\n", err_msg); sqlite3_free(err_msg); }
}

/* MENU PRINCIPAL */
int main() {
    initDB();

    int choix, choix2;

    do {
        printf("\n==================== Biblio PI ====================\n");
        printf("1. Bibliothecaire\n2. Client\n3. Quitter\nChoix: ");
        scanf("%d", &choix);
        getchar();

        if (choix == 1) {
            char mdp[51];
            printf("Entrez le mot de passe: ");
            saisirMotDePasse(mdp);
            printf("\n");

            if (strcmp(mdp, PASSWORD) != 0) {
                printf("Mot de passe incorrect ! Acces refuse.\n");
                continue;
            }
            printf("Acces autorise.Bienvenue.\n");

            do {
                printf("\n--- Menu Bibliothecaire ---\n");
                printf("1. Ajouter livre\n2. Afficher livres\n3. Voir historique\n0. Retour\nChoix: ");
                scanf("%d", &choix2);
                getchar();

                switch(choix2) {
                    case 1: ajouterLivre(); break;
                    case 2: afficherLivres(); break;
                    case 3: afficherHistorique(); break;
                    default: break;
                }
            } while (choix2 != 0);
        }

        else if (choix == 2) {
            do {
                printf("\n--- Menu Client ---\n");
                printf("1. Afficher livres\n2. Emprunter\n3. Retourner\n0. Retour\nChoix: ");
                scanf("%d", &choix2);
                getchar();

                switch(choix2) {
                    case 1: afficherLivres(); break;
                    case 2: emprunterLivre(); break;
                    case 3: retournerLivre(); break;
                    default: break;
                }
            } while (choix2 != 0);
        }

    } while (choix != 3);

    sqlite3_close(db);
    printf("Au revoir !\n");
    return 0;
}
