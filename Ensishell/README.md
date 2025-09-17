# ensimag-shell

> Projet TP – Implémentation d’un Shell Unix 

Ce projet est  fourni pour réaliser un mini-shell à la Unix. Il offre plusieurs variantes d’implémentation possibles, un moteur d’extension par scripts, et des jeux de tests intégrés.

---

## Installation et Compilation

1. **Cloner le projet**

```bash
git clone <url-du-dépôt>
cd ensishell
```

2. **Configurer le projet avec CMake**

```bash
mkdir build
cd build
cmake ..
```

3. **Compiler**

```bash
make
```

4. **Lancer les tests**

```bash
make test
```

---

## Structure du projet

- `src/` : code source principal du shell
- `tests/` : tests unitaires et fonctionnels
- `build/` : répertoire de compilation (créé par CMake)
- `CMakeLists.txt` : configuration du projet
- `AUTHORS` : noms des membres du groupe

---

## Fonctionnalités supportées

- Lecture de commandes avec GNU Readline
- Exécution de commandes simples
- Redirections, pipes (selon variante choisie)
- Extensions possibles avec Scheme (Guile) ou JavaScript
- Tests automatisés avec `CTest`

---

## Objectifs pédagogiques

- Comprendre le fonctionnement d’un shell Unix
- Manipuler les appels systèmes (fork, exec, wait…)
- Gérer les entrées/sorties et la mémoire
- Concevoir un programme modulaire, testable et extensible

---

## Licence

Tous les fichiers sont sous licence **GPL v3+**  
> https://www.gnu.org/licenses/gpl-3.0.html

---

