# Show

![La page Show](../img/show.png)

La page **Show** (F2) est votre écran d’exploitation : vous le construisez vous-même, sur mesure, avec des boutons, des faders, des rotatifs, des groupes, des playbacks, une horloge, des notes… Elle est pensée pour les écrans tactiles, pour rester en plein écran pendant le show et pour être utilisée aussi depuis le téléphone avec la [télécommande](remoto.md). Elle est enregistrée avec le show.

Un SHOW a des **pages**. Chaque page est faite de **sections** qui remplissent l’écran. Chaque section peut être divisée en deux moitiés, côte à côte ou l’une au-dessus de l’autre, autant de fois que vous le voulez, et chaque section affiche une chose : un tableau de boutons, un tableau de faders, un groupe, une horloge…

## Commencer

Avec un nouveau show, la page est vide et propose deux boutons :

- **« Nouvelle page »** : crée une page avec un tableau de boutons et passe en mode édition.
- **« Partir de mes groupes »** : crée la page « Groupes » avec tous vos groupes de Direct en haut et, en bas, un tableau de faders « Masters » (le grand master et les masters des premiers groupes), une section Rythme et une horloge. Ce bouton n’apparaît que si vous avez déjà des groupes.

## Le mode édition

Appuyez sur **« Modifier »** pour construire l’écran et sur **« Terminé »** pour revenir à son utilisation. En mode édition :

- Cliquez sur une section pour la **sélectionner** (dans un tableau, sur une de ses cellules ou sur son étiquette en haut à droite). Ses propriétés apparaissent dans le panneau **« Propriétés »** à droite.
- Quand la souris passe sur une section, et sur la section sélectionnée, une étiquette avec son type et trois boutons apparaît en haut à droite : **diviser en deux moitiés côte à côte**, **diviser l’une au-dessus de l’autre** et **retirer cette section** (dans une section avec un titre, ils sont dans sa barre de titre). Les mêmes se trouvent dans les propriétés : « Côte à côte », « Haut et bas » et « Retirer la section ».
- Les sections gardent leur hauteur : elles n’ont pas de barre en plus en édition. Avec le panneau des propriétés, elles ne se rétrécissent que jusqu’à la largeur où leurs tableaux tiennent sans défiler ; si cela ne suffit pas, la page défile sur les côtés avec la barre du bas (au plus, elle est aussi large que sans le panneau).
- Faites glisser le **séparateur** entre deux moitiés pour changer leur taille. Il s’aimante aux quarts, aux tiers et aux moitiés.
- Une section **« Vide »** affiche des boutons avec tous les types : cliquez sur l’un d’eux pour choisir ce qu’elle affiche. Si la section est petite et qu’ils ne tiennent pas, il ne reste qu’un bouton, **« Ce qu’elle affiche ▾ »**, avec la liste.
- Les flèches **Annuler** et **Rétablir**, à côté de « Terminé » (aussi **Ctrl+Z** et **Ctrl+Y**), annulent et rétablissent les modifications des pages. Une page ou une section supprimée retrouve sa place avec ses commandes. Au survol, elles disent ce qu’elles annulent ; plusieurs modifications à la suite comptent pour une seule. Elles repartent de zéro à l’ouverture d’un show, quand vous supprimez une scène ou un groupe de fixtures et quand vous déplacez ou supprimez une page de playbacks.

### Types de section

| Type | Ce qu’elle affiche |
|---|---|
| **Boutons** | Un tableau de boutons (colonnes × lignes). |
| **Faders** | Une rangée de faders. |
| **Un groupe** | Un groupe de Direct avec de grands boutons. |
| **Tous les groupes** | Tous les groupes de Direct, côte à côte. |
| **Playbacks** | Les playbacks de la page Playbacks, avec leur GO, leurs boutons et leur fader. |
| **Mixeur en direct** | Le [mixeur](directo.md#mixeur) de Direct. |
| **Horloge** | L’heure, avec secondes et date en option. |
| **Minuteur** | Un chronomètre ou un compte à rebours. |
| **Rythme : GO et Stop** | De grands **GO** et **Stop**, comme ceux de la barre du haut (ils changent ce que font les boutons des scènes), et **BeatGO**. Si la section est haute, aussi le tempo du show, avec **−** et **+** pour le corriger d’un dixième de BPM, **Tap** (il clignote sur le battement) et **Sur le 1**. Avec plus de hauteur, la [source du tempo](opciones.md#audio), **Figer**, **÷2**, **×2** et **+½** (il décale le battement d’un demi-temps). Si un mappage suit [la musique](mapeos.md#la-musique), **La musique pilote les lumières** l’active et la coupe. Les boutons de scènes à pas, de cuelists ou de FX en « BPM du show » contiennent leur barre de rythme. |
| **Notes** | Un texte à vous, de la taille que vous voulez. |
| **En cours** | Ce qui joue, avec un bouton pour l’arrêter. |
| **Rotatifs et roues** | Un tableau de rotatifs ou de molettes sans fin. |
| **Roue de couleur** | Une roue pour donner une couleur à un groupe de fixtures. |
| **Grille XY (pan et tilt)** | Une zone pour bouger des lyres. |
| **Palettes** | Les palettes de Programmer en grands boutons, par classe, avec les groupes de fixtures au-dessus : chaque bouton met ou retire sa palette sur le groupe choisi. |
| **Image** | Une image (un logo, un plan…). |
| **Niveaux DMX** | Les 512 canaux d’un univers, en direct. |
| **Vide** | Rien (en mode édition, la liste des types). |

### Propriétés de la section

Selon le type, le panneau des propriétés affiche :

- **Affiche** : le type de section.
- **Titre** : le texte de sa barre de titre. Sans titre, la section n’a pas de barre, en mode édition non plus.
- **Fond** : la couleur de fond de la section, parmi les mêmes couleurs que les boutons, ou **∅** (celle du thème). Elle apparaît comme une teinte, en édition, en jeu et sur le téléphone, et le texte posé dessus reste lisible.
- **Couleur de tous les boutons** (de tous les faders, de tous les rotatifs) : leur donne cette couleur à tous dans le tableau d’un coup. Les cellules vides restent vides.
- **Colonnes** et **Lignes** : la taille du tableau (jusqu’à 32). Les boutons, faders et rotatifs remplissent leurs cellules. Dans une section trop petite pour son tableau, les cellules ne rétrécissent pas au-delà de ce qui se lit et se touche : le tableau défile (à la molette ou en faisant glisser).
- **Remplir avec les scènes d’un groupe** (boutons) : place d’un coup un bouton pour chaque scène de ce groupe.
- **Groupe** (un groupe) : lequel elle affiche.
- **Fixtures** (roue de couleur et grille XY) : le groupe de fixtures sur lequel elles agissent, ou « Tous les fixtures avec couleur » / « Toutes les lyres ».
- **Classe**, **Groupe au départ** et **Colonnes** (palettes) : quelles palettes elle affiche (« Toutes les classes » ou une seule), sur quel groupe elles vont à l’ouverture du show (« Ses propres fixtures » ou un groupe de fixtures) et combien de boutons tiennent sur chaque ligne.
- **Montée** et **Descente** (palettes) : le temps que met la palette pour arriver quand vous l’appliquez et pour partir quand vous la retirez. À 0, aussitôt.
- **Image** (image) : le fichier, et « Image entière » ou « Remplir la section ».
- **Secondes** et **Date** (horloge).
- **Compte** (minuteur) : « Croissant (chronomètre) » ou « Décroissant (compte à rebours) », avec ses **Minutes**.
- **Texte** et **Taille** (notes).
- **Univers** (niveaux DMX).
- **Page de playbacks**, **Playbacks** et **Premier playback** (playbacks) : voir [Playbacks dans le SHOW](show.md#playbacks-dans-le-show).

## Boutons

1. Sélectionnez une section de boutons et cliquez sur une cellule vide (celle du **+**).
2. Appuyez sur **« Ajouter un bouton ici »**.
3. Choisissez son **Action** et ce dont elle a besoin (la scène, le groupe, la palette…).

Le moyen le plus rapide de remplir un tableau est de **faire glisser des scènes** depuis la liste sous les propriétés (« Faites glisser une scène sur une cellule : ») jusqu’aux cellules : chaque scène devient un bouton qui la lance.

### Actions d’un bouton

| Action | Ce qu’il fait |
|---|---|
| **Lancer une scène** | Lance la scène dans son groupe (ou seule, si elle n’est dans aucun groupe). Appuyé plusieurs fois de suite, il marque le [rythme](directo.md#rythme-dune-scène-à-pas) d’une scène à pas, d’une cuelist ou d’une scène FX avec des FX en « BPM du show ». Avec **Stop** dans la barre du haut, il l’arrête. **« Macro FX sur un groupe… »** crée la scène sur-le-champ, avec une [macro FX](programar.md#macros-fx) sur le groupe de fixtures de votre choix. |
| **Scène suivante d’un groupe** / **Scène précédente d’un groupe** | Dans un groupe, ou dans « Tous les groupes ». |
| **Libérer un groupe** | Un groupe, ou tous. |
| **Blackout** | Active ou retire le blackout. |
| **Tout arrêter** | Comme le bouton de la barre du haut. |
| **Tap tempo** | Marque le tempo du show (celui des FX et des scènes en mode BPM), avec ses décimales : plus il y a d’appuis à la suite (jusqu’à 17), plus il est exact ; un appui très loin de ce rythme ne le change pas, et deux appuis de ce genre à la suite qui concordent marquent un nouveau tempo. Chaque appui est un battement : les FX en « BPM du show » et les chenillards retombent dessus, au même tempo aussi. |
| **Sur le 1 (les FX en BPM recommencent)** | Appuyez au premier temps de la mesure : tous les FX en « BPM du show » recommencent ensemble sur ce battement et comptent leurs cycles à partir de là. Le tempo ne change pas. Les chenillards et les cuelists retombent seulement sur le battement, comme avec **Tap tempo**. |
| **BeatGO (division suivante)** | Comme le bouton BeatGO de la barre du haut. |
| **Une palette** | Applique la palette aux fixtures avec lesquels elle a été enregistrée (« Ses propres fixtures ») ou à un groupe de fixtures, comme une modification en direct du programmeur : elle passe par-dessus les scènes jusqu’à ce que vous appuyiez à nouveau. Avec **« Montée »** et **« Descente »**, elle arrive et part dans ce temps. |
| **GO de cuelist** / **Retour de cuelist** / **Libérer une cuelist** | Sur la cuelist que vous choisissez dans **Cuelist**. |
| **Aller à une cue…** | Saute à la **Cue** que vous choisissez dans cette cuelist. |
| **Armer les effets** | Arme ou désarme les [effets spéciaux protégés](directo.md#effets-spéciaux-protégés). Allumé tant qu’ils sont armés. Par défaut, rouge avec une flamme. |
| **Arrêt du show (maintenir 1 s)** | Maintenez-le une seconde pour mettre l’[arrêt du show](directo.md#arrêt-du-show), et de nouveau pour le lever ; pendant que vous le maintenez, une bande se remplit le long de son bord inférieur. Allumé tant qu’il est en place. Par défaut, jaune avec une main. |
| **Ramener ce qui jouait** | Pendant 10 s après « Tout arrêter » ou « Libérer les groupes » (tous les groupes, pas un seul), relance ce qu’ils ont arrêté ([Ramener ce qui jouait](directo.md#ramener-ce-qui-jouait)). Après une fermeture inattendue, il ramène aussi ce qui jouait avant la fermeture ([Après une fermeture inattendue](directo.md#après-une-fermeture-inattendue)). Allumé tant que c’est possible. Avec une flèche d’annulation. |
| **Fondu au noir** | Baisse la lumière pendant sa **Durée** (de 0,1 à 60 s ; 3 s par défaut), puis active le Blackout ([Fondu au noir](directo.md#fondu-au-noir)). Allumé, avec une bande, pendant le fondu. Avec une lune. |
| **Envoyer OSC** / **Envoyer MIDI** | Envoie un message à un autre programme, comme la vidéo ([Envoyer OSC et MIDI](mapeos.md#envoyer-osc-et-midi)). |

Un bouton apporté d’une autre page avec Alt+clic affiche « Un contrôle sur une autre page » et, en dessous, ce qu’il fait (« Fait : … »).

**Clic droit** sur un bouton : il arrête ce qu’il lance, même avec **GO** dans la barre du haut (avec GO, appuyer sur une scène qui joue ne l’arrête pas). Sa scène s’arrête ; les boutons suivante, précédente et libérer libèrent leur groupe ; ceux d’une cuelist ou d’un playback le libèrent ; celui d’une palette l’éteint. Une scène qu’un fader monté retient continue : seul son fader l’arrête. Celui d’« Armer les effets » les désarme. Les autres (blackout, tout arrêter, tap, BeatGO, arrêt du show, ramener et fondu au noir) ne font rien. Sur un écran tactile, utilisez **Stop** dans la barre du haut.

### Options d’un bouton

- **Étiquette** : son texte. Vide (« Automatique »), elle affiche le nom de la scène, de la palette ou de l’action.
- **Comportement** (scène, blackout et palette) : **« Bascule : on / off »** ou **« Flash : tant qu’on appuie »**. Les boutons flash portent un éclair dans le coin. Sur une scène, à la place de « Bascule » s’affiche **« Appuyer : selon GO / Stop »** : il la lance ou l’arrête selon **GO** et **Stop** de la barre du haut. Sur « Armer les effets » : **« Bascule : armer / désarmer »**, **« Armer »** ou **« Désarmer »** (celui-ci s’appelle « Désarmer les effets » et porte l’icône d’arrêt).
- **Touche du clavier** : une touche du clavier qui l’actionne tant que vous êtes sur la page Show. La lettre s’affiche dans le coin du bouton. Sur un bouton « Arrêt du show », maintenez la touche une seconde.
- **Couleur**, **Icône** et **Image** de fond (l’image est atténuée tant que le bouton est éteint).

Sa couleur est une bande en haut (le cinquième du bouton) ; allumé, il se remplit entièrement de sa couleur. Les couleurs sont vives et faciles à distinguer, aussi sur le téléphone. Un pad d’une Akai APC appris depuis le bouton s’allume de sa couleur et la suit (voir [Les couleurs du SHOW sur les pads](mapeos.md#les-couleurs-du-show-sur-les-pads)).

### Déplacer et retirer

En mode édition, faites glisser un bouton, un fader ou un rotatif vers une autre cellule, aussi d’une autre section, pour le déplacer. Les mappages d’un fader ou d’un rotatif le suivent. **Ctrl+C** et **Ctrl+V** (ou « Copier » et « Coller » dans les propriétés) le copient dans une autre cellule, aussi sur une autre page. Pour le retirer, sélectionnez-le et appuyez sur **Suppr** (ou « Retirer le bouton » / « Retirer le fader » dans les propriétés). **Échap** annule la sélection.

## Faders

Un fader du SHOW peut contrôler **plusieurs choses à la fois**. Dans ses propriétés, sous **Contrôle**, chaque élément est l’un de ceux-ci :

| Élément | Ce que fait le fader |
|---|---|
| **Lancer une scène (son intensité)** | En montant depuis 0, la scène démarre dans son groupe ; en descendant à 0, elle s’arrête ; entre les deux, c’est son intensité. Le fader ajoute sa scène : il n’en arrête aucune autre (ni celles de son groupe, même exclusif, ni celles que son mode « Au démarrage, libère » arrêterait), et aucun autre fader n’arrête la sienne, vous pouvez donc en monter plusieurs à la fois. Tant qu’il est monté, rien d’autre ne l’arrête : ni les boutons du groupe, ni le sien, ni « Libérer les groupes », ni « Tout arrêter » ; seulement le descendre tout en bas (fermer ou changer de show l’arrête aussi). Sur les canaux qu’elles partagent, à priorité égale, l’intensité est la plus haute et le reste (couleur, position…) vient de la dernière montée ; descendez-la et l’autre revient. Avec des priorités différentes, la plus haute l’emporte ([Priorités](directo.md#priorités)). |
| **Dimmer d’une scène (sans la lancer)** | Atténue la scène, quel que soit ce qui la lance (son groupe, un playback, un bouton, une super scène). Il ne la lance pas et ne l’arrête pas. Son niveau est enregistré avec le show et dure tant qu’il existe un fader ou un rotatif de dimmer sur cette scène : si vous le retirez, la scène revient à 100 %. |
| **Master d’un groupe** | Le master de ce groupe de Direct. |
| **Grand master** | Le GM de la barre du haut. |
| **Dimmer de fixtures** | Le dimmer du mixeur de tous les fixtures ou d’un groupe de fixtures. |
| **Vitesse de mouvement des lyres** | La vitesse de ce qui fait bouger les lyres (toutes ou celles d’un groupe) : leurs FX de pan/tilt, ceux du programmeur et les pas qui les déplacent. En bas ×0,1, au milieu la vitesse normale (×1), en haut ×10 ; le fader affiche le multiplicateur et un double-clic le remet à ×1. Un FX de pan/tilt et de couleur ne change que la vitesse du mouvement (et de ce qui lui est lié, qui tourne sur son horloge) ; une cuelist, celle de ses FX. Le canal de vitesse des moteurs n’est pas touché. |
| **Vitesse d’une scène** | La vitesse en direct de cette scène (×0,1 à ×10, comme celle du mouvement). |
| **Taille du FX d’une scène** / **Phase du FX d’une scène** | La taille en direct des FX de cette scène (0–200 %, 100 % au milieu ; un double-clic revient à 100 %) et leur phase (0–359°). Dans un groupe du Direct, ce sont celles de ses propriétés et elles sont enregistrées avec le show ; pour une scène sans groupe, elles ne sont pas enregistrées. |
| **Lancer une scène (sa vitesse)** | Comme « Lancer une scène (son intensité) », mais le fader est sa vitesse : tout en bas la scène est arrêtée ; en le montant, elle démarre dans son groupe et la course est sa vitesse, ×0,1 juste au-dessus du bas, ×1 au milieu et ×10 en haut. Le texte affiche « Arrêtée » tant qu’elle ne joue pas, et le fader suit la scène si on l’arrête ou la lance d’ailleurs. La vitesse ne vaut que pour cette fois : une fois arrêtée, la scène reprend la vitesse qu’elle avait (celle du Direct ne change pas). Un double-clic la met à ×1 (et la lance si elle était arrêtée). Comme celui d’intensité, il ajoute sa scène à son groupe et la retient : plusieurs à la fois jouent ensemble (y compris plusieurs scènes d’un même groupe exclusif sur un fader), et seul le descendre tout en bas l’arrête. |
| **BPM** | Le tempo du show, de 20 à 300. Il change sans saut : le battement continue là où il en est. |
| **Vitesse des cues (toutes les cuelists)** | La [vitesse de toutes les cuelists](playbacks.md#vitesse-des-cues) : leurs fondus (y compris ceux en cours), délais, Suivre et Attendre. De ×0,1 à ×10, comme celle du mouvement. Elle n’est pas enregistrée avec le show. |

La différence entre les deux éléments de scène : **« Lancer une scène (son intensité) »** est la scène elle-même, et il la lance et l’arrête ; **« Dimmer d’une scène (sans la lancer) »** ne fait que l’atténuer, même quand elle est lancée d’ailleurs. Vous pouvez utiliser les deux en même temps : avec le dimmer à 50 % et le fader qui la lance à 80 %, la scène sort à 40 %.

Appuyez sur **« Ajouter un autre élément »** pour en ajouter un et sur l’icône de corbeille pour le retirer. Si vous faites glisser une scène sur une cellule de faders, un fader qui la lance est créé.

Avec **Plage**, **De** … **à** … (de 0 à 100 %), la course du fader ne couvre que cette partie de ce qu’il pilote, pour tous ses éléments. Par exemple, la vitesse d’une scène de 20 à 80 %, ou un dimmer de 0 à 60 % pour qu’il ne dépasse pas cette valeur. Avec « De » au-dessus de « à », ou avec **« Inverser »**, le fader fonctionne à l’envers. Un fader qui lance une scène l’arrête à l’extrémité où la valeur est la plus basse (tout en bas ; tout en haut s’il est inversé), même si « De » n’est pas 0.

Le texte du fader affiche la valeur réelle (le %, le BPM ou, s’il ne contrôle que des vitesses, le multiplicateur ×), pas la position du fader. Si un autre contrôle amène la valeur hors de la plage, le fader reste à l’extrémité. Un fader qui ne contrôle que des vitesses (du mouvement, de scènes ou des cues, une ou plusieurs) revient à ×1 avec un double-clic.

Sous chaque fader, il y a un bouton **« Flash »** : il le porte tout en haut de sa course tant que vous appuyez et, quand vous relâchez, il rend exactement ce qu’il y avait. Il s’enlève ou se remet avec l’interrupteur « Bouton flash : à fond tant qu’on appuie » de ses propriétés. Sur le fader A/B d’un playback, le Flash est celui du playback : il le met à fond tant que vous appuyez, avec son attaque et sa retombée, sans bouger le fondu enchaîné ni passer à une autre cue (voir [Le flash](playbacks.md#le-flash)).

> **Conseil :** un fader avec « Master d’un groupe » de vos washes et « Dimmer de fixtures » des PAR du public vous donne un seul fader pour baisser toute la face.

## Rotatifs et roues

Les rotatifs contrôlent la même chose que les faders (le tableau ci-dessus), avec la même **Plage**. Chaque rotatif peut être :

- Un **rotatif** : il parcourt toute sa plage en trois quarts de tour. Un double-clic le ramène au début de sa course (la valeur de « De », ou celle de « à » s’il est inversé) ; s’il contrôle le BPM, à 90, ou à l’extrémité de la plage la plus proche si 90 est en dehors ; s’il ne contrôle que des vitesses, à ×1.
- Une **molette incrémentale** (« Molette incrémentale : tourne sans fin, chaque cran ajoute ou retire un pas ») : elle tourne sans fin, et chaque cran ajoute ou retire le **Pas** (de 1 à 25 %) à la valeur actuelle. Le pas est un % de la valeur, pas de la course, et la molette ne sort pas de la plage ; quand vous la tournez vers le haut avec la scène arrêtée, elle la lance sur « De ». L’arc qui l’entoure montre le niveau.

Pour les tourner, faites glisser autour du centre avec la souris ou le doigt, ou de haut en bas près du centre. Chaque cran de la molette de la souris les tourne un peu (sur une molette incrémentale, d’un cran).

## Roue de couleur et grille XY

- **Roue de couleur** : touchez la roue pour donner teinte et saturation (blanc au centre) aux fixtures de la section, ou appuyez sur l’un des échantillons du bas.
- **Grille XY (pan et tilt)** : faites glisser le point pour bouger les lyres. **« Centre »** les ramène au centre.

Les deux agissent comme une modification en direct du programmeur : elles passent par-dessus les scènes jusqu’à ce que vous appuyiez sur **« Libérer »**, et les scènes rendent alors la couleur ou la position. Comme le programmeur, elles laissent de côté les [effets spéciaux protégés](programar.md#effets-spéciaux-protégés) d’un groupe mélangé ; sur un groupe qui n’a qu’eux, les valeurs restent dans le programmeur, mais ne sortent pas. Les palettes « Tout » sur un groupe font de même.

## Palettes

La section **Palettes** met et retire en direct les [palettes](programar.md#palettes) de Programmer : elle ne change pas la sélection et n’enregistre rien (enregistrer et mettre à jour restent dans Programmer).

- En haut, les groupes : **« Ses propres fixtures »** (chaque palette sur les fixtures avec lesquels elle a été enregistrée) et vos [groupes de fixtures](patch.md#groupes-de-fixtures). Touchez-en un pour le choisir : il s’allume. Changer de groupe ne retire rien : les boutons montrent ce qui est mis sur le groupe choisi.
- En dessous, les palettes en grands boutons avec leur couleur, par classe (**Intensité**, **Position**, **Couleur**, **Faisceau** et **Tout**, chacune avec son titre), ou seulement celles de la **Classe** choisie. Un appui met la palette sur le groupe choisi et le bouton s’allume ; un autre appui, ou un clic droit, la retire et les scènes redonnent ces canaux. Une autre palette de la même classe sur ce groupe prend sa place.
- Une palette qui ne va sur aucun fixture du groupe apparaît atténuée et ne peut pas être pressée.
- **« Tout retirer »** retire du groupe choisi toutes les palettes de la section.

Elle fait la même chose qu’un bouton « Une palette » : une modification en direct du programmeur, par-dessus les scènes, que Programmer affiche et qu’« Enregistrer » inclut. « Tout réinitialiser » de Programmer la retire, ainsi qu’une scène qui démarre sur ces canaux, selon l’option [« Quand une scène démarre, les modifications en direct »](opciones.md#lecture) ; « Tout arrêter », « Libérer les groupes » et le Blackout, non. Avec « Vider le programmeur après l’enregistrement » (activée par défaut), enregistrer ou mettre à jour dans Programmer la retire aussi, tout comme charger une scène ou une cue pour la modifier ; avec « Aveugle » actif, le bouton s’allume mais la palette ne sort pas vers les projecteurs tant que vous ne le désactivez pas. La première fois que vous mettez une palette sur des fixtures avec lesquels elle n’a pas été enregistrée, elle leur donne leur place dans l’éventail, et cela s’enregistre avec le show.

Le groupe choisi est le même sur l’ordinateur et sur les téléphones et ne s’enregistre pas : à l’ouverture du show, il revient à son **« Groupe au départ »**. La section fonctionne aussi avec le SHOW verrouillé et dans la [télécommande](remoto.md). En mode Mapper, une palette s’assigne à un pad sur le groupe choisi à ce moment-là, et le mappage garde ce groupe.

## Groupes et mixeur

Les sections **Un groupe** et **Tous les groupes** affichent les colonnes de [Direct](directo.md) avec de grands boutons, leurs précédent/suivant, leur bouton de libération et leur master, sans options de modification. **Mixeur en direct** affiche les bandes du mixeur ajustées à la largeur.

Les groupes se **replient** aussi ici, avec la flèche à côté de leur nom : dans **Tous les groupes**, le groupe devient une bande étroite et les autres se partagent la largeur ; une section **Un groupe** qui occupe une moitié de la page se replie sur sa bande (ou sur son en-tête, si les moitiés sont l’une au-dessus de l’autre) et l’autre moitié s’agrandit. Leurs scènes continuent de jouer, et c’est enregistré avec la page (indépendamment du repli dans Direct). Dans un SHOW verrouillé, les groupes ne se replient pas.

## Playbacks dans le SHOW

La section **Playbacks** affiche des bandes identiques à celles de la page [Playbacks](playbacks.md) :

- **Page de playbacks** : **« Suivre la page actuelle »** (la barre de titre affiche ◀ le nom de la page ▶ pour la changer) ou une page fixe.
- **Playbacks** : combien sont affichés (jusqu’à 20) et **Premier playback** : à partir duquel.
- Trois interrupteurs pour afficher ou masquer le **deuxième bouton (Pause / Retour)**, le **troisième bouton (Flash)** et **la cue qu’il joue et la suivante**.

En mode édition, déposez une scène sur une bande pour la mettre sur ce playback.

## Utilitaires

- **Horloge** : heure et date de l’ordinateur.
- **Minuteur** : **« Démarrer »** / **« Pause »** et **« Réinitialiser »**. En compte à rebours, il devient orange dans la dernière minute et rouge en arrivant à zéro. Il continue de compter même si vous changez de page. La [télécommande](remoto.md) affiche le même minuteur. À l’ouverture d’un autre show, il revient à zéro.
- **Rythme** : **GO**, **Stop** et **BeatGO**.
- **Notes** : le texte que vous écrivez dans ses propriétés (la conduite, des consignes pour l’opérateur…).
- **En cours** : ce qui joue, avec le bouton d’arrêt à côté de chaque scène.
- **Niveaux DMX** : une grille avec les 512 canaux de l’univers choisi. La [télécommande](remoto.md) l’affiche aussi.
- **Image** : entière ou remplissant la section.

## Pages

- En mode édition, **« + Page »** ajoute une page.
- Cliquez sur le nom d’une page pour l’afficher. Les onglets de page s’affichent s’il y en a plus d’une. S’ils ne tiennent pas tous, la molette de la souris au-dessus d’eux les fait défiler.
- En mode édition, un double-clic sur un onglet le renomme ; le clic droit ouvre **« Renommer… »**, **« Déplacer à gauche »**, **« Déplacer à droite »** et **« Supprimer la page… »**. À la suppression, le programme indique combien de sections et de contrôles partent avec elle (et, si elle est fixée dans la barre d’onglets, que son onglet part aussi) ; **Ctrl+Z** la ramène.
- Le clic droit sur son nom, même hors du mode édition, propose **« Fixer dans la barre d’onglets »** : la page a son propre onglet dans la [barre latérale](index.md#la-barre-donglets), après ceux du programme, et c’est enregistré avec le show. Une page fixée porte une ancre à côté de son nom ; **« Retirer de la barre d’onglets »** la retire. Avec le SHOW verrouillé, il n’y a pas de menu.
- Chaque page a son propre identifiant : son onglet et ses mappages [« Page du SHOW »](mapeos.md#page-du-show) la suivent même si vous la déplacez ou la renommez. Une version antérieure du programme ouvre le show sans les pages fixées dans la barre ; si elle l’enregistre, ces mappages perdent leur page.

## Envoyer n’importe quel contrôle au SHOW

**Alt+clic** sur presque n’importe quel contrôle du programme le copie sur la page du SHOW que vous avez ouverte : une scène de Direct, le master d’un groupe, un bouton du mixeur, le grand master, le blackout, « Armer les effets », une palette de Programmer, les boutons et le fader d’un playback… Le programme l’indique par « Ajouté au SHOW, page « … » ».

Le nouveau contrôle va dans la première cellule libre d’un tableau de boutons ou de faders de cette page. S’il n’y en a aucune, une section vide en devient une (avec le titre « Tactile »), ou la dernière section est divisée.

## Plein écran et verrouillage

- **« Plein écran »** (F11) et **« Quitter le plein écran »**.
- **« Verrouiller »** : masque la barre latérale et ne laisse que le SHOW, sans modification ni navigation. Pour sortir, **maintenez « Déverrouiller » enfoncé** (une barre se remplit sous le bouton). S’il y a un mot de passe de verrouillage, il est demandé. Verrouiller active aussi le [Mode show](directo.md#mode-show).

### Dans une autre fenêtre

Avec deux écrans, une page en direct peut aller sur le second pendant que la fenêtre principale reste sur Programmer, Scènes ou Patch. Sur la page Show, appuyez sur le bouton aux **deux fenêtres**, ou faites un clic droit sur l’onglet Show, Direct, Playbacks, Moniteur ou sur une page du SHOW fixée à la barre et choisissez **« Ouvrir dans une autre fenêtre »**.

- Les boutons du haut choisissent ce qu’elle montre : Direct, Show, Playbacks, Moniteur ou le **plan de scène** tel qu’il joue. Le SHOW y a sa propre page ; il s’utilise, mais ne se modifie pas.
- **« Blackout »** et **« Tout arrêter »** y sont aussi, et **Échap** arrête tout depuis les deux fenêtres. **F11** la met en plein écran.
- Le programme retient son écran, sa taille et ce qu’elle montrait. Si elle était ouverte à la fermeture du programme, elle s’ouvre toute seule la fois suivante.
- Avec le SHOW verrouillé, cette fenêtre ne se ferme pas et ne change pas de vue : elle montre le SHOW, ou Moniteur ou le plan s’ils y étaient.
- Les messages du programme n’apparaissent que dans la fenêtre principale.

### Verrouillage et mode borne

- Dans Options › « SHOW et verrouillage », **« Ouvrir le SHOW en plein écran au démarrage »** ouvre directement le SHOW. Avec **« …et verrouillé »**, il démarre en plus verrouillé : seulement le SHOW, comme une borne.
- Si vous verrouillez la **« Modification du SHOW »** avec le cadenas de la barre du haut, le bouton « Modifier » disparaît : les pages s’utilisent, mais ne se modifient pas.

Voir [Options](opciones.md#show-et-verrouillage).

## Touches, mappages et télécommande

- Les **touches** des boutons ne fonctionnent que sur la page Show. C’est pourquoi, sur cette page, la touche G ne fait pas BeatGO.
- En mode Mapper, les boutons et les faders du SHOW peuvent être assignés à un contrôleur ; un contrôle MIDI peut bouger un fader du SHOW entier, avec tous ses éléments (voir [Mappages](mapeos.md)).
- Un mappage [« Page du SHOW »](mapeos.md#page-du-show) (une page, la suivante ou la précédente) change de page depuis un pad ou une touche, même avec le SHOW verrouillé.
- Les pages du SHOW s’affichent et s’utilisent sur le téléphone ou la tablette avec la [télécommande](remoto.md).
