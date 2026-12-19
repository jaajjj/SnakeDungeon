# Snake Dungeon

Un Snake en dungeon crawler, avec un donjon généré de façon procédurale à chaque étage. Projet fait sous Unreal Engine 5 en C++ à l'UQAC (2026).

<img src="docs/media/snake_gameplay.gif" width="640" alt="Le serpent mange des pommes dans le donjon" />

On avance case par case. Les pommes ajoutent un segment, et chaque monstre affiche la longueur qu'il faut avoir pour le manger. Si on est trop court, on meurt. Certains monstres font grandir, d'autres font rétrécir. Pour passer à l'étage suivant, il faut être assez long pour battre la statue qui garde l'escalier, et elle demande plus de longueur à chaque étage. Toucher un mur ou sa queue, c'est la fin de la partie.

<img src="docs/media/snake_gardien.gif" width="560" alt="Le serpent atteint la statue du gardien et descend" />

## Le générateur de donjon

Le générateur est un plugin Unreal à part (`DungeonGenerator`), qu'on peut réutiliser dans un autre projet. La construction est animée au début de chaque étage.

<img src="docs/media/snake_generation.gif" width="420" alt="Les étapes de la génération vues de haut" /> <img src="docs/media/snake_generation_jeu.gif" width="420" alt="La génération dans le jeu" />

### 1. Empilement
Des salles de tailles aléatoires apparaissent les unes sur les autres au centre.

### 2. Séparation
Les salles se repoussent jusqu'à ne plus se chevaucher.

### 3. Connexion
Un arbre couvrant relie toutes les salles, puis quelques liens en plus ajoutent des boucles pour éviter les culs-de-sac.

### 4. Couloirs
Les couloirs sont creusés. Quand deux salles sont trop loin, une petite salle est ajoutée entre les deux.

### 5. Placement
La salle de départ et celle du gardien sont choisies, puis les pommes et les monstres sont placés.

La même graine donne toujours le même donjon. Les réglages (nombre et taille des salles, largeur des couloirs, pourcentage de boucles) sont dans un Data Asset, `UDungeonConfig`.

Le jeu est téléchargeable sur itch.io, en version Windows : https://imas-01.itch.io/snake-dungeon

Fait en binôme avec Brewen Chausse.
