# Programmer

![La page Programmer](../img/programar.png)

**Programmer** (F3) est le programmeur : vous sélectionnez des fixtures, vous leur donnez dimmer, couleur, position, gobos ou n’importe quel autre canal, vous leur appliquez des FX et des palettes, et vous enregistrez le tout comme scène, cuelist ou cue.

Ce que vous mettez dans le programmeur **sort immédiatement et prime sur tout** (scènes, groupes et playbacks) jusqu’à ce que vous le vidiez. Le sous-titre de la page vous le rappelle : « N canaux dans le programmeur — ils priment sur les playbacks jusqu’à ce que vous les effaciez ».

La page contient, de haut en bas : l’en-tête avec ses boutons, la [ligne de commande](programar.md#ligne-de-commande), le panneau des **fixtures** à gauche et, à droite, le panneau **Rapide** et le panneau **Fonctions / Faders / Palettes / FX**.

## L’en-tête

- **« Beam on »** : dimmer à fond et shutter ouvert sur la sélection.
- **« Beam off »** : dimmer à zéro sur la sélection.
- **« Centrer »** : pan et tilt au centre.
- **« Aveugle »** : voir [Aveugle](programar.md#aveugle).
- **« Durée »** : le temps que mettent les palettes, les pastilles de couleur, les boutons de pourcentage, **« Beam on »**, **« Centrer »**, **« Follow »** et les boutons de réinitialisation pour arriver, au lieu de sauter. Elle vaut pour le dimmer, la couleur, pan et tilt, le zoom, l’iris et le focus ; les gobos, les roues et le shutter changent au début (à la fin, quand vous réinitialisez), et ce que vous bougez à la main part toujours aussitôt. Elle reste jusqu’à ce que vous la changiez (à 0, aussitôt) et repart de 0 à l’ouverture d’un show.
- **« Tout réinitialiser »** : libère toutes les modifications en direct (valeurs et FX). Les scènes se voient à nouveau.
- **« Réinitialiser sél. »** : ne libère que celles des fixtures sélectionnés.
- **« Parquer »** : parque en sortie les valeurs du programmeur des fixtures sélectionnés (voir [Parquer](programar.md#parquer)).
- **« Snapshot »**, **« Mettre à jour… »** et **« Enregistrer… »** : voir [Enregistrer](programar.md#enregistrer).

Dans une fenêtre étroite, certains boutons n’affichent que leur icône ; leur nom apparaît au survol de la souris.

## Sélectionner des fixtures

Le panneau **« Fixtures (N sél.) »** affiche une tuile par fixture avec son nom, son numéro (pour la ligne de commande), son adresse (univers.adresse) et l’icône de ce qu’il est, dans la couleur de son type, comme sur le plan (survolez-la pour lire son type). Une tuile sélectionnée affiche en haut à gauche son numéro d’ordre.

- **Clic** sur une tuile : sélectionne seulement celle-ci.
- **Ctrl+clic** : l’ajoute à la sélection ou l’en retire ; **Alt+clic** : l’en retire. **Maj+clic** : sélectionne toutes les tuiles depuis la dernière sur laquelle vous avez cliqué jusqu’à celle-ci (dans ce sens, qui est l’ordre de la sélection) ; **Ctrl+Maj+clic** les ajoute.
- **« + Ajouter »** et **« − Retirer »**, au début de la rangée de boutons (pour les écrans tactiles ; avec les tuiles affichées, seulement **+** et **−**) : avec « Ajouter » activé, un clic ajoute le fixture ou le retire, comme Ctrl+clic, et ce que vous tracez sur le plan est ajouté ; avec « Retirer », un clic ou un tracé retire de la sélection, comme avec Alt. Sur un groupe ou une sélection d’un groupe, « Ajouter » fait comme Ctrl+clic et « Retirer » retire ses fixtures de la sélection (l’isolement reste). Le plan le rappelle par un avis (« Mode ajout » ou « Mode retrait ») à côté de ses boutons de zoom. Un autre clic sur le bouton, ou sur l’avis, le désactive ; il n’est pas enregistré avec le show.
- **« Tout »** et **« Aucun »**, dans l’en-tête du panneau.
- **« Inverser »** : sélectionne ceux qui ne l’étaient pas.
- **½**, **⅓**, **¼** : garde un fixture sur deux, sur trois ou sur quatre.
- **◀ ▶** : décale la sélection vers la gauche ou vers la droite.
- **« Sélection ▾ »** : **« Ordre »** change l’ordre des fixtures sélectionnés, sans changer lesquels : « Inverser l’ordre », « De gauche à droite », « De droite à gauche », « Du fond vers l’avant », « De l’avant vers le fond », « Des extrémités vers le centre », « Du centre vers les extrémités » et « Par numéro ». **« Motifs »** en garde une partie : un sur deux, trois ou quatre, « Impairs (1er, 3e…) », « Pairs (2e, 4e…) », « Première moitié » ou « Seconde moitié ». Sans rien de sélectionné, les motifs prennent tous les fixtures dans l’ordre où on lit le plan (avec un groupe isolé, ceux de ce groupe). **« Sélection précédente »** et **« Sélection suivante »** parcourent les 20 dernières de la session. **« Par type »** choisit tous les fixtures d’une catégorie ou d’un modèle (avec « Ajouter » ou « Retirer » activé, il les ajoute ou les retire). **« Enregistrer comme groupe… »** en fait un nouveau groupe du Patch, dans leur ordre. Pendant que vous avancez avec PREV / NEXT, un anneau marque sur le plan ceux que vous parcourez.

**L’ordre compte** : l’ordre dans lequel vous sélectionnez les fixtures est celui que suivent les éventails, les FX et les Colour FX. Sur le plan 2D et sur les tuiles, chaque fixture sélectionné affiche son numéro d’ordre.

**Le plan en pleine page** : la page **Plan** est Programmer avec seulement ses fixtures sur le plan 2D, sur toute la largeur de la fenêtre : la même sélection, les mêmes groupes, la même ligne de commande et le même mot de passe. Pour donner des valeurs, revenez à Programmer (F3) : ce qui est sélectionné le reste. Elle est arrivée avec une mise à jour : elle est donc masquée dans le menu de la [barre d’onglets](index.md#la-barre-donglets) ; de là, vous l’ouvrez ou l’ajoutez à la barre. Un clic droit sur son onglet l’ouvre aussi dans une autre fenêtre, où elle ne sert qu’à regarder.

> **Conseil :** vous pouvez aussi sélectionner en tapant : `1 THRU 8` puis Entrée. Voir [la ligne de commande](programar.md#ligne-de-commande).

### Groupes de fixtures et sélections

Au-dessus des tuiles apparaissent les [groupes de fixtures](patch.md#groupes-de-fixtures) du Patch sous forme d’étiquettes rondes :

- **Clic** sur un groupe : sélectionne ses fixtures (avec le plan affiché, il l’isole aussi : voir [Isoler un groupe sur le plan](programar.md#isoler-un-groupe-sur-le-plan)). **Ctrl+clic** ou **Maj+clic** : les ajoute.
- L’étiquette s’allume quand tous ses fixtures sont sélectionnés. Au survol, vous voyez son numéro pour la ligne de commande (« GROUP 2 dans la ligne de commande »).
- Les **sélections** d’un groupe (parties ordonnées, avec leur icône) sélectionnent leurs fixtures dans leur ordre.
- Avec beaucoup de groupes, trois rangées d’étiquettes sont visibles et défilent avec la molette : **« Tous les groupes (N) »** les ouvre (jusqu’à la moitié du panneau) et **« Moins »** les replie. Les tuiles des fixtures restent ainsi visibles.

### Plan 2D

Le bouton de grille dans l’en-tête du panneau (« Plan 2D ») remplace les tuiles par le plan de scène :

- Un **clic** sur un fixture le sélectionne ; **Ctrl+clic** ou **Maj+clic** l’ajoute ou le retire ; **Alt+clic** le retire. Un clic qui ne touche aucun fixture prend le plus proche s’il est à moins d’un doigt (22 pixels) de son centre ; plus loin, dans le vide, il annule la sélection (avec Ctrl, Maj, Alt, « Ajouter » ou « Retirer », rien ne change).
- **Faites glisser** sur une zone vide du plateau pour sélectionner avec l’outil choisi au-dessus du plan. **« Rectangle »** numérote les fixtures dans le sens où vous le tracez : vers la droite, de gauche à droite, et vers la gauche, depuis la droite ; vers le bas, la rangée du fond d’abord, et vers le haut, celle de devant d’abord ; tracé nettement à la verticale, par colonnes. **« Lasso »** entoure les fixtures et les numérote comme on lit le plan (la rangée du fond d’abord, chacune de gauche à droite). **« Trait »** passe sur eux (il peut commencer sur un fixture) et les numérote dans l’ordre où vous les touchez. Pendant le tracé, ceux qui vont entrer sont marqués ; la sélection ne change qu’une fois, quand vous relâchez. Avec **Ctrl** ou **Maj** ils sont ajoutés à la sélection et avec **Alt** ils en sont retirés.
- Un **clic droit** sur un fixture (ou un doigt maintenu dessus ou tout près) ouvre son menu : son numéro, son nom, son adresse et son modèle, et **« Seulement celui-ci »**, **« Retirer de la sélection »**, **« Ceux de son type »** (tous ceux de son modèle, numérotés comme on lit le plan), **« Son groupe »** et **« Isoler son groupe »** (avec chaque groupe qui le contient ; « Son groupe » le sélectionne en entier, dans son ordre, et avec des groupes isolés seulement ses fixtures à l’intérieur).
- **« Étiquettes »**, au-dessus du plan, choisit ce qui est écrit sous chaque fixture : « Nom », « Numéro », « Adresse », « Numéro et nom », « Numéro et adresse » ou « Sans étiquettes ». C’est mémorisé ; le plan du Patch a le sien. Celles des fixtures très rapprochés sont masquées : zoomez pour les lire.
- La **molette** zoome ; faire glisser avec le **bouton droit** ou celui du milieu déplace la vue, et un double-clic avec ces boutons la recentre. **« Cadrer »**, à côté des boutons de zoom du coin, rapproche la vue de la sélection (sans sélection, du groupe isolé ou, s’il n’y en a pas, de toute la scène) ; un nouvel appui revient à toute la scène. Sur un écran tactile, **deux doigts** zooment et déplacent la vue. Faites glisser le **bord entre le plan et les commandes** pour l’élargir ou le rétrécir (double-clic : la largeur habituelle). Cet ordinateur mémorise la largeur, et si vous voyez les tuiles ou le plan.

Dans Programmer, le plan est toujours **en direct** : chaque fixture affiche sa couleur, son dimmer, son stroboscope (il clignote) et son gobo, ainsi que chaque pixel des barres et des matrices. Les fixtures se placent sur le [plan 2D du Patch](patch.md#plan-2d). Les effets spéciaux protégés portent leur bouclier et les fixtures parqués leur cadenas, comme dans le Patch. **« Vue de face »**, en bas à gauche, le montre comme le public le voit, avec les hauteurs : utile pour sélectionner les rangées d’un truss qui est au-dessus d’un autre.

### Isoler un groupe sur le plan

Avec le plan affiché, un clic sur un groupe l’**isole** et le **sélectionne en entier, dans son ordre** : les autres fixtures sont estompés et verrouillés sur le plan (ni un clic, ni le rectangle, le lasso ou le trait, ni la légende ne les sélectionnent, et le tracé peut commencer sur l’un d’eux), et à côté de la légende une étiquette indique quel groupe vous voyez et combien de fixtures il a. L’étiquette du groupe isolé a une bordure épaisse et un anneau. Sélectionner ne change pas la sortie (seulement avec « Surbrillance » activé, comme toujours).

- **Ctrl+clic** ou **Maj+clic** sur un autre groupe l’isole aussi et ajoute ses fixtures à la sélection : vous voyez les deux (« Seulement « Spots » et « Washes » · 8 fixtures »). Sur un groupe isolé, il sélectionne tout le groupe.
- Dans l’isolement, **« Tout »**, **« Inverser »**, **½ ⅓ ¼**, **◀ ▶** et PREV / NEXT sans rien de sélectionné ne touchent que ses fixtures. Sans groupe isolé, tout fonctionne comme toujours. Avec des groupes isolés, une **sélection** d’un groupe avec des fixtures de l’extérieur isole son propre groupe et ne sélectionne que ces fixtures ; **Ctrl+clic** dessus n’ajoute que ceux de l’intérieur (s’il n’y en a aucun, un message le dit). Une sélection avec des fixtures d’autres groupes termine l’isolement.
- Si vous sélectionnez un fixture de l’extérieur (avec la ligne de commande, `ALL` aussi, une palette, une cue ou un FX), l’isolement se termine tout seul : il ne cache jamais un fixture sélectionné.
- Pour terminer : un autre clic sur un groupe isolé, la **×** de l’étiquette ou **Échap** : avec des groupes isolés, le premier Échap les enlève et le second est « Tout arrêter » (le bouton « Tout arrêter » en haut fonctionne toujours et, pendant le fondu de « Tout arrêter en fondu », Échap arrête tout tout de suite). Cela se termine aussi en revenant aux tuiles, en ouvrant un autre show ou en retirant du groupe un fixture sélectionné ; un groupe supprimé ou vidé sort de l’isolement. La sélection reste comme elle était. Ce n’est pas enregistré avec le show.
- Dans les tuiles, un groupe sélectionne ses fixtures comme toujours, sans isoler.

## Le panneau Rapide

### Dimmer

Le fader **Dimmer** et les boutons **100%**, **75%**, **50%**, **25%** et **0%** donnent de l’intensité à la sélection. Sur un fixture à plusieurs dimmers, ils agissent sur son dimmer principal et sur ceux qui sont de la lumière (chaque tête, lampe, pixel ou fond), pas sur le flash d’un stroboscope, un effet, la fumée d’une machine à LED ni un contrôle de lampe.

### Couleur

Cliquez sur l’un des 16 échantillons, ou bougez **Teinte** et **Sat.** La couleur est mélangée sur les canaux RGB (la part de blanc va au canal blanc si le fixture en a un) ou CMY de chaque fixture. Pour les roues de couleur, utilisez leurs presets dans [Fonctions](programar.md#fonctions) › Couleur.

> **Conseil :** pour un éventail de dimmer, utilisez la ligne de commande : `@ 0 THRU 100` va de 0 % sur le premier à 100 % sur le dernier. L’éventail de position est dans [Fonctions › Position](programar.md#position-grille-xy-et-éventail).

## Fonctions

**Fonctions** affiche les canaux de la sélection par onglets : **Dimmer**, **Couleur**, **Position**, **Gobo**, **Faisceau**, **Focus** et **Autres**. Les onglets sans canaux dans la sélection sont désactivés.

Chaque canal est une carte avec son nom, sa valeur en %, un curseur et ses **presets** sous forme de boutons (avec leur couleur ou l’image de leur gobo si le profil les fournit). Cliquez sur un preset pour l’appliquer. La carte est marquée en orange quand le canal est dans le programmeur ; sa **×** le libère. Avec deux fixtures ou plus, le bouton **« Éventail »** de la carte (les flèches) répartit le canal sur la sélection, dans son ordre : choisissez **« Ouvert »**, **« En V »** ou **« Depuis le premier »**, comme pour la [position](programar.md#position-grille-xy-et-éventail), et bougez son curseur. Chaque fixture part de la valeur qu’il avait ; à 100 %, toute la course se trouve entre une extrémité et l’autre. Le curseur du canal déplace le centre et l’éventail reste ; appuyer de nouveau sur le bouton l’enlève. Les roues, les gobos et le shutter n’en ont pas ; sur un iris avec des pulsations, il ne parcourt que la partie qui ouvre et ferme.

Les canaux sont regroupés **par fonction**, pas par nom : « Red », « R » ou « Rouge » de fixtures différents sont le même contrôle, et de même pour dimmer, pan/tilt, CMY, roue de couleur, gobo, shutter, iris, zoom, focus, prisme… Chaque tête d’une barre garde ses canaux. Sur un fixture à plusieurs dimmers, celui qui va avec le dimmer des autres fixtures est son dimmer principal.

### Couleur : sélecteur et favoris

Dans l’onglet **Couleur**, le carré de gauche donne la teinte (d’un côté à l’autre) et la saturation (de haut en bas). Faites glisser la croix pour la placer, ou faites glisser ailleurs dans le carré pour un réglage fin. En dessous, vous choisissez comment elle se répartit : **« Une couleur »** pour toute la sélection ; **« Dégradé »**, d’une couleur sur le premier à une autre sur le dernier (appuyez sur « Premier » ou « Dernier » pour choisir celle que déplace la croix), ou **« Arc-en-ciel »**, toutes les teintes une fois, à partir de celle de la croix. L’ordre est celui de la sélection, et seuls comptent les fixtures qui mélangent RGB ou CMY, pas ceux à roue de couleur.

En dessous, **« Favoris »** : le **+** enregistre la couleur actuelle ; un clic sur un favori l’applique ; un clic droit le retire. Les favoris servent pour tous les shows.

### Position : grille XY et éventail

L’onglet **Position** ne bouge que le **pan** et le **tilt** (avec leurs canaux fins, en 16 bits). La rotation continue du pan ou du tilt et sa vitesse se trouvent dans **Autres**.

- Faites glisser la **croix** pour la placer, ou faites glisser ailleurs dans la grille pour un mouvement lent et fin.
- La barre de gauche est le **tilt** et celle du bas le **pan**.
- Avec plusieurs fixtures, chacun est un point sur la grille.
- **« Centrer »** met pan et tilt au centre.

À droite se trouve l’**Éventail** : il ouvre la position de la sélection, dans son ordre, chaque fixture à partir de là où il était.

- **« Ouvert »** : d’un bout à l’autre (le premier d’un côté, le dernier de l’autre, celui du milieu immobile).
- **« En V »** : les extrémités s’ouvrent et le centre reste immobile.
- **« Depuis le premier »** : le premier immobile et chacun un peu plus.
- **Pan** et **Tilt** : l’ouverture de chacun (de −100 à 100 % ; double-clic : à 0). À 100 %, les extrémités bougent d’une demi-grille.
- **« Sans éventail »** : les fixtures reviennent là où ils étaient.
- Le bouton **« Éventail »** sous la grille fait qu’un glissement sur celle-ci ouvre l’éventail au lieu de bouger : en travers, le pan ; de haut en bas, le tilt.

Si vous bougez ensuite la croix, le centre bouge et l’éventail est conservé. Si la position change par un autre moyen (une palette, une autre sélection, « Tout réinitialiser »), l’éventail revient à 0 et repart de là où sont les fixtures.

### Fixer : des lyres immobiles et les autres en mouvement

Le bouton **« Fixer »** sous la grille garde immobiles les lyres sélectionnées pendant qu’un mouvement (un [FX](programar.md#fx) de pan et tilt, un Move FX…) bouge les autres. Il s’enregistre avec la scène :

1. Sélectionnez les lyres qui ne doivent pas bouger. Il leur faut un pan ou un tilt dans le programmeur : la position où elles restent. Si un seul des deux a une valeur, l’autre continue de bouger.
2. Appuyez sur **« Fixer »**. Sur le plan 2D, elles portent un cadenas. Appuyez de nouveau pour les relâcher.
3. Enregistrez la scène ou mettez-la à jour.

Tant que cette scène joue, aucun mouvement de même priorité ou de priorité inférieure ne bouge ces lyres ; les autres suivent le mouvement que vous lancez. Pendant la programmation aussi : vous pouvez lancer un mouvement pour l’essayer. Un mouvement de priorité supérieure les bouge. Seuls le pan et le tilt sont fixés : les FX de dimmer, de couleur et les autres continuent sur elles.

Elles sont relâchées quand vous libérez la scène, avec son fondu, et quand vous en lancez une autre qui leur donne une position. Un mouvement enregistré avec sa propre position compte comme une autre position : lancé après, c’est lui qui commande. Le cadenas est enregistré dans les scènes statiques et les scènes de FX, pas dans les cues, les pas, les super scènes ni les palettes. **« Mettre à jour… »** et **« Enregistrer les modifications dans une scène »** ajoutent des cadenas mais n’en retirent pas : pour en retirer un, ouvrez la scène avec **« Modifier dans le programmeur »**, relâchez la lyre et appuyez sur **« Enregistrer le programmeur dans cette scène »**.

### Follow : viser un point

Le bouton **« Follow »** sous la grille remplace l’éventail par un plan de scène. Cliquez ou faites glisser dessus : **toutes les lyres sélectionnées visent ce point**, chacune avec son pan et son tilt, et une ligne relie chacune au point.

- **« Hauteur du point »** : 0 m est le sol ; montez-la pour viser, par exemple, le visage de la personne qui chante (1,6 m).
- Chaque lyre calcule son pan et son tilt d’après sa place sur le plan, sa hauteur, si elle est suspendue ou posée, et la direction vers laquelle elle regarde. Tout cela se règle dans [Patch › Plan 2D › « Hauteur et orientation »](patch.md#hauteur-et-orientation-follow).
- Quand vous faites glisser, chaque lyre prend le chemin le plus court depuis là où elle visait, sans faire le grand tour.
- Les valeurs restent dans le programmeur comme n’importe quel pan et tilt : enregistrez-les dans une scène, une cue ou une palette.
- En dessous s’affichent combien de lyres visent le point, lesquelles ne l’atteignent pas (elles restent au plus près possible), lesquelles n’ont pas la course de pan et de tilt dans leur définition (540° et 270° sont utilisés) et les scanners, qui ne bougent pas (leur miroir ne suit pas cette géométrie).
- Les inversions, les limites et la permutation de pan et tilt du [Patch](patch.md#limites) sont déjà prises en compte.

Si vous bougez la croix ou l’éventail, si vous appuyez sur « Centrer », ou si vous changez la sélection, le point disparaît.

> **Non testé avec du vrai matériel :** chaque fabricant oriente ses lyres à sa façon. Si l’une vise mal, ajustez son orientation ou inversez son pan ou son tilt dans « Hauteur et orientation ».

## Faders

**Faders** affiche chaque canal de la sélection sous forme de fader vertical, avec son nom, son groupe et sa valeur (0–255). Le bouton de liste ouvre ses **presets** (chacun avec sa plage à droite ; celui que le programmeur lui donne maintenant, coché) et la **×** le libère.

> **Conseil :** après avoir cliqué sur un fader ou un curseur, les flèches ↑ ↓ le bougent un par un et PgUp / PgDn dix par dix. Un double-clic le ramène à sa valeur de repos (normalement, zéro ; un master, à fond).

## Aveugle

Avec **« Aveugle »** actif, le programmeur modifie **sans rien envoyer aux projecteurs** : le plateau continue de montrer ce qui joue et vous préparez le look suivant. Le sous-titre prévient : « Aveugle : les projecteurs ne montrent pas ce que vous programmez ». Vous pouvez enregistrer comme d’habitude. Quand vous le désactivez, ce qui est dans le programmeur sort.

Avec la vue **« Plan 2D »**, le plan montre alors ce que vous programmez, avec ses FX en mouvement, et non ce qui sort : les fixtures que vous n’avez pas touchés apparaissent éteints. Le plan prend une bordure de la couleur des avertissements et le sous-titre dit « Aveugle : le plan montre ce que vous programmez, les projecteurs non ».

Pour voir ce que vous programmez dans un visualiseur, activez **« Avec « Aveugle », envoyer ce que vous programmez »** dans les [réglages d’une sortie réseau](salidas.md#plusieurs-sorties-et-réglages-du-réseau).

## Effets spéciaux protégés

Le programmeur n’envoie jamais un [effet spécial protégé](directo.md#effets-spéciaux-protégés) (un CO2, une flamme…) en sortie, même avec les effets armés :

- Sur une sélection qui mélange des effets protégés et d’autres fixtures, le programmeur ne leur donne rien : ni `@ FULL`, ni niveaux, couleurs, faders, « Localiser », « Beam on » ou « Beam off », palettes « Tout », FX ou macros. Leurs faders ne s’affichent pas, donc une scène enregistrée depuis cette sélection ne les contient jamais.
- Sur une sélection **d’effets protégés seulement**, les valeurs sont gardées pour que vous puissiez programmer une scène de CO2, mais elles ne sortent jamais, armées ou non. Le sous-titre dit « N canaux d’effets spéciaux : enregistrés, non émis », et leurs faders et cartes portent un bouclier rouge « non émis ». La scène que vous enregistrez les déclenche depuis le SHOW, un pad ou le téléphone avec les effets armés.
- Quand vous chargez une scène, un pas ou une cue avec un CO2, ses valeurs restent, et l’enregistrer de nouveau ne les perd pas. Ses FX sur des effets protégés sont gardés dans la scène, mais ne jouent pas dans le programmeur.
- « Snapshot » les laisse de côté, même pendant qu’ils se déclenchent ; « Surbrillance » ne les allume jamais. Les FX et les macros FX ne jouent jamais sur eux, et un message le dit (« 1 effet spécial protégé reste en dehors du FX »). Follow ne vise pas une lyre à flammes protégée sélectionnée avec d’autres fixtures.

## Surbrillance et localisation

Dans la barre de la ligne de commande :

- **« Surbrillance »** : la sélection à fond en blanc ouvert, par-dessus tout, pour voir de quels fixtures il s’agit. Ce n’est pas enregistré. Appuyez à nouveau pour l’enlever. Elle n’allume jamais les effets spéciaux protégés.
- **« Localiser »** : met la sélection à fond, en blanc ouvert, centrée et faisceau ouvert, **dans le programmeur** (ces valeurs-là sont enregistrées).
- **◀ ▶** (PREV / NEXT) : parcourt la sélection **un par un** : un seul fixture reste sélectionné et vous voyez où vous en êtes (« 2/8 »). **« Tous »** revient à toute la sélection (ALL). Sans rien de sélectionné, il parcourt tous les fixtures (avec des groupes isolés sur le plan, seulement les leurs).

## Palettes

Une **palette** garde une valeur d’intensité, de position, de couleur ou de faisceau pour chaque fixture, ou **tout** à la fois. Les scènes, les cues et les pas enregistrés avec une palette l’utilisent **par référence** : si vous mettez la palette à jour, ils changent tout seuls (les modifications en direct aussi).

Dans **Palettes**, il y a cinq colonnes : **Intensité**, **Position**, **Couleur**, **Faisceau** et **Tout**.

### Enregistrer une palette

1. Sélectionnez des fixtures et donnez-leur la valeur (par exemple, une couleur).
2. Dans la colonne **Couleur**, appuyez sur **« + Enregistrer »**.

La palette est créée avec un nom et un numéro (« Couleur 1 », COL 1). À partir de là, ce que vous enregistrez avec elle la suit.

### Palettes « Tout »

La colonne **Tout** enregistre d’un coup toutes les valeurs que la sélection a dans le programmeur (dimmer, couleur, position, gobos, zoom…), sauf les canaux de maintenance (lampe, reset). Elle est créée sous le nom « Tout 1 », PAL 1. Les valeurs qui venaient d’une autre palette (par exemple de POS 1) viennent alors de celle-ci : une palette ne garde pas d’autres palettes.

Appliquée, elle met tout cela. Sur un autre type de fixture, elle mélange sa couleur et le reste passe par attributs, comme les autres palettes. Dans la ligne de commande, c’est `PAL 1` (ou PALETA 1), car `ALL` et `TODO` sélectionnent déjà tous les fixtures.

### Palettes qui visent un point

Une palette de **Position** (ou **Tout**) enregistrée pendant que [Follow](programar.md#follow-viser-un-point) oriente les lyres garde aussi **le point**. Une cible sur la palette l’indique.

- Si vous changez la place d’une lyre sur le plan, sa hauteur, son orientation, sa course ou son inversion, ou si vous importez à nouveau le tableau avec un autre montage, la palette recalcule son pan et son tilt : les scènes, les cues et les pas qui l’utilisent visent toujours juste.
- Sur une lyre qui n’y a pas été enregistrée, elle vise le même point depuis sa place.
- Un message dit combien des lyres enregistrées dans la palette n’atteignent pas le point (elles restent au plus près), et la cible change de couleur.
- Si vous corrigez une lyre à la main et mettez la palette à jour, cette lyre reste comme vous la laissez et ne suit plus le point. Pour le déplacer, visez à nouveau avec Follow et choisissez **« Mettre à jour avec le programmeur »**.
- Les scanners et les effets spéciaux protégés ne bougent pas tout seuls.

### Utiliser une palette

Sélectionnez des fixtures et cliquez sur la palette : elle s’applique à la sélection. Une palette est marquée quand elle est appliquée à la sélection (plus nettement si elle l’est à toute la sélection). Sur un fixture qui n’a pas été enregistré dans la palette, elle utilise les valeurs d’un autre fixture du même type (réparties si c’est un éventail, voir plus bas) ou ses attributs : une couleur se mélange en RGB ou CMY, ou va à l’emplacement le plus proche de la roue de couleur.

Aussi : `COL 2`, `POS 1`, `BEAM 3`, `INT 4` ou `PAL 5` (celle de tout) dans la ligne de commande.

### Éventail dans une palette

Si vous enregistrez une palette avec des valeurs différentes sur chaque fixture (un éventail de position, une rampe de dimmer, un arc-en-ciel), la palette garde l’ordre dans lequel vous les avez sélectionnés. Quand vous l’appliquez à des fixtures qui n’ont pas été enregistrés, l’éventail **se répartit entre eux dans l’ordre de la sélection** : le premier prend les valeurs du premier enregistré, le dernier celles du dernier, et ceux du milieu, ce qu’il y a entre les deux. Pan, tilt, dimmer, couleurs et zoom passent en douceur ; les roues et les gobos prennent la valeur de l’enregistré le plus proche. Sur un autre type de fixture, la couleur est le mélange à sa place et le reste vient de l’enregistré le plus proche.

Chaque fixture garde sa place dans l’éventail, même si vous appliquez ensuite la palette avec une autre sélection. Les scènes, les cues et les pas enregistrés avec elle suivent la palette, et l’appliquer à nouveau donne les mêmes valeurs. Pour la répartir autrement, sélectionnez les fixtures dans le nouvel ordre et choisissez **« Répartir à nouveau sur la sélection »**. Sur un groupe du SHOW ou d’un mappage, elle se répartit dans l’ordre du groupe.

Une palette enregistrée sur un seul fixture de chaque type, ou avec les mêmes valeurs partout, fonctionne comme avant.

### Le menu d’une palette

Clic droit sur une palette :

- **« Appliquer à la sélection »**.
- **« Charger ses fixtures dans le programmeur »**.
- **« Répartir à nouveau sur la sélection »** : donne aux fixtures sélectionnés une nouvelle place dans l’éventail de la palette, dans l’ordre de la sélection. Ce qui les utilise change aussi.
- **« Mettre à jour avec le programmeur »** : ajoute ou change les valeurs du programmeur dans la palette. Les scènes qui l’utilisent changent aussi.
- **« Enregistrer par-dessus »** : l’enregistre à nouveau avec seulement ce qu’il y a maintenant.
- **« Renommer… »**, **« Changer son numéro… »** et **« Supprimer »** (les scènes gardent les valeurs).

Une icône de lien sur la palette indique que des scènes l’utilisent ; l’info-bulle dit combien, et sur combien de fixtures de plus elle est répartie.

> **Conseil :** les palettes peuvent être placées dans le [SHOW](show.md) (action « Une palette », ou une page entière avec la section [Palettes](show.md#palettes)), dans la [télécommande](remoto.md) et dans un [mappage](mapeos.md), sur leurs fixtures ou sur un groupe, comme modification en direct. Alt+clic sur une palette l’envoie au SHOW.

## FX

Un **FX** fait varier un paramètre de la sélection (le dimmer, le rouge, le zoom, pan et tilt ensemble…) autour de sa valeur dans le programmeur ou, s’il n’a pas de valeur, autour de ce qu’envoient les scènes en dessous. Il joue immédiatement et s’enregistre avec la scène. Un FX sans valeur de base reste au-dessus des scènes statiques de sa propre priorité, même si vous les lancez après, sauf sur les lyres [fixées](programar.md#fixer-des-lyres-immobiles-et-les-autres-en-mouvement). Sur un fixture à plusieurs têtes (une barre de pixels, un blinder à deux lampes), si le paramètre n’a pas de canal du fixture entier, toutes les têtes le font en même temps, comme une seule place de la vague.

Dans **FX**, il y a trois zones : les paramètres et les FX en cours à gauche, les contrôles du FX au centre et les macros à droite.

### Lancer un FX

1. Sélectionnez des fixtures.
2. Dans **Paramètre**, choisissez ce qu’il faut faire varier. Par défaut, c’est le dernier paramètre que vous avez touché. Ceux qui ont déjà un FX dans la sélection portent la marque « FX ». **Pan / tilt** et **Pan** ou **Tilt** font varier les mêmes canaux : en lancer un retire ces fixtures de l’autre.
3. Appuyez sur **« Lancer le FX »**, ou cliquez sur une **macro**.
4. Réglez les contrôles : le FX change en direct.

Les fixtures sans dimmer (RGB seul, RGBW…) ont aussi **Dimmer**, marqué « virtuel » : le FX atténue leur couleur comme le ferait un dimmer, toutes leurs têtes ensemble. Les macros d’intensité (chenillard, pulsation, stroboscope…) marchent aussi sur eux. Le CMY, les roues de couleur et les canaux dont l’option **Dimmer** est désactivée dans le Patch ne changent pas. C’est pour les FX seulement : le fader **Dimmer** du panneau Rapide et `@` ne trouvent toujours pas de dimmer sur ces fixtures.

Si un fixture a plusieurs dimmers à lui (un stroboscope avec son flash et une aura de couleur, un wash avec un dimmer de fond, une machine à fumée avec des LED), **Dimmer** est son dimmer principal, pas celui du flash, du fond ou de la fumée : on le reconnaît à son nom (« Master dimmer », « Dimmer », « Aura dimmer »…), même s’il n’est pas le premier canal. Les autres apparaissent en général dans **Paramètre** avec le nom de leur canal, chacun avec son propre FX. Les palettes d’intensité et les Colour FX qui agissent sur « Dimmer (valeur) » utilisent aussi le principal.

### Les contrôles du FX

- **La figure ou la forme** (le dessin de gauche, avec son nom) : cliquez dessus pour en choisir une autre. Pour pan/tilt, il y a **12 figures** (cercle, huit, carré, triangle, diamant, ligne de pan, ligne de tilt, diagonale, trèfle, lissajous, ballyhoo et croix). Pour le reste, la forme se choisit en trois parties : **« Forme »** (sinus, bosse, triangle, scie montante, carré, impulsion, carré inversé ou scie descendante), **« Côté »** de la ligne pointillée, qui est la valeur de base (« Au-dessus », « En dessous » ou « Des deux côtés »), et **« Sens »** (« Du premier au dernier » fixture ou « Du dernier au premier »). Les combinaisons qui n’existent pas sont désactivées, et un clic l’applique aussitôt, sans fermer. Si les fixtures sélectionnés n’ont pas tous la même forme, le nom indique « divers » et aucune n’est marquée : un clic sur n’importe laquelle, même celle qui est affichée, l’applique à tous. Au fond, ce sont toujours les **22 modes** d’avant (le numéro s’affiche en dessous), donc les shows et les macros jouent pareil. L’impulsion convient aux chenillards, avec un pas ; la scie « Des deux côtés » traverse la base.
- **Amplitude** (de 0 à 250 %). Pour pan/tilt, **« Amplitude pan »** et **« Amplitude tilt »** séparément.
- **Vitesse**, en BPM (double-clic sur le nombre : saisissez la valeur). **½** et **×2** la divisent ou la doublent. **« BPM du show »** lui fait suivre le tempo et le battement du show (un fader ou un rotatif de BPM du SHOW, ou un mappage de BPM ou de Tap) : les FX en « BPM du show », lancés à n’importe quel moment, vont sur le même battement que les chenillards et les scènes en mode BPM, et chaque appui sur Tap les y remet. Enregistré dans une scène FX, il suit à la place le rythme que vous tapez en appuyant sur le bouton de la scène, si elle en a un ([Direct](directo.md#rythme-dune-scène-à-pas)), et le panneau l’indique. **« Multiplicateur »** : de ×⅛ à ×8, avec ×⅙, ×⅓ et ×⅔ ; une valeur qui n’est pas dans la liste (d’un Move FX converti) s’affiche telle quelle.
- Pan/tilt seulement : **« Inverser le pan »**, **« Inverser le tilt »**, **« À l’envers »** et **« Rotation »** (0–359°).
- Seulement sur un FX de dimmer avec des fixtures sans dimmer : **« Dimmer virtuel »**, le niveau à partir duquel leur couleur est atténuée (0–100 %). Avec **« Auto »**, c’est celui des dimmers du même FX ou, s’il n’y en a pas, à fond. Déplacer le niveau le fixe ; le bouton d’à côté revient à « Auto ». La couleur du dessous (celle du programmeur, de la scène ou ce qu’envoient les scènes en dessous) est sa base, et un FX de couleur sur le même fixture s’y ajoute.

### Timing du FX

La façon dont le FX se répartit entre les fixtures :

- **Boutons de timing** (au-dessus des champs) : un clic remplit les champs ci-dessous. **« Ensemble »**, **« Vague »**, **« Pairs / impairs »**, **« Par 3 »**, **« Chenillard »**, **« Aléatoire »**, **« Du bord au centre »** (si la forme allait du dernier fixture au premier, elle va ensuite du premier au dernier), **« Du centre au bord »** (il prend aussi la forme du dernier fixture au premier), **« À l’envers »** (il inverse l’ordre ; avec « Du bord au centre », il échange le bord et le centre) et **« Cut / Doux »** (il échange le carré et le sinus, l’impulsion et la bosse). Celui qui correspond déjà au FX s’allume. Ils ne touchent ni à la vitesse, ni à l’amplitude, ni à la phase, ni à l’attente, ni à ce que chaque fixture a en propre (sa forme, son décalage et son délai), et ne changent rien tant que vous ne cliquez pas. Ceux qui changent la forme sont désactivés si tous les fixtures du FX ne sont pas sélectionnés, s’ils n’ont pas tous la même forme ou si le FX est lié à d’autres, et aussi si la forme n’a pas cette autre version : une scie n’a pas celle du dernier fixture au premier, et « Cut / Doux » n’échange que le sinus, le carré, la bosse et l’impulsion. « À l’envers » est aussi désactivé avec un ordre aléatoire ou « Par numéro », et si les fixtures sélectionnés sont dans des FX avec un autre regroupement ou un autre ordre. Au survol d’un bouton désactivé, il dit pourquoi. Pan/tilt n’a ni ceux-là ni « À l’envers » (la figure a le sien). Ils sont aussi dans l’éditeur d’une scène FX, dans Scènes.
- **« Sur le plan »** : la forme parcourt le plan 2D selon l’endroit où chaque fixture est accroché, et non selon l’ordre de votre sélection : **« D’un côté à l’autre »**, **« Depuis le centre »**, **« Autour »** (comme un phare) ou **« Spirale »**. Tant qu’il y a un motif, « Vague par X », « Pas par X », « Regroupement » et « Attente » sont désactivés, et « Ordre » n’a que « Sélection » et « Inversé », qui le retourne. Avec « Non », ou avec un bouton de timing autre que « À l’envers » et « Cut / Doux », le motif s’en va.
  - **« Répétitions »** (dans « Autour » et « Spirale », **« Bras »**) est le nombre de formes qui parcourent le plan à la fois, de 1 à 8. **« Largeur »** est la part du plan qu’occupe la forme ; le reste attend à la base. Avec **« Aller-retour »** (dans « D’un côté à l’autre » et « Depuis le centre »), elle revient par où elle est venue. **« Direction »** (dans « D’un côté à l’autre ») : 0° va de gauche à droite et 90°, du fond vers le public. Avec **« Vue de face »**, le motif suit la hauteur où chaque fixture est accroché et non sa profondeur : 90° va de haut en bas.
  - L’aperçu en dessous dessine les fixtures à leur place sur le plan. La croix est le centre du motif : faites-la glisser pour le déplacer ; un double clic la remet au milieu. « D’un côté à l’autre » n’a pas de centre.
  - La vitesse est celle d’un passage ou d’un tour entier, quel que soit le nombre de répétitions ; avec « Aller-retour », celle de l’aller et du retour. Si vous déplacez un fixture sur le plan, le FX qui joue le suit. Si les fixtures sont sur une seule rangée, « Autour » et « Spirale » la parcourent d’un côté à l’autre. Une barre à plusieurs têtes compte comme un seul point.
- **« Vague par X »** : la forme se répartit sur X fixtures (ou ensembles), chacun un peu plus tard.
- **« Pas par X »** : un fixture (ou ensemble) après l’autre, X à la fois.
- **« Regroupement »** : « Non », « Tous les X », « Blocs de X », « Diviser en X » (X parties, d’un fixture d’écart au plus), « Du bord au centre » ou « Par groupe » (de fixtures).
  - **« Du bord au centre »** réunit le premier et le dernier fixture, puis le deuxième et l’avant-dernier, et ainsi jusqu’au centre : la vague ou le pas va du bord au centre. X est le nombre de fixtures de chaque ensemble, la moitié de chaque bout (avec 2, le premier avec le dernier). Il n’inverse rien ; pour un miroir, voir [« Le miroir »](programar.md#le-miroir). Il est enregistré comme l’ancien « Miroir », donc les shows d’avant sonnent pareil.
  - **« Par groupe »** utilise les groupes du Patch qui répartissent les fixtures du FX sans se chevaucher. Un groupe qui les contient tous ne compte pas (par exemple, un avec tous les beams à côté des groupes de chaque rangée). S’ils peuvent se répartir de plusieurs façons, celle qui donne le plus de groupes l’emporte, puis celle qui laisse le moins de fixtures seuls, puis celle aux groupes les plus petits et, enfin, l’ordre des groupes dans le Patch. Un fixture qui n’est dans aucun de ces groupes forme un ensemble à lui seul. « Par fixture » montre le groupe de chacun.
- **« Ordre »** : « Sélection », « Inversé », « Aléatoire » (avec un bouton pour un autre ordre aléatoire), « Par numéro » (par les numéros de fixture du Patch) ou « Aléatoire espacé » : au hasard, mais avec « Pas par X » il n’allume pas en même temps deux fixtures proches sur le plan 2D, ni l’un juste après l’autre, tant qu’il y a de la place. Avec « Vague par X », ils se chevauchent et des voisins peuvent être allumés en même temps ; avec « Par groupe », seul l’ordre des groupes est aléatoire. « Regroupement » dit combien s’allument en même temps (« Blocs de X » : X ; « Diviser en X » : un sur X). Si aucun n’est sur le plan, c’est comme s’ils étaient en ligne, dans l’ordre de la sélection.
- **« Attente »** : temps à la base après chaque passage. En « BPM du show », le passage avec son attente dure le nombre entier de battements le plus proche (au moins le passage sans attente), donc chaque passage commence sur un battement. Hors du battement du show (vitesse propre ou rythme tapé), un changement de vitesse, de BPM ou de multiplicateur continue là où il en est dans le passage ; sur le battement du show, un nouveau multiplicateur le remet sur le battement.
- **« Phase »**.

Pour un décalage ou un délai propre à chaque fixture, voir [« Par fixture »](programar.md#décalage-et-délai-par-fixture).

En dessous, un aperçu animé dessine chaque fixture tel qu’il bouge : pendant que le FX joue, là où il en est vraiment, avec la vitesse de mouvement du SHOW et ses délais.

### FX en cours, lier et arrêter

- **« FX en cours (N) »** liste les FX du programmeur. Un clic sélectionne ses fixtures et son paramètre ; la **×** arrête tout le FX, avec les FX liés à lui, sans changer la sélection.
- **« Lier »** : les FX liés partagent la vitesse et le timing, tournent sur la même horloge et s’arrêtent ensemble. Un FX que vous liez plus tard se place là où en sont ceux déjà liés. « Lier » le joint au groupe de liaison d’un autre FX de la sélection ou, s’il n’y en a pas, au dernier que vous avez lié ; une macro avec plusieurs FX liés forme un groupe à elle, à part des vôtres. Avec plusieurs groupes, « FX en cours » montre le numéro de chacun. La vitesse de mouvement du SHOW s’applique à tout le groupe d’un FX de pan/tilt.
- **« Arrêter »** retire les fixtures sélectionnés du FX (avec tous, le FX entier) et aussi des FX liés à lui ; un FX lié sur d’autres fixtures continue (la **×** de « FX en cours » arrête tout) ; **« Arrêter tous les FX »** les arrête tous.
- Un nouveau FX démarre sur l’horloge de ce qui joue déjà. Sur des fixtures qui viennent d’un FX en cours du même paramètre (une macro sur une partie de celui-ci), il reprend là où en était ce FX. Sur d’autres fixtures, si un autre FX du paramètre tourne à la même vitesse et avec le même multiplicateur, il se place là où en est celui-ci : ainsi « Inverser le pan » sur un second groupe donne un miroir en phase. Un FX avec des délais part de 0.

« Tout réinitialiser » retire aussi les FX du programmeur. « Tout arrêter » de la barre du haut ne les retire pas : ce sont des modifications en direct.

### FX propres à chaque fixture

Un FX reste **un seul FX** même si vous changez une partie de ses fixtures. Si vous ne sélectionnez que certains des fixtures d’un FX et que vous changez la **forme, la taille, le sens (« À l’envers »), les inversions, la rotation ou la phase**, le changement est **propre à ces fixtures**, sur la même horloge : ils restent synchronisés avec les autres. La **vitesse et le timing** concernent toujours tout le FX.

- Le panneau prévient : « Ce FX est aussi sur d’autres fixtures… ».
- Avec tous ses fixtures sélectionnés, le changement s’applique à tout le FX.
- Si les fixtures sélectionnés ne font pas tous la même chose, **« Inverser le pan »**, **« Inverser le tilt »** et **« À l’envers »** s’affichent à moitié (avec une demi-barre de couleur en bas) et un clic les active sur tous ; la figure ou la forme, l’amplitude, la rotation et la phase indiquent « divers ».
- Si vous sélectionnez des fixtures qui n’étaient dans aucun FX du paramètre, ils rejoignent le FX (le premier, s’il y en a plusieurs), chacun à sa place selon son numéro de fixture. Si la sélection couvre plusieurs FX du même paramètre (par exemple, un par rangée), le panneau le dit (« La sélection couvre N FX ») et un changement va à chacun : chaque FX garde sa vague et son miroir. **« Fusionner en un FX »** les réunit en un seul, sur l’horloge du premier : chaque fixture garde sa forme, mais pas sa place dans la vague de son FX.
- Dans « FX en cours », vous voyez combien de fixtures ont quelque chose en propre (« N propres »).
- **« Comme les autres »** retire ce qui est propre aux fixtures sélectionnés : ils refont la même chose que le FX.

### Décalage et délai par fixture

Sous les contrôles d’un FX en cours, **« Par fixture »** (dépliez-le avec sa flèche) liste ses fixtures dans l’ordre du FX : numéro, nom, sa place dans la vague ou dans le pas (avec « Regroupement : Par groupe », aussi le groupe de son ensemble), et deux champs que vous changez à la main. Les fixtures sélectionnés sont mis en évidence. Un changement s’applique tout de suite, sur la même horloge.

- **« Décalage »** (0–1440°) : de combien il va derrière les autres dans la vague. 360° est un cycle entier et, dans un FX avec pas, une place. Il s’ajoute à la vague et à la phase.
- **« Délai »** (jusqu’à 60 s) : combien de temps plus tard il fait le FX. Quand le FX démarre (sa scène ou sa cue démarre, ou un nouveau FX dans le programmeur), il attend ce temps à la base, donc les fixtures démarrent l’un après l’autre. Ensuite il reste ce temps derrière. Il est en secondes même quand le FX suit le BPM du show ; pour suivre le tempo, utilisez le décalage.
- **« Répartir le décalage… »** et **« Répartir le délai… »** demandent la valeur du dernier et répartissent à partir de 0 entre les fixtures sélectionnés, dans l’ordre du FX.
- **« Sans décalage ni délai »** les retire des fixtures sélectionnés.
- **« Réordonner par numéro »** met les fixtures du FX dans l’ordre de leurs numéros du Patch, par exemple si l’un s’est retrouvé à la fin d’une rangée. Leurs places dans la vague et leurs jumeaux du miroir suivent cet ordre.

Changer la phase ou le timing les conserve, et « Comme les autres » n’y touche pas. Ce n’est pas la même chose que la phase propre de certains fixtures : cette phase remplace celle du FX ; le décalage s’y ajoute. Si vous mettez un délai plus long que le temps depuis lequel le FX tourne, ce fixture attend à la base jusqu’à l’atteindre. Le décalage et le délai sont enregistrés avec la scène ou la cue.

### Le miroir

Si les fixtures avec leur propre pan inversé (ou qui vont à l’envers, ou avec leur propre tilt inversé) sont **tous dans une moitié** du FX, chacun suit la vague de son jumeau de l’autre côté, et la vague sort donc aussi en miroir. Le panneau l’indique par « Miroir : … ».

Exemple avec 6 beams en cercle avec vague :

1. Sélectionnez les 6, choisissez **Pan / tilt**, appuyez sur **« Lancer le FX »**, figure **Cercle** et **« Vague par X »** sur « Tous ».
2. Sélectionnez seulement les 3 derniers et activez **« Inverser le pan »**.

Les 3 derniers bougent en miroir des 3 premiers et suivent la vague du 3e, du 2e et du 1er : un miroir synchronisé, avec n’importe quelle figure. **« À l’envers »** ne donne un miroir que sur les figures symétriques en pan (cercle, carré, triangle, diamant, trèfle et ligne de pan) ; sur un huit, une diagonale, un lissajous, une ligne de tilt, un ballyhoo ou une croix, chaque fixture à l’envers monte quand son jumeau descend, et le panneau n’indique pas « Miroir ». Si vous inversez un fixture sur deux (2, 4 et 6), ce n’est pas un miroir : chacun garde sa place dans la vague.

L’inversion du pan ou du tilt du Patch (dans [« Limites »](patch.md#limites)) est une correction physique, pour des lyres suspendues à l’envers ou tournées : elle les fait bouger comme les autres, donc elle ne compte pas pour le miroir du FX. Le miroir se fait dans le FX.

Un FX n’a qu’un miroir, entre ses deux moitiés. Pour un miroir dans chaque rangée, avec une vague dans chaque rangée, faites un FX par rangée et liez-les (**« Lier »**) : chacun avec sa vague et sa moitié inversée, tous sur la même horloge.

### Macros FX

À droite, les **macros FX** d’usine par catégories : **Position** (cercle, cercle en vague, huit, ballyhoo, balayage pan, cancan, pan en miroir, carré, triangle, trèfle, diamant, huit vertical, vague de tilt, dents de scie de tilt, cercle en miroir, croisés, éventail qui respire, zigzag, tilt et lumière), **Intensité** (vague de dimmer, chenillard, aléatoire, pulsation, respiration, stroboscope, du bord au centre, pairs / impairs, vague en cut, vague en dents de scie, du centre au bord, chenillard depuis le centre, trois par trois, stroboscope aléatoire, aléatoire espacé, chenillard soustractif, vague soustractive), **Couleur** (arc-en-ciel, rouge / bleu, feu, cyan / magenta, couleurs en cut, flash blanc) et **Faisceau** (zoom, iris, focus, vague de zoom, chenillard d’iris). Un clic applique la macro à la sélection. « Pan en miroir » inverse le pan de la seconde moitié de la sélection : un miroir avec n’importe quel nombre de têtes ; « Cercle en miroir » fait tourner la seconde moitié dans l’autre sens, « Croisés » inverse le pan d’une tête sur deux et « Éventail qui respire » ouvre et ferme les têtes depuis le centre. « Tilt et lumière » monte la lumière de chaque tête avec son tilt : allumée à un bout, éteinte à l’autre (seulement sur les fixtures qui bougent). Celles d’intensité à partir de « Pairs / impairs », « Couleurs en cut », « Flash blanc » et « Chenillard d’iris » arrivent avec « BPM du show » activé : elles vont au tempo du show, et le multiplicateur dit combien de cycles elles font à chaque battement ; celles de mouvement gardent leur propre vitesse. « Chenillard soustractif » et « Vague soustractive » baissent la lumière que chaque fixture a déjà : montez d’abord son dimmer, sinon elles ne se voient pas (un dimmer à 0 dans le programmeur, comme celui que laisse une autre macro, passe à fond). « Flash blanc » met en blanc un fixture après l’autre par-dessus sa couleur. Avec des PAR RGB et des têtes CMY ensemble, « Arc-en-ciel », « Couleurs en cut » et « Flash blanc » font une seule vague ou un seul chenillard sur toute la sélection. Celles de couleur, sauf « Flash blanc », éteignent ce qu’elles ne font pas varier : le blanc, l’ambre et l’UV (et le jaune dans cyan / magenta), pour qu’un blanc en dessous ne les rende pas pastel ; « Arc-en-ciel », « Couleurs en cut » et « Flash blanc » font aussi varier le cyan, le magenta et le jaune des têtes CMY, jamais le cyan d’un fixture qui a du rouge, du vert et du bleu. Une macro retire les FX de ce qu’elle met à une valeur sans le faire varier (le bleu de « Couleurs en cut » quand on met « Feu »), et une de position remplace tout le mouvement.

En haut, **« Rechercher… »** filtre par le nom, sans tenir compte des majuscules ni des accents (« cerc » trouve « Cercle », « Cercle en vague » et « Cercle en miroir ») ; **Échap** vide la recherche et rend le clavier à la ligne de commande. Dessous, les boutons choisissent les macros affichées : **« Toutes »**, **« Favorites »**, **« Position »**, **« Intensité »**, **« Couleur »**, **« Faisceau »**, **« Tout paramètre »**, **« Sur le plan »**, **« Les miennes »** et **« Ce show »**. Dans une fenêtre étroite, ils deviennent un seul bouton avec la catégorie, qui ouvre la liste. Si rien ne correspond, le panneau l’indique, et **« Rechercher dans toutes »** cherche la même chose dans « Toutes ».

- **Clic** sur une macro : elle va sur la sélection, comme expliqué plus haut. **Maj+clic** : elle s’ajoute **par-dessus** : aucun FX de la sélection ne s’en va (ni pour une valeur ni pour le mouvement) ; seul est remplacé, sur les mêmes fixtures, un FX du même paramètre, et un FX « Pan / tilt » par un FX de pan ou de tilt, ou l’inverse (ils passent par les mêmes canaux).
- Quand la souris passe sur une macro, son dessin devient 8 points qui font ce qu’elle ferait : ils s’allument comme une macro d’intensité, prennent les couleurs d’une macro de couleur ou bougent comme une macro de position. Seulement tant que la souris est dessus, et sans rien envoyer aux fixtures. Une macro avec un motif « Sur le plan » dessine, au lieu des 8 points, les fixtures sélectionnés à leur place.
- **« Tout paramètre »** : sinus, bosse, scie montante, scie descendante, triangle et impulsion, sur le paramètre choisi à gauche (le dimmer, le rouge, le zoom…). Sur le pan ou le tilt seuls, elles arrivent avec une taille plus petite. Avec **Pan / tilt**, elles sont grisées : choisissez un autre paramètre ; la souris dessus, elles disent pourquoi.
- **« Sur le plan »** : onze macros qui parcourent le plan 2D selon l’endroit où chaque fixture est accroché : spirale, explosion, implosion, anneaux, aller-retour, balayage, du fond vers l’avant, diagonale, phare, hélice et arc-en-ciel en spirale. Ici, les cases sont plus grandes et bougent toutes seules, sans la souris : chacune dessine les fixtures sélectionnés à leur place (vus de dessus, le public en bas) et montre ce qu’elle ferait, sans rien leur envoyer. Sans sélection, elle dessine une scène d’exemple ; avec plus de 100 fixtures, une partie seulement. Elles vont sur le paramètre choisi à gauche, au tempo du show. Le dimmer va du noir au plein ; un autre paramètre part de la valeur qu’il a dans le programmeur (s’il n’en a pas, le dessin prend la valeur par défaut du canal) et, si elle dépasse la moitié sur la plupart des fixtures, l’effet descend au lieu de monter. Sur le pan ou le tilt seuls, elles arrivent avec une taille plus petite, et avec **Pan / tilt** elles sont grisées. « Arc-en-ciel en spirale » va toujours sur la couleur. Vous pouvez ensuite changer le motif, la largeur ou le centre dans « Sur le plan » du FX.
- **« Ce show »** : les scènes FX du show ouvert, comme des macros : un clic les met sur la sélection. Elles ne se modifient pas d’ici ; **Dupliquer dans « Les miennes »** en fait une copie à vous.
- **« Favorites »** : celles marquées d’une **★** dans leur menu, dans l’ordre où vous les avez marquées. Elles sont propres à cet ordinateur et valent pour tous les shows.

Un clic droit sur une macro, son **⋯**, ou un appui long dessus (du doigt ou de la souris) ouvre son menu : **« Favorite »** (pas sur celles de « Ce show ») ; **« Changer la forme »**, qui met la forme de la macro (la figure avec sa rotation et ses inversions de pan et de tilt, ou le mode) sur les FX de son paramètre dans la sélection et garde le reste (la vitesse, la taille, le timing, la phase et, de chaque fixture, sa taille, son inversion, son décalage et son délai ; un dimmer à 0 passe à fond quand le FX ne fait plus que baisser la lumière, et un dimmer à fond revient à la valeur de la macro quand il ne fait plus que la monter ; sans FX sur ce paramètre, elle est grisée et dit pourquoi) ; et **Dupliquer dans « Les miennes »**, une copie à vous (« … (copie) »). Sur les vôtres, en plus : **« Mettre à jour avec le programmeur… »** (il demande d’abord : la macro prend les FX du programmeur et garde son nom et sa place parmi les favorites), **« Renommer »**, **« Exporter… »** (celle-là seulement) et **« Supprimer »**.

Le **⋯** du haut : **« Exporter mes macros… »** enregistre toutes les vôtres dans un fichier `.dtcfxlib`, pour un autre ordinateur ou pour les partager, et **« Importer des macros… »** les ajoute dans « Les miennes ». Un fichier qui n’est pas une bibliothèque de macros FX ne change rien, et un avis l’indique. « Les miennes » garde jusqu’à 1000 macros : une importation qui les dépasserait ne change rien non plus, et à 1000 aucune autre n’est enregistrée ni dupliquée. Si une macro du fichier est une autre version d’une des vôtres, il demande : **« Remplacer »**, **« Garder les deux »** (celle du fichier entre avec « (2) »), **« Ignorer »** ou **« Annuler »** (rien n’entre) ; **« Pareil pour les autres »** répond pour toutes. À la fin, il dit combien il en a ajouté, remplacé et ignoré.

**« Enregistrer comme macro… »** enregistre les FX du programmeur comme une macro à vous, dans **« Les miennes »**, pour tous les shows. Deux FX du même paramètre (un cercle sur certains fixtures et un huit sur d’autres) entrent en un seul, chaque fixture avec le sien ; s’ils n’allaient pas à la même vitesse ou avec le même timing, la macro garde ceux du premier et l’indique.

Une macro à vous garde ce que faisait chaque fixture du FX, selon sa place dans le FX (l’ordre dans lequel vous les avez sélectionnés) :

- ses valeurs de base : un éventail de positions, des couleurs différentes ;
- ce qu’il faisait à sa façon : la forme, la taille, le sens, les inversions (un miroir) ;
- son décalage et son délai.

Quand vous l’appliquez, le premier fixture sélectionné reçoit ce qu’avait le premier, le deuxième ce qu’avait le deuxième, et ainsi de suite. Avec plus ou moins de fixtures, le premier et le dernier reçoivent ce qu’avaient le premier et le dernier, et ceux du milieu se répartissent : les éventails, les délais et les moitiés s’étirent, et le miroir reste un miroir. Ce qui se répète tous les 2 ou 3 fixtures (un sur deux à l’envers, deux couleurs alternées) se répète de même sur n’importe quel nombre de fixtures. Les roues de couleurs et de gobos, le prisme et le shutter ne se répartissent pas : chaque fixture prend la valeur de la place la plus proche. Si tous avaient les mêmes valeurs et rien à leur façon, la macro sert pour n’importe quelle sélection, comme celles d’usine. Les macros enregistrées fixture par fixture portent la marque **1·2·3** ; passez la souris dessus pour voir combien de fixtures elles avaient.

**« Macro FX sur un groupe… »**, dans les propriétés d’un bouton du [SHOW](show.md#boutons) et dans un [mappage](mapeos.md) qui lance une scène, met une macro sur un groupe de fixtures sans passer par le programmeur : choisissez le groupe et cliquez sur la macro. Elle crée une scène FX normale dans le dossier « Macros FX », au nom de la macro et du groupe, et le bouton ou le mappage la lance déjà. Ce que vous avez dans le programmeur ne change pas. Les fixtures sont ceux du groupe à ce moment-là : si vous changez le groupe ou la macro ensuite, la scène reste telle quelle. Sa taille, sa phase et sa vitesse se changent en direct avec un fader ou un rotatif.

## Ligne de commande

La ligne de commande fonctionne comme celle d’une console. Quand vous ouvrez Programmer, elle reçoit le clavier : tapez et appuyez sur **Entrée**. À côté, vous voyez ce qu’elle a fait, ou pourquoi elle ne comprend pas.

| Commande | Ce qu’elle fait |
|---|---|
| `1 THRU 8` | Sélectionne les fixtures 1 à 8 (aussi `1 > 8` ou `1 / 8`). `8 THRU 1`, dans l’ordre inverse. |
| `1 + 3 - 2` | Ajoute et retire. `1,3,5` équivaut à `1 + 3 + 5`. Commencer par `+ 5` ou `- 5` modifie la sélection existante. |
| `GROUP 2` | Le groupe de fixtures 2 (dans l’ordre du Patch). `GROUP 1 THRU 3` : les groupes 1 à 3. |
| `ALL` | Tous les fixtures, par ordre de numéro (après NEXT / PREV, revient à toute la sélection). |
| `@ 50` | Dimmer à 50 %. `@ 5` vaut 50 % (un seul chiffre compte en dizaines). |
| `@ FULL` / `@ OUT` | Dimmer à fond ou à zéro. `@ @` met aussi à fond. |
| `@ 0 THRU 100` | Éventail de dimmer, de 0 % sur le premier à 100 % sur le dernier. |
| `@ + 10` / `@ - 10` | Monte ou baisse le dimmer de 10 %. |
| `POS 1`, `COL 2`, `BEAM 3`, `INT 4`, `PAL 5` | Applique la palette de position, de couleur, de faisceau, d’intensité ou « Tout » qui porte ce numéro. |
| `LOCATE` | Localiser. |
| `HIGHLIGHT` | Surbrillance (bascule). |
| `NEXT` / `PREV` | Un par un dans la sélection. |
| `REL` | Libère les modifications de la sélection. |
| `CLEAR` | Vide le programmeur. |
| `@ 50 TIME 3` | Y arrive en 3 secondes. `TIME 3` règle la **« Durée »** de l’en-tête ; `TIME 0` l’enlève. |
| `5 THRU 8 COPY 1 THRU 4` | Les fixtures 5 à 8 prennent les valeurs et les FX que 1 à 4 ont dans le programmeur. |
| `UNDO` / `REDO` | Annule ou rétablit la dernière modification du programmeur. |

Les commandes s’enchaînent : `1 THRU 4 @ FULL COL 2` sélectionne, met le dimmer à fond et applique la palette de couleur 2.

Les mots sont aussi acceptés en espagnol : HASTA, GRUPO, TODO, LLENO, TOPE, CERO, INTENSIDAD, POSICION, COLOR, HAZ, PALETA, LIMPIAR, RESALTAR, LOCALIZAR, SIGUIENTE, ANTERIOR, LIBERAR, TIEMPO, DESHACER, REHACER, IR, ATRÁS, GRABAR, ACTUALIZAR, ELIMINAR… et en abrégé : THR, FL, GRP (ou G), CLR, LOC, HI, SIG, ANT, REL.

### Commandes de cuelists

Elles agissent sur la **cuelist sélectionnée** : celle du playback sélectionné, celle que vous avez ouverte dans Scènes ou la dernière que vous avez créée.

| Commande | Ce qu’elle fait |
|---|---|
| `GO` | La cue suivante. |
| `BACK` | La cue précédente. |
| `GO CUE 3` | Saute à la cue 3. |
| `CUE 3` | Charge la cue 3 dans le programmeur (ce qu’on voit sur scène à cette cue) pour la modifier. |
| `REC` | Enregistre la cue suivante. `REC CUE 2.5` enregistre la cue 2.5 (entre la 2 et la 3). |
| `UPD` | Met à jour la cue chargée dans le programmeur ou, s’il n’y en a pas, celle qui joue. `UPD CUE 4`, la cue 4. |
| `DELETE CUE 4` | Supprime la cue 4 en gardant l’aspect des suivantes. |
| `PB 3` | Sélectionne le playback 3 de la page actuelle (et sa cuelist). |

Si une commande s’arrête à mi-chemin (par exemple, la palette n’existe pas), ce qu’elle a déjà fait reste fait, et seule la partie à corriger reste dans la ligne.

### Historique et clavier à l’écran

- **↑ ↓** parcourent les dernières commandes.
- **Échap** vide la ligne (avec la ligne vide, Échap équivaut à « Tout arrêter » ; avec des groupes isolés sur le plan, le premier termine l’isolement ; pendant le fondu de « Tout arrêter en fondu », Échap arrête tout tout de suite, même avec du texte saisi).
- Le bouton du **pavé** ouvre un clavier à l’écran pour les écrans tactiles, avec les chiffres, THRU, @, FULL, OUT, GROUP, INT, POS, COL, BEAM, PAL, HIGHLIGHT, REL, CLEAR, NEXT, PREV, ALL, LOCATE, CLR et les touches de cuelists (CUE, le point décimal, REC, UPD, GO, BACK, DELETE, PB). CLR vide la ligne, CLEAR le programmeur. Il reste ouvert pendant que vous choisissez des fixtures.

## Enregistrer

### La fenêtre « Enregistrer »

Appuyez sur **« Enregistrer… »** :

1. Dans **Enregistrer dans**, choisissez :
   - **« Nouvelle scène »** : une scène statique ou, si le programmeur contient des FX, une scène FX avec ses valeurs de base et ses FX.
   - **« Nouvelle cuelist »** : le programmeur devient la cue 1 d’une nouvelle cuelist. Avec **« La mettre sur le premier playback libre »** coché, elle apparaît aussi dans Playbacks.
   - **Une cuelist existante** : le programmeur est enregistré comme une de ses cues. La cuelist sélectionnée est choisie par défaut.
2. Tapez le **Nom** (et, pour une cue, le numéro dans **Cue** : vide, le suivant ; `2.5` va entre la 2 et la 3).
3. Pour une nouvelle scène ou cuelist : **« Ajouter au groupe »** (ou « Aucun groupe ») et **« Priorité (0-10) »**.
4. Pour une cue : **« Cette cue seulement (ce qu’elle change ne passe pas aux suivantes) »** et **« Toutes les valeurs (cue bloc) »** (aussi les valeurs égales à ce dont elle hérite, pour qu’elle reste identique quoi que fassent les cues précédentes). Si le programmeur contient plus d’un type d’attribut, **« Quoi enregistrer »** permet de n’en choisir que certains : **Intensité**, **Couleur**, **Position**, **Faisceau** et **FX** (les FX sans les valeurs de leur canal, qui vont avec leur attribut). À l’ouverture de la fenêtre, tout est coché. Si vous n’enregistrez ou ne mettez à jour que certains attributs, le programmeur n’est pas vidé et garde le reste.
5. Appuyez sur **« Enregistrer »** (ou « Enregistrer la cue N »).

Une cue ne garde que ce que le programmeur change par rapport à ce que les cues précédentes laissent sur scène. Si le numéro de cue existe déjà, le programme demande quoi faire : **« Fusionner »** (le programmeur entre dans la cue), **« Remplacer »** (la cue ne garde que ce qui vient du programmeur ; son nom et ses temps restent) ou **« Insérer après »** (une nouvelle cue entre celle-ci et la suivante).

**« Vider le programmeur après l’enregistrement »** vide le programmeur après chaque enregistrement et chaque mise à jour. L’option est mémorisée.

### Snapshot

Le menu **« Snapshot »** contient :

- **« Enregistrer les modifications dans une scène »** : met les valeurs du programmeur dans une scène statique existante. Les FX n’y entrent pas (une scène statique n’en a pas) et un avertissement l’indique ; pour les garder, utilisez **« Enregistrer… »**.
- **« Tout ce qui sort, dans une nouvelle scène… »** : tout ce que montrent les projecteurs maintenant (scènes, modifications en direct et le mixeur, sans le grand master) devient une nouvelle scène statique, sur chaque fixture allumé. Si « Surbrillance » est active, il faut d’abord la désactiver (« Désactiver la surbrillance »). Les effets spéciaux protégés restent en dehors, même s’ils se déclenchent.
- **« Seulement les modifications, dans une nouvelle scène… »** : aussi avec des FX (la nouvelle scène est une scène FX).

### Modifier des scènes et des cues

- **Une scène statique ou FX** : depuis Direct ou Scènes, **« Modifier dans le programmeur »** la charge dans le programmeur. Changez ce que vous voulez puis, dans [Scènes](escenas.md), appuyez sur **« Enregistrer le programmeur dans cette scène »**.
- **Une cue** : quand vous la chargez (double-clic sur la cue dans Scènes, « Charger », ou `CUE 3`), une barre « Modification de la cue 3 de « Chanson 1 » » apparaît. Changez les valeurs et appuyez sur **« Mettre à jour ▾ »** : **« Mettre à jour la cue 3 (se propage aux suivantes) »** ou **« Cette cue seulement (les suivantes gardent leur aspect) »**. La **×** arrête la modification de la cue (le programmeur garde ses valeurs). **« Seulement certains attributs… »** ne met dans la cue que ceux que vous choisissez (la couleur, par exemple), et le reste de la cue ne change pas.

### Mettre à jour ce qui est en cours

Pendant un show, changez ce que vous voulez dans Programmer et appuyez sur **« Mettre à jour… »**, dans l’en-tête. Une fenêtre liste ce qui est en cours et contient certains des canaux ou des FX que vous avez changés :

- **Les scènes** statiques et FX, avec le groupe qui les joue.
- **La cue en cours** de chaque cuelist. Si vous cochez une cue, **« Ces cues seulement (les suivantes gardent leur aspect) »** apparaît ; sans cette option, le changement se propage aux cues suivantes.
- **Les palettes** d’où viennent ces valeurs. Quand vous en mettez une à jour, toutes les scènes et cuelists qui l’utilisent changent ; la fenêtre dit combien il y en a.

Ce que montrent les projecteurs maintenant est coché. Ce qui est sous une autre scène indique « une autre passe par-dessus » et n’est pas coché, et les palettes non plus. Chaque élément ne reçoit que les canaux et les FX qu’il avait déjà : « Mettre à jour » ne lui ajoute jamais de fixtures ni de canaux. Si vous avez changé quelque chose que rien de ce qui est en cours ne contient, la fenêtre le compte et cela reste dans le programmeur ; pour le garder, utilisez **« Enregistrer… »**. Y restent aussi les changements sur des effets spéciaux protégés (une mise à jour n’en déclenche jamais) et un FX de pan seul ou de tilt seul là où un FX pan/tilt est en cours.

Les scènes à pas, les super scènes et les Colour FX (mappings compris) ne sont pas dans la liste : changez-les dans [Scènes](escenas.md). Avec **« Vider le programmeur après l’enregistrement »**, le programmeur n’est vidé que si tout ce qu’il contenait est enregistré dans ce que vous avez mis à jour.

## Vider le programmeur

- **« Tout réinitialiser »** (ou `CLEAR`) : libère tout le programmeur, valeurs et FX.
- **« Réinitialiser sél. »** (ou `REL`) : seulement les fixtures sélectionnés.
- La **×** d’une carte ou d’un fader : seulement ce canal.
- Les flèches **Annuler** et **Rétablir**, à côté de la ligne de commande (aussi **Ctrl+Z** et **Ctrl+Y**, ou `UNDO` et `REDO`), annulent et rétablissent les modifications de valeurs et de FX, une à une, jusqu’à 100 ; bouger un fader est une seule modification. Au survol de la souris, elles disent ce qu’elles annulent : « Annuler : Couleur · 6 fixtures ». La sélection reste telle quelle. On repart de zéro quand vous chargez une scène ou une cue, quand le Patch change et quand une palette est mise à jour ou supprimée. Si vous aviez chargé une cue et annulez un **« Tout réinitialiser »**, ses valeurs reviennent, mais pour la mettre à jour il faut la charger à nouveau.

Ce qui arrive aux modifications en direct quand une scène est lancée, et leur priorité face aux scènes, se décide dans [Options](opciones.md#lecture).

## Parquer

**« Parquer »**, dans l’en-tête (après « Réinitialiser sél. »), parque les valeurs que le programmeur a sur les fixtures sélectionnés : elles passent en sortie avec leurs [limites](patch.md#limites) (sans le grand master), au-dessus de tout, et le programmeur les libère. Les valeurs des autres fixtures restent dans le programmeur, et les FX du programmeur ne sont pas parqués. Il est désactivé si la sélection n’a pas de valeurs. Si vous changez les limites ensuite, ce qui est parqué ne change pas. Un effet spécial protégé est parqué éteint. Pour déparquer, utilisez le menu du fixture dans le Patch (clic droit) : voir [Parquer des canaux](patch.md#parquer-des-canaux).
