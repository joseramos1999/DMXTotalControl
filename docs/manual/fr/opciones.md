# Options

![La page Options](../img/opciones.png)

**Options** (F9) réunit les réglages du programme. À gauche se trouvent les réglages généraux, le démarrage, le verrouillage, la sécurité pendant le show, la sauvegarde automatique et les fermetures inattendues, les versions et la seconde copie, la lecture et l’audio ; à droite, la télécommande, la bibliothèque de fixtures, les mises à jour, l’aide et « À propos ». Les boutons du haut mènent à chaque section.

Les réglages de cette page appartiennent à l’ordinateur, pas au show : ils valent pour tous les shows que vous ouvrez. Seul l’arrêt du show (dans [Sécurité pendant le show](opciones.md#arrêt-du-show)) est enregistré avec le show.

## Général

- **Langue** : « Langue du système », Español, English, Português, Français, Italiano ou Deutsch. S’applique au prochain démarrage du programme.
- **Thème** : **Sombre**, **Clair**, **Contraste élevé** ou **Nuit (atténué)**. Il change immédiatement. Clair, pour les salles éclairées ; Contraste élevé, pour lire de loin ; Nuit, très sombre et en rouge, pour une régie dans le noir sans vous éblouir. La [télécommande](remoto.md) suit le même thème.
- **Taille de l’interface** : de 80 % à 150 %, plus petite pour les petits portables et plus grande pour les écrans tactiles. S’applique au prochain démarrage du programme.
- **Ouvrir le dernier show au démarrage**.
- **Page au démarrage** : la page qui s’ouvre au démarrage, un des onglets ou **La dernière utilisée**. Après une fermeture inattendue, c’est toujours Direct qui s’ouvre, et aussi si l’écran de cette page est verrouillé (au démarrage, le mot de passe n’est jamais demandé). Ne compte pas si le SHOW s’ouvre en plein écran au démarrage.
- **Barre d’onglets** : **Personnaliser…** choisit quels onglets sont dans la barre latérale et dans quel ordre, sur cet ordinateur. Voir [La barre d’onglets](index.md#la-barre-donglets).
- **Vérifier l’installation à l’ouverture d’un show** (activé) : quelques secondes après l’ouverture d’un show, si la [vérification de l’installation](patch.md#vérifier-linstallation) trouve quelque chose de grave, une barre le dit sur les pages de préparation (dans le SHOW, en Direct et avec le SHOW verrouillé, un message). Désactivé, elle n’avertit pas et les fixtures sans leur définition sont signalés à part (ceux d’un canal, toujours à part) ; « Vérifier » continue à compter.

> **Conseil :** le thème Clair convient mieux aux répétitions de jour ou en plein air ; Contraste élevé, quand il y a beaucoup de lumière autour de l’écran.

## SHOW et verrouillage

- **Ouvrir le SHOW en plein écran au démarrage** : pour les installations et les bornes. Le programme démarre sur la page Show en plein écran.
- **…et verrouillé** : il démarre en plus verrouillé : seulement le SHOW, sans navigation. Pour sortir, maintenez le bouton du cadenas enfoncé (avec le mot de passe, s’il y en a un). Voir [Show](show.md#plein-écran-et-verrouillage).
- **Verrouiller les écrans** : **« Verrouiller… »** / **« Déverrouiller… »**. C’est la même chose que le cadenas de la barre du haut.

### Verrouiller les écrans

Le verrouillage évite que quelque chose change par erreur pendant le show. Direct et le SHOW continuent de fonctionner, et les playbacks continuent de jouer.

1. Appuyez sur le **cadenas** de la barre du haut (ou sur « Verrouiller… » ici).
2. Choisissez ce qu’il faut verrouiller :
   - **Configuration** : Patch, Fixtures, Sorties, Mappages et Options. Il n’est pas non plus possible d’ouvrir ou de créer un autre show.
   - **Programmation** : Programmer et Scènes. Dans Playbacks, il n’est pas possible d’enregistrer, de mettre à jour ni d’assigner.
   - **Modification du SHOW** : les pages du SHOW s’utilisent, elles ne se modifient pas.
3. Si vous le souhaitez, tapez un **mot de passe** (il est facultatif).
4. Appuyez sur **« Verrouiller »**.

Les pages verrouillées portent un cadenas dans la barre latérale. Quand vous en ouvrez une, le mot de passe est demandé (s’il y en a un) et tout est déverrouillé. Pour déverrouiller, appuyez sur le cadenas de la barre du haut. **« Supprimer le mot de passe »** se trouve dans la même fenêtre, au moment de verrouiller.

## Sécurité pendant le show

Ce qui protège le show pendant le direct (voir [Sécurité pendant le show](directo.md#sécurité-pendant-le-show)) :

- **Garder l’ordinateur éveillé** (activé par défaut) : tant que le programme est ouvert, Windows ne met pas l’ordinateur en veille et n’éteint pas l’écran. Quand vous fermez le programme, ou désactivez ce réglage, Windows recommence comme d’habitude. Rien ne change dans les réglages de Windows.
- **Mode show** (désactivé par défaut) : fermer le programme ou ouvrir un autre show demande de maintenir un bouton enfoncé. Verrouiller le SHOW l’active ; le déverrouiller ne le désactive pas. Le bouclier de la barre du haut l’active et le désactive aussi (voir [Mode show](directo.md#mode-show)).
- **Tout arrêter en fondu** : de 0 à 5 s (0 par défaut : tout de suite, comme toujours). Les fonctions baissent pendant cette durée ; Échap deux fois, tout de suite. Pendant 10 secondes, Ctrl+Z ramène ce qui a été arrêté (voir [Tout arrêter en fondu](directo.md#tout-arrêter-en-fondu)).
- **Désarmer les effets inutilisés après** : de 0 à 120 minutes sans déclenchement (10 par défaut ; 0, « Jamais »). Jamais pendant qu’un effet se déclenche (voir [Effets spéciaux protégés](directo.md#effets-spéciaux-protégés)).
- **Sur batterie** et **La suspension sélective USB est activée** n’apparaissent que quand c’est le cas. Le premier dit combien de batterie il reste ; le second a **« Comment la désactiver »**, qui ouvre la section [Suspension sélective USB](opciones.md#suspension-sélective-usb), plus bas.

### Arrêt du show

Ce qu’éclaire l’[arrêt du show](directo.md#arrêt-du-show), et à quel niveau. Ceci est enregistré avec le show, dans sa section de DMX Total Control (QLC+ ne le lit pas).

- **Fixtures** : **« Toutes les lumières »** (par défaut) ou **« Ces groupes… »**, qui ouvre la liste des groupes de fixtures du show pour les cocher (« Groupes qu’éclaire l’arrêt du show »). Sans aucun coché, toutes les lumières. Un groupe supprimé disparaît de lui-même. Des groupes choisis, seules les lumières s’allument : jamais leur fumée, leurs hazers, leurs stroboscopes ni leurs lasers.
- **Niveau** : de 0 à 100 % (100 par défaut).

S’allument les lyres, les scanners, les PAR et washes, les barres LED, les blinders et les dimmers. Un dimmer générique (Generic › Generic Dimmer) seulement quand son nom dit que c’est une lumière (PAR, FRESNEL, DIMMER, BLINDER, PROJECTEUR, DÉCOUPE, CONTRE, LUMIÈRE, SPOT, PC, SALLE…) ou que son icône sur le plan est celle d’une lumière. Ceux qui s’appellent VIDÉO, TRIGGER, DÉCLENCHEUR, RELAIS, MOTEUR, ÉCRAN, KABUKI, RIDEAU… restent tels quels, même dans un groupe choisi ; un PYRO… est un effet spécial protégé et s’éteint. Pour en éclairer un, donnez-lui une icône de lumière dans Patch › « Aspect » › « Icône ». Les dimmers de la bibliothèque s’allument comme toujours.

<a id="usb-selective-suspend"></a>

### Suspension sélective USB

Windows peut suspendre un port USB qui lui semble inactif pour économiser l’énergie, et l’interface DMX avec lui : la sortie s’arrête en plein show. C’est un réglage du mode de gestion de l’alimentation de Windows. Le programme ne fait que le lire au démarrage (et le signale par une barre bleue et sur cette page) : il ne le change jamais. Pour la désactiver :

1. Ouvrez le **Panneau de configuration** › **Matériel et audio** › **Options d’alimentation**.
2. À côté du mode que vous utilisez, cliquez sur **« Modifier les paramètres du mode »**, puis sur **« Modifier les paramètres d’alimentation avancés »**.
3. Ouvrez **« Paramètres USB »** › **« Paramètre de la suspension sélective USB »** et choisissez **« Désactivé »** pour **« Sur batterie »** et pour **« Sur secteur »** (sans batterie, il n’y a qu’une valeur).
4. Cliquez sur **« OK »**.

Si l’interface s’arrête encore, ouvrez le **Gestionnaire de périphériques** et, dans les propriétés de chaque **« Concentrateur USB racine »**, onglet **« Gestion de l’alimentation »**, décochez **« Autoriser l’ordinateur à éteindre ce périphérique pour économiser l’énergie »**. Les noms peuvent un peu changer selon la version de Windows.

> **Non testé avec du matériel réel :** les changements de batterie et d’alimentation, le pourcentage de batterie, l’effet réel de garder l’ordinateur éveillé et la lecture de la suspension sélective USB.

## Sauvegarde automatique et fermetures inattendues

- **Enregistrer une copie de récupération**, **Toutes les (minutes)** : de 1 à 60.
- **Rouvrir le programme après une erreur** (activé) : après une erreur, le programme se rouvre tout seul en quelques secondes, au repos, et demande ; pas après une session de moins de 60 s ni deux fois en 10 minutes (voir [Après une fermeture inattendue](directo.md#après-une-fermeture-inattendue)).

La sauvegarde automatique ne touche pas au fichier du show : toutes les quelques minutes, s’il y a des modifications non enregistrées, elle enregistre à part une copie de récupération, et le point **●** reste affiché. Seul **Enregistrer** écrit le fichier ; la version d’avant le premier enregistrement de chaque session est gardée en `.bak`. De plus, chaque Enregistrer garde le fichier qu’il remplace dans le dossier « Versions » (voir [Versions précédentes](opciones.md#versions-précédentes)). La copie est supprimée quand vous enregistrez, quand vous fermez (en enregistrant ou non) et quand vous ouvrez un autre show. Si le programme se ferme de façon inattendue, il vous propose à la réouverture ce qui jouait et la copie dans un seul avis (« Le programme s’est fermé brusquement », avec « Récupérer aussi les modifications non enregistrées »), ou seulement la copie si rien ne jouait (« Récupérer le show non enregistré ? ») : la récupérer ouvre ce show avec ses modifications, toujours non enregistrées ; enregistrez-le pour les garder. Une copie que vous n’utilisez pas n’est pas effacée : elle est mise de côté, dans « Copies de récupération » (la flèche **▾** à côté d’« Ouvrir »), jusqu’à ce que vous enregistriez de nouveau son show ou pendant 30 jours. « Abandonner », dans « Récupérer le show non enregistré ? », l’efface. La barre du haut affiche l’heure de la dernière copie (« copie de récupération… ») ; si elle échoue (un disque plein), un avertissement apparaît en rouge, et le [témoin de santé](directo.md#témoin-de-santé) le rappelle en orange jusqu’à la prochaine bonne copie ou jusqu’à ce que vous enregistriez. « Ouvrir Options », dans sa liste, vous amène à cette section, qui le dit aussi.

## Versions et seconde copie

En plus de la sauvegarde automatique, deux protections de plus pour le fichier du show : les versions précédentes, à côté du show, et une seconde copie dans un autre dossier (une clé USB ou le portable de secours).

### Versions précédentes

Chaque **Enregistrer** garde le fichier du show qu’il remplace, tel qu’il était, dans un dossier **« Versions »** à côté du show, avec la date et l’heure où ce fichier a été enregistré : `Versions\EDC 2026-11-21 23.15.07.qxw`. De même pour enregistrer par-dessus un autre fichier avec « Enregistrer sous… » (celui qui était là est gardé, dans son propre dossier), pour la copie pour QLC+ par-dessus un fichier et pour « Revenir à cette version ». Si rien n’a changé, il n’y a pas de version ; la sauvegarde automatique, les importations et les copies de récupération ne font pas de versions. Le dossier prend son nom dans la langue du programme quand il est créé (Versiones, Versions, Versões, Versioni, Versionen) et tous sont lus. Le `.bak` reste comme toujours.

- **Garder les versions précédentes** (activé par défaut). Désactivé, aucune nouvelle version n’est faite, mais celles qui existent restent visibles et s’ouvrent.
- **Garder les plus récentes** : de 5 à 100 (20 par défaut), et **…et la plus récente de chaque jour, pendant (jours)** : de 0 à 365 (30 par défaut ; 0, seulement les plus récentes). 50 au plus par show, ou le nombre du dessus s’il est plus grand. Celles en trop sont retirées à l’enregistrement et vont à la Corbeille (supprimées si le lecteur n’en a pas). Si vous baissez les nombres, un avertissement dit combien le prochain Enregistrer en retirera (« Au prochain Enregistrer, 6 versions de « EDC » seront supprimées »).

Les versions sont dans la flèche **▾** à côté d’« Ouvrir », dans **« Versions précédentes »**, la plus récente en haut : « Aujourd’hui 18:40 », « Hier 23:15 », « jeu. 19 nov. · 21:02 », avec « · 1.1.0 » si une autre version du programme l’a enregistrée, et une coche sur celle qui est ouverte ; tout en haut, avant la liste, **« Ouvrir le dossier des versions »**. Sans versions (un show sans titre ou pas encore enregistré deux fois), l’entrée est grisée (et, avec les versions désactivées, elle le dit). En ouvrir une remplace le show ouvert comme « Ouvrir » (il demande d’abord s’il faut enregistrer les modifications et, en Mode show, de maintenir un bouton enfoncé) : elle s’ouvre sans titre, comme « EDC (version 2026-11-21 23.15) », avec les sons, vidéos et images du dossier du show, et le fichier du show n’est pas touché. Une barre bleue le dit sur les pages de préparation (toutes sauf Direct et le SHOW), avec **« Revenir à cette version »** (il demande d’abord ; le show qui était là devient une version, même avec les versions désactivées ; s’il n’est plus dans son dossier, la version y est enregistrée sous son nom), **« Enregistrer sous… »** (dans le dossier du show, avec ce nom) et **« Ouvrir le show actuel »**. Dans Direct, dans le SHOW et avec le SHOW verrouillé, pas de barre, qui déplacerait les boutons sous la main : un message le dit une fois à l’ouverture, avec l’endroit où sont ses boutons, et la barre apparaît quand vous passez à une page de préparation. Un fichier d’un dossier de versions s’ouvre toujours ainsi, aussi depuis l’Explorateur, et n’est jamais enregistré par-dessus. Pour récupérer une seule scène effacée, importez-la depuis la version (voir [Patch](patch.md#importer-dun-autre-show)).

### Seconde copie

Avec **« Copier aussi dans un autre dossier »**, chaque **Enregistrer** copie aussi le show dans un autre dossier : une clé USB, ou un dossier partagé du portable de secours. C’est une copie à sens unique : ce qui change là-bas ne revient jamais sur cet ordinateur, et les versions précédentes restent ici. Le show va dans un dossier qui porte le nom du dossier du show (`E:\DTC\DMXTotalControl\EDC.qxw` ; « Shows » pour un show à la racine d’un lecteur), ainsi les sons et les vidéos restent à leur place sur l’autre ordinateur. Les fixtures voyagent dans le fichier du show. Les copies n’entrent jamais dans les shows récents.

- **Copier aussi dans un autre dossier** (désactivé par défaut) et **Dossier de la copie**, avec **« Choisir… »** : un dossier pour tous les shows. Il s’affiche avec le nom de son lecteur : « E:\DTC (« KINGSTON ») ». On ne peut choisir ni le dossier du show ouvert (ni un dossier à l’intérieur) ni un dossier de versions.
- **Copier aussi les sons, vidéos et images** (activé par défaut) : ceux qui sont dans le dossier du show, seulement s’ils y manquent ou ont changé. Ceux qui sont hors du dossier ne sont pas copiés, et en dessous il est dit combien et lesquels (« 1 fichier du show est hors de son dossier et n’est pas copié : Outro.wav »). Le SHOW garde ses images par leur chemin complet : elles ne se verront pas sur un autre ordinateur si le dossier change (elles sont nommées en dessous).
- En dessous, où en est la copie : « Dernière copie : « EDC » à 19:09 », « Copie de « EDC » · Intro.wav (42 %) », en orange le dossier qui n’est pas là ou ne répond pas, en rouge une erreur (le lecteur plein, protégé en écriture, un fichier de plus de 4 Go sur un lecteur FAT32… ; un fichier qui ne peut pas partir, comme celui-là, laisse partir les autres). **« Copier maintenant »** réessaie ce qui attend (en mode show, avec aussi ses sons, vidéos et images) ou, si rien n’attend, copie le show ouvert.

Elle ne bloque jamais le programme : la copie se fait à part, après l’enregistrement du show ; les sons et les vidéos à 4 Mo/s au plus, et en mode show seulement le fichier du show (le reste avec « Copier maintenant » ou à la fin du mode show ; si le mode show est activé au milieu d’une copie, ce qui manque attend). Si le dossier n’est pas là à l’enregistrement (la clé n’est pas branchée), un message le dit une fois par show, sous « Show enregistré » (« Le second dossier n’est pas là (E:\DTC) : la copie sera faite à son retour »), le nom du show dans la barre du haut est suivi de **« · sans seconde copie »** en orange jusqu’à ce qu’il soit copié, et le [témoin de santé](directo.md#témoin-de-santé) dit « Seconde copie en attente » (« Ouvrir Options » amène à cette section). Elle est réessayée à l’enregistrement, au branchement d’un lecteur, chaque minute, avec « Copier maintenant » et à la réouverture du programme, et elle le dit une fois faite : « Copie faite dans E:\DTC ». Un dossier qui met plus de 20 s à répondre s’affiche en orange (« le dossier ne répond pas ») : rien n’est annulé. Une clé qui change de lettre (elle était E: et elle est maintenant F:) est retrouvée toute seule ; une clé formatée à nouveau, seulement si elle a le même nom et que le dossier y est encore ; sinon, « choisissez à nouveau le dossier dans Options » (choisir à nouveau le même dossier, sur une nouvelle clé à cette lettre, marche aussi : on regarde à nouveau sur quel lecteur il est).

Elle n’écrit jamais par-dessus une copie modifiée sur un autre ordinateur (le portable de secours y a enregistré) : elle la met d’abord de côté sous un autre nom, « EDC (modifié sur un autre ordinateur 2026-11-21 19.09).qxw », et un message le dit (un seul pour tous les fichiers d’une copie) ; le témoin de santé le rappelle (« Une copie modifiée sur un autre ordinateur a été mise à part ») jusqu’à l’ouverture d’un autre show. Un lecteur FAT32 garde l’heure locale : après le passage à l’heure d’été ou d’hiver, ses copies ne comptent pas comme modifiées. Une copie à moitié faite (une clé retirée pendant la copie) ne remplace jamais la précédente. Si le show n’a pas pu être enregistré (un disque plein), la copie se fait quand même avec ce qui allait être enregistré : « EDC.qxw n’a pas pu être enregistré, mais il y en a une copie dans E:\DTC\DMXTotalControl\EDC.qxw ». Un show ouvert depuis le second dossier n’est pas copié. À la fermeture, le programme attend au plus 3 s une copie qui ne finit pas ; ce qui manque est copié à la prochaine ouverture.

> **Non testé avec du matériel réel :** des clés USB retirées en pleine copie, des lecteurs FAT32 et exFAT, des lettres de lecteur qui changent, le dossier partagé d’un portable en veille, une clé USB bloquée à la fermeture du programme, la fenêtre « Il n’y a pas de disque dans le lecteur » de Windows, les dossiers OneDrive et la sortie DMX USB pendant une grosse copie.

### Un show enregistré avec une version plus récente

Depuis cette version, le fichier du show dit quelles parties il contient. À l’ouverture d’un show enregistré avec une version plus récente de DMX Total Control, une barre le dit (la bleue et l’orange sur les pages de préparation ; dans Direct, dans le SHOW et avec le SHOW verrouillé, un message avec son texte à l’ouverture) :

- **Bleue** (peut être masquée) : seule la version est plus récente ; il peut avoir des parties que celle-ci ne connaît pas.
- **Orange** (peut être masquée) : il contient des parties que cette version ne connaît pas et qui seraient perdues en l’enregistrant par-dessus ; **« Enregistrer sous… »** propose un autre nom, avec le numéro de cette version du programme (« EDC (1.2.0) »).
- **Rouge**, sur toutes les pages, aussi dans Direct, dans le SHOW et avec le SHOW verrouillé : il contient des réglages de sécurité que cette version n’applique pas (effets spéciaux protégés, canaux parqués, arrêt du show, protection du grand master). Mettez le programme à jour avant le show ; **« Compris »** retire la barre un instant après, pour qu’un double appui ne déclenche pas ce qui se trouve dessous. Ce que vous enregistrez avec cette version n’a plus ces réglages : l’enregistrer par-dessus (après la question) retire la barre, et l’enregistrer sous un autre nom la garde et dit où ils sont encore (le fichier d’avant, ou sa version dans « Versions précédentes ») ; mettre le programme à jour ne les rend pas au show enregistré.

Enregistrer par-dessus un tel fichier (Enregistrer, « Enregistrer sous… », « Revenir à cette version ») demande d’abord, une fois par fichier à chaque session, **« Enregistrer par-dessus « EDC » ? »** : **« Enregistrer sous un autre nom… »** (il propose « EDC (1.2.0) » dans le même dossier), « Enregistrer par-dessus » (le fichier qui était là reste comme version) ou « Annuler ». Les versions du programme antérieures à celle-ci n’avertissent pas : utilisez la même version sur tous les ordinateurs du show.

> **Non testé avec du matériel réel :** les versions d’un show dans un dossier OneDrive, sur un réseau ou sur une clé USB, et la Corbeille de ces lecteurs.

## Lecture

- **Priorité par défaut des nouvelles scènes** : de 0 à 10. Si deux scènes contrôlent le même canal, la priorité la plus haute l’emporte (voir [Priorités](directo.md#priorités)).
- **Priorité des modifications en direct** : ce que vous réglez dans Programmer l’emporte sur les scènes de cette priorité et en dessous. Avec 10, sur toutes les scènes.
- **Quand une scène démarre, les modifications en direct** :
  - **« Rendent ses canaux à la scène »** : les canaux que touche la scène ne sont plus dans le programmeur.
  - **« Restent toujours »**.
  - **« Sont toutes réinitialisées »** : le programmeur est vidé.
- **Le grand master agit sur** : **« Canaux d’intensité »** (la lumière : les dimmers et les couleurs des fixtures sans dimmer) ou **« Tous les canaux »**. Il ne baisse jamais les fixtures [protégés du grand master](patch.md#limites).

## Audio

- **Entrée audio** : le micro ou l’entrée ligne qu’écoutent **Pulsation** et les matrices audio. **« Par défaut du système »** utilise celle du système d’exploitation. Pulsation change d’entrée immédiatement ; une matrice audio déjà en cours, à son prochain démarrage. Une entrée choisie qui n’est pas connectée pour l’instant apparaît comme « (non connectée) », et en attendant, celle par défaut est utilisée.
- **Timecode LTC** : les cuelists « Timecode » avec un [timecode externe](escenas.md#options-de-la-cuelist) suivent le LTC qui arrive par l’entrée audio, vers l’avant et à sa vitesse normale. Si l’entrée est stéréo, ses deux canaux sont mélangés : ne mettez pas de musique sur l’autre. Il appartient à cet ordinateur, pas au show.
- **Tempo du show** : d’où vient le BPM. Il appartient à cet ordinateur, pas au show. Les FX en « BPM du show », les scènes en BPM et les chases le suivent tout seuls.
  - **« À la main (Tap) »** : celui que vous tapez ou écrivez, comme toujours.
  - **« Écouter la musique »** : celui de la musique de l’entrée audio.
  - **« Horloge MIDI »** : celui d’une table de mixage DJ ou d’un logiciel de musique. Activez d’abord son appareil dans [Mappages](mapeos.md).
  - **« Logiciel de DJ (OS2L) »** : les battements d’un logiciel de DJ par le réseau. Le logiciel le trouve tout seul ; sinon, donnez-lui l’IP de cet ordinateur et le port affiché dessous. Windows peut vous demander l’autorisation pour le réseau.
  - Dessous, vous lisez si les battements arrivent. S’ils se perdent, le dernier BPM continue. Quand vous le changez à la main (Tap, **−**, **+**, un fader ou une cue), il est **figé** : relâchez **Figer** dans la section [Rythme](show.md#types-de-section) du SHOW pour les suivre à nouveau.

## Shows récents

La liste des derniers shows ouverts (aussi dans la flèche **▾** de la barre du haut, avec les [versions précédentes](opciones.md#versions-précédentes) du show ouvert). **« Vider la liste »** l’efface. Un clic sur l’un d’eux l’ouvre.

## Télécommande

Pour utiliser les pages du SHOW depuis un téléphone ou une tablette sur le même réseau Wi-Fi, sans rien installer :

- **Télécommande activée**.
- **Port** : changez-le si un autre programme l’utilise (par défaut, 8800). S’il est occupé, un avertissement apparaît en rouge.
- **PIN** : demandé une fois sur chaque appareil. Vide, tout le monde sur le réseau peut l’utiliser.
- **Nom sur le réseau** : le téléphone ouvre la télécommande avec `http://dmxtotalcontrol.local:8800/`, même quand l’adresse de l’ordinateur change (iPhone, iPad et téléphones Android récents). Si un autre ordinateur utilise déjà le nom, celui-ci prend `dmxtotalcontrol-2`. Vide, il n’y a pas de nom. Si le port réseau 5353 n’est pas disponible, ou si d’autres ordinateurs utilisent le nom et `-2` à `-9`, un avertissement apparaît en rouge.
- Les **adresses** à ouvrir dans le navigateur du téléphone, avec un bouton pour les copier. Devant chacune figure le nom de son réseau, tel que Windows l’appelle (« Wi-Fi », « Ethernet 2 »). L’adresse **« Par son nom »** vient en premier, puis le Wi-Fi, le câble (Ethernet), et enfin les adaptateurs virtuels et les VPN. La liste se met à jour toute seule quelques secondes après la connexion ou la déconnexion d’un réseau. Si l’ordinateur n’est sur aucun réseau, un avertissement apparaît à la place.
- Un **code QR** de l’adresse encadrée (au début, la première numérique), pour l’ouvrir avec l’appareil photo du téléphone. Cliquez sur une autre adresse pour la changer. S’il y a un PIN, le code le contient et le téléphone entre sans le demander. **« Plus grand »** l’affiche en grand.
- Le nombre d’appareils connectés.

Voir [Télécommande](remoto.md).

## Visualiseur 3D

Le **visualiseur 3D** est un programme à part, qui s’installe séparément : il montre la scène en 3D avec la lumière de ce show, pendant que vous le programmez et en direct. Quand il est sur cet ordinateur, la [barre du haut](index.md#la-barre-du-haut) a le bouton du **cube** :

- **Un clic** sur le cube ouvre le visualiseur (ou se connecte à la fenêtre qu’il a ouverte avant) et lui passe le show enregistré. Si à côté du show il y a un projet du visualiseur du même nom (`.mvr`), il ouvre ce projet : la scène que vous y avez enregistrée, sans les modifications faites ensuite au show. Quand vous ouvrez un autre show ici, il s’ouvre là-bas aussi. Si le visualiseur a des modifications non enregistrées, il garde son projet et le signale : elles ne se perdent jamais.
- **Connecté**, le cube est mis en évidence et le visualiseur reçoit la sortie DMX de cet ordinateur telle qu’elle sort (avec le grand master, le Blackout et les canaux parqués), même si [Sorties](salidas.md) n’a aucune sortie. Elle passe en sACN seulement à l’intérieur de l’ordinateur, jamais sur le réseau : l’univers 1 est le sACN 1, le 2 le sACN 2, et ainsi de suite. Sa priorité est 150, pour que le visualiseur la préfère à une sortie E1.31 des mêmes univers.
- Connecté, le menu du cube a **« Ouvrir ce show dans le visualiseur 3D »** (le show tel qu’il est enregistré : enregistrez d’abord pour voir vos modifications ; ou son `.mvr`, s’il en a un) et **« Déconnecter le visualiseur 3D »** (il arrête d’envoyer du DMX ; le visualiseur reste ouvert). Si vous fermez le visualiseur, le cube s’éteint et le signale. En orange, il démarre, ou il a perdu la connexion et réessaie.

Dans cette section :

- **Programme** : indique s’il s’agit du visualiseur installé ou d’un programme choisi à la main. **« Choisir… »** utilise un autre programme (`.exe`), par exemple une version d’essai ; **« Utiliser celui installé »** revient à celui installé.
- **État** : connecté (et combien d’univers il reçoit) ou non connecté, avec **« Ouvrir le visualiseur 3D »** ou **« Déconnecter »**.

## Bibliothèque de fixtures

Indique combien de définitions de fixtures sont disponibles (la bibliothèque intégrée, les génériques et les vôtres) et permet de l’enrichir :

- **Fixtures du show ouvert** : apparaît quand le show ouvert a des fixtures sans leur définition, des types que votre bibliothèque n’a pas ou des types avec une autre version dans celle-ci, et dit combien. **« Voir… »** ouvre « Fixtures de ce show » (voir [Fixtures](fixtures.md#les-fixtures-voyagent-avec-le-show)).
- **Open Fixture Library** : **« Télécharger »** (nécessite internet). Une fois téléchargée, vous voyez combien de fixtures elle contient et quand elle a été téléchargée, et le bouton devient **« Mettre à jour »** : il apporte les fixtures nouveaux et améliorés, et conserve vos fixtures et ceux que la bibliothèque n’a plus. S’il y a des nouveautés, le programme le signale et le bouton est mis en évidence (voir [Fixtures](fixtures.md#open-fixture-library)).
- **Importer des fichiers de fixtures** : **« Importer… »** des définitions `.qxf` (le format de QLC+), des fichiers `.gdtf` ou un `.zip` qui les contient.
- **Fixtures GDTF** : **« GDTF-Share… »** recherche, télécharge et importe des fixtures de GDTF-Share (voir [Fixtures](fixtures.md#gdtf-share)) ; **« Importer GDTF… »** importe des fichiers, des dossiers ou le `.zip` de son téléchargement groupé. Indique combien de fixtures GDTF se trouvent dans la bibliothèque.
- **Fixtures téléchargés depuis GDTF-Share** : apparaît quand il y en a. **« Convertir à nouveau »** les convertit de nouveau avec cette version du programme, à partir du `.gdtf` conservé (voir [Fixtures](fixtures.md#convertir-à-nouveau)).
- **Révisions plus récentes sur GDTF-Share** : apparaît quand des fixtures GDTF de la bibliothèque ont une révision plus récente sur GDTF-Share. **« Mettre à jour »** les affiche dans GDTF-Share, où **« Tout mettre à jour »** télécharge la plus récente de chacun et la convertit : les fixtures patchés avec eux la reçoivent. Compte ceux que vous avez téléchargés depuis GDTF-Share. Un fichier importé à la main compte si le texte de sa dernière révision correspond à une seule révision de GDTF-Share. Utilise la dernière liste de GDTF-Share que le programme possède (voir [Fixtures](fixtures.md#révisions-plus-récentes)).
- **Importer mes fixtures QLC+** : **« Importer »** copie les fixtures que vous avez créés dans QLC+.
- **Dossier des fixtures utilisateur** : **« Ouvrir le dossier »**.

Tout cela est expliqué dans [Fixtures](fixtures.md).

## Mises à jour

- **Rechercher les mises à jour au démarrage** : une fois par jour, sur GitHub : le programme et, si vous avez téléchargé l’Open Fixture Library, si elle a de nouveaux fixtures (un avis le signale). Si vous avez enregistré votre compte GDTF-Share, il se connecte aussi à GDTF-Share et signale si les fixtures que vous y avez téléchargés ont des révisions plus récentes (chaque révision est signalée une fois). Rien n’est téléchargé ni installé sans vous le demander. Sans internet, cela ne gêne pas.
- **Inclure les versions de test** : les nouveautés plus tôt, moins testées. Avec une version de test installée, l'option est activée, et la version finale arrive comme une mise à jour de plus.

En dessous s’affichent l’état (« Vous avez la dernière version », « La version … est disponible ») et les boutons :

- **« Rechercher les mises à jour »** : vérifie maintenant (l’Open Fixture Library aussi).
- **« Nouveautés »** : ce qui est nouveau dans cette version.
- **« Télécharger et installer »** : télécharge l’installateur et vérifie son empreinte SHA-256 avant de l’enregistrer. Si une version ne publie pas son empreinte, elle ne peut être téléchargée que depuis sa page (« Voir sur GitHub »).
- **« Installer maintenant »** : le programme se ferme (il propose d’abord d’enregistrer le show), la nouvelle version s’installe et le programme se rouvre.
- **« À la fermeture »** / **« Pas à la fermeture »** : l’installer quand vous fermez le programme.
- **« Voir sur GitHub »** : la page de la version.

Quand une nouvelle version existe, un avis apparaît aussi au-dessus des pages avec les mêmes boutons. **« Plus tard »** masque l’avis pour cette version ; elle reste disponible ici.

## Aide

- **Manuel** : **« Ouvrir le manuel »** ouvre ce manuel sur son sommaire. F12 ou le bouton **« ? »** de la barre du haut l’ouvrent sur la page où vous êtes. Il s’affiche dans la langue du programme (espagnol, anglais, portugais, français, italien ou allemand) ; les captures d’écran sont celles de la version espagnole.
- **Guide de premiers pas** : **« Lancer le guide »** rouvre le guide (voir [Premiers pas](primeros-pasos.md#le-guide)).
- **Shows d’exemple** : ils sont dans la flèche **▾** à côté d’« Ouvrir » dans la barre du haut, dans « Exemples » (voir [le sommaire](index.md#le-guide-et-les-shows-dexemple)).
- **Signaler une erreur** : **« Signaler une erreur… »** prépare un texte en anglais pour un nouveau ticket GitHub sur une session (la version, Windows, comment elle s’est fermée, les interfaces et la fin de son journal), sans chemins, sans votre nom d’utilisateur ni celui de l’ordinateur ; vous le lisez en entier, le copiez avec « Copier » et « Ouvrir GitHub » ouvre un nouveau ticket vide. Le programme n’envoie rien.
- **Journaux des sessions** : **« Ouvrir le dossier »** ouvre `%LOCALAPPDATA%\DMXTotalControl\DMX Total Control\logs` : un fichier par session avec ce que le programme a fait (en anglais, pour qui corrige une erreur), les 20 dernières sessions et 60 jours au plus. Ils restent sur l’ordinateur.

## À propos

La version du programme, sa licence (logiciel libre, Apache 2.0) et les crédits.
