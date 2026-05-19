#include <SDL.h>
#include <SDL_mixer.h>
#include <SDL_ttf.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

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
  int nb_deplacements;
  int score[2];
  long temps_debut;
  Position joueur;
} InfoJeuTR;

typedef enum { ACCUEIL, SELECTION_NIVEAU, JEU } EtatJeu;

typedef struct {
  SDL_Rect rect;
  char* texte;
  bool selectionne;
} Bouton;

typedef struct {
  EtatJeu etat_actuel;
  Bouton* boutons;
  int nombre_boutons;
  int bouton_selectionne;
  char maps[11][50];
  bool est_tuto;
} MenuJeu;

typedef struct {
  SDL_Window* fenetre;
  SDL_Renderer* renderer;
} Moteur;

typedef struct {
  SDL_Texture* mur;
  SDL_Texture* joueur;
  SDL_Texture* caisse;
  SDL_Texture* cible;
  SDL_Texture* sol;
  SDL_Texture* fond_menu_accueil;
  SDL_Texture* fond_menu_niveaux;
} Textures;

Textures textures;
TTF_Font* police = NULL;
Mix_Music* musique_menu = NULL;
Mix_Music* musique_niveau = NULL;
Mix_Chunk* son_victoire = NULL;

bool verif_gagne(InfoJeuTR* game);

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

  // init des stats au demarage
  game->nb_deplacements = 0;
  game->temps_debut = time(NULL);
  game->score[0] = 69, game->score[1] = 80;

  return true;
}

void calcul_score(InfoJeuTR* game) {
  long temps_actuel = time(NULL);
  long temps_ecoule = temps_actuel - game->temps_debut;

  int malus_deplacements = game->nb_deplacements * 3;
  int malus_temps = temps_ecoule * 2;

  if (game->nb_deplacements == 1) {
    game->score[0] = 800;  // score au debut
  } else {
    // calcul du score
    game->score[0] = 800 - malus_deplacements - malus_temps;
  }

  if (game->score[0] < 0) {
    game->score[0] = 0;  // le cas où le joueur est nul
  }

  if (verif_gagne(game)) {
    game->score[0] += game->score[1];  // bonus
  }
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

  game->nb_deplacements++;
  calcul_score(game);
}

void free_boutons(MenuJeu* menu) {
  for (int i = 0; i < menu->nombre_boutons; i++) {
    free(menu->boutons[i].texte);
  }
  free(menu->boutons);
  menu->boutons = NULL;
}

void init_menu(MenuJeu* menu, bool reinitialiser) {
  menu->etat_actuel = ACCUEIL;
  menu->bouton_selectionne = 0;

  if (!reinitialiser) {
    // premier appel de la fonction
    for (int i = 0; i <= 10; i++) {
      sprintf(menu->maps[i], "niveaux/map%d.txt", i);
    }
    Mix_HaltMusic();
    Mix_PlayMusic(musique_menu, -1);
  }

  if (menu->boutons != NULL) {
    // reutilisation des boutons
    free_boutons(menu);
  }

  // initialisation des boutons du menu d'accueil
  menu->nombre_boutons = 2;
  menu->boutons = malloc(sizeof(Bouton) * menu->nombre_boutons);
  const char* textes[] = {"Charger Tuto", "Selection des niveaux"};

  for (int i = 0; i < menu->nombre_boutons; i++) {
    menu->boutons[i].rect = (SDL_Rect){350, 240 + i * 80, 260, 50};
    menu->boutons[i].texte = strdup(textes[i]);
    if (i == 0) {  // sélectionner le tuto par défaut
      menu->boutons[i].selectionne = true;
    } else {
      menu->boutons[i].selectionne = false;
    }
  }
}

void init_boutons_niveaux(MenuJeu* menu) {
  if (menu->boutons != NULL) {
    free_boutons(menu);
  }

  // initialisation des boutons du menu des niveaux
  menu->nombre_boutons = 10;
  menu->boutons = malloc(sizeof(Bouton) * menu->nombre_boutons);
  menu->bouton_selectionne = 0;

  for (int i = 0; i < 10; i++) {
    menu->boutons[i].rect = (SDL_Rect){350, 25 + i * 50, 260, 40};
    char* texte = malloc(15);
    sprintf(texte, "Niveau %d", i + 1);
    menu->boutons[i].texte = texte;
    if (i == 0) {  // sélectionner le premier par défaut
      menu->boutons[i].selectionne = true;
    } else {
      menu->boutons[i].selectionne = false;
    }
  }
}

// initialisation de SDL en gérant les erreurs
bool init_sdl(Moteur* param) {
  if (TTF_Init() == -1) {
    printf("Erreur TTF_Init: %s\n", TTF_GetError());
    return false;
  }

  police = TTF_OpenFont("assets/font.ttf", 16);
  if (!police) {
    printf("Erreur TTF_OpenFont: %s\n", TTF_GetError());
    return false;
  }

  if (SDL_Init(SDL_INIT_VIDEO) < 0) {
    printf("Erreur SDL_Init: %s\n", SDL_GetError());
    return false;
  }

  if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
    printf("Erreur Mix_OpenAudio: %s\n", Mix_GetError());
    SDL_Quit();
    return false;
  }

  param->fenetre =
      SDL_CreateWindow("SOKOBAN", SDL_WINDOWPOS_UNDEFINED,
                       SDL_WINDOWPOS_UNDEFINED, 960, 540, SDL_WINDOW_SHOWN);
  if (!param->fenetre) {
    printf("Erreur SDL_CreateWindow: %s\n", SDL_GetError());
    SDL_Quit();
    return false;
  }

  param->renderer =
      SDL_CreateRenderer(param->fenetre, -1, SDL_RENDERER_ACCELERATED);
  if (!param->renderer) {
    printf("Erreur SDL_CreateRenderer: %s\n", SDL_GetError());
    SDL_DestroyWindow(param->fenetre);
    SDL_Quit();
    return false;
  }
  return true;
}

void free_sdl(Moteur* param) {
  TTF_CloseFont(police);
  Mix_FreeMusic(musique_menu);
  Mix_FreeMusic(musique_niveau);
  Mix_FreeChunk(son_victoire);

  Mix_CloseAudio();
  SDL_DestroyRenderer(param->renderer);
  SDL_DestroyWindow(param->fenetre);
  TTF_Quit();
  SDL_Quit();
}

void dessiner_texte(SDL_Renderer* renderer, TTF_Font* police, const char* texte,
                    SDL_Color couleur, SDL_Rect* rect) {
  // créer une surface contenant le texte
  SDL_Surface* surface = TTF_RenderText_Blended(police, texte, couleur);
  if (!surface) {
    printf("Erreur TTF_RenderText_Blended: %s\n", TTF_GetError());
    return;  // en cas d'erreur
  }

  // créer une texture à partir de la surface
  SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
  if (!texture) {
    printf("Erreur SDL_CreateTextureFromSurface: %s\n", SDL_GetError());
    SDL_FreeSurface(surface);
    return;  // en cas d'erreur
  }

  // copier la texture sur le renderer
  SDL_RenderCopy(renderer, texture, NULL, rect);
  SDL_DestroyTexture(texture);  // free
  SDL_FreeSurface(surface);
}

void dessiner_bouton(SDL_Renderer* renderer, TTF_Font* police, Bouton* bouton) {
  // definir la couleur du bouton et remplir le rect
  SDL_SetRenderDrawColor(renderer, 90, 90, 90, 255);
  SDL_RenderFillRect(renderer, &bouton->rect);

  if (bouton->selectionne) {
    // dessiner une bordure autour du bouton sélectionné
    SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
    SDL_Rect bordure = bouton->rect;
    SDL_RenderDrawRect(renderer, &bordure);
    bordure.x += 1;
    bordure.y += 1;
    bordure.w -= 2;
    bordure.h -= 2;
    SDL_RenderDrawRect(renderer, &bordure);
  }

  // définir la couleur du texte et un rect
  SDL_Color couleur_texte = {255, 255, 255, 255};
  SDL_Rect rect_texte = {bouton->rect.x + 6, bouton->rect.y + 8,
                         bouton->rect.w - 10, bouton->rect.h - 10};

  dessiner_texte(renderer, police, bouton->texte, couleur_texte, &rect_texte);
}

bool charger_textures(SDL_Renderer* renderer, Textures* textures) {
  textures->mur =
      SDL_CreateTextureFromSurface(renderer, SDL_LoadBMP("assets/mur.bmp"));
  textures->joueur =
      SDL_CreateTextureFromSurface(renderer, SDL_LoadBMP("assets/avatar.bmp"));
  textures->caisse =
      SDL_CreateTextureFromSurface(renderer, SDL_LoadBMP("assets/caisse.bmp"));
  textures->cible =
      SDL_CreateTextureFromSurface(renderer, SDL_LoadBMP("assets/monstre.bmp"));
  textures->sol =
      SDL_CreateTextureFromSurface(renderer, SDL_LoadBMP("assets/sol.bmp"));
  textures->fond_menu_accueil =
      SDL_CreateTextureFromSurface(renderer, SDL_LoadBMP("assets/menu1.bmp"));
  textures->fond_menu_niveaux =
      SDL_CreateTextureFromSurface(renderer, SDL_LoadBMP("assets/menu2.bmp"));

  if (!textures->mur || !textures->joueur || !textures->caisse ||
      !textures->cible || !textures->sol || !textures->fond_menu_accueil ||
      !textures->fond_menu_niveaux) {
    printf("Erreur SDL_CreateTextureFromSurface: %s\n", SDL_GetError());
    return false;  // en cas d'erreur
  }
  return true;
}

bool charger_audio() {
  musique_menu = Mix_LoadMUS("assets/menu.mp3");
  musique_niveau = Mix_LoadMUS("assets/jeu.mp3");
  son_victoire = Mix_LoadWAV("assets/victoire.wav");

  if (!musique_menu || !musique_niveau || !son_victoire) {
    printf("Erreur Mix_Load: %s\n", Mix_GetError());
    return false;  // en cas d'erreur
  }
  return true;
}

void afficher_case(SDL_Renderer* renderer, int x, int y, char type) {
  SDL_Rect rect = {x * 40, y * 40, 40, 40};  // une case
  SDL_Texture* texture = NULL;

  switch (type) {  // utiliser la bonne case
    case MUR:
      texture = textures.mur;
      break;
    case JOUEUR:
      texture = textures.joueur;
      break;
    case CAISSE:
      texture = textures.caisse;
      break;
    case CIBLE:
      texture = textures.cible;
      break;
    case VIDE:
      texture = textures.sol;
      break;
  }

  if (texture) {
    SDL_RenderCopy(renderer, texture, NULL, &rect);
  }  // copier la case à sa position (x,y de rect)
}

void chrono_formater(long temps_debut, char* buffer) {
  long temps_actuel = time(NULL);
  long temps_ecoule = temps_actuel - temps_debut;
  int mins = temps_ecoule / 60;
  int secs = temps_ecoule % 60;
  sprintf(buffer, "%02d:%02d", mins, secs);  // format mm:ss
}

void affichage_jeu(SDL_Renderer* renderer, InfoJeuTR* game) {
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);  // définir la couleur du fond
  SDL_RenderClear(renderer);                       // appliquer le changement

  for (int y = 0; y < game->ligne; y++) {
    for (int x = 0; x < game->colone; x++) {
      // dessiner les cases
      afficher_case(renderer, x, y, game->grille[y][x]);
    }
  }

  // affichage des stats du jeu

  char affichage_deplacements[32];
  char affichage_chrono[32];
  char affichage_score[32];

  char formatage_chrono[32];
  chrono_formater(game->temps_debut, formatage_chrono);

  // préparer les chaines
  sprintf(affichage_deplacements, "Deplacements: %d", game->nb_deplacements);
  sprintf(affichage_chrono, "Temps: %s", formatage_chrono);
  sprintf(affichage_score, "Score: %d", game->score[0]);

  // définir les rect des stats
  SDL_Rect rect_depl = {10, 500, 200, 30};
  SDL_Rect rect_score = {380, 500, 200, 30};
  SDL_Rect rect_temps = {750, 500, 200, 30};

  SDL_Color couleur_texte = {255, 255, 255, 255};  // definir la couleur

  // puis dessiner le texte
  dessiner_texte(renderer, police, affichage_deplacements, couleur_texte,
                 &rect_depl);
  dessiner_texte(renderer, police, affichage_score, couleur_texte, &rect_score);
  dessiner_texte(renderer, police, affichage_chrono, couleur_texte,
                 &rect_temps);

  SDL_RenderPresent(renderer);  // affiche tout
}

void afficher_menu(SDL_Renderer* renderer, MenuJeu* menu, TTF_Font* police) {
  SDL_Texture* fond = NULL;
  // utiliser le fond qui correspond au menu actuel
  if (menu->etat_actuel == ACCUEIL) {
    fond = textures.fond_menu_accueil;
  } else if (menu->etat_actuel == SELECTION_NIVEAU) {
    fond = textures.fond_menu_niveaux;
  }

  if (fond) {  // copier le fond
    SDL_Rect rect_fond = {0, 0, 960, 540};
    SDL_RenderCopy(renderer, fond, NULL, &rect_fond);
  }

  for (int i = 0; i < menu->nombre_boutons; i++) {
    dessiner_bouton(renderer, police, &menu->boutons[i]);
  }  // dessine les boutons qui doivent etre afficher

  SDL_RenderPresent(renderer);  // affiche tout
}

void free_textures(Textures* textures) {
  SDL_DestroyTexture(textures->mur);
  SDL_DestroyTexture(textures->joueur);
  SDL_DestroyTexture(textures->caisse);
  SDL_DestroyTexture(textures->cible);
  SDL_DestroyTexture(textures->sol);
  SDL_DestroyTexture(textures->fond_menu_accueil);
  SDL_DestroyTexture(textures->fond_menu_niveaux);
}  // pour libérer la mémoire

void changer_selection(MenuJeu* menu, int direction) {
  // désélectionner
  menu->boutons[menu->bouton_selectionne].selectionne = false;

  /* changer le bouton sélectionné en fonction de la direction
  et gérer le débordement */
  menu->bouton_selectionne =
      (menu->bouton_selectionne + direction + menu->nombre_boutons) %
      menu->nombre_boutons;

  // active la sélection
  menu->boutons[menu->bouton_selectionne].selectionne = true;
}

bool gerer_ev_jeu(SDL_Event* event, InfoJeuTR* game, MenuJeu* menu) {
  // évenements dans le jeu (déplacer le perso ou quitter le niveau)
  switch (event->key.keysym.sym) {
    case SDLK_z:
    case SDLK_w:
      deplacer_joueur(game, 0, -1);
      break;
    case SDLK_s:
      deplacer_joueur(game, 0, 1);
      break;
    case SDLK_q:
    case SDLK_a:
      deplacer_joueur(game, -1, 0);
      break;
    case SDLK_d:
      deplacer_joueur(game, 1, 0);
      break;
    case SDLK_r:
      if (menu->est_tuto == false &&
          lire_fichier_map(game, menu->maps[menu->bouton_selectionne + 1])) {
        Mix_HaltMusic();
        SDL_Delay(200);
        Mix_PlayMusic(musique_niveau, -1);
      }
      break;
    case SDLK_BACKSPACE:  // aller au menu des niveaux
      menu->etat_actuel = SELECTION_NIVEAU;
      init_boutons_niveaux(menu);
      Mix_HaltMusic();
      Mix_PlayMusic(musique_menu, -1);
      return true;
  }
  return false;
}

void gerer_ev_menu(SDL_Event* event, MenuJeu* menu, InfoJeuTR* game) {
  // navigation dans les menus et lancer un niveau
  switch (event->key.keysym.sym) {
    case SDLK_UP:
      changer_selection(menu, -1);
      break;
    case SDLK_DOWN:
      changer_selection(menu, 1);
      break;
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
      if (menu->etat_actuel == ACCUEIL) {
        if (menu->bouton_selectionne == 0) {
          // lancer la map tuto
          if (lire_fichier_map(game, menu->maps[0])) {
            menu->etat_actuel = JEU;
            menu->est_tuto = true;
            Mix_HaltMusic();
            SDL_Delay(200);
            Mix_PlayMusic(musique_niveau, -1);
          }
        } else if (menu->bouton_selectionne == 1) {
          // passer au menu suivant
          menu->etat_actuel = SELECTION_NIVEAU;
          init_boutons_niveaux(menu);
        }
      } else if (menu->etat_actuel == SELECTION_NIVEAU) {
        // lancer le niveau choisi
        if (lire_fichier_map(game, menu->maps[menu->bouton_selectionne + 1])) {
          menu->etat_actuel = JEU;
          menu->est_tuto = false;
          Mix_HaltMusic();
          SDL_Delay(200);
          Mix_PlayMusic(musique_niveau, -1);
        }
      }
      break;
    case SDLK_BACKSPACE:  // retour à l'accueil
      if (menu->etat_actuel == SELECTION_NIVEAU) {
        init_menu(menu, true);
      }
      break;
  }
}

void post_victoire(MenuJeu* menu, SDL_Renderer* renderer, TTF_Font* police) {
  Mix_HaltMusic();
  Mix_PlayChannel(-1, son_victoire, 0);
  SDL_Delay(1500);

  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
  SDL_RenderClear(renderer);  // remplir l'écran de noir

  SDL_Color couleur_texte = {255, 255, 255, 255};
  SDL_Rect rect_texte = {200, 240, 560, 60};

  dessiner_texte(renderer, police, "Bravo ! Tu as gagne !", couleur_texte,
                 &rect_texte);

  SDL_RenderPresent(renderer);  // afficher le message de victoire
  SDL_Delay(2500);

  if (menu->est_tuto) {
    init_menu(menu, true);  // retour, à l'accueil si tuto
  } else {                  // sinon au menu des niveaux
    menu->etat_actuel = SELECTION_NIVEAU;
    init_boutons_niveaux(menu);
  }

  Mix_PlayMusic(musique_menu, -1);
}

bool verif_gagne(InfoJeuTR* game) {
  return game->cibles_atteintes == game->total_cibles;
}

int main(int argc, char* argv[]) {
  Moteur param;
  InfoJeuTR game;
  MenuJeu menu = {0};

  // gestion d'erreurs
  if (!init_sdl(&param)) return 1;
  if (!charger_textures(param.renderer, &textures)) return 1;
  if (!charger_audio()) return 1;

  Mix_VolumeMusic(32);      // baisser le volume
  init_menu(&menu, false);  // initialiser le menu

  bool drapeau = true;
  while (drapeau) {  // boucle du jeu
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_QUIT) {
        drapeau = false;  // quit
        break;
      }

      if (event.type == SDL_KEYDOWN) {
        if (event.key.keysym.sym == SDLK_ESCAPE) {
          drapeau = false;  // quit
          break;
        } else if (menu.etat_actuel == JEU) {
          gerer_ev_jeu(&event, &game, &menu);
        } else {
          gerer_ev_menu(&event, &menu, &game);
        }
      }
    }

    if (menu.etat_actuel == JEU) {
      affichage_jeu(param.renderer, &game);  // afficher un niveau
      if (verif_gagne(&game)) {
        // verfier si le joueur a gagné
        post_victoire(&menu, param.renderer, police);
      }
    } else {
      afficher_menu(param.renderer, &menu, police);  // afficher les menus
    }

    SDL_Delay(20);  // limite IPS
  }

  free_textures(&textures);
  free_boutons(&menu);
  free_sdl(&param);
  return 0;
}