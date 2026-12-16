<h1 align="center">🐍 Snake Dungeon</h1>

<!-- Logo / bannière : remplacer par une image du jeu -->

<p align="center">
  <img src="https://img.shields.io/badge/Unreal_Engine_5-0E1128?style=for-the-badge&logo=unrealengine&logoColor=white" alt="Unreal Engine 5" />
  <img src="https://img.shields.io/badge/C++-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++" />
  <img src="https://img.shields.io/badge/Génération_procédurale-6A0DAD?style=for-the-badge" alt="Génération procédurale" />
  <img src="https://img.shields.io/badge/itch.io-Bientôt-FA5C5C?style=for-the-badge&logo=itchdotio&logoColor=white" alt="itch.io" />
</p>

<p align="center">
  <em>Un dungeon crawler où vous êtes le serpent. Grandissez, dévorez, descendez.</em>
</p>

---

## Contexte du Projet

**Snake Dungeon** est un projet réalisé sous **Unreal Engine 5** en **C++** à l'**UQAC**.

🎯 **Objectif du projet :** faire un **dungeon crawler façon Snake**, avec une **génération aléatoire de donjon** maison, développée comme un **plugin Unreal réutilisable** (`DungeonGenerator`).

---

## Le Concept

Vous êtes un serpent qui avance case par case dans un donjon généré aléatoirement.

- 🍎 **Mangez des pommes** pour allonger votre corps.
- 👾 **Affrontez les monstres** : chacun affiche une **longueur requise**. Si vous êtes assez long, vous le dévorez, sinon vous mourez ! Certains vous font **grandir**, d'autres vous **rétrécissent**.
- 🗿 **Battez le gardien** : la statue de l'étage garde l'escalier vers l'étage suivant. Il faut être très long pour la vaincre.
- ⬇️ **Descendez** : chaque nouvel étage est un nouveau donjon, avec des ennemis plus exigeants.

Comme dans un vrai Snake, se mordre la queue ou foncer dans un mur, c'est la fin de la partie.

---

## La Génération de Donjon

C'est le cœur du projet. Le donjon se construit **sous vos yeux**, en plusieurs étapes animées :

<p align="center">
  <img src="docs/media/snake_generation.gif" width="520" alt="Étapes de la génération du donjon" />
  <br>
  <i>Empilement, explosion, arbre couvrant puis boucles (en pointillés)</i>
</p>

1. 📦 **Empilement** : des salles de tailles aléatoires apparaissent les unes sur les autres au centre de la carte.
2. 💥 **Explosion** : les salles se repoussent jusqu'à ne plus se chevaucher.
3. 🌳 **Connexion** : un **arbre couvrant** relie toutes les salles, en partant de la plus proche à chaque fois. Quelques **liens supplémentaires** créent des **boucles**, pour éviter que chaque branche finisse en cul-de-sac.
4. 🚪 **Couloirs** : les couloirs sont creusés entre les salles. Si deux salles sont trop éloignées, une **petite salle intermédiaire** est ajoutée entre elles.
5. 🏁 **Salles spéciales** : le jeu choisit la **salle de départ** et la **salle du gardien**, puis place les pommes et les monstres.

Le tout est piloté par une **graine (seed)** : la même graine donne toujours le même donjon. Les réglages (nombre et taille des salles, largeur des couloirs, % de boucles…) sont dans un **Data Asset** `UDungeonConfig`.

---

## Contrôles

| Action | Touches |
|---|---|
| Diriger le serpent | `Z` `Q` `S` `D` / `W` `A` `S` `D` / Flèches |

---

## Côté Technique

- **Plugin `DungeonGenerator`** : `ADungeonBuilder` génère le donjon dans une grille (`Sol`, `Mur`, `Orbe`, `Vide`) et l'affiche avec des **Instanced Static Meshes**, ce qui permet un rendu fluide même avec des milliers de cases.
- **Outils dans l'éditeur** : boutons *Graine suivante* et *Graine au hasard* pour tester rapidement des dizaines de donjons.
- **`ASnakePawn`** : déplacement case par case sur la grille, corps en instances.
- **`ASnakeGameMode`** : gère les étages, place les pommes, les monstres et le gardien, et règle la difficulté selon l'étage.

---

## Stack Technique

- **Moteur :** Unreal Engine 5
- **Langage :** C++ & Blueprints
- **Architecture :** plugin runtime + Data Assets
- **Versioning :** Git + Git LFS, Perforce

---

## Jouer

🎮 Lien itch.io : *bientôt disponible*
