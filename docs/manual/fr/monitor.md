# Moniteur

La page **Moniteur** réunit ce qui sort en DMX, ce qui joue et ce qui entre depuis les contrôleurs, pour le garder sous les yeux pendant le show. Elle sert seulement à regarder : rien sur cette page ne change le show ni ce qui sort.

## Comment l’ouvrir

La page Moniteur n’a pas de touche F. Comme elle est arrivée avec une mise à jour, elle est hors de la [barre d’onglets](index.md#la-barre-donglets), marquée « Nouveau » dans son menu et dans **Personnaliser la barre** :

- **Onglets masqués › Moniteur** l’ouvre sans la mettre dans la barre.
- **Ajouter un onglet › Moniteur**, ou son interrupteur **Dans la barre** dans Personnaliser la barre, la met dans la barre, avant Options.
- **Ctrl+1** … **Ctrl+9** l’ouvrent si son onglet fait partie des neuf premiers de la barre. Mis dans la barre habituelle, il est le dixième : montez-le si vous voulez l’une de ces touches.
- Un mappage [« Aller à un onglet »](mapeos.md#aller-à-un-onglet) (d’une touche, d’un pad ou d’OSC) l’ouvre même hors de la barre, et dans [Options](opciones.md#général) elle peut être la **Page au démarrage**.

Elle n’est jamais verrouillée, car elle ne change rien : elle s’ouvre aussi avec la Configuration verrouillée. Avec le SHOW verrouillé (voir [Plein écran et verrouillage](show.md#plein-écran-et-verrouillage)), elle ne se voit pas : il ne reste que le SHOW.

Elle ne lit que pendant que vous la voyez : sur une autre page, avec le SHOW verrouillé ou avec la fenêtre réduite, elle ne lit rien et ne coûte rien à l’ordinateur.

## Sortie DMX

Les 512 canaux d’un univers tels qu’ils sortent du programme, comme dans [« Niveaux DMX »](salidas.md#niveaux-dmx) de Sorties : choisissez l’**Univers** dans la liste déroulante et, si vous voulez, **« Afficher en % »**. Seul l’univers affiché est lu : avec beaucoup d’univers, cela coûte autant qu’avec un seul. Moniteur choisit son univers indépendamment de Sorties, et ce choix n’est pas enregistré.

**« Noms des fixtures »** est coché d’emblée : le nom de chaque fixture s’affiche dans une bande au-dessus de ses canaux, une fois par rangée (si un fixture continue sur la rangée suivante, il a son nom sur les deux), avec un trait là où il commence. Survolez un canal pour voir son fixture et ce que dit sa marque.

Les marques sont celles des Niveaux DMX : un **cadenas** sur un canal [parqué](patch.md#parquer-des-canaux), un **bouclier** sur un [effet spécial protégé](directo.md#effets-spéciaux-protégés) et une **main rouge** sur ce que met l’[arrêt du show](directo.md#arrêt-du-show). Tant qu’il y en a une, la légende s’affiche sous les canaux : « Parqué », « Effet spécial protégé » et « Arrêt du show ».

## Ce qui joue

Une ligne pour chaque scène qui joue d’elle-même : les mêmes que celles qu’arrête **« Tout arrêter »** (voir [Pause, libérer et arrêter](directo.md#pause-libérer-et-arrêter)), plus celles que retient un fader du SHOW. Celles qui jouent à l’intérieur d’une autre (les pas d’une scène à pas, les pistes d’une super scène) n’apparaissent pas : seule celle qui les porte apparaît. Le programmeur n’apparaît pas non plus. La liste se met à jour quatre fois par seconde.

Chaque ligne porte la couleur et l’icône de son type, son nom et, dessous, son type (suivi de « En pause » si elle est en pause) et d’où elle vient : « Groupe … » (le groupe où elle joue), « Playback », « Fader du SHOW » (un fader du SHOW monté la retient) ou « Flash » (tant qu’un flash est maintenu) ; et dans une cuelist, la cue en scène et son nom (« Cue 2 · Refrain »). À droite, son niveau : celui de son playback ou de son fader, le master de son groupe et le dimmer de la scène, avant le grand master.

Les lignes n’ont pas de boutons : pour arrêter quelque chose, utilisez « Tout arrêter », son groupe ou son playback. Quand rien ne joue, la liste indique « Rien ne joue ».

## Entrées

C’est le même moniteur que l’onglet [« Moniteur » de Mappages](mapeos.md#moniteur) : l’heure, **IN** ou **OUT**, l’appareil (ou « Clavier »), le message et sa valeur, les plus récents en haut. **« Effacer »** vide la liste ici et dans Mappages. Ici, vous le voyez aussi avec la Configuration verrouillée. Avec beaucoup de messages à la suite, la liste se met à jour dix fois par seconde ; dans une fenêtre étroite, l’heure s’affiche sans les millisecondes.

> **Non testé avec du matériel réel :** le CPU qu’utilise Moniteur à l’écran avec la sortie DMX USB en marche et avec beaucoup d’univers Art-Net ou sACN, et les entrées avec beaucoup de messages à la suite d’un contrôleur ou d’une console DMX.
