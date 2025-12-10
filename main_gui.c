#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdbool.h>

#define LONGUEUR_CODE 4
#define CHIFFRES_MAX 6
#define MAX_TENTATIVES 3
#define TAILLE_MAX_QUEUE (4 * 4)
#define TAILLE_MAX_CHEMIN (4 * 4)

// Window dimensions
#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 750

// Colors
#define COLOR_PRIMARY RGB(41, 128, 185)
#define COLOR_SUCCESS RGB(39, 174, 96)
#define COLOR_DANGER RGB(231, 76, 60)
#define COLOR_WARNING RGB(243, 156, 18)
#define COLOR_INFO RGB(52, 152, 219)
#define COLOR_DARK RGB(44, 62, 80)
#define COLOR_LIGHT RGB(236, 240, 241)
#define COLOR_GOLD RGB(255, 215, 0)
#define COLOR_SILVER RGB(192, 192, 192)
#define COLOR_BRONZE RGB(205, 127, 50)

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

// Game state management
typedef enum {
    STATE_WELCOME,
    STATE_PLAYER_NAMES,
    STATE_GAME1_INTRO,
    STATE_GAME1_PLAY,
    STATE_GAME2_INTRO,
    STATE_GAME2_PLAY,
    STATE_GAME3_INTRO,
    STATE_GAME3_PLAY,
    STATE_GAME4_INTRO,
    STATE_GAME4_PLAY,
    STATE_RESULTS,
    STATE_FINAL_RANKING
} GameState;

// Global variables
HWND hwndMain;
Joueur t[3] = {0};
GameState currentState = STATE_WELCOME;
int currentPlayer = 0;
char inputBuffer[256] = {0};
int inputCursorPos = 0;

// Game 1 variables
int game1_a, game1_b, game1_c, game1_d, game1_e, game1_f, game1_cible;
int game1_step = 0; // 0=enter numbers, 1=enter expression

// Game 2 variables
int code_secret[4];
int essai[4];
int tentatives = 0;
int bien_places = 0;
int mal_places = 0;

// Game 3 variables
char m[4][4];
int grid_input_row = 0;
int grid_input_col = 0;
int game3_step = 0; // 0=input grid, 1=input path

// Game 4 variables
int tableau[5];
char game1_message[256] = {0};
char game2_message[256] = {0};
char game3_message[256] = {0};
char game4_message[256] = {0};

int dx[] = {-1, 1, 0, 0};
int dy[] = {0, 0, -1, 1};
char directions_char[] = {'N', 'S', 'O', 'E'};

// Forward declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void DrawText_Custom(HDC hdc, const char* text, int x, int y, COLORREF color, int size);
void DrawTextBold(HDC hdc, const char* text, int x, int y, COLORREF color, int size);
void DrawBox(HDC hdc, int x, int y, int width, int height, COLORREF borderColor, COLORREF fillColor);
void DrawButton(HDC hdc, const char* text, int x, int y, int width, int height, COLORREF color);
void ProcessInput();
void ResetInputBuffer();
void SaveScoreboard();

// Original game functions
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
        return strdup("ERREUR: D ou A non trouve.");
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

void ResetInputBuffer() {
    memset(inputBuffer, 0, sizeof(inputBuffer));
    inputCursorPos = 0;
}

void SaveScoreboard() {
    FILE *file = fopen("scoreboard.txt", "w");
    if (file == NULL) {
        return;
    }
    
    fprintf(file, "========================================\n");
    fprintf(file, "    JEU D'ARENE - TABLEAU DES SCORES    \n");
    fprintf(file, "========================================\n\n");
    
    // Sort players for ranking
    Joueur sortedPlayers[3];
    memcpy(sortedPlayers, t, sizeof(t));
    qsort(sortedPlayers, 3, sizeof(Joueur), comparer_joueurs);
    
    fprintf(file, "CLASSEMENT FINAL:\n");
    fprintf(file, "----------------------------------------\n");
    for (int i = 0; i < 3; i++) {
        fprintf(file, "%d. %-5s - %3d points\n", 
                i + 1, sortedPlayers[i].nom, sortedPlayers[i].score_total);
    }
    
    fprintf(file, "\n\nDETAIL DES SCORES PAR JEU:\n");
    fprintf(file, "----------------------------------------\n");
    fprintf(file, "NOM   | JEU1 | JEU2 | JEU3 | JEU4 | TOTAL\n");
    fprintf(file, "------|------|------|------|------|------\n");
    
    for (int i = 0; i < 3; i++) {
        fprintf(file, "%-5s |  %2d  |  %2d  |  %2d  |  %2d  |  %3d\n",
                sortedPlayers[i].nom,
                sortedPlayers[i].score_jeu_1,
                sortedPlayers[i].score_jeu_2,
                sortedPlayers[i].score_jeu_3,
                sortedPlayers[i].score_jeu_4,
                sortedPlayers[i].score_total);
    }
    
    fprintf(file, "\n\nSTATISTIQUES:\n");
    fprintf(file, "----------------------------------------\n");
    
    int maxScore = sortedPlayers[0].score_total;
    int minScore = sortedPlayers[2].score_total;
    float avgScore = (sortedPlayers[0].score_total + sortedPlayers[1].score_total + sortedPlayers[2].score_total) / 3.0;
    
    fprintf(file, "Score Maximum  : %d / 110\n", maxScore);
    fprintf(file, "Score Minimum  : %d / 110\n", minScore);
    fprintf(file, "Score Moyen    : %.1f / 110\n", avgScore);
    
    fprintf(file, "\n========================================\n");
    fprintf(file, "GAGNANT: %s avec %d points!\n", sortedPlayers[0].nom, sortedPlayers[0].score_total);
    fprintf(file, "========================================\n");
    
    fclose(file);
}

void DrawText_Custom(HDC hdc, const char* text, int x, int y, COLORREF color, int size) {
    HFONT hFont = CreateFont(size, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    TextOut(hdc, x, y, text, strlen(text));
    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
}

void DrawTextBold(HDC hdc, const char* text, int x, int y, COLORREF color, int size) {
    HFONT hFont = CreateFont(size, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    TextOut(hdc, x, y, text, strlen(text));
    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
}

void DrawBox(HDC hdc, int x, int y, int width, int height, COLORREF borderColor, COLORREF fillColor) {
    HPEN hPen = CreatePen(PS_SOLID, 2, borderColor);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
    HBRUSH hBrush = CreateSolidBrush(fillColor);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
    
    RoundRect(hdc, x, y, x + width, y + height, 10, 10);
    
    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hBrush);
    DeleteObject(hPen);
}

void DrawButton(HDC hdc, const char* text, int x, int y, int width, int height, COLORREF color) {
    DrawBox(hdc, x, y, width, height, color, color);
    
    SIZE textSize;
    HFONT hFont = CreateFont(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
    GetTextExtentPoint32(hdc, text, strlen(text), &textSize);
    
    int textX = x + (width - textSize.cx) / 2;
    int textY = y + (height - textSize.cy) / 2;
    
    SetTextColor(hdc, RGB(255, 255, 255));
    SetBkMode(hdc, TRANSPARENT);
    TextOut(hdc, textX, textY, text, strlen(text));
    
    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
}

void ProcessInput() {
    char buffer[256];
    strcpy(buffer, inputBuffer);
    
    switch(currentState) {
        case STATE_WELCOME:
        case STATE_GAME1_INTRO:
        case STATE_GAME2_INTRO:
        case STATE_GAME3_INTRO:
        case STATE_GAME4_INTRO:
        case STATE_RESULTS:
        case STATE_FINAL_RANKING:
            // These states are handled by Enter key in WM_CHAR
            break;
            
        case STATE_PLAYER_NAMES:
            if (strlen(buffer) > 0) {
                size_t len = strlen(buffer);
                if (len > 5) len = 5;
                memcpy(t[currentPlayer].nom, buffer, len);
                t[currentPlayer].nom[len] = '\0';
                currentPlayer++;
                
                if (currentPlayer >= 3) {
                    currentState = STATE_GAME1_INTRO;
                    currentPlayer = 0;
                }
            }
            ResetInputBuffer();
            InvalidateRect(hwndMain, NULL, TRUE);
            break;
            
        case STATE_GAME1_PLAY:
            if (game1_step == 0) {
                // Parse 7 numbers: 6 operands + 1 target
                int parsed = sscanf(buffer, "%d %d %d %d %d %d %d", 
                                   &game1_a, &game1_b, &game1_c, &game1_d, &game1_e, &game1_f, &game1_cible);
                if (parsed == 7) {
                    game1_step = 1;
                    strcpy(game1_message, "Nombres acceptes! Entrez votre combinaison.");
                } else {
                    strcpy(game1_message, "ERREUR: Entrez exactement 7 nombres!");
                }
            } else if (game1_step == 1) {
                // Validate expression contains only allowed characters
                bool valid_expr = true;
                for (int i = 0; buffer[i]; i++) {
                    if (!isdigit(buffer[i]) && buffer[i] != '+' && buffer[i] != '-' && 
                        buffer[i] != '*' && buffer[i] != '/' && buffer[i] != ' ') {
                        valid_expr = false;
                        break;
                    }
                }
                
                if (!valid_expr) {
                    strcpy(game1_message, "ERREUR: Utilisez seulement +, -, *, / et chiffres!");
                } else {
                    // Evaluate expression
                    int resultat = evaluer_priorite(buffer);
                    
                    if (resultat == game1_cible) {
                        t[currentPlayer].score_jeu_1 = 10;
                        sprintf(game1_message, "BRAVO! %s obtient 10 points!", t[currentPlayer].nom);
                    } else {
                        t[currentPlayer].score_jeu_1 = 0;
                        sprintf(game1_message, "FAUX! Resultat: %d (attendu: %d). 0 point.", 
                                resultat, game1_cible);
                    }
                    
                    currentPlayer++;
                    game1_step = 0;
                    
                    if (currentPlayer >= 3) {
                        currentState = STATE_GAME2_INTRO;
                        currentPlayer = 0;
                    }
                }
            }
            ResetInputBuffer();
            InvalidateRect(hwndMain, NULL, TRUE);
            break;
            
        case STATE_GAME2_PLAY:
            if (strlen(buffer) != LONGUEUR_CODE) {
                sprintf(game2_message, "ERREUR: Entrez exactement %d chiffres!", LONGUEUR_CODE);
            } else {
                bool valid = true;
                for (int i = 0; i < LONGUEUR_CODE; i++) {
                    if (!isdigit(buffer[i])) {
                        valid = false;
                        strcpy(game2_message, "ERREUR: Utilisez seulement des chiffres!");
                        break;
                    }
                    essai[i] = buffer[i] - '0';
                    if (essai[i] < 1 || essai[i] > CHIFFRES_MAX) {
                        valid = false;
                        sprintf(game2_message, "ERREUR: Chiffres entre 1 et %d uniquement!", CHIFFRES_MAX);
                        break;
                    }
                }
                
                if (valid) {
                    tentatives++;
                    analyser_essai(code_secret, essai, &bien_places, &mal_places);
                    
                    if (bien_places == LONGUEUR_CODE) {
                        t[currentPlayer].score_jeu_2 = 30;
                        sprintf(game2_message, "BRAVO! Code trouve en %d tentative(s)! 30 points!", tentatives);
                        
                        currentPlayer++;
                        tentatives = 0;
                        
                        if (currentPlayer >= 3) {
                            currentState = STATE_GAME3_INTRO;
                            currentPlayer = 0;
                        } else {
                            srand(GetTickCount() + currentPlayer * 1000);
                            generer_code_secret(code_secret);
                        }
                    } else if (tentatives >= MAX_TENTATIVES) {
                        t[currentPlayer].score_jeu_2 = 0;
                        sprintf(game2_message, "DOMMAGE! Le code etait: %d%d%d%d. 0 point.", 
                                code_secret[0], code_secret[1], code_secret[2], code_secret[3]);
                        
                        currentPlayer++;
                        tentatives = 0;
                        
                        if (currentPlayer >= 3) {
                            currentState = STATE_GAME3_INTRO;
                            currentPlayer = 0;
                        } else {
                            srand(GetTickCount() + currentPlayer * 1000);
                            generer_code_secret(code_secret);
                        }
                    } else {
                        sprintf(game2_message, "Bien places: %d, Mal places: %d. Continuez!", 
                                bien_places, mal_places);
                    }
                }
            }
            ResetInputBuffer();
            InvalidateRect(hwndMain, NULL, TRUE);
            break;
            
        case STATE_GAME3_PLAY:
            if (game3_step == 0) {
                // Input grid element
                if (strlen(buffer) != 1) {
                    strcpy(game3_message, "ERREUR: Entrez UN SEUL caractere!");
                } else {
                    char ch = toupper(buffer[0]);
                    if (ch != '#' && ch != '.' && ch != 'A' && ch != 'D') {
                        strcpy(game3_message, "ERREUR: Utilisez #, ., A ou D uniquement!");
                    } else {
                        m[grid_input_row][grid_input_col] = ch;
                        grid_input_col++;
                        
                        if (grid_input_col >= 4) {
                            grid_input_col = 0;
                            grid_input_row++;
                        }
                        
                        if (grid_input_row >= 4) {
                            game3_step = 1;
                            strcpy(game3_message, "Grille complete! Entrez le chemin.");
                        } else {
                            sprintf(game3_message, "Element accepte. Position suivante: (%d,%d)", 
                                    grid_input_row, grid_input_col);
                        }
                    }
                }
            } else if (game3_step == 1) {
                // Validate path contains only valid directions
                bool valid_path = true;
                for (int i = 0; buffer[i]; i++) {
                    char ch = toupper(buffer[i]);
                    if (ch != 'N' && ch != 'S' && ch != 'E' && ch != 'O') {
                        valid_path = false;
                        break;
                    }
                    buffer[i] = ch;
                }
                
                if (!valid_path) {
                    strcpy(game3_message, "ERREUR: Utilisez N, S, E, O uniquement!");
                } else {
                    // Check path
                    char *plus_court_chemin = obtenir_plus_court_chemin(m);
                    
                    if (strcmp(buffer, plus_court_chemin) == 0) {
                        t[currentPlayer].score_jeu_3 = 50;
                        sprintf(game3_message, "PARFAIT! Chemin optimal! %s gagne 50 points!", 
                                t[currentPlayer].nom);
                    } else {
                        t[currentPlayer].score_jeu_3 = 0;
                        sprintf(game3_message, "FAUX! Le chemin optimal etait: %s. 0 point.", 
                                plus_court_chemin);
                    }
                    
                    free(plus_court_chemin);
                    
                    currentPlayer++;
                    game3_step = 0;
                    grid_input_row = 0;
                    grid_input_col = 0;
                    
                    if (currentPlayer >= 3) {
                        currentState = STATE_GAME4_INTRO;
                        currentPlayer = 0;
                    }
                }
            }
            ResetInputBuffer();
            InvalidateRect(hwndMain, NULL, TRUE);
            break;
            
        case STATE_GAME4_PLAY:
            {
                // Validate input
                if (strcmp(buffer, "bulles") != 0 && strcmp(buffer, "selection") != 0 && 
                    strcmp(buffer, "insertion") != 0) {
                    strcpy(game4_message, "ERREUR: Choisissez bulles, selection ou insertion!");
                } else {
                    char *reponse_optimale = trie_optimal(tableau);
                    
                    if (strcmp(buffer, reponse_optimale) == 0) {
                        t[currentPlayer].score_jeu_4 = 20;
                        sprintf(game4_message, "EXCELLENT! %s trouve le tri optimal! 20 points!", 
                                t[currentPlayer].nom);
                    } else {
                        t[currentPlayer].score_jeu_4 = 0;
                        sprintf(game4_message, "FAUX! Le tri optimal etait: %s. 0 point.", 
                                reponse_optimale);
                    }
                    
                    currentPlayer++;
                    
                    if (currentPlayer >= 3) {
                        // Calculate total scores
                        for (int i = 0; i < 3; i++) {
                            t[i].score_total = t[i].score_jeu_1 + t[i].score_jeu_2 + 
                                             t[i].score_jeu_3 + t[i].score_jeu_4;
                        }
                        currentState = STATE_RESULTS;
                        currentPlayer = 0;
                    }
                }
            }
            ResetInputBuffer();
            InvalidateRect(hwndMain, NULL, TRUE);
            break;
    }
}

void DrawWelcomeScreen(HDC hdc) {
    // Draw header box
    DrawBox(hdc, 150, 50, 700, 120, COLOR_PRIMARY, COLOR_PRIMARY);
    DrawTextBold(hdc, "JEU D'ARENE", 360, 80, RGB(255, 255, 255), 36);
    DrawText_Custom(hdc, "Defis Algorithmiques - 3 Joueurs", 300, 130, RGB(255, 255, 255), 20);
    
    // Game list box
    DrawBox(hdc, 100, 200, 800, 280, COLOR_LIGHT, RGB(255, 255, 255));
    
    DrawTextBold(hdc, "4 DEFIS VOUS ATTENDENT:", 320, 220, COLOR_DARK, 22);
    
    DrawBox(hdc, 150, 260, 700, 50, COLOR_SUCCESS, RGB(230, 245, 235));
    DrawText_Custom(hdc, "1. Le Compte Est Bon Simple", 180, 275, COLOR_DARK, 18);
    DrawTextBold(hdc, "10 PTS", 750, 275, COLOR_SUCCESS, 18);
    
    DrawBox(hdc, 150, 320, 700, 50, COLOR_INFO, RGB(230, 240, 250));
    DrawText_Custom(hdc, "2. Mastermind Algorithmique", 180, 335, COLOR_DARK, 18);
    DrawTextBold(hdc, "30 PTS", 750, 335, COLOR_INFO, 18);
    
    DrawBox(hdc, 150, 380, 700, 50, COLOR_WARNING, RGB(255, 245, 230));
    DrawText_Custom(hdc, "3. Course de Robots", 180, 395, COLOR_DARK, 18);
    DrawTextBold(hdc, "50 PTS", 750, 395, COLOR_WARNING, 18);
    
    DrawBox(hdc, 150, 440, 700, 50, COLOR_DANGER, RGB(255, 235, 235));
    DrawText_Custom(hdc, "4. Tri Ultimate", 180, 455, COLOR_DARK, 18);
    DrawTextBold(hdc, "20 PTS", 750, 455, COLOR_DANGER, 18);
    
    // Total score
    DrawBox(hdc, 300, 520, 400, 50, COLOR_GOLD, RGB(255, 250, 220));
    DrawTextBold(hdc, "SCORE MAXIMUM: 110 POINTS", 340, 535, COLOR_DARK, 20);
    
    // Start button
    DrawButton(hdc, "APPUYEZ SUR ENTREE POUR COMMENCER", 250, 600, 500, 50, COLOR_SUCCESS);
}

void DrawPlayerNamesScreen(HDC hdc) {
    char buffer[256];
    
    // Header
    DrawBox(hdc, 150, 40, 700, 80, COLOR_PRIMARY, COLOR_PRIMARY);
    DrawTextBold(hdc, "ENREGISTREMENT DES JOUEURS", 280, 65, RGB(255, 255, 255), 28);
    
    // Current player indicator
    DrawBox(hdc, 300, 150, 400, 80, COLOR_INFO, RGB(230, 240, 250));
    sprintf(buffer, "JOUEUR %d / 3", currentPlayer + 1);
    DrawTextBold(hdc, buffer, 410, 175, COLOR_DARK, 28);
    
    DrawText_Custom(hdc, "Entrez votre nom (max 5 caracteres)", 310, 260, COLOR_DARK, 20);
    
    // Input box with shadow
    DrawBox(hdc, 252, 302, 496, 54, RGB(200, 200, 200), RGB(240, 240, 240));
    DrawBox(hdc, 250, 300, 500, 50, COLOR_PRIMARY, RGB(255, 255, 200));
    DrawTextBold(hdc, inputBuffer, 270, 315, COLOR_DARK, 22);
    
    // Show already registered players
    if (currentPlayer > 0) {
        DrawBox(hdc, 200, 420, 600, 50 + currentPlayer * 40, COLOR_LIGHT, RGB(255, 255, 255));
        DrawTextBold(hdc, "Joueurs enregistres:", 350, 435, COLOR_SUCCESS, 20);
        
        int yPos = 475;
        for (int i = 0; i < currentPlayer; i++) {
            sprintf(buffer, "%d. %s", i + 1, t[i].nom);
            DrawText_Custom(hdc, buffer, 380, yPos, COLOR_DARK, 18);
            yPos += 35;
        }
    }
}

void DrawGame1Intro(HDC hdc) {
    // Header
    DrawBox(hdc, 100, 40, 800, 80, COLOR_SUCCESS, COLOR_SUCCESS);
    DrawTextBold(hdc, "DEFI 1: LE COMPTE EST BON SIMPLE", 220, 65, RGB(255, 255, 255), 28);
    
    // Rules box
    DrawBox(hdc, 50, 150, 900, 280, COLOR_LIGHT, RGB(255, 255, 255));
    DrawTextBold(hdc, "REGLES DU JEU:", 400, 170, COLOR_DARK, 24);
    
    DrawText_Custom(hdc, "1. Proposez 6 nombres et un nombre cible", 100, 220, COLOR_DARK, 19);
    DrawText_Custom(hdc, "2. Trouvez une combinaison avec +, -, *, /", 100, 255, COLOR_DARK, 19);
    DrawText_Custom(hdc, "3. Utilisez uniquement les 6 nombres proposes", 100, 290, COLOR_DARK, 19);
    DrawText_Custom(hdc, "4. La priorite des operations est respectee (* et / avant + et -)", 100, 325, COLOR_DARK, 19);
    
    // Score box
    DrawBox(hdc, 300, 370, 400, 50, COLOR_SUCCESS, RGB(230, 245, 235));
    DrawTextBold(hdc, "RECOMPENSE: 10 POINTS", 370, 385, COLOR_SUCCESS, 20);
    
    // Example
    DrawBox(hdc, 200, 460, 600, 120, COLOR_INFO, RGB(230, 240, 250));
    DrawTextBold(hdc, "EXEMPLE:", 420, 475, COLOR_DARK, 20);
    DrawText_Custom(hdc, "Nombres: 1 2 3 4 5 6  |  Cible: 100", 250, 510, COLOR_DARK, 18);
    DrawText_Custom(hdc, "Solution possible: 5*4*3+10*2 = 100", 260, 540, COLOR_SUCCESS, 18);
    
    DrawButton(hdc, "APPUYEZ SUR ENTREE POUR COMMENCER", 250, 620, 500, 50, COLOR_SUCCESS);
}

void DrawGame1Play(HDC hdc) {
    char buffer[256];
    
    // Player name header
    DrawBox(hdc, 250, 20, 500, 60, COLOR_PRIMARY, COLOR_PRIMARY);
    sprintf(buffer, "JOUEUR: %s", t[currentPlayer].nom);
    DrawTextBold(hdc, buffer, 380, 40, RGB(255, 255, 255), 26);
    
    if (game1_step == 0) {
        DrawBox(hdc, 100, 110, 800, 100, COLOR_INFO, RGB(230, 240, 250));
        DrawTextBold(hdc, "Etape 1: Entrez vos nombres", 330, 130, COLOR_DARK, 22);
        DrawText_Custom(hdc, "Format: a b c d e f cible", 350, 165, COLOR_DARK, 18);
        DrawText_Custom(hdc, "Exemple: 1 2 3 4 5 6 100", 350, 190, RGB(100, 100, 100), 16);
        
        DrawBox(hdc, 100, 240, 800, 50, COLOR_PRIMARY, RGB(255, 255, 200));
        DrawTextBold(hdc, inputBuffer, 120, 255, COLOR_DARK, 20);
        
        // Show message if any
        if (strlen(game1_message) > 0) {
            COLORREF msgColor = (strstr(game1_message, "ERREUR") != NULL) ? COLOR_DANGER : COLOR_SUCCESS;
            DrawBox(hdc, 150, 320, 700, 50, msgColor, RGB(255, 240, 240));
            DrawText_Custom(hdc, game1_message, 170, 335, COLOR_DARK, 18);
        }
    } else {
        DrawBox(hdc, 100, 110, 800, 120, COLOR_SUCCESS, RGB(230, 245, 235));
        sprintf(buffer, "Nombres: %d, %d, %d, %d, %d, %d", 
                game1_a, game1_b, game1_c, game1_d, game1_e, game1_f);
        DrawTextBold(hdc, buffer, 200, 135, COLOR_DARK, 20);
        
        sprintf(buffer, "CIBLE: %d", game1_cible);
        DrawTextBold(hdc, buffer, 400, 175, COLOR_DANGER, 26);
        
        DrawText_Custom(hdc, "Etape 2: Entrez votre combinaison", 300, 260, COLOR_DARK, 20);
        DrawText_Custom(hdc, "Exemple: 10+20-5*2", 370, 290, RGB(100, 100, 100), 16);
        
        DrawBox(hdc, 150, 330, 700, 50, COLOR_PRIMARY, RGB(255, 255, 200));
        DrawTextBold(hdc, inputBuffer, 170, 345, COLOR_DARK, 20);
        
        // Show message if any
        if (strlen(game1_message) > 0) {
            COLORREF msgColor = (strstr(game1_message, "ERREUR") != NULL || strstr(game1_message, "FAUX") != NULL) ? 
                               COLOR_DANGER : COLOR_SUCCESS;
            COLORREF bgColor = (strstr(game1_message, "ERREUR") != NULL || strstr(game1_message, "FAUX") != NULL) ? 
                              RGB(255, 240, 240) : RGB(240, 255, 240);
            DrawBox(hdc, 100, 410, 800, 60, msgColor, bgColor);
            DrawTextBold(hdc, game1_message, 120, 430, COLOR_DARK, 18);
        }
    }
    
    // Show scores of completed players
    if (currentPlayer > 0) {
        DrawBox(hdc, 150, 550, 700, 40 + currentPlayer * 35, COLOR_LIGHT, RGB(255, 255, 255));
        DrawTextBold(hdc, "Scores:", 420, 560, COLOR_DARK, 18);
        int yPos = 595;
        for (int i = 0; i < currentPlayer; i++) {
            sprintf(buffer, "%s: %d points", t[i].nom, t[i].score_jeu_1);
            DrawText_Custom(hdc, buffer, 380, yPos, 
                           (t[i].score_jeu_1 > 0) ? COLOR_SUCCESS : COLOR_DANGER, 18);
            yPos += 30;
        }
    }
}

void DrawGame2Intro(HDC hdc) {
    // Header
    DrawBox(hdc, 100, 40, 800, 80, COLOR_INFO, COLOR_INFO);
    DrawTextBold(hdc, "DEFI 2: MASTERMIND ALGORITHMIQUE", 200, 65, RGB(255, 255, 255), 28);
    
    // Rules box
    DrawBox(hdc, 50, 150, 900, 280, COLOR_LIGHT, RGB(255, 255, 255));
    DrawTextBold(hdc, "REGLES DU JEU:", 400, 170, COLOR_DARK, 24);
    
    DrawText_Custom(hdc, "1. Devinez un code secret de 4 chiffres (1 a 6)", 100, 220, COLOR_DARK, 19);
    DrawText_Custom(hdc, "2. Vous avez 3 tentatives pour trouver le code", 100, 255, COLOR_DARK, 19);
    DrawText_Custom(hdc, "3. Bien places: bon chiffre, bonne position", 100, 290, COLOR_DARK, 19);
    DrawText_Custom(hdc, "4. Mal places: bon chiffre, mauvaise position", 100, 325, COLOR_DARK, 19);
    
    // Score box
    DrawBox(hdc, 300, 370, 400, 50, COLOR_INFO, RGB(230, 240, 250));
    DrawTextBold(hdc, "RECOMPENSE: 30 POINTS", 370, 385, COLOR_INFO, 20);
    
    // Example
    DrawBox(hdc, 200, 460, 600, 120, COLOR_WARNING, RGB(255, 245, 230));
    DrawTextBold(hdc, "EXEMPLE:", 420, 475, COLOR_DARK, 20);
    DrawText_Custom(hdc, "Code secret: 1 2 3 4", 330, 510, COLOR_DARK, 18);
    DrawText_Custom(hdc, "Votre essai: 1 3 2 4 -> 2 bien places, 2 mal places", 220, 540, COLOR_INFO, 18);
    
    DrawButton(hdc, "APPUYEZ SUR ENTREE POUR COMMENCER", 250, 620, 500, 50, COLOR_INFO);
}

void DrawGame2Play(HDC hdc) {
    char buffer[256];
    
    // Player name header
    DrawBox(hdc, 250, 20, 500, 60, COLOR_PRIMARY, COLOR_PRIMARY);
    sprintf(buffer, "JOUEUR: %s", t[currentPlayer].nom);
    DrawTextBold(hdc, buffer, 380, 40, RGB(255, 255, 255), 26);
    
    // Attempt counter
    COLORREF attemptColor = (tentatives >= 2) ? COLOR_DANGER : COLOR_INFO;
    DrawBox(hdc, 350, 100, 300, 50, attemptColor, RGB(240, 240, 255));
    sprintf(buffer, "TENTATIVE %d / %d", tentatives + 1, MAX_TENTATIVES);
    DrawTextBold(hdc, buffer, 410, 115, COLOR_DARK, 22);
    
    DrawText_Custom(hdc, "Entrez 4 chiffres (1-6):", 350, 180, COLOR_DARK, 20);
    DrawText_Custom(hdc, "Exemple: 1234", 400, 210, RGB(100, 100, 100), 16);
    
    // Input box
    DrawBox(hdc, 300, 250, 400, 50, COLOR_PRIMARY, RGB(255, 255, 200));
    DrawTextBold(hdc, inputBuffer, 420, 265, COLOR_DARK, 24);
    
    // Show previous attempt results
    if (tentatives > 0) {
        COLORREF resultBg = (bien_places == 4) ? RGB(230, 255, 230) : RGB(255, 250, 230);
        DrawBox(hdc, 200, 330, 600, 100, COLOR_WARNING, resultBg);
        DrawTextBold(hdc, "RESULTAT DE LA DERNIERE TENTATIVE:", 250, 350, COLOR_DARK, 18);
        
        sprintf(buffer, "Bien places: %d", bien_places);
        DrawText_Custom(hdc, buffer, 280, 385, COLOR_SUCCESS, 20);
        
        sprintf(buffer, "Mal places: %d", mal_places);
        DrawText_Custom(hdc, buffer, 520, 385, COLOR_WARNING, 20);
    }
    
    // Show message if any
    if (strlen(game2_message) > 0) {
        COLORREF msgColor = (strstr(game2_message, "ERREUR") != NULL || strstr(game2_message, "DOMMAGE") != NULL) ? 
                           COLOR_DANGER : COLOR_SUCCESS;
        COLORREF bgColor = (strstr(game2_message, "ERREUR") != NULL || strstr(game2_message, "DOMMAGE") != NULL) ? 
                          RGB(255, 240, 240) : RGB(240, 255, 240);
        DrawBox(hdc, 100, 460, 800, 60, msgColor, bgColor);
        DrawTextBold(hdc, game2_message, 120, 480, COLOR_DARK, 17);
    }
    
    // Show completed players
    if (currentPlayer > 0) {
        DrawBox(hdc, 150, 570, 700, 40 + currentPlayer * 35, COLOR_LIGHT, RGB(255, 255, 255));
        DrawTextBold(hdc, "Scores:", 420, 580, COLOR_DARK, 18);
        int yPos = 615;
        for (int i = 0; i < currentPlayer; i++) {
            sprintf(buffer, "%s: %d points", t[i].nom, t[i].score_jeu_2);
            DrawText_Custom(hdc, buffer, 380, yPos, 
                           (t[i].score_jeu_2 > 0) ? COLOR_SUCCESS : COLOR_DANGER, 18);
            yPos += 30;
        }
    }
}

void DrawGame3Intro(HDC hdc) {
    // Header
    DrawBox(hdc, 100, 40, 800, 80, COLOR_WARNING, COLOR_WARNING);
    DrawTextBold(hdc, "DEFI 3: COURSE DE ROBOTS", 270, 65, RGB(255, 255, 255), 28);
    
    // Rules box
    DrawBox(hdc, 50, 150, 900, 280, COLOR_LIGHT, RGB(255, 255, 255));
    DrawTextBold(hdc, "REGLES DU JEU:", 400, 170, COLOR_DARK, 24);
    
    DrawText_Custom(hdc, "1. Construisez une grille 4x4 avec des obstacles", 100, 220, COLOR_DARK, 19);
    DrawText_Custom(hdc, "2. # = mur, . = case libre, D = depart, A = arrivee", 100, 255, COLOR_DARK, 19);
    DrawText_Custom(hdc, "3. Trouvez le plus court chemin du depart a l'arrivee", 100, 290, COLOR_DARK, 19);
    DrawText_Custom(hdc, "4. N=Nord, S=Sud, E=Est, O=Ouest", 100, 325, COLOR_DARK, 19);
    
    // Score box
    DrawBox(hdc, 300, 370, 400, 50, COLOR_WARNING, RGB(255, 245, 230));
    DrawTextBold(hdc, "RECOMPENSE: 50 POINTS", 370, 385, COLOR_WARNING, 20);
    
    // Example
    DrawBox(hdc, 250, 460, 500, 120, COLOR_INFO, RGB(230, 240, 250));
    DrawTextBold(hdc, "EXEMPLE:", 420, 475, COLOR_DARK, 20);
    DrawText_Custom(hdc, "D . . A  ->  Chemin: EEE (3 pas vers l'Est)", 270, 510, COLOR_DARK, 18);
    DrawText_Custom(hdc, ". . # .", 330, 540, RGB(100, 100, 100), 18);
    
    DrawButton(hdc, "APPUYEZ SUR ENTREE POUR COMMENCER", 250, 620, 500, 50, COLOR_WARNING);
}

void DrawGame3Play(HDC hdc) {
    char buffer[256];
    
    // Player name header
    DrawBox(hdc, 250, 20, 500, 60, COLOR_PRIMARY, COLOR_PRIMARY);
    sprintf(buffer, "JOUEUR: %s", t[currentPlayer].nom);
    DrawTextBold(hdc, buffer, 380, 40, RGB(255, 255, 255), 26);
    
    if (game3_step == 0) {
        sprintf(buffer, "Entrez l'element (%d,%d)", grid_input_row, grid_input_col);
        DrawTextBold(hdc, buffer, 360, 100, COLOR_DARK, 22);
        DrawText_Custom(hdc, "Utilisez: # (mur), . (libre), D (depart), A (arrivee)", 220, 135, COLOR_DARK, 17);
        
        // Input box
        DrawBox(hdc, 400, 170, 200, 50, COLOR_PRIMARY, RGB(255, 255, 200));
        DrawTextBold(hdc, inputBuffer, 470, 185, COLOR_DARK, 24);
        
        // Show message if any
        if (strlen(game3_message) > 0) {
            COLORREF msgColor = (strstr(game3_message, "ERREUR") != NULL) ? COLOR_DANGER : COLOR_SUCCESS;
            COLORREF bgColor = (strstr(game3_message, "ERREUR") != NULL) ? RGB(255, 240, 240) : RGB(240, 255, 240);
            DrawBox(hdc, 200, 240, 600, 50, msgColor, bgColor);
            DrawText_Custom(hdc, game3_message, 220, 255, COLOR_DARK, 16);
        }
        
        // Draw current grid state
        DrawTextBold(hdc, "GRILLE EN CONSTRUCTION:", 350, 320, COLOR_DARK, 20);
        
        int startX = 350;
        int startY = 360;
        int cellSize = 60;
        
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                COLORREF bgColor = RGB(240, 240, 240);
                COLORREF borderColor = RGB(150, 150, 150);
                
                if (i == grid_input_row && j == grid_input_col) {
                    bgColor = RGB(255, 255, 150);
                    borderColor = COLOR_WARNING;
                }
                
                DrawBox(hdc, startX + j * cellSize, startY + i * cellSize, cellSize, cellSize, borderColor, bgColor);
                
                if (i < grid_input_row || (i == grid_input_row && j < grid_input_col)) {
                    char cellText[2] = {m[i][j], '\0'};
                    COLORREF cellColor = COLOR_DARK;
                    if (m[i][j] == '#') cellColor = COLOR_DANGER;
                    else if (m[i][j] == 'D') cellColor = COLOR_SUCCESS;
                    else if (m[i][j] == 'A') cellColor = COLOR_INFO;
                    
                    DrawTextBold(hdc, cellText, startX + j * cellSize + 22, startY + i * cellSize + 18, cellColor, 24);
                }
            }
        }
    } else {
        DrawTextBold(hdc, "GRILLE COMPLETE!", 380, 90, COLOR_SUCCESS, 24);
        
        int startX = 350;
        int startY = 130;
        int cellSize = 60;
        
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                COLORREF bgColor = RGB(240, 240, 240);
                COLORREF borderColor = RGB(150, 150, 150);
                
                if (m[i][j] == '#') {
                    bgColor = RGB(60, 60, 60);
                    borderColor = COLOR_DANGER;
                } else if (m[i][j] == 'D') {
                    bgColor = RGB(200, 255, 200);
                    borderColor = COLOR_SUCCESS;
                } else if (m[i][j] == 'A') {
                    bgColor = RGB(255, 200, 200);
                    borderColor = COLOR_DANGER;
                }
                
                DrawBox(hdc, startX + j * cellSize, startY + i * cellSize, cellSize, cellSize, borderColor, bgColor);
                
                char cellText[2] = {m[i][j], '\0'};
                COLORREF textColor = (m[i][j] == '#') ? RGB(255, 255, 255) : COLOR_DARK;
                DrawTextBold(hdc, cellText, startX + j * cellSize + 22, startY + i * cellSize + 18, textColor, 24);
            }
        }
        
        DrawText_Custom(hdc, "Entrez le chemin (N/S/E/O):", 330, 400, COLOR_DARK, 20);
        DrawText_Custom(hdc, "Exemple: SSNNNEEE", 360, 430, RGB(100, 100, 100), 16);
        
        // Input box
        DrawBox(hdc, 250, 470, 500, 50, COLOR_PRIMARY, RGB(255, 255, 200));
        DrawTextBold(hdc, inputBuffer, 270, 485, COLOR_DARK, 20);
        
        // Show message if any
        if (strlen(game3_message) > 0) {
            COLORREF msgColor = (strstr(game3_message, "ERREUR") != NULL || strstr(game3_message, "FAUX") != NULL) ? 
                               COLOR_DANGER : COLOR_SUCCESS;
            COLORREF bgColor = (strstr(game3_message, "ERREUR") != NULL || strstr(game3_message, "FAUX") != NULL) ? 
                              RGB(255, 240, 240) : RGB(240, 255, 240);
            DrawBox(hdc, 100, 550, 800, 60, msgColor, bgColor);
            DrawTextBold(hdc, game3_message, 120, 570, COLOR_DARK, 17);
        }
    }
}

void DrawGame4Intro(HDC hdc) {
    // Header
    DrawBox(hdc, 100, 40, 800, 80, COLOR_DANGER, COLOR_DANGER);
    DrawTextBold(hdc, "DEFI 4: TRI ULTIMATE", 310, 65, RGB(255, 255, 255), 28);
    
    char buffer[256];
    sprintf(buffer, "TABLEAU: [%d, %d, %d, %d, %d]", 
            tableau[0], tableau[1], tableau[2], tableau[3], tableau[4]);
    DrawBox(hdc, 200, 150, 600, 70, COLOR_WARNING, RGB(255, 245, 230));
    DrawTextBold(hdc, buffer, 280, 175, COLOR_DARK, 24);
    
    // Rules box
    DrawBox(hdc, 50, 250, 900, 230, COLOR_LIGHT, RGB(255, 255, 255));
    DrawTextBold(hdc, "REGLES DU JEU:", 400, 270, COLOR_DARK, 24);
    
    DrawText_Custom(hdc, "1. Identifiez le tri optimal pour ce tableau", 100, 315, COLOR_DARK, 19);
    DrawText_Custom(hdc, "2. Choix possibles: bulles, selection, insertion", 100, 350, COLOR_DARK, 19);
    DrawText_Custom(hdc, "3. Le tri optimal = moins de permutations", 100, 385, COLOR_DARK, 19);
    
    // Score box
    DrawBox(hdc, 300, 420, 400, 50, COLOR_DANGER, RGB(255, 235, 235));
    DrawTextBold(hdc, "RECOMPENSE: 20 POINTS", 370, 435, COLOR_DANGER, 20);
    
    // Info
    DrawBox(hdc, 200, 510, 600, 100, COLOR_INFO, RGB(230, 240, 250));
    DrawTextBold(hdc, "RAPPEL:", 420, 525, COLOR_DARK, 20);
    DrawText_Custom(hdc, "- Tri a bulles: compare les elements adjacents", 220, 555, COLOR_DARK, 17);
    DrawText_Custom(hdc, "- Tri par selection: cherche le minimum", 220, 580, COLOR_DARK, 17);
    
    DrawButton(hdc, "APPUYEZ SUR ENTREE POUR COMMENCER", 250, 650, 500, 50, COLOR_DANGER);
}

void DrawGame4Play(HDC hdc) {
    char buffer[256];
    
    // Player name header
    DrawBox(hdc, 250, 20, 500, 60, COLOR_PRIMARY, COLOR_PRIMARY);
    sprintf(buffer, "JOUEUR: %s", t[currentPlayer].nom);
    DrawTextBold(hdc, buffer, 380, 40, RGB(255, 255, 255), 26);
    
    // Display array
    sprintf(buffer, "TABLEAU: [%d, %d, %d, %d, %d]", 
            tableau[0], tableau[1], tableau[2], tableau[3], tableau[4]);
    DrawBox(hdc, 250, 110, 500, 70, COLOR_WARNING, RGB(255, 245, 230));
    DrawTextBold(hdc, buffer, 300, 135, COLOR_DARK, 24);
    
    DrawTextBold(hdc, "Quel est le tri optimal?", 330, 220, COLOR_DARK, 22);
    DrawText_Custom(hdc, "(bulles, selection, ou insertion)", 310, 255, RGB(100, 100, 100), 18);
    
    // Input box
    DrawBox(hdc, 250, 300, 500, 50, COLOR_PRIMARY, RGB(255, 255, 200));
    DrawTextBold(hdc, inputBuffer, 420, 315, COLOR_DARK, 22);
    
    // Show message if any
    if (strlen(game4_message) > 0) {
        COLORREF msgColor = (strstr(game4_message, "ERREUR") != NULL || strstr(game4_message, "FAUX") != NULL) ? 
                           COLOR_DANGER : COLOR_SUCCESS;
        COLORREF bgColor = (strstr(game4_message, "ERREUR") != NULL || strstr(game4_message, "FAUX") != NULL) ? 
                          RGB(255, 240, 240) : RGB(240, 255, 240);
        DrawBox(hdc, 100, 390, 800, 60, msgColor, bgColor);
        DrawTextBold(hdc, game4_message, 120, 410, COLOR_DARK, 18);
    }
    
    // Show completed players
    if (currentPlayer > 0) {
        DrawBox(hdc, 150, 500, 700, 40 + currentPlayer * 35, COLOR_LIGHT, RGB(255, 255, 255));
        DrawTextBold(hdc, "Scores:", 420, 510, COLOR_DARK, 18);
        int yPos = 545;
        for (int i = 0; i < currentPlayer; i++) {
            sprintf(buffer, "%s: %d points", t[i].nom, t[i].score_jeu_4);
            DrawText_Custom(hdc, buffer, 380, yPos, 
                           (t[i].score_jeu_4 > 0) ? COLOR_SUCCESS : COLOR_DANGER, 18);
            yPos += 30;
        }
    }
}

void DrawResultsScreen(HDC hdc) {
    char buffer[256];
    
    // Header
    DrawBox(hdc, 150, 30, 700, 80, COLOR_PRIMARY, COLOR_PRIMARY);
    DrawTextBold(hdc, "TABLEAU DES SCORES FINALS", 280, 60, RGB(255, 255, 255), 30);
    
    // Table header
    DrawBox(hdc, 80, 140, 840, 50, COLOR_DARK, COLOR_DARK);
    DrawTextBold(hdc, "NOM", 150, 157, RGB(255, 255, 255), 20);
    DrawTextBold(hdc, "JEU 1", 320, 157, RGB(255, 255, 255), 20);
    DrawTextBold(hdc, "JEU 2", 450, 157, RGB(255, 255, 255), 20);
    DrawTextBold(hdc, "JEU 3", 580, 157, RGB(255, 255, 255), 20);
    DrawTextBold(hdc, "JEU 4", 710, 157, RGB(255, 255, 255), 20);
    DrawTextBold(hdc, "TOTAL", 820, 157, RGB(255, 215, 0), 20);
    
    int yPos = 200;
    COLORREF rowColors[] = {RGB(245, 255, 245), RGB(255, 255, 245), RGB(255, 245, 245)};
    
    for (int i = 0; i < 3; i++) {
        DrawBox(hdc, 80, yPos, 840, 60, COLOR_LIGHT, rowColors[i]);
        
        DrawTextBold(hdc, t[i].nom, 150, yPos + 20, COLOR_DARK, 20);
        
        sprintf(buffer, "%d", t[i].score_jeu_1);
        COLORREF color1 = (t[i].score_jeu_1 > 0) ? COLOR_SUCCESS : COLOR_DANGER;
        DrawTextBold(hdc, buffer, 335, yPos + 20, color1, 20);
        
        sprintf(buffer, "%d", t[i].score_jeu_2);
        COLORREF color2 = (t[i].score_jeu_2 > 0) ? COLOR_SUCCESS : COLOR_DANGER;
        DrawTextBold(hdc, buffer, 465, yPos + 20, color2, 20);
        
        sprintf(buffer, "%d", t[i].score_jeu_3);
        COLORREF color3 = (t[i].score_jeu_3 > 0) ? COLOR_SUCCESS : COLOR_DANGER;
        DrawTextBold(hdc, buffer, 595, yPos + 20, color3, 20);
        
        sprintf(buffer, "%d", t[i].score_jeu_4);
        COLORREF color4 = (t[i].score_jeu_4 > 0) ? COLOR_SUCCESS : COLOR_DANGER;
        DrawTextBold(hdc, buffer, 725, yPos + 20, color4, 20);
        
        sprintf(buffer, "%d", t[i].score_total);
        DrawTextBold(hdc, buffer, 835, yPos + 20, COLOR_PRIMARY, 22);
        
        yPos += 70;
    }
    
    // Stats box
    int maxScore = 0;
    int minScore = 110;
    for (int i = 0; i < 3; i++) {
        if (t[i].score_total > maxScore) maxScore = t[i].score_total;
        if (t[i].score_total < minScore) minScore = t[i].score_total;
    }
    
    DrawBox(hdc, 200, 480, 600, 100, COLOR_INFO, RGB(230, 240, 250));
    DrawTextBold(hdc, "STATISTIQUES:", 410, 500, COLOR_DARK, 20);
    
    sprintf(buffer, "Score Maximum: %d / 110", maxScore);
    DrawText_Custom(hdc, buffer, 350, 535, COLOR_SUCCESS, 18);
    
    sprintf(buffer, "Score Minimum: %d / 110", minScore);
    DrawText_Custom(hdc, buffer, 350, 560, COLOR_DANGER, 18);
    
    DrawButton(hdc, "VOIR LE CLASSEMENT FINAL", 280, 620, 440, 50, COLOR_PRIMARY);
}

void DrawFinalRankingScreen(HDC hdc) {
    char buffer[256];
    
    // Header with animation-style colors
    DrawBox(hdc, 100, 30, 800, 90, COLOR_GOLD, COLOR_GOLD);
    DrawTextBold(hdc, "CLASSEMENT FINAL", 330, 60, RGB(255, 255, 255), 36);
    
    // Sort players
    Joueur sortedPlayers[3];
    memcpy(sortedPlayers, t, sizeof(t));
    qsort(sortedPlayers, 3, sizeof(Joueur), comparer_joueurs);
    
    int yPos = 170;
    COLORREF medalColors[] = {COLOR_GOLD, COLOR_SILVER, COLOR_BRONZE};
    COLORREF bgColors[] = {RGB(255, 250, 220), RGB(245, 245, 250), RGB(255, 245, 235)};
    char* positions[] = {"1ER", "2EME", "3EME"};
    char* trophies[] = {"***", "**", "*"};
    
    for (int i = 0; i < 3; i++) {
        DrawBox(hdc, 100, yPos, 800, 90, medalColors[i], bgColors[i]);
        
        // Position badge
        DrawBox(hdc, 120, yPos + 15, 100, 60, medalColors[i], medalColors[i]);
        DrawTextBold(hdc, positions[i], 140, yPos + 33, RGB(255, 255, 255), 28);
        
        // Player name
        DrawTextBold(hdc, sortedPlayers[i].nom, 260, yPos + 20, COLOR_DARK, 28);
        
        // Trophy symbols
        DrawTextBold(hdc, trophies[i], 440, yPos + 25, medalColors[i], 24);
        
        // Score
        sprintf(buffer, "%d points", sortedPlayers[i].score_total);
        DrawBox(hdc, 600, yPos + 20, 250, 50, COLOR_DARK, COLOR_DARK);
        DrawTextBold(hdc, buffer, 640, yPos + 33, RGB(255, 215, 0), 24);
        
        yPos += 110;
    }
    
    // Congratulations
    DrawBox(hdc, 200, 520, 600, 70, COLOR_SUCCESS, RGB(230, 255, 230));
    sprintf(buffer, "FELICITATIONS %s!", sortedPlayers[0].nom);
    DrawTextBold(hdc, buffer, 300, 545, COLOR_DARK, 26);
    
    // File saved message
    DrawBox(hdc, 250, 620, 500, 80, COLOR_INFO, RGB(230, 240, 250));
    DrawTextBold(hdc, "FIN DU JEU!", 400, 635, COLOR_DARK, 24);
    DrawText_Custom(hdc, "Scores sauvegardes dans scoreboard.txt", 280, 665, COLOR_SUCCESS, 18);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch(msg) {
        case WM_CREATE:
            srand(12345); // Fixed seed for consistent random numbers
            // Generate array for game 4
            for (int k = 0; k < 5; k++) {
                tableau[k] = rand() % 10;
            }
            break;
            
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            
            // Gradient background
            RECT rect;
            GetClientRect(hwnd, &rect);
            
            // Create gradient from white to light blue
            TRIVERTEX vertex[2];
            vertex[0].x     = 0;
            vertex[0].y     = 0;
            vertex[0].Red   = 0xf000;
            vertex[0].Green = 0xf800;
            vertex[0].Blue  = 0xff00;
            vertex[0].Alpha = 0x0000;

            vertex[1].x     = rect.right;
            vertex[1].y     = rect.bottom;
            vertex[1].Red   = 0xe000;
            vertex[1].Green = 0xf000;
            vertex[1].Blue  = 0xff00;
            vertex[1].Alpha = 0x0000;

            GRADIENT_RECT gRect;
            gRect.UpperLeft  = 0;
            gRect.LowerRight = 1;
            GradientFill(hdc, vertex, 2, &gRect, 1, GRADIENT_FILL_RECT_V);
            
            switch(currentState) {
                case STATE_WELCOME:
                    DrawWelcomeScreen(hdc);
                    break;
                case STATE_PLAYER_NAMES:
                    DrawPlayerNamesScreen(hdc);
                    break;
                case STATE_GAME1_INTRO:
                    DrawGame1Intro(hdc);
                    break;
                case STATE_GAME1_PLAY:
                    DrawGame1Play(hdc);
                    break;
                case STATE_GAME2_INTRO:
                    DrawGame2Intro(hdc);
                    break;
                case STATE_GAME2_PLAY:
                    DrawGame2Play(hdc);
                    break;
                case STATE_GAME3_INTRO:
                    DrawGame3Intro(hdc);
                    break;
                case STATE_GAME3_PLAY:
                    DrawGame3Play(hdc);
                    break;
                case STATE_GAME4_INTRO:
                    DrawGame4Intro(hdc);
                    break;
                case STATE_GAME4_PLAY:
                    DrawGame4Play(hdc);
                    break;
                case STATE_RESULTS:
                    DrawResultsScreen(hdc);
                    break;
                case STATE_FINAL_RANKING:
                    DrawFinalRankingScreen(hdc);
                    break;
            }
            
            EndPaint(hwnd, &ps);
            break;
        }
        
        case WM_CHAR: {
            char ch = (char)wParam;
            
            if (ch == '\r' || ch == '\n') { // Enter key
                if (currentState == STATE_WELCOME) {
                    currentState = STATE_PLAYER_NAMES;
                    ResetInputBuffer();
                    InvalidateRect(hwnd, NULL, TRUE);
                } else if (currentState == STATE_GAME1_INTRO) {
                    currentState = STATE_GAME1_PLAY;
                    game1_step = 0;
                    memset(game1_message, 0, sizeof(game1_message));
                    ResetInputBuffer();
                    InvalidateRect(hwnd, NULL, TRUE);
                } else if (currentState == STATE_GAME2_INTRO) {
                    currentState = STATE_GAME2_PLAY;
                    srand(GetTickCount()); // Use system tick count for variety
                    generer_code_secret(code_secret);
                    tentatives = 0;
                    memset(game2_message, 0, sizeof(game2_message));
                    ResetInputBuffer();
                    InvalidateRect(hwnd, NULL, TRUE);
                } else if (currentState == STATE_GAME3_INTRO) {
                    currentState = STATE_GAME3_PLAY;
                    grid_input_row = 0;
                    grid_input_col = 0;
                    game3_step = 0;
                    memset(game3_message, 0, sizeof(game3_message));
                    ResetInputBuffer();
                    InvalidateRect(hwnd, NULL, TRUE);
                } else if (currentState == STATE_GAME4_INTRO) {
                    currentState = STATE_GAME4_PLAY;
                    memset(game4_message, 0, sizeof(game4_message));
                    ResetInputBuffer();
                    InvalidateRect(hwnd, NULL, TRUE);
                } else if (currentState == STATE_RESULTS) {
                    currentState = STATE_FINAL_RANKING;
                    SaveScoreboard();
                    InvalidateRect(hwnd, NULL, TRUE);
                } else {
                    ProcessInput();
                }
            } else if (ch == '\b') { // Backspace
                if (inputCursorPos > 0) {
                    inputCursorPos--;
                    inputBuffer[inputCursorPos] = '\0';
                    InvalidateRect(hwnd, NULL, TRUE);
                }
            } else if (ch >= 32 && ch < 127) { // Printable characters
                if (inputCursorPos < sizeof(inputBuffer) - 1) {
                    inputBuffer[inputCursorPos++] = ch;
                    inputBuffer[inputCursorPos] = '\0';
                    InvalidateRect(hwnd, NULL, TRUE);
                }
            }
            break;
        }
        
        case WM_KEYDOWN: {
            if (wParam == VK_ESCAPE) {
                PostQuitMessage(0);
            }
            break;
        }
        
        case WM_DESTROY:
            PostQuitMessage(0);
            break;
            
        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASSEX wc = {0};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = "ArenaGameClass";
    
    if (!RegisterClassEx(&wc)) {
        MessageBox(NULL, "Window Registration Failed!", "Error", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }
    
    hwndMain = CreateWindowEx(
        0,
        "ArenaGameClass",
        "Jeu d'Arene - Defis Algorithmiques",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        NULL, NULL, hInstance, NULL
    );
    
    if (hwndMain == NULL) {
        MessageBox(NULL, "Window Creation Failed!", "Error", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }
    
    ShowWindow(hwndMain, nCmdShow);
    UpdateWindow(hwndMain);
    
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    return msg.wParam;
}
