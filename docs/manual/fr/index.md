# Manuel de DMX Total Control

DMX Total Control est un logiciel libre pour piloter l’éclairage DMX depuis un ordinateur sous Windows. Il est pensé pour le live : vous lancez des scènes par groupes, vous programmez vite avec le programmeur, vous envoyez des cuelists avec GO sur les playbacks et, si vous le souhaitez, vous construisez votre propre écran tactile (le SHOW) et vous l’utilisez aussi depuis votre téléphone.

Avec DMX Total Control, vous pouvez :

- Patcher les fixtures de votre installation avec une bibliothèque de milliers de définitions, plus l’Open Fixture Library, GDTF-Share, l’import GDTF et vos propres fixtures.
- Donner dimmer, couleur, position, gobos et n’importe quel autre canal aux fixtures sélectionnés, avec des palettes, des FX et une ligne de commande.
- Enregistrer des scènes statiques, des pas, des FX, des super scènes avec timeline et audio, et des cuelists avec tracking.
- Les lancer dans Direct par groupes, sur les Playbacks avec GO ou depuis votre SHOW.
- Sortir le DMX par des interfaces DMX USB, Art-Net ou sACN, et tout piloter depuis MIDI, OSC, une entrée DMX ou le clavier.
- Vérifier l’installation avant le show : sorties, réseau, contrôleurs, fixtures sans leur définition, le plan et plus, avec un clic vers là où cela se corrige.

Les shows sont enregistrés dans des fichiers `.qxw`, le même format que celui de QLC+ : vous pouvez donc ouvrir des shows faits avec QLC+. QLC+ ne lit pas les cuelists : pour les emmener dans QLC+, enregistrez une copie pour QLC+ (voir [Scènes](escenas.md#cuelists-et-qlc)). Si le programme est déjà ouvert et que vous ouvrez un show depuis l’Explorateur (double-clic sur le fichier), il s’ouvre dans cette même fenêtre, qui passe au premier plan (il vous demande d’abord quoi faire des modifications non enregistrées). S’il est encore en train de s’ouvrir, il attend jusqu’à 30 s environ ; s’il ne répond toujours pas, un message vous le dit et aucun second programme ne s’ouvre : il n’y en a jamais deux à la fois qui envoient vers la même interface. S’il ne peut pas écrire dans son dossier de données, le message le dit.

## Comment ouvrir ce manuel

Appuyez sur **F12** ou sur le bouton **« ? »** de la barre du haut. Le manuel s’ouvre sur le côté droit de la fenêtre, à la page qui explique la page où vous êtes : si vous êtes dans Programmer, il s’ouvre sur [Programmer](programar.md). Les liens mènent à d’autres pages du manuel ; depuis le panneau, vous pouvez revenir à la page précédente ou à ce « Sommaire ». Il s’ouvre aussi depuis Options › Aide › **« Ouvrir le manuel »**.

## Le guide et les shows d’exemple

- **Le guide de premiers pas** : une carte en bas à droite qui vous fait parcourir les pages en cinq étapes (les fixtures, un look, une scène, Direct et les playbacks). Il apparaît la première fois que vous ouvrez le programme ; ensuite, dans Options › Aide › **« Lancer le guide »**. Les pages restent utilisables pendant qu’il est ouvert. Voir [Premiers pas](primeros-pasos.md).
- **Les shows d’exemple** : des shows déjà faits, à ouvrir pour essayer. Ils sont dans la flèche **▾** à côté d’« Ouvrir », dans **« Exemples »** :
  - **Primeros pasos** : le show d’entraînement du guide, avec 4 PAR, 2 lyres et le groupe « Mis escenas » vide.
  - **Bolo pequeño** : des PAR devant et derrière, des stroboscopes et une machine à fumée. Couleurs, effets et pleins feux dans trois groupes, et une page de SHOW construite avec eux.
  - **Concierto con cabezas móviles** : des palettes de couleur et de position, un cercle en miroir et une chanson en cuelist sur les playbacks.
  - **Sala con playbacks** : une cuelist par chanson sur la première page de playbacks, et un SHOW avec ces playbacks.

Les exemples s’ouvrent comme n’importe quel show : si vous enregistrez des modifications, utilisez « Enregistrer sous… » pour laisser l’exemple tel qu’il était.

## La fenêtre du programme

La fenêtre a trois parties : la barre du haut, la barre latérale avec les pages, et la page que vous utilisez.

### Les pages

| Page | Touche | À quoi elle sert |
|---|---|---|
| Direct | F1 | Lancer les scènes par groupes et utiliser le mixeur |
| Show | F2 | Votre écran de show : boutons, faders, rotatifs, groupes, horloge… |
| Playbacks | F10 | Des faders avec GO, pause et flash pour les cuelists et les scènes |
| Programmer | F3 | Sélectionner des fixtures, leur donner des valeurs, des FX et des palettes, et enregistrer |
| Scènes | F4 | Créer et modifier des scènes, des effets, des super scènes et des cuelists |
| Patch | F5 | Les fixtures de l’installation, leurs adresses, les groupes et le plan 2D |
| Fixtures | F6 | Créer vos propres définitions de fixtures |
| Sorties | F7 | Univers et interfaces DMX |
| Mappages | F8 | Contrôleurs MIDI, OSC, entrée DMX et clavier |
| Moniteur | — | Ce qui sort en DMX, ce qui entre et ce qui joue |
| Plan | — | Le plan de Programmer en pleine page, avec les groupes |
| Options | F9 | Réglages du programme, bibliothèque de fixtures et mises à jour |

**F11** met la fenêtre en plein écran ou lui rend sa taille. Si une page est verrouillée, elle porte un cadenas dans la barre latérale et, quand vous l’ouvrez, le mot de passe est demandé, s’il y en a un (voir [Options](opciones.md#show-et-verrouillage)).

En bas de la barre latérale se trouvent la version du programme et le **CPU** qu’il utilise (« CPU 12 % », tous les cœurs de l’ordinateur réunis). Dès 70 %, il devient orange, et dès 90 %, rouge : la sortie peut perdre le rythme. Fermez d’autres programmes ou arrêtez quelques effets. Avec la souris dessus, il indique aussi ce qu’utilise tout l’ordinateur. Le [témoin de santé](directo.md#témoin-de-santé) prévient quand le CPU reste élevé ou que des trames arrivent en retard, aussi avec le SHOW verrouillé, quand la barre latérale n’est pas affichée.

### La barre d’onglets

Les onglets de la barre latérale peuvent être ordonnés et masqués sur chaque ordinateur. Faites un clic droit sur la barre, ou maintenez un onglet appuyé, pour ouvrir son menu : **Masquer**, **Monter**, **Descendre**, les **Onglets masqués** (pour en ouvrir un sans le mettre dans la barre), **Ajouter un onglet**, **Personnaliser la barre…** et **Réinitialiser la barre** (les onglets comme à l’installation du programme). **Personnaliser la barre** (aussi dans [Options](opciones.md#général)) montre toutes les pages dans l’ordre, chacune avec ses flèches et l’interrupteur **Dans la barre**. Les changements se voient aussitôt et sont enregistrés sur cet ordinateur, pas dans le show. Les onglets ne changent d’ordre qu’avec les flèches ou avec Monter et Descendre, jamais en les faisant glisser.

- **Options** n’est jamais masqué : c’est le chemin pour revenir à cette liste.
- Masquer n’est pas verrouiller : une page masquée s’ouvre toujours avec sa touche F, un lien de « Vérifier » ou un mappage [« Aller à un onglet »](mapeos.md#aller-à-un-onglet), et ce qui est mappé fonctionne toujours. Tant qu’elle est à l’écran, son onglet apparaît atténué au bout de la barre, et son menu propose **Remettre dans la barre**. Pour la protéger, verrouillez son écran.
- **Pages du SHOW dans la barre** : une page du [SHOW](show.md#pages) peut avoir son propre onglet. Fixez-la avec un clic droit sur son nom › **« Fixer dans la barre d’onglets »**, ou depuis **Ajouter un onglet › Pages du SHOW**. Leurs onglets vont ensemble à la fin, après ceux du programme, et sont enregistrés avec le show, pas sur cet ordinateur : ainsi les onglets habituels ne changent pas de place d’un show à l’autre. **Monter** et **Descendre** les ordonnent entre eux ; **Retirer de la barre** retire son onglet, et la page reste dans le SHOW. Dans **Personnaliser la barre**, ils apparaissent à part, sous « Pages du SHOW ».
- L’onglet **Show** (et **F2**) ouvre le SHOW sur une page qui n’est pas fixée : celle qui est affichée, ou la dernière d’entre elles que vous avez vue (si toutes sont fixées, le SHOW tel qu’il est). Tant qu’une page fixée est affichée, c’est son onglet qui s’allume, pas celui de Show.
- **Ajouter un onglet › Nouvelle page du SHOW** crée une page, la fixe dans la barre et l’ouvre : **« Page vierge »** (pour la construire en mode édition), **« Régisseur »** (l’horloge, un compte à rebours, des notes et ce qui joue), **« Effets spéciaux »** (les armer, l’arrêt du show et le fondu au noir, et un bouton flash pour chaque scène qui déclenche un effet protégé), **« Mixeur »** (le mixeur en direct, le grand master et les masters des groupes) ou **« Palettes »** (les palettes en grands boutons avec les groupes de fixtures au-dessus, pour les mettre et les retirer en direct ; voir [Palettes](show.md#palettes)).
- Avec la Configuration verrouillée, changer la barre (masquer, ajouter, déplacer, personnaliser ou réinitialiser) demande le mot de passe. Fixer, retirer ou déplacer une page du SHOW, ou en créer une, change le show : le mot de passe est aussi demandé avec la Modification du SHOW verrouillée.
- **Ctrl+1** à **Ctrl+9** ouvrent du premier au neuvième onglet de la barre, dans son ordre, ceux des pages du SHOW aussi. Les touches F ouvrent toujours leur page, où que soit son onglet.
- Si les onglets ne tiennent pas, la barre défile avec la molette ou avec le doigt. Quand elle bouge toute seule (vous avez ouvert une page avec une touche, un lien ou un mappage, ou ses onglets ont changé), elle ignore les appuis pendant une demi-seconde.
- Les pages nouvelles qu’apporte une mise à jour arrivent masquées, marquées « Nouveau » dans le menu et dans Personnaliser la barre, comme [Moniteur](monitor.md) et [Plan](programar.md).

### La barre du haut

![La barre du haut avec le témoin de santé : tout va bien, et une erreur](../img/piloto.png)

De gauche à droite :

- **Le témoin de santé** : l’icône du programme porte un point vert tant que tout va bien. Si quelque chose ne va pas, le nom du programme est remplacé par ce qui se passe, en orange (un avertissement) ou sur fond rouge (une erreur), aussi avec le SHOW verrouillé. Cliquez dessus pour voir la liste et ouvrir la page où cela se corrige (voir [Témoin de santé](directo.md#témoin-de-santé)).
- **Le show** : son nom. Un point **●** devant indique des modifications non enregistrées ; si la sauvegarde automatique est active, l’heure de la dernière copie de récupération s’affiche aussi (« copie de récupération… »). Avec la [seconde copie](opciones.md#seconde-copie), **« · sans seconde copie »** en orange indique que le dernier Enregistrer n’est pas encore dans son dossier (la clé n’est pas branchée) ; le témoin le dit aussi.
- **Fichier** : « Nouveau show (Ctrl+N) », « Ouvrir (Ctrl+O) », la flèche **▾** avec les shows récents, les versions précédentes du show, les copies de récupération et les « Exemples », « Enregistrer (Ctrl+S) » et « Enregistrer sous… » (Ctrl+Maj+S).
- **Le cube** : le [visualiseur 3D](opciones.md#visualiseur-3d), seulement s’il est sur cet ordinateur (pas avec le SHOW verrouillé). Il l’ouvre avec ce show et lui envoie la sortie DMX ; connecté, il est mis en évidence.
- **Rythme** : **« GO »** et **« Stop »** changent ce que font les boutons des scènes (dans Direct, le SHOW, les mappages et le téléphone). Avec **GO** allumé, appuyer sur une scène la lance et les appuis suivants marquent son rythme, sans jamais l’arrêter ; avec **Stop** allumé, appuyer sur une scène l’arrête. L’un des deux est toujours allumé, et le programme démarre en **GO** ([Direct](directo.md#rythme-dune-scène-à-pas)). Chaque bouton d’une scène à pas, d’une cuelist ou d’un FX en « BPM du show » en cours (dans Direct, le SHOW, les playbacks et le téléphone) contient une **barre coupée en deux** qui allume un côté puis l’autre à chaque pas (dans un FX, à chaque battement) : vous voyez ainsi le rythme de chacune. Ensuite, **« BeatGO »** (division suivante des scènes pilotées par BeatGO, aussi avec la touche G) et **« Pulsation »**, qui écoute l’entrée audio de l’ordinateur (choisie dans [Options](opciones.md#audio)) : chaque pic qui dépasse la ligne du vumètre fait avancer les scènes pilotées par Pulsation. Faites glisser la ligne du vumètre pour changer le seuil. Le tempo du show, celui des FX et des scènes en mode BPM, se change avec un fader ou un rotatif de BPM du [SHOW](show.md) ou avec les [mappages](mapeos.md).
- **Le cadenas** : verrouille des écrans pour que rien ne change par erreur (voir [Options](opciones.md#show-et-verrouillage)).
- **Le bouclier** : le [Mode show](directo.md#mode-show). Activé (orange), fermer le programme ou ouvrir un autre show demande de maintenir un bouton enfoncé.
- **La cible** : le mode Mapper, pour assigner des contrôles MIDI, OSC ou des touches (voir [Mappages](mapeos.md#mode-mapper)). Son voyant vert clignote à chaque message reçu.
- **« N en cours »** : le nombre de scènes et d’effets en cours.
- **GM** : le grand master. En dessous de 100 %, il devient orange. Avec des fixtures qui en sont protégés, une **ancre** à côté (voir [Masters](directo.md#masters)).
- **« Armer les effets »** : seulement si le show a des effets spéciaux protégés (CO2, flammes, étincelles, confettis). Il les arme ou les désarme ; sa flèche **▾** montre les derniers déclenchements (voir [Direct](directo.md#effets-spéciaux-protégés)).
- **« Blackout »** (Ctrl+B) : met toute la sortie au noir tant qu’il est allumé. Il désarme aussi les effets spéciaux.
- **« Tout arrêter »** (Échap) : arrête tout ce qui joue. Le programmeur n’est pas vidé. Les scènes qu’un fader du SHOW monté retient continuent : seul le fait de descendre ce fader les arrête. Il désarme aussi les effets spéciaux, et pendant 10 s vous pouvez [ramener ce qui jouait](directo.md#ramener-ce-qui-jouait).
- **« ? »** : ouvre ce manuel (F12).

Dans une fenêtre étroite ou sur un petit écran, la barre se compacte : le nom du show est raccourci (et ce que dit le témoin de santé, qui, avec le SHOW verrouillé, prend aussi la place des boutons de fichier : avec la souris dessus, on le lit en entier), « Enregistrer sous… » devient une icône, « N en cours » se réduit au nombre et, dans les plus étroites, « Blackout » et « Tout arrêter » n’affichent que leur icône (avec des effets spéciaux dans le show, « Armer les effets » aussi, en dessous de 1450 px de large). Survolez une icône avec la souris pour voir ce que c’est. Si tout paraît petit ou grand, changez la **Taille de l’interface** dans [Options](opciones.md#général).

Quand vous fermez le programme, ou que vous ouvrez ou créez un autre show, s’il y a des modifications non enregistrées, la question « Enregistrer les modifications ? » s’affiche avec « Annuler », « Ne pas enregistrer » et « Enregistrer » ; avec le [Mode show](directo.md#mode-show) activé, il faut d’abord maintenir un bouton enfoncé. À la fermeture, le programme désarme les effets spéciaux, relâche les canaux parqués, arrête toutes les scènes, les playbacks et le programmeur, et laisse les sorties envoyer la scène au repos : beaucoup d’appareils gardent la dernière chose qu’ils ont reçue.

Si le show que vous ouvrez utilise des fichiers manquants (ses sons, vidéos ou images ; par exemple, un show venu d’un autre ordinateur), un avis en donne la liste. Le show fonctionne sans eux. Avec **« Chercher dans un dossier… »**, vous choisissez le dossier où ils se trouvent : ils sont recherchés par leur nom, y compris dans ses sous-dossiers, et le show les utilise désormais (enregistrez-le pour le garder ainsi).

Les définitions des fixtures voyagent dans le show : un show venu d’un autre ordinateur a ses fixtures même si votre bibliothèque ne les a pas. S’il en manque une (un show enregistré avec une version antérieure ou avec QLC+), un message le dit à l’ouverture du show (celui de la [vérification de l’installation](patch.md#vérifier-linstallation), pour des fixtures de plusieurs canaux), et dans le Patch l’étiquette **« Définitions manquantes »** les montre (voir [Fixtures](fixtures.md#les-fixtures-voyagent-avec-le-show)).

> **Conseil :** si le programme s’est fermé de façon inattendue, à la réouverture il dit comment il s’est fermé et vous propose **« Revenir à ce qui jouait »** et les modifications non enregistrées ; la scène reste au repos tant que vous n’avez pas choisi (voir [Après une fermeture inattendue](directo.md#après-une-fermeture-inattendue)).

## Comment ce manuel est organisé

Commencez par **Premiers pas** si c’est la première fois. Les autres pages expliquent chaque page du programme et se lisent dans n’importe quel ordre.

1. [Premiers pas](primeros-pasos.md) : une première session complète, du patch à l’enregistrement du show.
2. [Direct](directo.md) : groupes, exclusif ou mélange, fondu enchaîné, masters, libérations, flash, mixeur et la sécurité pendant le show (Mode show, effets spéciaux protégés, arrêt du show, ramener ce qui jouait et fondu au noir).
3. [Show](show.md) : l’écran tactile, ses sections, boutons, faders, rotatifs, roue de couleur, grille XY, modification et verrouillage.
4. [Playbacks](playbacks.md) : pages de playbacks, GO, Pause/Retour, Flash, niveaux, enregistrer sur un playback et contrôleurs APC.
5. [Programmer](programar.md) : sélection, groupes, plan 2D, dimmer, couleur, position, fonctions, faders, palettes, FX, éventail, aveugle, surbrillance et localisation, ligne de commande, enregistrer et mettre à jour.
6. [Scènes](escenas.md) : tous les types de scène, super scènes, cuelists avec tracking, dossiers, import et export.
7. [Patch](patch.md) : ajouter des fixtures, adresses, univers, numéros, groupes de fixtures, plan 2D, limites, matrices LED, import depuis un autre show, effets spéciaux protégés, parcage des canaux et vérification de l’installation.
8. [Fixtures](fixtures.md) : la bibliothèque, les fixtures qui voyagent avec le show, le créateur de fixtures, l’Open Fixture Library, GDTF-Share, GDTF et vos fixtures.
9. [Sorties](salidas.md) : univers, interfaces DMX USB, Art-Net et sACN, et le moniteur des niveaux DMX.
10. [Mappages](mapeos.md) : MIDI, OSC, entrée DMX et clavier, le mode Mapper et les modèles pour Akai APC et SMC-PAD.
11. [Moniteur](monitor.md) : les niveaux DMX en sortie avec les noms des fixtures et les canaux parqués, ce qui joue et ce qui entre depuis les contrôleurs.
12. [Options](opciones.md) : langue, thème, taille, démarrage, verrouillage, sécurité pendant le show, sauvegarde automatique et fermetures inattendues, versions et seconde copie, priorités, télécommande, bibliothèque, mises à jour.
13. [Télécommande](remoto.md) : le SHOW sur le téléphone ou la tablette.
14. [Raccourcis clavier](atajos.md) : toutes les touches et combinaisons.

## Les mots que vous verrez souvent

- **Fixture** : chaque appareil d’éclairage patché (un PAR, une lyre, un ruban LED…).
- **Univers** : 512 canaux DMX. Chaque univers sort par une interface.
- **Programmeur** : là où vous donnez des valeurs aux fixtures sélectionnés. Ce qui est dans le programmeur prime sur tout jusqu’à ce que vous le vidiez.
- **Scène** : ce que vous enregistrez pour le rejouer ensuite. Il en existe plusieurs types : statique, pas, FX, super scène, cuelist… (voir [Scènes](escenas.md)).
- **Groupe** : une colonne de scènes dans Direct. Dans un groupe exclusif, une seule scène joue à la fois.
- **Groupe de fixtures** : un ensemble de fixtures pour les sélectionner d’un coup (ils se créent dans [Patch](patch.md#groupes-de-fixtures)).
- **Cuelist** : une liste de cues qui avancent avec GO. Chaque cue ne garde que ce qui change.
- **Playback** : un fader avec ses boutons (GO, Pause/Retour, Flash) qui joue une cuelist ou une scène.
- **Palette** : une valeur enregistrée (une couleur, une position…) que les scènes suivent par référence : si vous changez la palette, les scènes qui l’utilisent changent.
- **Priorité** : de 0 à 10. Si deux scènes contrôlent le même canal, celle qui a la priorité la plus haute l’emporte.
- **SHOW** : l’écran d’exploitation que vous construisez vous-même.
- **Effet spécial protégé** : une machine à CO2, à flammes, à étincelles ou à confettis qui ne se déclenche qu’avec les effets armés (voir [Direct](directo.md#effets-spéciaux-protégés)).
- **Parquer** : garder des canaux à une valeur fixe en sortie, au-dessus de tout le reste (voir [Patch](patch.md#parquer-des-canaux)).
