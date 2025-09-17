# ensimag-video — TP Threads : Lecteur vidéo (ogg/theora/vorbis)


## Objectif du projet

L'objectif de ce TP est d'implémenter un **lecteur vidéo multithreadé** en langage C (ou C++) en utilisant :

- Les **threads POSIX (Pthreads)** ou `C11`/`C++ Threads`
- Des **moniteurs** pour gérer les synchronisations
- Des formats de compression **ogg/theora/vorbis**
- L'affichage via la **bibliothèque SDL2**

Vous devrez :

- Lancer les différents threads (audio, vidéo, affichage)
- Gérer les synchronisations (barrière, producteur-consommateur)
- Protéger les structures critiques partagées
- Générer un rendu fluide d’une vidéo `.ogv`

---

## 🛠️ Compilation

### 1. Prérequis

- `gcc` ou `g++`
- `cmake`
- `make`
- `libogg-dev`, `libtheora-dev`, `libvorbis-dev`, `libsdl2-dev`
- **CMake ≥ 3.20**

### 2. Étapes

```bash
git clone <lien_du_dépôt>
cd ensimag-video/C         
mkdir build
cd build
cmake ..
make
```

---

## Tests

### Pour la version C uniquement :

```bash
make test     # Lance les tests fournis
make check    # Vérifie les erreurs potentielles avec Coccinelle
```

---

## Exécution

Pour lire une vidéo :

```bash
./ensivideo chemin/vers/video.ogv
```

---

## Threads créés

- `theoraStreamReader`: décode les images vidéo
- `vorbisStreamReader`: décode l'audio
- `draw2SDL`: affiche les images à l’écran

---

## Synchronisation et Moniteurs

Implémentés dans `synchro.c` / `synchro.h` :

- **Barrière** : affichage "Done!" après tous les "Hello"
- **Protection des accès concurrents** : mutex/cond sur la hashmap des flux
- **Producteur-consommateur** : pour gérer le tampon de textures vidéo
- **Synchronisation de la taille de fenêtre** : attente de création avant affichage

---

## Organisation du code

- `ensivideo.c` : point d'entrée (main)
- `ensitheora.c` : décodage vidéo
- `ensivorbis.c` : décodage audio
- `synchro.c/.h` : synchronisations à compléter
- `stream_common.c` : lecture du fichier OGG
- `test/` : tests pour barrière et synchronisation

---


## Remarques pédagogiques

Ce projet met en œuvre :

- Synchronisation par moniteurs (mutex + condition)
- Gestion avancée des threads (lancement, terminaison, partage d’état)
- Communication inter-threads (producteur/consommateur)
- Usage de bibliothèques systèmes (SDL2, ogg, theora, vorbis)
- Compilation avec `cmake` moderne

---

