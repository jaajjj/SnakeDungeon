<div align="center">

<img src="docs/media/snake_gameplay.gif" width="640" alt="Le serpent mange des pommes dans le donjon" />

# Snake Dungeon

**Un dungeon crawler où vous êtes le serpent. Chaque étage est un donjon généré à la volée.**

<img src="https://img.shields.io/badge/Unreal_Engine-5.8-6B0011?style=flat-square&logo=unrealengine&logoColor=white" alt="Unreal Engine 5.8" />
<img src="https://img.shields.io/badge/C++-6B0011?style=flat-square&logo=cplusplus&logoColor=white" alt="C++" />
<img src="https://img.shields.io/badge/Génération_procédurale-6B0011?style=flat-square" alt="Génération procédurale" />
<img src="https://img.shields.io/badge/UQAC-2026-B06070?style=flat-square" alt="UQAC 2026" />

[Le projet](#le-projet) &nbsp;|&nbsp; [Le jeu](#le-jeu) &nbsp;|&nbsp; [La génération](#la-génération) &nbsp;|&nbsp; [Jouer](#jouer)

</div>

<br>

## Le projet

<table>
<tr>
<td width="50%" valign="top">

**Objectif**

Faire un dungeon crawler en mode Snake, avec un générateur de donjon fait maison.

</td>
<td width="50%" valign="top">

**L'approche**

Le générateur est un plugin Unreal indépendant du jeu (`DungeonGenerator`). Il est réutilisable dans un autre projet, et la construction du donjon est animée en direct.

</td>
</tr>
</table>

## Le jeu

On contrôle un serpent qui avance case par case dans le donjon. Le but de chaque étage : devenir assez long pour vaincre le gardien et descendre.

<table>
<tr>
<td width="33%" valign="top">

**Les pommes**

Chaque pomme ajoute un segment au serpent.

</td>
<td width="33%" valign="top">

**Les monstres**

Chaque monstre affiche une longueur requise. Assez long, on le dévore. Trop court, c'est la mort. Certains font grandir, d'autres rétrécir.

</td>
<td width="33%" valign="top">

**Le gardien**

Une statue garde l'escalier de chaque étage. Il faut être très long pour la battre, et les étages suivants sont plus exigeants.

</td>
</tr>
</table>

Comme dans tout bon Snake, un mur ou sa propre queue mettent fin à la partie.

<div align="center">
<img src="docs/media/snake_gardien.gif" width="560" alt="Le serpent atteint la statue du gardien et descend à l'étage suivant" />
</div>

## La génération

Le donjon se construit sous les yeux du joueur, en cinq étapes.

<table>
<tr>
<td width="50%" align="center"><img src="docs/media/snake_generation.gif" width="100%" alt="Les étapes de la génération" /><br><sub>Les étapes, vues de haut</sub></td>
<td width="50%" align="center"><img src="docs/media/snake_generation_jeu.gif" width="100%" alt="La génération dans le jeu" /><br><sub>La même chose en jeu, au début d'un étage</sub></td>
</tr>
</table>

| Étape | Ce qui se passe |
|:-:|---|
| **1. Empilement** | Des salles de tailles aléatoires apparaissent les unes sur les autres au centre. |
| **2. Explosion** | Les salles se repoussent jusqu'à ne plus se chevaucher. |
| **3. Connexion** | Un arbre couvrant relie toutes les salles, puis quelques liens en plus créent des boucles pour éviter les culs-de-sac. |
| **4. Couloirs** | Les couloirs sont creusés. Si deux salles sont trop éloignées, une petite salle intermédiaire est ajoutée entre elles. |
| **5. Placement** | Le jeu choisit la salle de départ et celle du gardien, puis place les pommes et les monstres. |

Tout dépend d'une graine : la même graine donne toujours le même donjon. Les réglages (nombre et taille des salles, largeur des couloirs, pourcentage de boucles…) sont regroupés dans un Data Asset, `UDungeonConfig`.

## Jouer

Le jeu est disponible gratuitement sur itch.io, en version Windows.

<div align="center">
<a href="https://imas-01.itch.io/snake-dungeon"><img src="https://img.shields.io/badge/itch.io-Jouer_gratuitement-FA5C5C?style=for-the-badge&logo=itchdotio&logoColor=white" alt="Jouer sur itch.io" /></a>
</div>

<br>

<div align="center">
<sub>Réalisé en binôme avec Brewen Chausse<br>Sami Hajadi | UQAC 2026</sub>
</div>
