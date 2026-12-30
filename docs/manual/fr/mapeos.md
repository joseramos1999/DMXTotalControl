# Mappages

![La page Mappages](../img/mapeos.png)

**Mappages** (F8) sert à piloter le show depuis l’extérieur : contrôleurs **MIDI**, **OSC** depuis une autre application, une console par **entrée DMX** ou le **clavier**. Un mappage relie un contrôle de votre appareil (un pad, un fader, une touche…) à un élément du programme (une scène, un master, un GO…). Les mappages sont enregistrés avec le show.

La page a trois onglets : **« Mappages »**, **« Appareils »** et **« Moniteur »**, et les boutons **« Vérifier »** (la [vérification de l’installation](patch.md#vérifier-linstallation)) et **« Apprendre »**.

## Appareils

Dans **« Appareils »** apparaissent les appareils d’entrée que le programme trouve, avec leur type (MIDI, OSC ou DMX), leur nom et l’univers qu’ils utilisent. Les contrôleurs (MIDI et OSC) et les appareils que vous utilisez déjà viennent d’abord, sous **« Contrôleurs et appareils utilisés »** ; ensuite, sous **« Entrées DMX : interfaces et réseau »**, les autres entrées DMX, avec une ligne par carte réseau.

1. Branchez le contrôleur : il apparaît tout seul (sinon, appuyez sur **« Rechercher à nouveau »**).
2. Activez son **« Entrée »**.
3. Si l’appareil a une sortie, activez **« Feedback (LED) »** pour que le programme allume ses LED ou bouge ses faders motorisés.

Sur une Akai APC (APC mini, APC mini mk2 ou APC40 mkII) ou un SMC-PAD en USB dont l’entrée et le feedback sont activés apparaît **« Préparer »**. Ce bouton met le contrôleur dans le mode qu’utilisent ses mappages et renvoie toutes ses LED. Quand vous le rebranchez, cela se fait tout seul ; utilisez-le si ses LED ne sont pas correctes ou après avoir changé son mode.

Un appareil **OSC** activé affiche en dessous **« Écoute sur le port »** et **« Feedback vers »**, avec son IP et son port. Vous pouvez les changer : ils sont enregistrés dans le show. Si vous n’y touchez pas, les ports dépendent de l’univers de l’appareil. `127.0.0.1` n’atteint que cet ordinateur : pour envoyer le feedback à une tablette ou à un autre ordinateur, activez l’appareil avec l’adresse de votre carte réseau et saisissez l’IP de l’autre dans « Feedback vers ».

Le mappage d’un appareil non connecté est conservé et fonctionne à nouveau quand vous le connectez (voir [Si un contrôleur est débranché](mapeos.md#si-un-contrôleur-est-débranché)). Un contrôleur avec des mappages qui n’est pas connecté, pas activé ou qui ne s’ouvre pas apparaît comme grave dans [« Vérifier »](patch.md#vérifier-linstallation) ; si seules ses LED sortent par la sortie d’un autre appareil, comme avertissement. Désactiver l’appareil qui a pris son numéro ne le retire pas du show : l’enregistrement garde le contrôleur du show.

L’entrée d’un appareil MIDI amène aussi son timecode MIDI (MTC) aux [cuelists « Timecode »](escenas.md#options-de-la-cuelist) qui le suivent. Il suffit d’activer son **« Entrée »** ; aucun mappage n’est nécessaire. Celle d’Art-Net amène de même le timecode du réseau.

### La musique

Sous les appareils, **« La musique (entrée audio) »** fonctionne comme un contrôleur de plus : ses **graves**, ses **médiums**, ses **aigus** et son **volume** pilotent ce que vous choisissez. Par exemple, les graves pilotent le master d’un groupe, un coup de grosse caisse fait le flash des blinders et les aigus augmentent la vitesse d’un FX.

1. Appuyez sur **« Mapper »** et cliquez sur ce que vous voulez piloter.
2. Dans la barre du haut, à côté de **« Ou avec la musique : »**, appuyez sur **Graves**, **Médiums**, **Aigus** ou **Volume**.

- Un **fader** suit le niveau. Avec son **minimum** et son **maximum**, vous choisissez entre quelles valeurs il bouge.
- Un **bouton** reste enfoncé tant que le niveau dépasse son **seuil** (le trait de l’indicateur). Il commence en mode **Flash**.
- **Gain** : de combien le niveau monte. Le programme s’adapte déjà tout seul au volume de la musique qui arrive.
- **Chute** : le temps qu’il met à redescendre après un coup.
- **« Entrée »** coupe la musique pour tous ses mappages : comme si elle se taisait. Dans le SHOW, elle est aussi dans la section [Rythme](show.md#types-de-section), avec **« La musique pilote les lumières »**.

**Tout arrêter** ne coupe pas la musique : le coup suivant relance ce qu’elle pilote. L’armement des effets spéciaux, l’arrêt du show, le Blackout, Tout arrêter et le fondu au noir ne peuvent pas être mappés à la musique. Tant que les **effets spéciaux sont armés**, la musique n’appuie sur aucun bouton et ne bouge ni les masters, ni les dimmers des scènes, ni les faders des playbacks et du SHOW (ils restent où ils étaient) : seule la main les déclenche. L’entrée se choisit dans [Options › Audio](opciones.md#audio) ; ces réglages appartiennent à l’ordinateur, pas au show.

### Si un contrôleur est débranché

Si vous débranchez un contrôleur MIDI activé programme ouvert (ou si son câble se détache, ou si un hub USB n’est plus alimenté), sa ligne dans « Appareils » reste, avec son univers et ses mappages, et indique en orange **« En attente de branchement »**. Ce que vous teniez appuyé dessus est relâché, comme si vous leviez le doigt : un flash s’éteint, un tir d’effet spécial s’arrête et un arrêt de show que vous mainteniez ne se met pas (un arrêt déjà mis reste mis). Les faders restent où ils étaient et les effets spéciaux armés restent armés. Un message rouge le dit (« APC mini mk2 a été déconnecté. Ce qu’il tenait appuyé a été relâché ; ses mappages reviennent d’eux-mêmes quand il est rebranché. ») et, s’il a des mappages, le [témoin de santé](directo.md#témoin-de-santé) reste rouge jusqu’à son retour. Pendant ce temps, rien ne lui est envoyé, ni à un autre appareil à sa place.

Quand vous le rebranchez, le programme l’ouvre tout seul en une ou deux secondes et lui renvoie toutes ses LED ; une Akai APC revient aussi à son mode : « APC mini mk2 reconnecté : son mode et ses LED, prêts ». Un fader avec « Reprendre le fader » que vous avez bougé pendant qu’il était débranché ne fait rien sauter : il doit d’abord passer par sa valeur. Si seule son entrée revient, il fonctionne et indique **« LED : en attente de branchement »** jusqu’au retour de sa sortie. Les autres appareils MIDI ne sont pas touchés : ni quand vous débranchez ou branchez celui-ci, ni quand vous branchez ou débranchez une interface DMX USB.

Un show ouvert sans son contrôleur l’attend : il n’utilise jamais un autre appareil MIDI à sa place, il le dit (« APC mini mk2 n’est pas connecté : ses mappages fonctionneront dès qu’il sera branché » ; s’il a des mappages et que « Vérifier l’installation à l’ouverture d’un show » est activé, c’est l’avis de la vérification qui le dit) et, à l’enregistrement, il garde son nom. Il fonctionne dès que vous le branchez.

Si, à son retour, Windows lui donne le nom d’un deuxième appareil identique (« 2- APC mini mk2 »), le programme l’utilise comme le sien et le dit (« APC mini mk2 connecté en tant que « 2- APC mini mk2 » ») ; le show continue d’enregistrer son nom. S’il revient sous un tout autre nom, sa ligne attend : appuyez sur **« Utiliser un autre… »** et choisissez l’appareil ; son univers et tous ses mappages passent à celui-ci (le show change). Le bouton est aussi sur les contrôleurs MIDI que le programme ne connaît pas, pour passer leurs mappages à un autre appareil qui n’en a pas encore. Deux contrôleurs qui ont exactement le même nom ne se distinguent pas : si vous en débranchez un, l’autre peut prendre sa place jusqu’à son retour.

Un contrôleur branché qui ne s’ouvre pas (un autre programme l’utilise) apparaît en rouge, **« Ne s’ouvre pas : un autre programme l’utilise peut-être »**, avec un message : fermez ce programme et le contrôleur s’ouvre tout seul en quelques secondes. **« Rechercher à nouveau »** cherche ceux qui manquent et, de plus, ferme et rouvre un instant les contrôleurs branchés et leur renvoie leur mode et leurs LED, au cas où l’un d’eux ne répondrait plus ; au retour de veille, le programme le fait tout seul. Un nouveau contrôleur que le show n’utilise pas apparaît tout seul dans la liste ; si c’est une Akai APC ou un SMC-PAD en USB, ou s’il a des mappages dans ce show, une barre le dit sur les pages de préparation, **« Nouveau contrôleur MIDI : … »**, avec **« Activer »**. Dans le SHOW, en Direct et avec le SHOW verrouillé, pas de barre, qui déplacerait les boutons sous votre main : un message en bas le dit, « Nouveau contrôleur MIDI : … · activez-le dans Mappages › Appareils », et la barre attend sur les pages de préparation. Il ne s’active jamais tout seul.

> **Non testé avec du matériel réel :** seulement que Windows voit une APC mini mk2 débranchée puis rebranchée sur le même port USB. Restent à tester : le programme avec elle, un autre port USB, la débrancher et la rebrancher très vite, le retour de veille, un autre programme qui l’utilise, deux contrôleurs identiques, l’APC40 mkII et les pads MIDI Bluetooth.

## Mode Mapper

Le moyen le plus rapide de créer des mappages est le **mode Mapper** (« Apprendre ») :

1. Activez l’entrée de votre appareil dans « Appareils ».
2. Appuyez sur la **cible** de la barre du haut (ou sur **« Apprendre »** dans cette page). Les contrôles qui peuvent être mappés sont marqués en **violet** ; un nombre dans le coin indique combien de mappages ils ont déjà.
3. Cliquez sur un contrôle du programme : une scène de Direct, un master, un bouton du mixeur, un playback…
4. La barre violette indique « Bougez un contrôle de votre appareil ou appuyez sur une touche pour : … ». Bougez le fader, appuyez sur le pad ou sur une touche.
5. Le programme confirme « Mappé : … ». Passez au contrôle suivant.
6. Appuyez sur **« Terminé »** (ou Échap) pour sortir.

En mode Mapper, **Maj+clic** utilise le contrôle au lieu de le mapper. **Échap** annule le contrôle en attente ; un autre Échap quitte le mode. Le bouton « Mappages » de la barre violette vous amène sur cette page.

Un contrôle du programme peut avoir plusieurs mappages (par exemple, un pad d’un contrôleur et une touche).

> **Conseil :** quand vous apprenez un bouton d’une Akai APC ou un pad d’un SMC-PAD en USB, le mappage arrive déjà avec les LED en vert pendant que l’élément joue. Si vous l’apprenez depuis un bouton du SHOW ou un playback, il prend sa couleur au lieu du vert (voir [Les couleurs du SHOW sur les pads](mapeos.md#les-couleurs-du-show-sur-les-pads)).

### Ce qui peut être mappé

- **Barre du haut** : le [témoin de santé](directo.md#témoin-de-santé), GO, Stop, BeatGO, grand master, Blackout, Tout arrêter et « Armer les effets ».
- **Direct** : chaque scène, ◀ ▶, Pause et Libérer les groupes de l’en-tête, et dans chaque groupe sa libération, précédent, suivant et master.
- **Mixeur** : sur chaque bande, le dimmer, la teinte, la saturation, le stroboscope et sa vitesse, et les boutons Full, Blackout, Flash, Flash excl. et Full excl.
- **Programmer** : les palettes.
- **Playbacks** : les noms de page, ◀ ▶ de page, « Tout libérer », « Retour », le grand GO, et pour chaque playback sa ×, son nom (sélectionner), ses trois boutons et son fader.
- **SHOW** : les boutons et les faders (le fader entier, avec tous ses éléments), ◀ ▶ des sections de playbacks et les palettes des sections [Palettes](show.md#palettes) (sur le groupe choisi à ce moment-là).
- **La barre d’onglets** non : en mode Mapper, elle continue de changer de page. Pour ouvrir un onglet depuis un pad ou une touche, créez sur cette page un mappage [« Aller à un onglet »](mapeos.md#aller-à-un-onglet), et pour une page du SHOW, un mappage [« Page du SHOW »](mapeos.md#page-du-show).

## La liste des mappages

Dans **« Mappages »**, chaque ligne affiche le contrôle de l’appareil, ce qu’il pilote et son comportement. Un point violet indique un bouton et un point bleu un fader. Cliquez sur un mappage pour le modifier à droite, ou appuyez sur **« Ajouter »** pour en créer un vide.

Les touches et les boutons du contrôleur des listes de cues de QLC+ peuvent arriver comme mappages, et ceux de vos cuelists vont dans la copie pour QLC+ (voir [Scènes](escenas.md#cuelists-et-qlc)).

## Modifier un mappage

### Contrôle

- **Le type** : **MIDI**, **OSC**, **« Entrée DMX »**, **« Clavier »** ou **« La musique »** (ses graves, médiums, aigus ou son volume).
- **Appareil** : un appareil précis ou **« Tout appareil »**.
- **MIDI** : **CC** ou **Note**, son numéro (0–127) et le **Canal** MIDI (1–16).
- **OSC** : le chemin, par exemple `/scene/1`.
- **Entrée DMX** : le **Canal** (1–512).
- **Clavier** : la touche, par exemple `Q` ou `F9`.
- **« Apprendre le contrôle »** : appuyez dessus puis bougez le contrôle de l’appareil pour remplir tout ce qui précède.

### Pilote

Ce que fait le mappage. Les **boutons** :

| Destination | Ce qu’il fait |
|---|---|
| Lancer une scène | La scène choisie (ou « La scène sélectionnée »), dans son groupe. **« Macro FX sur un groupe… »** en crée une nouvelle avec une [macro FX](programar.md#macros-fx). |
| Scène N d’un groupe | La scène qui occupe cette place dans le groupe (**Numéro de scène**). |
| Libérer un groupe / Scène suivante d’un groupe / Scène précédente d’un groupe | Dans un groupe ou dans « Tous les groupes ». |
| Blackout, Tout arrêter, Tout mettre en pause, Tap tempo, Sur le 1, BeatGO, GO, Stop | Comme leurs boutons (GO et Stop choisissent le mode, comme dans la barre du haut : l’un des deux est toujours allumé). La LED de Tap tempo clignote au tempo du show. |
| Entrée DMX | Met dans les lumières et en retire le [DMX qui entre](salidas.md#mélanger-le-dmx-qui-entre). Éteinte si le show n’a pas d’entrée. |
| Palette | La palette sur ses propres fixtures ou sur un groupe de fixtures, avec son temps de montée et de descente. |
| Mixeur : full, blackout, flash, flash exclusif, full exclusif, stroboscope | Sur la bande choisie du mixeur. |
| Playback : GO, retour, pause / retour, flash, libérer, sélectionner | Sur un playback. |
| Playback : aller à une cue | Saute à la **Cue** indiquée (1 est la première de la liste). |
| GO du playback sélectionné / Retour du playback sélectionné | Comme le grand GO et « Retour » de Playbacks. |
| Page de playbacks N / suivante / précédente | Change la page de playbacks. |
| Libérer tous les playbacks | Comme « Tout libérer ». |
| Armer les effets spéciaux | Arme ou désarme les [effets spéciaux protégés](directo.md#effets-spéciaux-protégés). |
| Arrêt du show (maintenir 1 s) | Maintenu une seconde, met ou lève l’[arrêt du show](directo.md#arrêt-du-show). |
| Ramener ce qui jouait | Pendant 10 s après Tout arrêter ou Libérer les groupes (dans « Tous les groupes », pas dans un seul), relance ce qu’ils ont arrêté ; après une fermeture inattendue, ramène aussi ce qui jouait avant la fermeture (sa LED s’allume tant que c’est proposé). |
| Fondu au noir | Baisse la lumière pendant sa **Durée** (3 s par défaut ; la liste affiche « Fondu au noir — 3 s »), puis active le Blackout. |
| État du direct | Indique que vous avez vu les problèmes du [témoin de santé](directo.md#témoin-de-santé) : son pad cesse de clignoter. Ne change rien d’autre, et les actions des cues ne l’appuient jamais. |
| Aller à un onglet | Ouvre la page que vous choisissez en dessous, même si elle est masquée dans la barre. Voir [Aller à un onglet](mapeos.md#aller-à-un-onglet). |
| Page du SHOW / Page suivante du SHOW / Page précédente du SHOW | Le SHOW à l’écran sur cette page, même verrouillé. Voir [Page du SHOW](mapeos.md#page-du-show). |
| Shift : maintenu, les contrôles font autre chose | Tant que vous le maintenez, les contrôles font leurs mappages **« Avec Shift maintenu »**. Voir [Shift et banques](mapeos.md#shift-et-banques). |
| Banque : les 8 groupes suivants / Banque : les 8 scènes suivantes | Les mappages qui suivent les banques passent aux 8 suivants ; après les derniers, aux premiers. |
| Envoyer OSC / Envoyer MIDI | Envoie un message à un autre programme, comme la vidéo. Voir [Envoyer OSC et MIDI](mapeos.md#envoyer-osc-et-midi). |

Les **faders** :

| Destination | Ce qu’il bouge |
|---|---|
| Grand master | Le GM. |
| Master d’un groupe | Le master de ce groupe. |
| Vitesse en direct d’un groupe | La vitesse en direct des scènes en cours dans ce groupe (×1 au milieu). |
| Dimmer en direct d’une scène / Vitesse en direct d’une scène / Taille en direct d’une scène / Phase en direct d’une scène | Les curseurs en direct de la scène choisie (ou « La scène sélectionnée »). La taille (0–200 %, 100 % au milieu) et la phase (0–359°) sont celles de ses FX. |
| BPM | Le tempo. |
| Mixeur : dimmer, teinte, saturation, vitesse du stroboscope | Sur la bande choisie. |
| Fader du SHOW | Un fader du SHOW entier. |
| Playback : fader | Le fader d’un playback. |
| Vitesse des cues (toutes les cuelists) | La [vitesse de toutes les cuelists](playbacks.md#vitesse-des-cues) : ×0,1 en bas, ×1 au milieu, ×10 en haut. |
| Temps en direct d’un playback / Temps en direct du playback sélectionné | Le [temps de la cue](playbacks.md#temps-en-direct) en cours de fondu. En fader : au milieu, le temps avec lequel elle a commencé ; en bas ×0,1 et en haut ×10. En encodeur ou par pressions : 10 % de plus ou de moins par pas. |

Pour les playbacks, vous choisissez la **page** (« Page actuelle (suit) », qui suit la page affichée, ou une page fixe) et le numéro de **Playback**. Avec **« Ou une cuelist ou une scène, où qu’elle soit »**, le mappage agit sur cette cuelist ou cette scène sur n’importe quel playback où elle se trouve. Dans « aller à une cue », vous voyez à quelle cue il mène maintenant (« Maintenant : cue 3 de Chanson 1 »).

### La scène sélectionnée

Dans « Lancer une scène », « Dimmer en direct d’une scène », « Vitesse en direct d’une scène », « Taille en direct d’une scène » et « Phase en direct d’une scène », la liste des scènes commence par **« La scène sélectionnée »**. Ce mappage agit sur la dernière scène sur laquelle vous avez appuyé.

- **Sélectionnent une scène** : appuyer dessus dans Direct, sur un bouton du SHOW, sur un contrôleur ou sur le téléphone, et la lancer avec « Scène suivante d’un groupe » ou « Scène précédente d’un groupe ».
- **Ne la changent pas** : les faders du SHOW, les playbacks, les actions des cues et « Essayer » dans Scènes.
- Elle reste sélectionnée quand elle s’arrête. Elle n’est pas enregistrée : à l’ouverture d’un show ou d’un nouveau show, il n’y en a aucune.
- Sous la liste, vous voyez laquelle c’est maintenant (« Maintenant : Couplet »). Sans aucune, le mappage ne fait rien et sa LED reste éteinte.
- Un bouton lance, arrête ou flashe la scène sélectionnée au moment où vous appuyez, dans son groupe et selon GO / Stop. Sa LED montre l’état de cette scène.
- Sur un fader absolu, **« Reprendre le fader (sans moteur) »** s’active : quand la scène change, le niveau ne saute pas. Le fader prend la main quand il rejoint le niveau de la nouvelle scène. Vous pouvez le désactiver.
- Dans Direct, la scène sélectionnée porte une fine barre sur son bord inférieur, tant qu’un mappage utilise « La scène sélectionnée » ou en mode Mapper.

Exemple : les pads de l’APC lancent des scènes, et ainsi les sélectionnent. Un bouton rotatif va sur « Vitesse en direct d’une scène » › « La scène sélectionnée ». Il change la vitesse de la dernière scène sur laquelle vous avez appuyé.

### Aller à un onglet

**« Aller à un onglet »** ouvre une page du programme depuis un pad, une touche, OSC ou une entrée DMX, même si elle est masquée dans la [barre d’onglets](index.md#la-barre-donglets). Choisissez l’onglet sous **Pilote**. Ainsi n’importe quel onglet peut avoir une touche, même ceux qui n’ont pas de touche F, comme [Moniteur](monitor.md). Et une rangée de pads d’une APC peut servir de barre d’onglets.

- Il agit à l’appui et n’a pas de **Comportement**.
- Il ne demande jamais le mot de passe : si l’écran de cette page est verrouillé, la page ne change pas et un avis le signale.
- Il ne fait rien avec le SHOW verrouillé ni avec une boîte de dialogue ou un menu ouverts : aucune page ne change derrière eux.
- En mode Mapper, avec un contrôle en attente, appuyer sur le pad l’apprend et ne change pas de page.
- Sa LED affiche **« À l’écran »** tant que cette page est affichée et **« Une autre page »** sinon.
- Il ne peut pas être mis dans le SHOW ni pressé depuis le téléphone ou depuis une cue : le téléphone ne change jamais la page de cet ordinateur.
- Un mappage vers un onglet que cette version n’a pas (d’un show fait avec une version plus récente) est gardé tel quel et ne fait rien : la liste affiche « (absent de cette version) » et « Vérifier » le compte parmi les mappages qui ne font plus rien.

Non testé sur les contrôleurs.

### Page du SHOW

**« Page du SHOW »** affiche le SHOW à l’écran sur la page que vous choisissez sous **Pilote**. **« Page suivante du SHOW »** et **« Page précédente du SHOW »** passent à la page voisine de celle qu’affiche le SHOW. Ainsi une rangée de pads change les pages du SHOW sans toucher l’écran, même en mode borne.

- Il agit à l’appui et n’a pas de **Comportement**.
- Il fonctionne aussi avec le SHOW verrouillé (la borne), sans le déverrouiller, et ne demande jamais le mot de passe.
- Il ne fait rien avec une boîte de dialogue ou un menu ouverts. Après la dernière page, « suivante » ne fait rien, et avant la première, « précédente » non plus : il ne revient pas au début.
- Il suit sa page même si vous la déplacez ou la renommez. Si vous la supprimez, la liste affiche « page supprimée », il ne fait rien et « Vérifier » le compte parmi les mappages qui ne font plus rien.
- En mode Mapper, avec un contrôle en attente, appuyer sur le pad l’apprend et ne change pas de page.
- Sa LED : dans « Page du SHOW », **« À l’écran »** tant que le SHOW est affiché sur cette page et **« Une autre page »** sinon ; dans « suivante » et « précédente », allumée tant qu’il y a une page où aller.
- Il ne peut pas être mis dans le SHOW ni pressé depuis le téléphone ou depuis une cue.

Non testé sur les contrôleurs.

### Envoyer OSC et MIDI

**« Envoyer OSC »** et **« Envoyer MIDI »** envoient un message à un autre programme, comme la vidéo ou le son, en même temps que les lumières. Peuvent les envoyer un contrôle mappé, un bouton du SHOW, une cue dans ses actions au départ et une scène quand elle démarre ou s’arrête (dans Direct, dans ses propriétés, **« Messages… »**).

- **OSC** : l’**adresse** (par exemple, `/calque1/clip2`), la **valeur**, et l’**IP** et le **port** de l’autre programme. Dans la valeur, `1` est un nombre entier, `0.5` un décimal et tout le reste un texte ; vide, le message part sans valeur. L’IP `127.0.0.1` est ce même ordinateur.
- **MIDI** : l’**appareil**, le **message** (note, contrôle ou program change), le **canal**, le **numéro** et la **valeur**. L’appareil a besoin de son entrée et de son feedback activés dans **Appareils**. Une note se relâche toute seule aussitôt.
- **« Envoyer maintenant »** l’envoie, pour l’essayer.

Un contrôle ou un bouton envoie quand vous l’appuyez ; rien ne part quand vous le relâchez. Les messages d’une scène sont enregistrés dans le show, mais ils ne sont pas copiés quand vous la dupliquez. Quand vous ramenez ce qui jouait, ses messages de départ repartent ; quand vous mettez à jour une scène qui joue, non.

### Envoyer le tempo du show

Un appareil MIDI peut recevoir le BPM du show en **horloge MIDI** : le programme vidéo ou une boîte à rythmes vont alors avec les lumières. Dans **Appareils**, activez son entrée, son feedback et **« Envoyer le tempo »**. C’est enregistré dans le show. Les contrôleurs que le programme connaît n’ont pas cette option.

- Pour un autre programme de cet ordinateur, il faut un port MIDI virtuel. Dans ce programme, choisissez le port comme horloge d’entrée.
- À l’activation, il reçoit un « Start » au premier temps de la mesure suivante. **« Sur le 1 »** en envoie un autre à cet instant.
- Si vous utilisez le **Tap**, l’horloge rejoint la nouvelle pulsation en un ou deux temps, sans saut.

Non testé avec un programme vidéo.

### Shift et banques

Avec **Shift**, un pad ou un fader peut faire deux choses. Mappez un bouton du contrôleur sur « Shift : maintenu, les contrôles font autre chose ». Tant que vous le maintenez :

- Les contrôles qui ont un mappage **« Avec Shift maintenu »** ne font que celui-là. Les autres restent pareils.
- Leurs LED montrent ce qu’ils font maintenant, et les faders avec « Reprendre le fader » doivent rejoindre à nouveau leur niveau.
- Relâcher un pad relâche ce qu’il a pressé, même si vous avez relâché Shift avant.

Pour apprendre un mappage avec Shift, maintenez Shift et bougez le contrôle : la liste l’affiche comme « Shift + … ». Il y a un seul Shift pour tous les contrôleurs.

Les **banques** vont au-delà des 8 premiers groupes et scènes. Chaque appui sur « Banque : les 8 groupes suivants » ou « Banque : les 8 scènes suivantes » passe à la banque suivante, et un message dit laquelle est affichée. Les mappages avec **« Suit les banques »** changent : dans la deuxième banque, celui du groupe 1 est celui du 9 et celui de la scène 3, celui de la 11. Là où il n’y a ni groupe ni scène, le pad s’éteint.

Non testé sur les contrôleurs.

### Comportement

Pour les **boutons** :

- **« Bascule : chaque appui on / off »** : chaque appui allume ou éteint. Sur une scène, il s’appelle **« Appuyer : selon GO / Stop »** : il la lance ou l’arrête selon GO et Stop de la barre du haut.
- **« Flash : tant qu’on appuie »**.
- **« Allumer seulement »** / **« Éteindre seulement »**.

Les boutons de playback agissent à l’appui, sauf le flash, et n’ont pas cette option.

Sur **« Armer les effets spéciaux »**, « Bascule : chaque appui on / off » arme ou désarme, « Allumer seulement » arme, « Éteindre seulement » désarme et « Flash : tant qu’on appuie » les garde armés tant que vous maintenez. **« Arrêt du show »**, **« Ramener ce qui jouait »** et **« Fondu au noir »** n’ont pas cette option : l’arrêt du show compte combien de temps vous maintenez et quand vous relâchez (si le message de relâchement se perd, il change quand même au bout de la seconde, et la fois suivante fonctionne comme toujours) ; les deux autres agissent à l’appui. Les actions des cues n’arment jamais les effets, ne mettent pas l’arrêt du show, ne ramènent rien et ne font pas de fondu au noir.

Le flash d’un playback utilise l’attaque et la retombée de ce playback (voir [Propriétés d’un playback](playbacks.md#propriétés-dun-playback)). Avec « Ou une cuelist ou une scène, où qu’elle soit », il utilise celles du premier playback qui la contient ; si elle n’est sur aucun playback, c’est immédiat. Avec « Bascule », un appui pendant la retombée le fait remonter.

Pour les **faders** :

- **« Absolu : suit le fader »**.
- **« Incrémental : un pas par appui »** (pour des boutons qui montent ou descendent).
- **« Relatif : encodeur sans fin »** et **« Relatif : encodeur, 1 monte et 127 descend »** (encodeurs sans fin).
- **« De »** … **« à »** : la plage, de 0 à 100 %. **« Inverser »** la retourne.
- **« Pas % »** et **« En boucle »** (incrémental et relatif).
- **« Reprendre le fader (sans moteur) »** (absolu) : le fader du contrôleur ne pilote le niveau qu’après l’avoir rejoint, sans sauts. Avec un fader motorisé, ce n’est pas nécessaire. Sur le fader A/B d’un playback, la première valeur reçue dit seulement où il est ; ensuite, le fader du contrôleur doit rejoindre celui de l’écran.

### Feedback

En MIDI ou OSC, **« Feedback »** fait que le programme **allume le bouton de l’appareil** ou **bouge son fader motorisé**. Seul ce qui change est envoyé.

Un fader motorisé (absolu) ne bouge pas pendant que vous le bougez. Le programme attend que vous le laissiez immobile 0,4 s et ne le corrige que si sa cible a fini à une autre valeur, par exemple parce qu’autre chose l’a changée. Tant que vous n’y touchez pas, l’écran, une autre page de playbacks ou un autre contrôle le bougent aussitôt. Les encodeurs et les boutons n’attendent pas.

Pour les LED des boutons MIDI :

1. Dans **« LED de »**, choisissez **« Tout contrôleur (numéros) »** ou votre contrôleur : **Akai APC mini**, **Akai APC mini mk2**, **Akai APC40 mkII** ou **SMC-PAD**.
2. Pour **« Activé »**, **« Désactivé »**, **« En pause »** et, sur les scènes, **« En fondu »**, choisissez la couleur dans les échantillons (sur une APC) ou tapez la valeur (0–127) pour tout autre contrôleur.
3. Sur les pads RGB, choisissez aussi comment ils s’allument : **« Atténué »**, **« Plein »**, **« Pulsé »** ou **« Clignotant »** sur l’APC mini mk2 et le SMC-PAD, et **« Fixe »**, **« Pulsé »** ou **« Clignotant »** sur l’APC40 mkII. En pulsé ou en clignotant, le pad alterne entre la couleur et le noir. Sans rien choisir, « Activé » s’allume en **« Plein »** (**« Fixe »** sur l’APC40 mkII), « Désactivé » en **« Atténué »** (**« Fixe »** sur l’APC40 mkII) et « En fondu » en **« Pulsé »**.

**« En fondu »** (sur « Lancer une scène » et « Scène N d’un groupe ») : activez **« Couleur propre pendant le fondu »** et le bouton prend cette couleur pendant que la scène entre avec son fondu et pendant qu’elle sort avec le sien. Sur une cuelist, il la prend pendant le fondu de sa cue. Sinon, à l’entrée il s’allume comme « Activé » et à la sortie comme « Désactivé ». Une scène en pause ou en attente s’allume comme « En pause ».

Quand vous apprenez un pad d’une Akai APC : **« Armer les effets spéciaux »** s’allume en rouge tant qu’ils sont armés et reste éteint sinon (rouge à 100 % sur l’APC mini mk2) ; **« Arrêt du show »**, en rouge tant qu’il est en place et en rouge clignotant pendant que vous le maintenez ; **« Ramener ce qui jouait »**, en jaune tant que c’est possible (pulsant sur l’APC mini mk2 et l’APC40 mkII) ; **« Fondu au noir »** s’allume pendant le fondu. Les boutons à une seule LED s’allument comme d’habitude (l’arrêt du show clignote pendant que vous le maintenez). Non testé sur les contrôleurs.

**« État du direct »** a quatre états : **« Nouvelle erreur »**, **« Tout va bien »**, **« Avertissement »** et **« Erreur vue »** (celui-ci toujours avec sa couleur : il n’a pas d’interrupteur). Quand vous l’apprenez sur un pad d’une APC mini mk2 ou d’une APC40 mkII : magenta clignotant avec une nouvelle erreur, magenta avec une erreur vue, orange avec seulement des avertissements et éteint quand tout va bien (un pad vert allumé veut dire « en cours » dans les modèles). Sur un pad de l’une des deux fait à la main (en le choisissant dans **« Pilote »**, aussi sur un pad qui pilotait autre chose), sans rien choisir, « Nouvelle erreur » s’allume en **« Clignotant »** et « Erreur vue » en **« Plein »** (**« Fixe »** sur l’APC40 mkII) avec la couleur de « Nouvelle erreur » (ou celle de « En fondu », s’il l’apportait d’une scène) si vous n’en choisissez pas une autre ; ce que vous choisissez dans ses lignes l’emporte. Un pad qui pilotait autre chose garde ses couleurs et la façon dont s’allume « Avertissement », sauf si elle le confond avec « Nouvelle erreur » ou « Erreur vue » : « Avertissement » passe alors en **« Pulsé »** ; s’il était vert, choisissez d’autres couleurs, car un vert allumé veut dire « en cours ». L’APC mini de première génération n’a pas d’autres couleurs : rouge clignotant avec une nouvelle erreur, rouge avec une erreur vue et jaune clignotant avec des avertissements ; placez-le loin du pad de « Armer les effets spéciaux ». Sur un pad de l’APC mini de première génération fait à la main, clignoter n’est qu’un échantillon de plus (ceux marqués « ~ », comme « Rouge, clignotant »), et sur un autre contrôleur, qu’un numéro de plus : chaque état s’allume avec l’échantillon ou le numéro qu’il a, et « Erreur vue », sans le sien, comme « Nouvelle erreur ». L’appuyer veut dire « compris » : les problèmes actuels, avertissements compris, sont vus et le pad cesse de clignoter ; un nouveau le refait clignoter. Le pad d’un contrôleur débranché ne peut rien afficher. Non testé sur les contrôleurs.

Les LED du contrôleur s’éteignent quand vous fermez le programme, quand vous effacez un mappage ou le déplacez vers un autre contrôle, quand vous ouvrez un autre show ou quand vous désactivez l’appareil ou son feedback.

### Les couleurs du SHOW sur les pads

Un pad RGB d’une Akai APC (APC mini mk2 ou APC40 mkII) que vous apprenez depuis un **bouton du SHOW** s’allume de la couleur de ce bouton : plein pendant qu’il joue, atténué quand il est éteint (sur l’APC40 mkII, une teinte plus sombre de la même couleur) et pulsé en pause. Si vous changez la couleur du bouton, le pad change avec elle, et si vous déplacez le bouton dans sa section, le pad le suit. Un bouton en **« Flash : tant qu’on appuie »** donne un pad en flash. L’APC mini de première génération n’a que le vert, le rouge et le jaune : le pad prend la plus proche et s’éteint quand rien ne joue ; avec un bouton bleu, cyan, violet, blanc ou gris, il garde ses propres couleurs. Un bouton sans couleur propre donne au pad le bleu qu’il a dans le thème « Sombre » et sur le téléphone, même si vous utilisez un autre thème.

Les pads que vous apprenez depuis les boutons d’un **playback** (GO, Pause/Retour, Flash) prennent la couleur du playback : la sienne ou, s’il n’en a pas, celle de son type de scène. Ils suivent le playback qui est à cette place : si vous changez de page de playbacks, ils prennent la couleur de celui de la nouvelle page ; avec la place vide, ils restent comme ils étaient.

Dans l’éditeur du mappage, **« Couleur de la LED »** dit d’où elle vient (« Du bouton du SHOW : Rouge · Principale ») :

- **« Chercher dans le SHOW »** : les boutons du SHOW qui font la même chose que le mappage, avec leur couleur. Choisissez-en un et le pad prend sa couleur.
- **« Couleurs propres »** : retire le lien. Le pad garde les couleurs qu’il a et vous pouvez les choisir dans les échantillons.
- **« Désactivé »** : **« Sa couleur, atténuée »** ou **« Sombre »**.

Si son bouton n’est plus là (par exemple, vous avez supprimé sa section), le pad prend la couleur du bouton qui fait la même chose ailleurs dans le SHOW ; s’il y en a plusieurs de couleurs différentes, il garde celles qu’il avait jusqu’à ce que vous en choisissiez un. Tout arrêter, tap et BeatGO n’ont pas d’état : leur pad s’allume atténué et passe en plein tant que vous le maintenez. Les pads de **« Armer les effets spéciaux »**, **« Arrêt du show »**, **« Ramener ce qui jouait »**, **« Fondu au noir »** et **« État du direct »** gardent toujours leurs couleurs ; les boutons à une seule LED et les touches n’ont pas de couleur.

Pour les pads d’un contrôleur qui a déjà des mappages (par exemple, de « Tout mapper »), ouvrez **« Tout mapper »** sur sa ligne dans « Appareils » et choisissez **« Prendre les couleurs du SHOW »**. Chaque pad qui fait la même chose qu’un bouton du SHOW prend sa couleur, et les boutons d’un playback sans bouton dans le SHOW, celle du playback. Un message dit combien de pads ont pris une couleur et combien font la même chose que des boutons de plusieurs couleurs : pour ceux-là, choisissez-en un avec « Chercher dans le SHOW ». Les pads qui prennent déjà une couleur ne changent pas.

Dans la liste des mappages, un carré montre la couleur avec laquelle chaque pad s’allume, avec un maillon si c’est celle d’un bouton du SHOW ou d’un playback. Le lien est enregistré avec le show.

> **Non testé avec du matériel réel :** à quel point les couleurs des pads ressemblent à celles de l’écran, si l’atténué se distingue bien de l’éteint, les teintes sombres de l’APC40 mkII et le timing des messages MIDI. Les couleurs viennent de la table de couleurs de chaque contrôleur.

### Dupliquer et supprimer

**« Dupliquer »** crée une copie du mappage (utile pour un autre appareil ou un autre canal) et **« Supprimer »** l’efface. Une question le confirme avant. Dans la liste, **↑** et **↓** passent d’un mappage à l’autre, **Suppr** supprime celui qui est sélectionné et **« Rechercher… »** la filtre.

## Clavier

Les mappages de clavier fonctionnent sur n’importe quelle page et ont la priorité sur les raccourcis du programme qui utilisent la même touche. Ils ne se déclenchent pas pendant que vous tapez dans un champ de texte (dans Programmer, tant que la ligne de commande a le clavier) ni avec Ctrl ou Alt enfoncé. Les boutons du SHOW ont en plus leur propre touche, qui ne fonctionne que sur la page Show (voir [Show](show.md#options-dun-bouton)). La touche **Pause** est celle de l’[arrêt du show](directo.md#arrêt-du-show) (appuyée deux fois) et ne peut pas être apprise. Si un show avait déjà un mappage sur Pause, Pause continue à faire ce que fait ce mappage et non l’arrêt du show, qui reste possible avec un bouton du SHOW, un pad ou le téléphone : à son ouverture un message le dit une fois (« Ce show mappe la touche Pause : … »), sa ligne s’affiche en orange (« Touche PAUSE (à la place de l’arrêt du show) ») et l’éditeur avertit sous la touche. Supprimez-le ou donnez-lui une autre touche pour avoir l’arrêt du show sur Pause. Un mappage de clavier vers « Arrêt du show » sur une autre touche se maintient 1 s, comme un pad (sur un portable sans Pause) ; si le programme perd le clavier pendant que vous la maintenez (une autre fenêtre, un message de Windows), elle est relâchée et rien ne change.

## Modèles pour Akai APC

**« Tout mapper »** assigne d’un coup un contrôleur entier. Ce bouton se trouve sur chaque appareil MIDI de l’onglet « Appareils » :

1. Appuyez sur **« Tout mapper »** sur votre contrôleur.
2. Choisissez le modèle :
   - **« Akai APC mini → Groupes »** / **« Akai APC mini mk2 → Groupes »**
   - **« Akai APC mini → Playbacks »** / **« Akai APC mini mk2 → Playbacks »**
   - **« Akai APC40 mkII → Playbacks »**
   - **« SMC-PAD → Groupes »** (voir [Le SMC-PAD en USB](mapeos.md#le-smc-pad-en-usb))
3. Lisez ce que fait chaque contrôle et appuyez sur **« Mapper »**. Les mappages que cet appareil avait sont remplacés ; si son entrée était désactivée, elle est activée.

**→ Groupes** (APC mini et mk2) : chaque colonne de pads lance les scènes d’un groupe (vert : en cours ; jaune : prête ; éteint : pas de scène). Les faders sont les masters des groupes et le dernier le grand master. Les boutons sous les pads libèrent les groupes ; ceux de droite sont banque de groupes, banque de scènes, pause, tap, BeatGO, précédent, suivant et flash. Avec Shift maintenu, chaque pad fait le flash de sa scène, chaque fader est la vitesse de son groupe, et le premier bouton de droite est blackout et le dernier, tout arrêter. Les faders reprennent le niveau.

**→ Playbacks** (APC mini et mk2) : chaque colonne est un playback 1-8 de la page de playbacks actuelle : son fader (il reprend le niveau) et, depuis le bas, GO, Pause/Retour, Flash et ses 5 premières cues (la cue 1 en haut). Le bouton sous les pads le libère. Le dernier fader est le grand master ; les boutons de droite sont page précédente et suivante, GO et Retour du playback sélectionné, blackout (avec Shift), tap, BeatGO et tout arrêter (avec Shift). Si le fader d’un playback est en A/B (voir [Le fader](playbacks.md#le-fader)), chaque course du fader de l’APC est un GO dont vous faites le fondu à la main.

**→ Playbacks** (APC40 mkII) : chaque piste est un playback 1-8 de la page actuelle : son fader, GO sur le bouton de piste, Pause/Retour sur S, Flash sur l’armement d’enregistrement, sélectionner et libérer, et ses 5 premières cues sur les clips (vert : en cours ; vert pulsé : la suivante ; bleu atténué : les autres). Les boutons de scène vont aux pages 1-5, les boutons de banque changent la page et le groupe, et Play et Record sont GO et Retour du playback sélectionné. Les potentiomètres device sont les faders des playbacks 9-16 et les potentiomètres de piste, les masters des premiers groupes.

L’APC mini mk2 passe d’elle-même en mode Session, et l’APC40 mkII en mode Ableton : au démarrage du programme, à l’ouverture d’un show, quand vous activez son feedback, quand vous la rebranchez et avec « Tout mapper ». En mode Note ou Batterie, les pads de la mk2 n’atteignent pas les mappages.

> **Conseil :** après « Tout mapper », chaque contrôle apparaît comme un mappage normal dans la liste : vous pouvez changer n’importe lequel, ou l’effacer, sans toucher aux autres.

**Vos modèles :** dans le même menu, **« Enregistrer ses mappages comme modèle… »** enregistre dans un fichier `.dtcmap` les mappages du contrôleur, avec les couleurs de ses LED. **« Avec un de mes modèles… »** l’applique à n’importe quel contrôleur, dans ce show ou dans un autre, et remplace les mappages de cet appareil. Chaque contrôle va à ce qui porte le même nom dans ce show (sa scène, son groupe, sa palette ou sa page du SHOW) ; les playbacks vont par leur page et leur numéro. Ce qui n’y est pas ne fait rien, et un message dit combien d’éléments manquent. Les mappages de faders du SHOW ne passent qu’entre des shows avec les mêmes pages, comme deux versions d’un même show. Utilisez-le sur un contrôleur du même modèle : chaque modèle a ses notes et ses couleurs.

## Le SMC-PAD en USB

Le **SMC-PAD** (16 pads de couleur, 8 molettes et 5 boutons) prend ses couleurs du programme quand il est **branché en USB** : activez-le dans « Appareils » sous son nom, **SMC-PAD** (ses autres ports, « MIDIIN2 (SMC-PAD) » et « MIDIIN3 (SMC-PAD) », ne sont pas nécessaires). Ses pads ont les mêmes couleurs que ceux de l’APC mini mk2 et s’allument des mêmes façons, aussi avec les [couleurs du SHOW](mapeos.md#les-couleurs-du-show-sur-les-pads). Ses molettes et ses boutons se mappent, mais n’ont pas de lumière.

- **En Bluetooth**, il se mappe de la même façon, mais ses pads ne prennent pas de couleurs. Si vous l’aviez déjà mappé en Bluetooth, branchez-le en USB et, sur la ligne de son port Bluetooth, appuyez sur **« Utiliser un autre… »** et choisissez **SMC-PAD** : tous ses mappages passent à l’USB, cette fois avec des couleurs.
- **« Tout mapper » › « SMC-PAD → Groupes »** : chaque colonne de pads lance les 4 premières scènes d’un groupe, de haut en bas (vert : en cours ; jaune : prête ; éteint : pas de scène) : les groupes 1-4 avec PAD BANK allumé et 5-8 avec PAD BANK éteint. Les molettes sont les masters des groupes et reprennent le niveau. ◀ change la banque de groupes, ▶ celle de scènes, lecture est BeatGO, stop est tout arrêter et enregistrer est Shift. Avec Shift maintenu, les pads lancent les scènes 5-8, les molettes sont la vitesse des groupes, lecture est tap et stop est blackout.
- **Avec PAD BANK éteint**, les notes de ses pads changent avec l’octave de l’appareil. Le modèle utilise celle qu’il a quand on le branche.
- **Pendant que vous appuyez sur un pad**, l’appareil change sa lumière de lui-même ; au relâchement, la couleur du programme revient.
- **Ses propres couleurs ne sont pas perdues** : le programme n’enregistre rien dans sa mémoire. Elles reviennent quand vous le désactivez, coupez son feedback, fermez le programme ou le débranchez.

> **Non testé avec du matériel réel :** sur un vrai SMC-PAD, ses couleurs, ses luminosités et la pulsation ont été vues, avec un essai à part. Reste à l’utiliser avec le programme dans un show, pendant des heures et avec une autre version de l’appareil.

## Moniteur

**« Moniteur »** affiche les **messages entrants et sortants** : l’heure, **IN** ou **OUT**, l’appareil (ou « Clavier »), le message et sa valeur. Bougez un contrôle d’un appareil activé pour voir ce qu’il envoie. **« Effacer »** vide la liste. Le même moniteur, avec la même liste, se trouve sur la page [Moniteur](monitor.md#entrées), à côté de la sortie DMX et de ce qui joue.

Le moniteur affiche en **OUT** les changements de mode envoyés par le programme : « SysEx · mode Session » sur l’APC mini mk2 et « SysEx · mode Ableton » sur l’APC40 mkII.

Le voyant vert de la cible, dans la barre du haut, clignote à chaque message reçu.

## Alt+clic

Hors du mode Mapper, **Alt+clic** sur un contrôle mappable l’envoie au SHOW : voir [Show](show.md#envoyer-nimporte-quel-contrôle-au-show).
