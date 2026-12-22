# Sorties

![La page Sorties](../img/salidas.png)

**Sorties** (F7) connecte chaque **univers** du show (512 canaux DMX) à une **interface** : une interface DMX USB, un nœud Art-Net ou une sortie sACN. Elle contient aussi le moniteur des [niveaux DMX](salidas.md#niveaux-dmx), qui montre en direct ce qui sort.

Dans l’en-tête :

- **« Univers »** / **« Niveaux DMX »** : les deux vues de la page.
- **« Actualiser »** : recherche à nouveau les interfaces connectées.
- **« Vérifier »** : la [vérification de l’installation](patch.md#vérifier-linstallation), avec le nombre de problèmes graves ou d’avertissements.
- **« Retirer l’univers »** et **« Ajouter un univers »**.

## Connecter un univers

1. Branchez l’interface à l’ordinateur (ou au réseau, pour Art-Net et sACN).
2. Si elle n’apparaît pas dans **« Sorties détectées »**, appuyez sur **« Actualiser »**.
3. Sur la ligne de l’univers, ouvrez la liste déroulante (elle indique « Non connecté ») et choisissez la sortie.

Chaque sortie apparaît avec le nom de son type et celui de l’interface ou du réseau : « DMX USB — … », « ArtNet — … », « E1.31 — … » (E1.31 est sACN). L’univers connecté est marqué en vert. Pour le déconnecter, choisissez « Non connecté ».

Les interfaces DMX USB (les FTDI, comme Enttec, Eurolite ou DMXKing, et les série) sont détectées toutes seules quand vous les branchez ou les débranchez programme ouvert. Si vous débranchez celle d’un univers, l’univers attend cette même interface (« En attente de … ») et y revient quand vous la rebranchez, même dans un autre ordre : il ne passe jamais sur une autre. Seules deux interfaces identiques avec le même numéro de série (certains clones) ne se distinguent pas : avec deux interfaces de ce genre, ouvrez le show avec les deux branchées. Quand les interfaces changent, les sorties DMX USB ouvertes se ferment et se rouvrent un instant. Les interfaces uDMX et Peperoni branchées programme ouvert apparaissent au redémarrage du programme. Le [témoin de santé](directo.md#témoin-de-santé) passe au rouge (« Univers 1 sans interface ») jusqu’à son retour (orange si l’univers n’a pas de fixtures ou si elle manquait déjà à l’ouverture du show).

Un univers qui sort par un port MIDI (rare) attend lui aussi ce port par son nom (« En attente de … ») et y revient quand vous le branchez.

Les sorties Art-Net et sACN sont les adresses réseau de cet ordinateur (« ArtNet — 192.168.1.10 »). Si vous ouvrez un show dont l’adresse n’est sur aucune carte réseau de cet ordinateur (un autre portable, le câble du nœud débranché), l’univers attend cette adresse (« En attente de 192.168.1.10 ») au lieu de sortir par une autre carte, et l’enregistrement du show la conserve. Dès qu’une carte a cette adresse (vous branchez le câble, le réseau la lui donne), l’univers y revient tout seul, en quelques secondes. Une adresse qui apparaît programme ouvert (une autre carte, un VPN) s’ajoute à la fin de la liste sans déplacer les autres ; une adresse qui disparaît reste dans la liste jusqu’au redémarrage du programme.

Si la carte réseau d’une sortie Art-Net ou sACN perd sa connexion ou disparaît pendant le show (le câble se débranche, le Wi-Fi tombe), le [témoin de santé](directo.md#témoin-de-santé) prévient en quelques secondes ; si la carte revient avec une autre adresse, choisissez cette sortie. Une ligne avec un problème du témoin ne s’affiche jamais en vert : sa bordure devient rouge (orange sans fixtures) et sous son nom elle dit ce qui se passe (« L’interface n’est pas connectée », « L’interface ne s’ouvre pas », « Le réseau 192.168.1.10 n’est pas là »).

Si la sortie que demandait le show ne peut pas attendre ainsi (un type de sortie qui n’est pas installé sur cet ordinateur, ou une interface qui ne se cherche pas par son nom), l’univers reste non connecté ou sort par la sortie qui a son numéro : sous son nom, on voit en orange la sortie que demandait le show (« Le show : ArtNet — 192.168.1.10 (pas installé ici) », ou « (absent ici) »), il n’est pas marqué en vert et [« Vérifier »](patch.md#vérifier-linstallation) le signale.

> **Non testé avec du matériel réel :** les cartes réseau débranchées puis rebranchées, le Wi-Fi perdu, les changements d’adresse et la reprise de la réception des nœuds Art-Net et sACN quand leur adresse revient.

La connexion est mémorisée pour la prochaine fois que vous ouvrez le programme, et enregistrée avec le show : celle que demandait le show et qui n’est pas sur cet ordinateur reste enregistrée jusqu’à ce que vous en choisissiez une autre.

> **Conseil :** les interfaces DMX USB basées sur des puces FTDI ont besoin de leurs pilotes. Si vous ne les avez pas, l’installateur du programme propose à la fin la page pour les télécharger.

## Plusieurs sorties et réglages du réseau

Un univers peut sortir par plusieurs endroits à la fois, avec les mêmes valeurs : par exemple, l’interface DMX USB pour les lumières et Art-Net pour un autre ordinateur. Appuyez sur **« Ajouter une sortie »** sur sa ligne et choisissez-en une autre. Pour en retirer une, choisissez « Non connecté » dans sa liste déroulante. La ligne n’est verte que quand toutes sortent.

Sous une sortie réseau (Art-Net ou sACN), vous voyez où elle va. Le bouton de l’engrenage ouvre ses réglages :

- **Univers :** le numéro qu’il a sur le réseau. En Art-Net il commence à 0, et à côté vous le voyez en net, subnet et univers, comme le demandent beaucoup de nœuds. En sACN il commence à 1. Si vous ne le changez pas, l’univers 1 du programme est le 0 en Art-Net et le 1 en sACN.
- **Envoyer à :** **« Tous »** les appareils du réseau ou **« Une adresse »**, l’IP d’un seul appareil. En Art-Net, les nœuds qui ont répondu apparaissent en dessous : cliquez sur l’un d’eux pour prendre son adresse.
- **Priorité** (sACN seulement) : si deux appareils envoient le même univers, les récepteurs suivent la plus haute. D’habitude c’est 100 ; le maximum est 200.
- **Avec « Aveugle », envoyer ce que vous programmez :** tant que « Aveugle » est actif dans Programmer, cette sortie envoie ce qui est dans le programmeur, avec ses FX, et les autres continuent avec le plateau. C’est pour un visualiseur : **ne l’activez pas sur une sortie avec de vrais projecteurs**. Quand vous désactivez « Aveugle », elle envoie de nouveau la même chose que les autres. Les effets spéciaux protégés ne sortent jamais du programmeur ici non plus, et le Blackout et l’arrêt du show l’éteignent aussi.

Les sorties et leurs réglages sont enregistrés avec le show. Sans show enregistré, le programme ne retient que la première sortie de chaque univers, sans ses réglages.

> **Non testé avec du matériel réel :** deux sorties à la fois, les réglages avec des nœuds Art-Net et sACN, et la liste des nœuds.

## Mélanger le DMX qui entre

Un univers peut aussi recevoir le DMX d’une autre console ou d’un autre programme (par Art-Net, par sACN ou par une interface DMX USB avec entrée) et le mélanger à ce qui sort : par exemple, le programme de vidéo donne la couleur des barres LED et vous faites le reste. Appuyez sur **« Ajouter une entrée »** dans sa ligne :

- **Vient de :** l’adresse réseau de cet ordinateur ou l’interface par laquelle il arrive. Sur le réseau, choisissez aussi le numéro d’univers, comme pour les sorties. Une interface avec un seul connecteur ne peut pas envoyer et recevoir en même temps : si elle est déjà une sortie, elle ne s’ouvre pas comme entrée.
- **Mélange :** **« Le plus haut l’emporte, dans tout l’univers »**, ou **« Elle commande, sur les fixtures que vous choisissez »** : sur ces fixtures, on ne voit ni ce que vous lancez ni ce que vous programmez.

Le grand master, les limites, le mélangeur, les canaux parqués, le Blackout et l’arrêt du show l’emportent sur ce qui entre, et cela ne déclenche jamais un [effet spécial protégé](directo.md#effets-spéciaux-protégés). Les canaux sans fixture ne baissent pas avec le grand master, mais le Blackout les éteint.

**« Tout arrêter »** (Échap) la retire des lumières, et [« Ramener ce qui jouait »](directo.md#ramener-ce-qui-jouait) la remet. Le bouton **« Entrée DMX »**, au-dessus des univers, la met et la retire ; vous pouvez aussi le [mapper](mapeos.md) et l’amener au SHOW. À l’ouverture d’un show avec des entrées, elles sont mises.

Sous les sorties de l’univers, vous voyez d’où elle vient et si elle arrive. Si rien n’arrive sur le réseau pendant 5 secondes, ou si son interface est débranchée, les lumières gardent la dernière valeur envoyée et le [témoin de santé](directo.md#témoin-de-santé) prévient. Avec une interface USB, on ne remarque pas si son câble DMX est retiré. Un univers que ce même programme envoie n’est pas mélangé.

> **Non testé avec du matériel réel :** l’entrée d’une autre console, d’un autre programme ou d’une interface. Si rien n’arrive, vérifiez que le pare-feu de Windows laisse passer DMX Total Control.

## Univers

- **« Ajouter un univers »** en ajoute un à la fin. Quand vous patchez, vous choisissez dans quel univers va chaque fixture.
- Cliquez sur le **nom** d’un univers pour le changer (le nom est enregistré avec le show).
- **« Retirer l’univers »** retire le **dernier** (il en reste toujours un). S’il a des fixtures patchés, ce n’est pas possible : déplacez-les d’abord dans un autre univers ou supprimez-les dans le Patch. Si c’est l’entrée d’un contrôleur, le programme demande d’abord confirmation, car ce contrôleur ne fonctionnera plus jusqu’à ce que vous le réactiviez dans Mappages.

## Niveaux DMX

**« Niveaux DMX »** affiche les 512 canaux d’un univers tels qu’ils sortent du programme, avec tout appliqué (scènes, programmeur, mixeur, grand master, limites, canaux parqués, arrêt du show…) ; un effet spécial protégé désarmé affiche 0 même si sa scène joue :

- Choisissez l’**Univers** dans la liste déroulante.
- Chaque case contient le numéro du canal et sa valeur (0–255). **« Afficher en % »** passe en pourcentage.
- Les cases avec un bord appartiennent à un fixture. Survolez un canal pour voir à quel fixture il appartient (« Nom — canal N »). Avec **« Noms des fixtures »**, le nom de chaque fixture s’affiche au-dessus de ses canaux, une fois par rangée.
- En haut à droite de la case, un **cadenas** marque un canal [parqué](patch.md#parquer-des-canaux) (« parqué à 77 », « · aussi en blackout »), un **bouclier** un [effet spécial protégé](directo.md#effets-spéciaux-protégés) (« effet spécial protégé (désarmé : 0 en sortie) », « (armé) » ou, avec un cadenas, « parqué éteint ») et une **main rouge** ce que met l’[arrêt du show](directo.md#arrêt-du-show) (« arrêt du show », ou « arrêt du show : il reste où il est » sur le pan et le tilt). Un canal parqué sous l’arrêt du show indique « parqué à 77, sous l’arrêt du show », et pendant un fondu au noir, un canal sans « aussi en blackout » indique « parqué à 77, qui descend avec le fondu au noir ». Les marques sont sur le canal propre du fixture, avant l’échange du pan et du tilt. Tant qu’il y a une marque, sa légende s’affiche sous les canaux.

> **Conseil :** si un fixture ne répond pas, regardez ici si son canal bouge. S’il bouge, le problème vient du câble, de l’adresse de l’appareil ou de l’interface ; sinon, du patch ou de ce que vous lancez.

Le même moniteur peut être une section du [SHOW](show.md) (« Niveaux DMX ») et se trouve sur la page [Moniteur](monitor.md#sortie-dmx), avec les noms des fixtures.

## Entrée DMX

Une interface avec entrée DMX (ou une console branchée dessus) permet de piloter le programme : elle s’active comme appareil dans [Mappages](mapeos.md#appareils). Pour mélanger aux lumières ce qui entre, voyez [Mélanger le DMX qui entre](salidas.md#mélanger-le-dmx-qui-entre).
