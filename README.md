## Informations générales

- La fenêtre mesure **960 x 540 pixels** et n'est pas resizable

- Pour lancer le jeu, vous devez avoir :
    - Le dossier `assets`
    - Le dossier `niveaux`
    - Les fichiers `.dll` de **SDL**

    *Ces éléments doivent être dans le même répertoire que l'exécutable (soko.exe)*

- Pour compiler le jeu en utilisant le **Makefile** fourni, vous devez également avoir :
    - Le fichier `sokoban.c`
    - La bibliothèque **SDL** installée sur votre ordinateur (et remplacer le chemin d'installation dans le Makefile)

**Note** : Ce projet a été réalisé sur Windows et compilé pour Windows. Pour compiler et tester sur Linux, il faudra modifier le Makefile.

## Contrôles

- **ESC** (ou clic sur le X de la fenêtre) pour quitter
- **R** pour respawn

- **Déplacer le personnage** :
    - Vers le haut : **Z** (ou **W** *pour un clavier qwerty*)
    - Vers le bas : **S**
    - Vers la droite : **D**
    - Vers la gauche : **Q** (ou **A** *pour un clavier qwerty*)
    
- **Navigation dans les menus** :
    - **Flèches** (↑ ↓) : Sélectionner les boutons
    - **ENTRÉE** : Valider un bouton
    - **BACKSPACE** : Revenir en arrière