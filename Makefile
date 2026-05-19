CC=gcc
WARNING=-Wall -Wextra

SDL_CHEMIN=C:/Users/user/scoop/apps/sdl2/2.30.10
SDL_INCLUDE=-I$(SDL_CHEMIN)/include/SDL2
SDL_BIB=-L$(SDL_CHEMIN)/lib
SDL_BIBS=-lSDL2main -lSDL2

SDL_F_CHEMIN=C:/Users/user/scoop/apps/sdl2-ttf/2.24.0
SDL_F_INCLUDE=-I$(SDL_F_CHEMIN)/include/SDL2_ttf
SDL_F_BIB=-L$(SDL_F_CHEMIN)/lib
SDL_F_BIBS=-lSDL2_ttf

SDL_M_CHEMIN=C:/Users/user/scoop/apps/sdl2-mixer/2.8.0
SDL_M_INCLUDE=-I$(SDL_M_CHEMIN)/include/SDL2_mixer
SDL_M_BIB=-L$(SDL_M_CHEMIN)/lib
SDL_M_BIBS=-lSDL2_mixer

FINAL_CFLAGS=$(WARNING) $(SDL_INCLUDE) $(SDL_F_INCLUDE) $(SDL_M_INCLUDE)
FINAL_BIBS=$(SDL_BIB) $(SDL_BIBS) $(SDL_F_BIB) $(SDL_F_BIBS) $(SDL_M_BIB) $(SDL_M_BIBS)

CIBLE=soko.exe
SRC=sokoban.c
OBJ=$(SRC:.c=.o)
# RC=./assets/icone/icone.rc
RES_OBJ=./assets/icone/icone.res

.PHONY: all clean

all: $(CIBLE)

$(CIBLE): $(OBJ)
	$(CC) $(OBJ) $(RES_OBJ) -o $(CIBLE) $(FINAL_BIBS)

%.o: %.c
	$(CC) $(FINAL_CFLAGS) -c $< -o $@

clean:
	del /F /Q $(OBJ) $(CIBLE)