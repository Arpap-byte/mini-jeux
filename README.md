# 🐔 Chicken Launcher

Un mini-jeu de lancer inspiré des classiques "Yeti Sports" !

Lance ta poule avec un lance-pierre et essaie d'atteindre la plus grande distance possible en utilisant les bonus et en évitant les obstacles.

## 🎮 Contrôles

| Touche | Action |
|--------|--------|
| **ESPACE** | Valider l'angle → Valider la puissance → Utiliser le "Vol de poule" |
| **R** | Recommencer la partie |
| **ESC** | Quitter |

## 🎯 Comment jouer

1. **Visée** : Une barre oscille - appuyez sur ESPACE pour fixer l'angle de tir
2. **Puissance** : Une autre barre oscille - appuyez sur ESPACE au bon moment pour la puissance
3. **Vol !** : Votre poule est lancée !
4. **Vol de poule** : Appuyez sur ESPACE UNE SEULE FOIS pendant le vol pour un boost supplémentaire

## 🎁 Éléments du jeu

### Bonus (verts)
- **🔴 Trampoline** : Fait rebondir la poule très haut
- **💨 Courant d'air** : Pousse la poule vers l'avant
- **📐 Rampe** : Relance la poule en l'air

### Obstacles (à éviter !)
- **🪨 Rocher** : Ralentit fortement
- **🌳 Arbre** : Bloque le passage
- **🟨 Botte de foin** : Ralentit un peu

## 📦 Installation

### Prérequis : Raylib

#### Ubuntu/Debian
```bash
sudo apt update
sudo apt install libraylib-dev
```

#### Fedora
```bash
sudo dnf install raylib-devel
```

#### Arch Linux
```bash
sudo pacman -S raylib
```

#### macOS (Homebrew)
```bash
brew install raylib
```

#### Windows (MSYS2/MinGW)
```bash
pacman -S mingw-w64-x86_64-raylib
```

#### Compilation manuelle de Raylib
Si Raylib n'est pas disponible via le gestionnaire de paquets :
```bash
git clone https://github.com/raysan5/raylib.git
cd raylib/src
make PLATFORM=PLATFORM_DESKTOP
sudo make install
```

### Compilation du jeu

```bash
cd chicken_launcher
make
```

### Lancer le jeu

```bash
./chicken_launcher
# ou
make run
```

## 🏗️ Structure du projet

```
chicken_launcher/
├── main.c          # Code source complet du jeu
├── Makefile        # Script de compilation
└── README.md       # Ce fichier
```

## 🔧 Compilation pour différentes plateformes

### Linux
```bash
make
```

### macOS
```bash
make
```

### Windows (avec MinGW)
```bash
mingw32-make
# ou
make
```

### Cross-compilation Windows depuis Linux
```bash
x86_64-w64-mingw32-gcc main.c -o chicken_launcher.exe \
    -I/path/to/raylib/include -L/path/to/raylib/lib \
    -lraylib -lopengl32 -lgdi32 -lwinmm -static
```

## 🎨 Caractéristiques

- ✅ Physique réaliste (gravité, rebonds, friction)
- ✅ Génération procédurale du monde
- ✅ Système de bonus et obstacles
- ✅ "Vol de poule" unique par partie
- ✅ Système de score et record
- ✅ Particules et animations
- ✅ Timing aléatoire pour plus de challenge

## 📝 Licence

Projet libre - Amusez-vous bien ! 🐔

## 🎬 Inspirations

- Yeti Sports (Penguin Toss)
- Kitten Cannon
- Hedgehog Launch

---

*Fait avec ❤️ et Raylib*
