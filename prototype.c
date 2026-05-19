#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MUR '#'
#define JOUEUR 'P'
#define CAISSE 'C'
#define CIBLE 'I'
#define VIDE ' '

typedef struct {
  int x;
  int y;
} Position;

typedef struct {
  char grille[30][30];
  char grille_originale[30][30];
  int ligne;
  int colone;
  int cibles_atteintes;
  int total_cibles;
  Position joueur;
} InfoJeuTR;

bool lire_fichier_map(InfoJeuTR* game, const char* nomfichier) {
  // ouvrir puis lire le fichier map
  FILE* fichier = fopen(nomfichier, "r");
  if (fichier == NULL) {
    perror("Erreur d'ouverture du fichier");
    return false;
  }

  char lecture[30];
  int ligne = 0, max_col = 0;
  game->total_cibles = 0;
  game->cibles_atteintes = 0;

  while (fgets(lecture, 30, fichier) && ligne < 30) {
    int len = strlen(lecture);
    if (lecture[len - 1] == '\n') {
      lecture[len - 1] = '\0';
      len--;
    }

    for (int col = 0; col < len; col++) {
      // remplir les matrices avec le contenu de la map
      game->grille[ligne][col] = lecture[col];
      game->grille_originale[ligne][col] = lecture[col];

      if (lecture[col] == JOUEUR) {
        // definir les coords de départ du joueur
        game->joueur.x = col;
        game->joueur.y = ligne;
      } else if (lecture[col] == CIBLE) {
        // definir le nb de cibles présentes dans la map
        game->total_cibles++;
      }
    }

    for (int col = len; col < 30; col++) {
      // remplir les cases restantes par des espaces
      game->grille[ligne][col] = VIDE;
      game->grille_originale[ligne][col] = VIDE;
    }

    if (len > max_col) max_col = len;
    ligne++;
  }

  game->ligne = ligne;
  game->colone = max_col;
  fclose(fichier);
  return true;
}

bool est_dans_limite(InfoJeuTR* game, int x, int y) {
  return (x >= 0) && (x < game->colone) && (y >= 0) && (y < game->ligne);
}

bool deplacement(InfoJeuTR* game, int dx, int dy) {
  int nouv_x = game->joueur.x + dx;
  int nouv_y = game->joueur.y + dy;

  if (!est_dans_limite(game, nouv_x, nouv_y) ||
      game->grille[nouv_y][nouv_x] == MUR) {
    return false;  // deplacement impossible
  }

  if (game->grille[nouv_y][nouv_x] == CAISSE &&
      (!est_dans_limite(game, nouv_x + dx, nouv_y + dy) ||
       game->grille[nouv_y + dy][nouv_x + dx] == MUR ||
       game->grille[nouv_y + dy][nouv_x + dx] == CAISSE)) {
    return false;  // deplacement impossible
  }

  return true;  // deplacement possible (selon les regles du jeu)
}

void deplacer_caisse(InfoJeuTR* game, int nouv_x, int nouv_y, int dx, int dy) {
  int caisse_nouv_x = nouv_x + dx;
  int caisse_nouv_y = nouv_y + dy;

  if (game->grille_originale[nouv_y][nouv_x] == CIBLE) {
    // ajuster le compteur si la caisse quitte une cible
    game->cibles_atteintes--;
  }
  if (game->grille_originale[caisse_nouv_y][caisse_nouv_x] == CIBLE) {
    // ajuster le compteur si la caisse atteint une cible
    game->cibles_atteintes++;
  }

  game->grille[caisse_nouv_y][caisse_nouv_x] = CAISSE;
  game->grille[nouv_y][nouv_x] = VIDE;
}

void deplacer_joueur(InfoJeuTR* game, int dx, int dy) {
  if (!deplacement(game, dx, dy))
    return;  // annuler l’action si le deplacement est non valide

  int nouv_x = game->joueur.x + dx;
  int nouv_y = game->joueur.y + dy;

  if (game->grille[nouv_y][nouv_x] == CAISSE) {
    deplacer_caisse(game, nouv_x, nouv_y, dx, dy);
  }  // si le joueur pousse une caisse on la déplace

  if (game->grille_originale[game->joueur.y][game->joueur.x] == CIBLE) {
    game->grille[game->joueur.y][game->joueur.x] = CIBLE;
  } else {
    game->grille[game->joueur.y][game->joueur.x] = VIDE;
  }  // gérer le cas où le joueur passe sur une cible

  game->grille[nouv_y][nouv_x] = JOUEUR;
  game->joueur.x = nouv_x;  // màj position
  game->joueur.y = nouv_y;
}

bool verif_gagne(InfoJeuTR* game) {
  return game->cibles_atteintes == game->total_cibles;
}

void affichage(InfoJeuTR* game) {
  system("cls");  // "clear" sur linux
  for (int y = 0; y < game->ligne; y++) {
    for (int x = 0; x < game->colone; x++) {
      printf("%c", game->grille[y][x]);
    }
    printf("\n");
  }
}

int main(int argc, char* argv[]) {
  if (argc != 2) {
    printf("Erreur: Ajoutez une map pour jouer.\n");
    return 1;
  }

  InfoJeuTR game;
  char saisie;

  if (!lire_fichier_map(&game, argv[1])) return 1;

  // boucle du jeu
  while (1) {
    affichage(&game);
    printf("\nWASD ou ZQSD pour se deplacer (X pour quitter): ");
    scanf(" %c", &saisie);

    int dx = 0, dy = 0;
    switch (tolower(saisie)) {
      case 'w':
      case 'z':
        dy = -1;
        break;
      case 's':
        dy = 1;
        break;
      case 'a':
      case 'q':
        dx = -1;
        break;
      case 'd':
        dx = 1;
        break;
      case 'x':
        return 0;
    }

    deplacer_joueur(&game, dx, dy);

    if (verif_gagne(&game)) {
      affichage(&game);
      printf("\nBravo, tu as gagne !\n");
      break;
    }
  }
  return 0;
}