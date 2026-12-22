# Télécommande

La **télécommande** affiche les pages du [SHOW](show.md) dans le navigateur d’un téléphone ou d’une tablette connectés au même réseau Wi-Fi que l’ordinateur. Rien à installer : elle fonctionne dans les deux sens, donc ce que vous touchez sur le téléphone change sur l’ordinateur et ce qui change sur l’ordinateur se voit sur le téléphone.

## L’activer

1. Sur l’ordinateur, ouvrez **Options** (F9) › **Télécommande**.
2. Activez **« Télécommande activée »**.
3. Si vous le souhaitez, tapez un **PIN**. Sans PIN, n’importe qui sur le réseau peut l’utiliser.
4. En dessous apparaissent les **adresses** de l’ordinateur (par exemple `http://192.168.1.20:8800/`), une pour chaque réseau auquel il est connecté, précédée du nom du réseau. Le Wi-Fi vient en premier. Le bouton de copie met l’adresse dans le presse-papiers. Si l’ordinateur a un **nom sur le réseau**, la première adresse est celle du nom, par exemple `http://dmxtotalcontrol.local:8800/` (plus bas).

## Connecter le téléphone ou la tablette

1. Connectez le téléphone au **même réseau Wi-Fi** que l’ordinateur.
2. Ouvrez le navigateur et tapez l’une des adresses, ou scannez le code QR (plus bas).
3. S’il y a un PIN, tapez-le et appuyez sur **OK**. Il n’est demandé qu’une fois sur chaque appareil.

Dans Options, vous voyez combien d’appareils sont connectés.

> **Conseil :** ajoutez la page à l’écran d’accueil du téléphone : elle s’ouvre comme une application, avec l’icône du programme.

> **Conseil :** si le téléphone ne se connecte pas, vérifiez que les deux sont sur le même réseau et que le pare-feu de Windows autorise DMX Total Control à utiliser le réseau. Si un autre programme utilise le port, changez-le dans Options (l’avertissement apparaît en rouge).

> **Conseil :** la première fois que vous activez la télécommande, Windows demande si DMX Total Control peut utiliser le réseau. Autorisez-le sur les réseaux **privés**. Si Windows considère le Wi-Fi comme un réseau **public**, le téléphone n’atteint pas l’ordinateur : passez-le en privé dans les paramètres réseau de Windows.

> **Conseil :** si le Wi-Fi de la salle empêche les appareils de se voir, activez sur l’ordinateur le **point d’accès sans fil mobile** de Windows et connectez-y le téléphone. La télécommande est alors toujours à `http://192.168.137.1:8800/`.

## Scanner le code QR

Quand la télécommande est activée, un **code QR** apparaît sous les adresses. Il ouvre la télécommande sans rien taper :

1. Connectez le téléphone ou la tablette au **même réseau Wi-Fi** que l’ordinateur.
2. Pointez son appareil photo vers le code.
3. Touchez le lien qui apparaît.

- Le code contient l’adresse qui a la bordure de couleur : au début, la première adresse numérique, qui fonctionne sur tous les téléphones. Pour en utiliser une autre, cliquez sur sa ligne ou sur son bouton de code QR.
- S’il y a un PIN, le code le contient aussi : le téléphone entre sans le demander. Le PIN ne reste pas dans la barre d’adresse du navigateur.
- C’est pourquoi, avec un PIN, quiconque photographie le code peut entrer.
- **« Plus grand »** affiche le code en grand, pour le scanner à quelques mètres.
- Avec le thème **Nuit**, le code est atténué, pour ne pas éblouir.

## Profils : un PIN pour chaque personne

Dans Options › Télécommande, **« Ajouter un profil »** crée un autre PIN qui n’ouvre qu’une partie de la télécommande : le régisseur voit le minuteur et ce qui joue, la personne aux effets a sa page et son armement, et le PIN du dessus ouvre toujours tout.

- **Pages :** choisissez les pages du SHOW qu’il reçoit, ou **« Toutes les pages »**. **« Playbacks »** est la page des playbacks de la télécommande.
- **« Toucher » :** désactivé, le téléphone voit ses pages mais ne peut rien changer.
- **« Blackout, arrêt du show et « Ramener » »** et **« Armer les effets spéciaux » :** les boutons de la barre de la télécommande. Sans eux, ils n’apparaissent pas, et l’ordinateur ne les accepte pas non plus de ce téléphone.
- **« Régler les lumières » :** ajoute la page [« Réglage »](remoto.md#régler-depuis-la-scène). Il faut aussi « Toucher ».
- Les profils sont enregistrés sur cet ordinateur, pas dans le show. Les pages vont par leur **nom**, donc un profil sert pour tous les shows qui ont une page du même nom. Si vous renommez une page, le profil ne la voit plus.
- Avec le PIN du dessus vide et un profil avec un PIN, la télécommande demande un PIN et seuls les profils entrent.
- Un profil sans PIN, ou avec un PIN déjà utilisé, ne laisse entrer personne : il l’indique en dessous.
- Si vous modifiez un profil, les téléphones qui l’utilisent changent aussitôt. Si vous changez son PIN, ils sortent.
- Sous les adresses, vous pouvez choisir pour qui est le **code QR** : il contient le PIN de ce profil.

> **Important :** un bouton du SHOW fait la même chose sur le téléphone que sur l’ordinateur. Si une page du profil a un bouton de Blackout ou d’armement, ce bouton fonctionne même si le profil n’a pas l’autorisation.

## Le trouver par son nom

Le routeur peut donner une autre adresse à l’ordinateur d’un jour à l’autre. Le nom, lui, ne change pas : quand la télécommande est activée, le téléphone ouvre `http://dmxtotalcontrol.local:8800/` même si l’adresse a changé. Ainsi, l’icône de l’écran d’accueil continue de fonctionner.

Si vous ouvrez la télécommande avec le code QR ou une adresse numérique, le téléphone vérifie en arrière-plan s’il atteint l’ordinateur par son nom. Si c’est le cas, il passe tout seul à `http://dmxtotalcontrol.local:8800/`, sur la même page et sans demander le PIN. Ajoutez l’icône à l’écran d’accueil après ce changement : la barre d’adresse affiche alors le nom.

- Dans Options, l’adresse **« Par son nom »** est la première de la liste.
- Le nom se change dans **Nom sur le réseau**. Il accepte les lettres, les chiffres et les tirets ; les majuscules deviennent des minuscules et les espaces des tirets. Vide, il n’y a pas de nom.
- Cela fonctionne sur iPhone et iPad, et sur les téléphones avec Android 12 ou plus récent. Sur les plus anciens, utilisez une adresse numérique ou le code QR.
- Cela ne fonctionne pas si le téléphone a un VPN activé ou utilise les données mobiles.
- Si le téléphone n’atteint pas l’ordinateur par son nom, il reste sur l’adresse numérique, sans aucun avertissement.
- Si le nom cesse ensuite de répondre, le téléphone revient à l’adresse numérique, à condition que cette adresse réponde.
- Si un autre ordinateur du réseau utilise déjà le nom (par exemple, un autre DMX Total Control), celui-ci prend le suivant, `dmxtotalcontrol-2`, et Options l’indique sous le nom.
- Si le port réseau 5353 n’est pas disponible, ou si d’autres ordinateurs utilisent déjà le nom et `-2` à `-9`, un avertissement apparaît en rouge. Les adresses numériques fonctionnent toujours.

## Ce qui s’affiche

En haut se trouve la barre de la télécommande :

- Le **nom du show** et les **onglets** des pages du SHOW. Le téléphone se souvient de la dernière page ouverte. Sur un téléphone étroit, le nom se raccourcit, et il ne se masque que si les onglets n’auraient pas de place (dans un show avec des effets spéciaux, dont le bouton d’armement est dans la barre).
- L’**état de l’ordinateur** (un triangle avec un nombre) : seulement quand le [témoin de santé](directo.md#témoin-de-santé) voit quelque chose, en orange (avertissements) ou en rouge (erreurs), avec le nombre de problèmes ; il clignote trois fois avec une nouvelle erreur. Un appui affiche la liste « État de l’ordinateur », avec l’heure et un texte court de chaque problème (sans chiffres ni adresses ; les cinq premiers, et combien d’autres il y a), et « Corrigez-le sur l’ordinateur. » ; un appui en dehors la ferme. Tant que tout va bien, il ne s’affiche pas.
- Un **point** qui indique si la connexion avec l’ordinateur est établie.
- **BO** : blackout.
- **Armer** (avec une flamme) : seulement si le show a des effets spéciaux protégés ; en rouge, « ARMÉS », avec les effets armés. Sur un téléphone tenu à la verticale (480 px de large ou moins), il n’affiche que la flamme.
- La **main** : l’[arrêt du show](directo.md#arrêt-du-show). Maintenez-la une seconde (une bande se remplit) ; en rouge tant qu’il est en place.
- Le bouton de **plein écran**.

En dessous, la page avec ses sections, comme sur l’ordinateur :

- **Boutons** : ils s’actionnent avec le doigt, y compris les flash (tant que le doigt est dessus). Ils s’allument quand ils sont actifs.
- **Faders** : ils se font glisser ; ceux qui ont un bouton **Flash** l’ont en dessous.
- **Rotatifs et roues** : ils se tournent en faisant glisser le doigt de haut en bas. Les faders et les rotatifs suivent la même [plage](show.md#faders) que sur l’ordinateur et affichent la valeur réelle.
- **Groupes** : leurs scènes en boutons et leur master.
- **Playbacks** : les bandes avec leur nom, la cue en cours et la suivante, **GO**, **Retour**, leur fader et **Flash**. Un fader A/B affiche « A/B » et où en est son fondu, avec une bordure en pointillés. Les sections qui suivent la page actuelle ont ◀ ▶ pour la changer.
- **Roue de couleur** et **grille XY**, avec leurs boutons **Libérer** et **Centre**.
- **Palettes** : les groupes en haut et les palettes par classe. Un appui met ou retire la palette sur le groupe choisi, et **Tout retirer** les retire toutes. Le groupe choisi est le même sur l’ordinateur et sur les téléphones.
- **Horloge**, **Rythme** (**GO**, **Stop** et **BeatGO** ; les boutons de scènes à pas, de cuelists ou de FX en « BPM du show » contiennent leur barre de rythme), **notes**, **en cours** et **image**.
- **Minuteur** : c’est le même que sur l’ordinateur, avec **Démarrer** / **Pause** et **Réinitialiser**. Si vous le démarrez sur le téléphone, il compte aussi sur l’ordinateur. Si vous le mettez en pause sur l’ordinateur, il s’arrête sur tous les téléphones. En compte à rebours, il devient orange dans la dernière minute et rouge en arrivant à zéro.
- **Niveaux DMX** : les 512 canaux de l’univers choisi, comme sur l’ordinateur : plus la valeur est haute, plus la case est lumineuse. Le téléphone les reçoit environ 8 fois par seconde, seulement tant que cette page est à l’écran.
- **Mixeur en direct** : les mêmes bandes que le [mixeur](directo.md#mixeur) de l’ordinateur, côte à côte : « Tous les fixtures » et une pour chaque groupe de fixtures. Si elles ne tiennent pas, faites-les défiler sur le côté. Chaque bande contient le dimmer, **Full**, **Blackout**, **Teinte**, **Saturation**, **Réinitialiser la couleur**, **Stroboscope** avec sa vitesse, **Flash**, **Flash excl.** et **Full excl.**
  - **Flash** et **Flash excl.** agissent tant que le doigt est dessus. Ils sont relâchés si le téléphone perd la connexion, se verrouille ou si vous changez d’application.
  - En les relâchant, ils s’éteignent, même s’ils étaient bloqués allumés sur l’ordinateur (Ctrl+clic).
  - Le bord d’une bande devient orange avec un flash ou un full, et rouge avec un blackout.
  - Ce que vous changez sur le téléphone change sur l’ordinateur, et inversement.

Si un playback a quelque chose d’assigné, la télécommande ajoute une page **« Playbacks »** avec les bandes de la page de playbacks actuelle.

La télécommande utilise le même [thème](opciones.md#général) que le programme et s’affiche dans la langue du téléphone si c’est l’espagnol, le portugais, le français, l’italien ou l’allemand (sinon, en anglais).

## Régler depuis la scène

Une page du téléphone pour déplacer les lumières pendant que vous êtes sur scène. Activez-la dans **Options › Télécommande › « Page pour régler les lumières »**, ou dans le profil de la personne qui règle. La télécommande l’ajoute à la fin, sous le nom **« Réglage »** :

1. Écrivez le **numéro** d’un fixture et appuyez sur **OK**, ou touchez un **groupe**.
2. **◀** et **▶** passent au précédent et au suivant : un par un dans le groupe ou, avec un seul fixture, par son numéro. **« Tous »** revient au groupe entier.
3. **« Surbrillance »** le met en blanc et au maximum, pour le trouver.
4. Faites glisser le point de la **grille** pour le déplacer. Avec **« Fin »**, le doigt le déplace depuis sa place et dix fois plus lentement. **« Centre »** le ramène au centre.
5. Les barres ont le zoom, la mise au point, l’iris, le gobo et ce qui donne sa forme au faisceau, si le fixture l’a. **−** et **+** vont pas à pas ; sur une roue, de gobo en gobo.
6. Touchez une **palette de position** pour y amener les lumières. Corrigez la position et maintenez une seconde **« Maintenir pour mettre à jour »** : la palette garde la nouvelle.

- C’est la **même sélection** et le même programmeur que dans Programmer : ce que vous faites sur le téléphone se voit sur l’ordinateur, et inversement. Deux personnes qui règlent en même temps déplacent les mêmes lumières.
- Ce que vous déplacez reste dans le programmeur jusqu’à ce que vous appuyiez sur **« Libérer »** ou que vous l’enregistriez sur l’ordinateur. « Libérer » lâche tout ce que le programmeur a de ces fixtures, aussi la couleur ou le dimmer réglés sur l’ordinateur.
- Mettre à jour une palette change toutes les scènes qui l’utilisent, et cela ne s’annule pas.
- Elle fonctionne même si Programmer est verrouillé par mot de passe sur l’ordinateur : l’autorisation est cette option ou le profil.
- Si Programmer est en Aveugle, les lumières ne bougent pas, et la page le dit.
- Les effets spéciaux protégés ne se déplacent pas d’ici.

## Sécurité sur le téléphone

- **Armer** : un appui demande le contraire de ce qu’affiche le téléphone, donc un message qui arrive en retard ou deux fois n’arme jamais ce qui vient d’être désarmé. Armés, une barre rouge **« EFFETS ARMÉS »** dit ce qui se déclenche et a **« Désarmer »** (voir [Effets spéciaux protégés](directo.md#effets-spéciaux-protégés)).
- **Arrêt du show** : la main de la barre, ou un bouton « Arrêt du show » du SHOW, maintenus une seconde. En place, une barre rouge **« ARRÊT DU SHOW »** avec **« Maintenir pour lever »**. Un téléphone qui se déconnecte pendant qu’il le maintient le relâche sans rien changer, et deux téléphones à la fois comptent comme un seul maintien (voir [Arrêt du show](directo.md#arrêt-du-show)).
- **Ramener ce qui jouait** : après Tout arrêter, une barre bleue avec **« Ramener »** et une bande de 10 s (un appui dans sa première demi-seconde ne compte pas). Après une fermeture inattendue, la même barre dit « Avant la fermeture : revenir à ce qui jouait » : maintenez 1 s **« Maintenir pour revenir »** (voir [Après une fermeture inattendue](directo.md#après-une-fermeture-inattendue)).
- Ces barres se placent sous la barre de la télécommande, et la page se raccourcit. Les boutons du SHOW « Armer les effets », « Arrêt du show », « Ramener » et « Fondu au noir » fonctionnent depuis le téléphone et s’y allument aussi.

> **Non testé avec du matériel réel :** la télécommande n’a pas été essayée sur un vrai téléphone avec un Wi-Fi qui coupe ; seulement le côté ordinateur et la page dans un navigateur.

## Si la connexion est coupée

Si le téléphone perd la connexion, « Pas de connexion avec DMX Total Control. Nouvel essai… » apparaît et il se reconnecte tout seul. Ce que le doigt maintenait (un flash, un bouton) est relâché sur l’ordinateur, pour que rien ne reste allumé. Un arrêt du show qu’on était en train de maintenir est aussi relâché, sans rien changer.
