#include <stdio.h>
#include <time.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdbool.h>
#define LONGUEUR_CODE 4
#define CHIFFRES_MAX 6
#define MAX_TENTATIVES 3
#define TAILLE_MAX_QUEUE (4 * 4)
#define TAILLE_MAX_CHEMIN (4 * 4)

typedef struct {
    char nom[6];
    int score_jeu_1;
    int score_jeu_2;
    int score_jeu_3;
    int score_jeu_4;
    int score_total;
} Joueur;

typedef struct {
    int x;
    int y;
    char chemin[TAILLE_MAX_CHEMIN];
} Etat;

int dx[] = {-1, 1, 0, 0};
int dy[] = {0, 0, -1, 1};
char directions_char[] = {'N', 'S', 'O', 'E'};

int comparer_joueurs(const void *a, const void *b) {
    Joueur *joueurA = (Joueur *)a;
    Joueur *joueurB = (Joueur *)b;
    
    if (joueurA->score_total < joueurB->score_total) return 1;
    if (joueurA->score_total > joueurB->score_total) return -1;
    
    return 0;
}


int lire_nombre(const char *expr, int *index) {
    int nombre = 0;
    while (expr[*index] == ' ') {
        (*index)++;
    }
    while (expr[*index] != '\0' && isdigit(expr[*index])) {
        nombre = nombre * 10 + (expr[*index] - '0');
        (*index)++;
    }
    return nombre;
}

int evaluer_priorite(const char *expr) {
    int i = 0;
    int resultat = 0;
    char operateur_principal = '+';
    int terme = 0;
    
    while (expr[i] != '\0') {
        
        terme = lire_nombre(expr, &i);

        while (expr[i] != '\0') {
            
            while (expr[i] == ' ') {
                i++;
            }
            
            char operateur_secondaire = expr[i];
            
            if (operateur_secondaire == '*' || operateur_secondaire == '/') {
                i++;
                int operande_secondaire = lire_nombre(expr, &i);
                
                if (operateur_secondaire == '*') {
                    terme *= operande_secondaire;
                } else if (operateur_secondaire == '/') {
                    if (operande_secondaire == 0) {
                        return 0;
                    }
                    terme /= operande_secondaire;
                }
            } else {
                break;
            }
        }

        if (operateur_principal == '+') {
            resultat += terme;
        } else if (operateur_principal == '-') {
            resultat -= terme;
        }

        while (expr[i] == ' ') {
            i++;
        }
        
        if (expr[i] == '+' || expr[i] == '-') {
            operateur_principal = expr[i];
            i++;
        }
    }

    return resultat;
}

void generer_code_secret(int code_secret[]) {
    for (int i = 0; i < LONGUEUR_CODE; i++) {
        code_secret[i] = (rand() % CHIFFRES_MAX) + 1;
    }
}

void lire_essai(int essai[]) {
    char input_str[100];
    printf("\nEntrez votre essai (%d chiffres de 1 à %d, ex: 1234) : ", LONGUEUR_CODE, CHIFFRES_MAX);

    if (fgets(input_str, sizeof(input_str), stdin) == NULL) {
        printf("Erreur de lecture de saisie.\n");
        return lire_essai(essai);
    }
    input_str[strcspn(input_str, "\n")] = 0;

    if (strlen(input_str) != LONGUEUR_CODE) {
        printf("Erreur : L'essai doit contenir exactement %d chiffres.\n", LONGUEUR_CODE);
        return lire_essai(essai);
    }

    for (int i = 0; i < LONGUEUR_CODE; i++) {
        if (!isdigit(input_str[i])) {
            printf("Erreur : L'essai ne doit contenir que des chiffres.\n");
            return lire_essai(essai);
        }

        essai[i] = input_str[i] - '0';

        if (essai[i] < 1 || essai[i] > CHIFFRES_MAX) {
            printf("Erreur : Chaque chiffre doit être entre 1 et %d.\n", CHIFFRES_MAX);
            return lire_essai(essai);
        }
    }
}

void analyser_essai(const int code_secret[], const int essai[], int *bien_places, int *mal_places) {
    *bien_places = 0;
    *mal_places = 0;

    bool secret_marque[LONGUEUR_CODE] = {false};
    bool essai_marque[LONGUEUR_CODE] = {false};

    for (int i = 0; i < LONGUEUR_CODE; i++) {
        if (code_secret[i] == essai[i]) {
            (*bien_places)++;
            secret_marque[i] = true;
            essai_marque[i] = true;
        }
    }

    for (int i = 0; i < LONGUEUR_CODE; i++) {
        if (!essai_marque[i]) {
            for (int j = 0; j < LONGUEUR_CODE; j++) {
                if (!secret_marque[j] && essai[i] == code_secret[j]) {
                    (*mal_places)++;
                    secret_marque[j] = true;
                    break;
                }
            }
        }
    }
}

int permutations_bulle(int T[5]) {
    int A[5];
    for(int i = 0; i < 5; i++) A[i] = T[i];

    int count = 0, tmp;

    for(int i = 0; i < 4; i++) {
        for(int j = 0; j < 4 - i; j++) {
            if(A[j] > A[j+1]) {
                tmp = A[j];
                A[j] = A[j+1];
                A[j+1] = tmp;
                count++;
            }
        }
    }
    return count;
}

int permutations_selection(int T[5]) {
    int A[5];
    for(int i = 0; i < 5; i++) A[i] = T[i];

    int count = 0, tmp;

    for(int i = 0; i < 4; i++) {
        int min = i;
        for(int j = i + 1; j < 5; j++) {
            if(A[j] < A[min])
                min = j;
        }
        if(min != i) {
            tmp = A[i];
            A[i] = A[min];
            A[min] = tmp;
            count++;
        }
    }
    return count;
}

int permutations_insertion(int T[5]) {
    int A[5];
    for(int i = 0; i < 5; i++) A[i] = T[i];

    int count = 0, tmp;

    for(int i = 1; i < 5; i++) {
        int j = i;
        while(j > 0 && A[j] < A[j - 1]) {
            tmp = A[j];
            A[j] = A[j - 1];
            A[j - 1] = tmp;
            j--;
            count++;
        }
    }
    return count;
}

char *trie_optimal(int T[5]) {
    int pBulle      = permutations_bulle(T);
    int pSelection = permutations_selection(T);
    int pInsertion = permutations_insertion(T);

    int min = pBulle;
    static char optimal_result[20];
    strcpy(optimal_result, "bulles");

    if(pSelection < min) {
        min = pSelection;
        strcpy(optimal_result, "selection");
    }

    if(pInsertion < min) {
        min = pInsertion;
        strcpy(optimal_result, "insertion");
    }

    return optimal_result;
}

char* chercher_plus_court_chemin_bfs(char m[4][4]) {
    
    int depart_x = -1, depart_y = -1;
    int arrivee_x = -1, arrivee_y = -1;
    
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if (m[i][j] == 'D') {
                depart_x = i;
                depart_y = j;
            } else if (m[i][j] == 'A') {
                arrivee_x = i;
                arrivee_y = j;
            }
        }
    }
    
    if (depart_x == -1 || arrivee_x == -1) {
        return strdup("ERREUR: D ou A non trouvé.");
    }
    
    int visite[4][4] = {0}; 
    
    Etat queue[TAILLE_MAX_QUEUE];
    int tete = 0; 
    int queue_taille = 0; 

    Etat depart_etat = {depart_x, depart_y, ""};
    queue[queue_taille++] = depart_etat;
    visite[depart_x][depart_y] = 1;

    while (tete < queue_taille) {
        Etat actuel = queue[tete++]; 
        int x = actuel.x;
        int y = actuel.y;

        if (x == arrivee_x && y == arrivee_y) {
            return strdup(actuel.chemin);
        }

        for (int i = 0; i < 4; i++) {
            int nx = x + dx[i];
            int ny = y + dy[i];
            char mouvement = directions_char[i];
            
            if (nx >= 0 && nx < 4 && ny >= 0 && ny < 4 &&
                visite[nx][ny] == 0 && (m[nx][ny] == '.' || m[nx][ny] == 'A')) 
            {
                visite[nx][ny] = 1;
                
                Etat nouvel_etat;
                nouvel_etat.x = nx;
                nouvel_etat.y = ny;
                
                strcpy(nouvel_etat.chemin, actuel.chemin);
                int len = strlen(nouvel_etat.chemin);
                if (len + 1 < TAILLE_MAX_CHEMIN) {
                    nouvel_etat.chemin[len] = mouvement;
                    nouvel_etat.chemin[len + 1] = '\0';
                }
                
                if (queue_taille < TAILLE_MAX_QUEUE) {
                    queue[queue_taille++] = nouvel_etat;
                }
            }
        }
    }

    return strdup("PAS DE CHEMIN");
}

char* obtenir_plus_court_chemin(char m[4][4]){
    char *plus_court_chemin = chercher_plus_court_chemin_bfs(m);
    return plus_court_chemin;
}

int main(){
    Joueur t[3] = {0};
    char nom_joueur[100];
    char trie[20];
    char combinaison[100];
    int a, b, c, d, e, f, cible, resultat , i,k;
    
    printf("\n=== DÉBUT DES JEUX : 3 JOUEURS ===\n");
    for (int i = 0; i < 3; i++) {
        t[i].score_jeu_1 = 0;
        t[i].score_jeu_2 = 0;
        t[i].score_jeu_3 = 0;
        t[i].score_jeu_4 = 0;
        t[i].score_total = 0;

        printf("\n--- JOUEUR NUMÉRO %d ---\n", i + 1);
        printf("Donnez votre nom (max 5 caractères) : ");
        if (fgets(nom_joueur, sizeof(nom_joueur), stdin) == NULL) {
            printf("Erreur de lecture de nom.\n");
            i--; 
            continue;
        }
        nom_joueur[strcspn(nom_joueur, "\n")] = 0;
        strncpy(t[i].nom, nom_joueur, 5);
        t[i].nom[5] = '\0'; 
    }

    printf("\n--- ON COMMENCE!!!!---\n");
    printf("\n--- DÉFI 1 : LE COMPTE EST BON SIMPLE ---\n");
    for (int i = 0; i < 3; i++) {
        printf("\n---JOUEUR NUMERO %d : %s---\n",i+1, t[i].nom);
        printf("Proposez 6 nombres et une cible (ex: 1 2 3 4 5 6 100) : \n");
        if (scanf("%d %d %d %d %d %d %d", &a, &b, &c, &d, &e, &f, &cible) != 7) {
            printf("Erreur de lecture des nombres. Saut du défi pour ce joueur.\n");
            int ch; while ((ch = getchar()) != '\n' && ch != EOF);
            continue; 
        }
        
        printf("Nombres disponibles : %d, %d, %d, %d, %d, %d\n", a, b, c, d, e, f);
        printf("Cible à atteindre : %d\n", cible);

        int ch; while ((ch = getchar()) != '\n' && ch != EOF);

        printf("Donnez une combinaison (utilisez uniquement les chiffres precedents  et +/-, ex: 10+20-5) : ");
        if (scanf("%s",combinaison) != 1) {
            printf("Erreur de lecture de combinaison. Saut du défi pour ce joueur.\n");
            while ((ch = getchar()) != '\n' && ch != EOF);
            continue; 
        }
        
        resultat = evaluer_priorite(combinaison);
        if (resultat == cible) {
            printf("Bravo!!! La combinaison vaut %d.\n", resultat);
            t[i].score_jeu_1 = 10;
        } else {
            printf("Faux. La combinaison vaut %d ( alors que le Cible vaut  : %d).\n", resultat, cible);
            t[i].score_jeu_1 = 0;
        }
    }
    printf("\n--- DÉFI 2 : MASTERMIND ALGORITHMIQUE ---\n");
    for (i=0;i<3;i++){
        printf("\n---JOUEUR NUMERO %d : %s---\n",i+1, t[i].nom);

        int code_secret[4];
        int essai[4];
        int tentatives = 0;
        int bien_places = 0;
        int mal_places = 0;

        srand(time(NULL) + i * 1000 + i); 
        generer_code_secret(code_secret);

        printf("Objectif : Deviner le code secret de %d chiffres (1 à %d). Vous avez %d tentatives.\n", LONGUEUR_CODE, CHIFFRES_MAX, MAX_TENTATIVES);

        while (tentatives < MAX_TENTATIVES && bien_places != LONGUEUR_CODE) {
            tentatives++;
            printf("\n--- Tentative n°%d / %d ---\n", tentatives, MAX_TENTATIVES);

            lire_essai(essai);

            bien_places = 0;
            mal_places = 0;
            analyser_essai(code_secret, essai, &bien_places, &mal_places);


            printf("\nRESULTAT DE L'ESSAI :\n");
            printf("  - Bon chiffres Bien placés : %d\n", bien_places);
            printf("  - Bon chiffres Mal placés : %d\n", mal_places);
        }

        if (bien_places == LONGUEUR_CODE) {
            printf("FÉLICITATIONS ! Vous avez trouvé le code en %d tentatives.\n", tentatives);
            t[i].score_jeu_2 = 30;
        }
        else {
            printf("Dommage ! Vous avez épuisé vos tentatives.\n");
            printf("Le code secret était : ");
            for (int k = 0; k < LONGUEUR_CODE; k++) printf("%d", code_secret[k]);
            printf("\n");
            t[i].score_jeu_2 = 0;
        }
    }

    printf("\n--- DÉFI 3 : COURSE DE ROBOTS ---\n");
    for (i=0;i<3;i++){
        int l,c;
        char ch[TAILLE_MAX_CHEMIN];
        char m[4][4];
        char elt[2];

        printf("\n---JOUEUR NUMERO %d : %s---\n",i+1, t[i].nom);
        printf("DONER UNE GRILLE 4x4 AVEC MURS(#) ,DEPART(D) ET ARRIVEE(A) :\n");
    
        
        for (l=0; l<4; l++){
            for (c=0; c<4; c++){
                printf("donner l'element (%d,%d) (soit #, ., A, D) : ", l, c);
                if (scanf(" %1s", elt) != 1) { 
                    printf("Erreur de lecture de l'élément. Utilisation de '.' par défaut.\n");
                    elt[0] = '.';
                }
                int ch; while ((ch = getchar()) != '\n' && ch != EOF);
                m[l][c] = elt[0];
            }
        }

        printf("\n====Grille entrée :====\n");
        for (l=0; l<4; l++){
            for (c=0; c<4; c++){
                printf("%c ", m[l][c]);
            }
            printf("\n");
        }

        char *plus_court_chemin= obtenir_plus_court_chemin(m);

        printf("\nPROPOSER LE PLUS COURT CHEMIN (EX:SSNNNEEE) AVEC S=SUD , N=NORD , E=EST , O=OUEST : ");
        if (scanf("%s",ch) != 1) {
            printf("Erreur de lecture du chemin proposé.\n");
            strcpy(ch, "INVALIDE");
        }


        if (strcmp(ch, plus_court_chemin) == 0){
            t[i].score_jeu_3=50;
            printf("BRAAAVOOOO !! C'est le chemin le plus court : %s\n", plus_court_chemin);
        }
        else {
             printf("FAUX. Le chemin le plus court est : %s\n", plus_court_chemin);
             t[i].score_jeu_3=0;
        }

        free(plus_court_chemin);
    }
    
    printf("\n--- DÉFI 4 : TRI ULTIMATE---\n");
    int tableau[5];
    srand(time(NULL) + 10);
    for(k=0;k<5;k++){
        tableau[k] = rand() % 10;
    }
    printf("Tableau généré : [");
    for (int k=0; k<5; k++){
        printf(" %d ",tableau[k]);
    }
    printf("]\n");

    char *reponse_optimale = trie_optimal(tableau);

    for(i=0;i<3;i++){
        printf("\n%s, QUEL EST LE TRI OPTIMAL PARMIS (bulles, selection, insertion) ? ", t[i].nom);
        scanf("%s",trie);

        if (strcmp(trie, reponse_optimale) == 0){
            t[i].score_jeu_4=20;
        }
        else {
            t[i].score_jeu_4=0;
        }
    }
    
    for (int i = 0; i < 3; i++) {
        t[i].score_total = t[i].score_jeu_1 + t[i].score_jeu_2 + t[i].score_jeu_3 + t[i].score_jeu_4;
    }
    

    printf("\n--- TABLEAU DES SCORES FINALS ---\n");
    printf("\n");
    for (int i = 0;i < 3; i++) {
        printf("|NOM:%s|J1=%d|J2=%d|J3=%d|J4=%d|SF=%d |\n",
               t[i].nom, t[i].score_jeu_1, t[i].score_jeu_2,t[i].score_jeu_3,t[i].score_jeu_4);
    }
    qsort(t, 3, sizeof(Joueur), comparer_joueurs);
    printf("\n--- CLASSEMENT FINAL  ---\n");

    for (int i = 0; i < 3; i++) {
        printf("| N°%d | Nom: %-5s | Score Final: %-3d |\n", 
               i + 1, t[i].nom, t[i].score_total);
    }
    printf("---------------------------------------------------\n");
    printf("=====FIN DE JEUX !!!!====");
    return 0;
}