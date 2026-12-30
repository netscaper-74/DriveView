![DriveView V3 : regarde dans le virage, en première et troisième personne](docs/cover-fr.png)

# DriveView

**Regarde dans le virage.**

Un petit plugin pour GTA VI sur PC. En première personne, la vue tourne un peu du côté où tu tournes, et tu vois mieux où tu vas. Il règle aussi le champ de vision et la vue à la première ou troisième personne, et il active ou coupe les clignotants, les feux stop et le volume de la radio, le tout dans un seul menu en jeu.

**[Télécharger](https://github.com/netscaper-74/DriveView/releases/latest)** · [English](README.md)

> Version 3.1.0. Regarde [ce qui a été testé](#ce-qui-a-été-testé) avant de l'installer.

> **Il est désactivé quand tu l'installes**, et le jeu reste comme il est. Appuie sur **F6** en jeu et mets **DriveView** sur **Activé**.

## Ce que ça fait

![Menu principal](docs/main-fr.png)

- **Virages.** En première personne, la vue tourne vers le virage avec ton volant et la voiture. Les gauche-droite rapides sont adoucis et les petites corrections ignorées. Elle te laisse la main quand tu touches le stick droit, vises, regardes derrière, te gares ou recules.
- **Champ de vision.** Des réglages séparés à pied et en conduite, en première et troisième personne, et une vue qui s'élargit avec la vitesse.
- **Première ou troisième personne.** Choisie dans le menu, à pied, en voiture et à moto. Au départ, troisième personne partout, et le **F7** du launcher marche toujours. Rien ne change la vue tout seul.
- **Freinage et moto.** Quand tu freines fort, la vue se resserre et plonge un peu, comme si tu partais en avant. À moto, l'horizon peut rester droit. Tout se coupe.
- **Caméra en troisième personne.** La caméra peut aussi tourner autour de la voiture pour te montrer le virage vu de l'extérieur, et revenir toute seule derrière la voiture quand tu lâches le stick droit ou la souris. Tu choisis au bout de combien de temps et à quelle vitesse. Les deux sont désactivés au départ. Quand tu freines fort, la vue s'y resserre aussi, et elle peut plonger comme en première personne.
- **Centrage de la caméra.** Dans certaines voitures, le jeu te place un peu à côté du volant. Décale la vue première personne à la main, à gauche ou à droite, ou laisse le mod mesurer l'écart dans chaque voiture. La vue peut aussi tourner avec la voiture, au lieu de la suivre avec un temps de retard. Désactivé au départ.
- **Reflets du soleil (expérimental).** Baisse-les en première personne au volant pour mieux voir la route face au soleil. Ça agit sur tous les reflets, pas seulement sur le pare-brise. Désactivé au départ, et il faut VISE.
- **Voiture.** Clignotants automatiques, feux stop à l'arrêt et volume de la radio, activés ou coupés sans quitter le jeu. Ce sont les [mods de LoronsoDev](#voiture).
- **Un seul interrupteur pour tout.** Désactivé, tu retrouves aussitôt la vue, le champ de vision et les reflets du jeu, et tes réglages sont gardés. Les trois mods de la page Voiture ont le leur.
- **Léger, Normal, Fort**, ou tes propres réglages.

## Il te faut

- Windows 10 ou 11, 64 bits
- GTA VI 1.0.2.1. Avec une autre version, le menu s'ouvre mais la caméra reste celle du jeu
- Un launcher avec le chargeur de mods VISE (Clancy, Tequila, VODKA, Vodka Continued, LarpMoreBetter) ou avec ViceHook (Victory Bogdy)

## Installer

Ferme d'abord le jeu.

**Avec VISE.** Extrais le zip dans le dossier qui contient `vise_core.dll`. Le fichier doit se retrouver dans `plugins\DriveView.asi`.

| Launcher | Dossier |
|---|---|
| Clancy | `mods\vise` |
| Tequila, VODKA, Vodka Continued | le dossier du launcher (là où VISE est installé) |
| LarpMoreBetter | `bin`, ou glisse `DriveView.asi` dans son onglet **Mods** |

**Avec ViceHook seulement.** Mets `DriveView.asi` dans le dossier `mods`, à côté de `ViceHook.dll`.

## Utiliser

| | Clavier | Manette |
|---|---|---|
| Ouvrir ou fermer le menu | **F6** | maintenir **L1 + R1**, puis **flèche du haut** (LB + RB sur Xbox) |
| Bouger, changer | Flèches | Croix directionnelle ou stick gauche |
| Choisir / retour | Entrée / Échap | A ou Croix / B ou Rond |

La première ligne, **DriveView**, active et coupe le mod. Quand il est coupé, les lignes sans effet sont grises ; tu peux quand même les régler.

Tant que le menu est ouvert, rien de ce que tu presses n'arrive au jeu. La touche, la taille et la langue sont dans **Options du menu**.

**Laisse le champ de vision du launcher par défaut** : DriveView s'ajoute au sien, les deux s'additionneraient.

### Virages

![Virages](docs/corners-fr.png)

Si la vue bouge trop pour toi, monte d'abord **Douceur**, puis baisse **En voiture**. La **Zone morte**, c'est de combien tu peux tourner le volant avant que la vue suive.

### Champ de vision

![Champ de vision](docs/fov-fr.png)

### Première ou troisième personne

![Vue](docs/view-fr.png)

### Caméra en troisième personne

![Caméra en troisième personne](docs/third-fr.png)

**Regard dans les virages**, c'est de combien la caméra tourne autour de la voiture, qui reste à sa place à l'écran. La vitesse, la douceur et la zone morte sont celles de la page Virages. **Retour derrière la voiture** sert quand tu as bougé la caméra toi-même : une fois que tu la lâches et que tu roules, le jeu ramène sa propre caméra, à la vitesse que tu choisis. En plein virage, il attend d'en sortir. Touche le stick et tu reprends la main. À l'arrêt, en visant ou en vol, rien ne bouge.

**Plus serré au freinage** et **La vue plonge au freinage** sont les deux mêmes effets qu'en première personne, chacun activé ou coupé ici. Leur force se règle dans les pages Champ de vision et Virages.

### Centrage de la caméra

![Centrage de la caméra](docs/centre-fr.png)

En première personne au volant, si une voiture ne te place pas bien en face. **Décaler à gauche ou à droite** agit tout de suite : garde le menu ouvert et regarde le volant. Le décalage reste ensuite le même dans toutes les voitures. **Automatique** mesure plutôt chaque voiture, quand tu roules droit une seconde ou deux ; les deux s'additionnent.

**Vue fixée à la voiture**, c'est pour ceux qui trouvent la vue en retard : dans un virage, le jeu tourne ta tête quelques degrés après la voiture, et ce réglage enlève ce retard. Il te laisse la main quand tu regardes autour de toi, et ne fait rien à moto. Il marche avec **Regard dans les virages** ou sans : mets **En voiture** à 0 dans cette page pour une vue qui suit seulement la voiture.

### Voiture

![Voiture](docs/car-fr.png)

Derrière cette page, il y a trois mods faits par [LoronsoDev](https://github.com/LoronsoDev/gta6-vise-mods), leur développeur d'origine, à qui reviennent le mérite et nos remerciements : Auto Indicators, Immersive Lights et Radio Volume. **Ils ne sont pas inclus ici** : installe-les d'abord. DriveView écrit seulement la ligne `Enabled` de leurs propres fichiers de réglages, et ils suivent en deux secondes.

- **Pas installé** : ce mod n'est pas dans ce launcher.
- **Toujours actif** : cette version du mod n'a pas d'interrupteur. C'est le cas de Radio Volume 1.0.1 et plus ancien. Celui qui a l'interrupteur est dans [notre version adaptée du mod de LoronsoDev](https://github.com/netscaper-74/gta6-vise-mods/releases) pour VISE et ViceHook, 1.2.1-clancy.5 ou plus récente.

## Fichier de réglages

`DriveView\DriveView.ini`, à côté du plugin. Au même endroit, `DriveView.log` note ce que le mod a trouvé et, pendant que tu conduis, ce que la caméra a fait. Il ne contient jamais ce que tu tapes.

## Désinstaller

Supprime `DriveView.asi` et le dossier `DriveView` à côté.

## Ce qui a été testé

| | |
|---|---|
| Clancy 2.1.0, Tequila 0.7.2 | En jeu, avec VISE : menu, virages, champ de vision, première et troisième personne, en voiture |
| VODKA, Vodka Continued, LarpMoreBetter | Même chargeur de mods, **pas encore en jeu** |
| Victory Bogdy | Démarré comme le fait ViceHook, hors du jeu. **Pas encore en jeu** |
| VODKA RDNA | **Pas essayé** |
| Vue plus serrée au freinage, reflets du soleil | Ajoutés en dernier : testés hors du jeu seulement, **pas encore en jeu** |
| Caméra en troisième personne | En jeu, par un joueur, qui a vu les cheveux se détacher dans les virages, puis un à-coup au retour de la caméra. Les corrections de la 3.0.1 et de la 3.1.0 sont testées hors du jeu seulement |
| Centrage de la caméra, vue fixée à la voiture | Testés hors du jeu seulement, **pas encore en jeu** |
| Hors du jeu | Les calculs de la caméra, toutes les pages du menu, et le plugin fini dans un faux jeu qui prend des virages, freine, se met en pause et descend de voiture |

## En cas de problème

- **Le menu s'ouvre mais rien ne change en jeu.** Le mod est désactivé au départ : mets **DriveView**, la première ligne, sur **Activé**.
- **F6 ne fait rien.** Regarde `DriveView.log`. Pas de fichier : le plugin n'est pas chargé, vérifie le dossier. Si un autre outil utilise F6, change la touche dans Options du menu.
- **Le menu dit « Caméra indisponible » ou « Version du jeu non prise en charge ».** Le jeu n'est pas la version que le mod connaît. Dans ce cas, rien n'est changé.
- **La vue tourne trop ou pas assez.** Caméra de conduite > Léger ou Fort, ou Regard dans les virages pour chaque valeur.
- **Ça donne mal au cœur.** Monte Douceur et Zone morte, et coupe le mouvement de tête et la vue plus serrée au freinage.
- **Quelque chose cloche.** Mets **DriveView** sur **Désactivé**, puis ouvre une Issue avec `DriveView.log`.

## Alerte antivirus

DriveView tourne à l'intérieur du jeu, y lit le clavier et la manette pour son menu, et n'est pas signé. Un antivirus peut donc réagir. Le code est ici, les versions sont fabriquées par GitHub à partir de lui, et `SHA256SUMS.txt` permet de vérifier ton téléchargement.

**Vie privée.** Aucun accès au réseau, aucune touche enregistrée.

## Open source, pour tout le monde

DriveView est libre et gratuit. Tu peux l'utiliser, le modifier, le reprendre dans ton propre mod et le redistribuer, sans demander la permission. La seule condition est de garder le texte de la licence avec le code. Idées, corrections et retours sont les bienvenus : voir [CONTRIBUTING.md](CONTRIBUTING.md). Le fonctionnement et la compilation sont expliqués dans le [README anglais](README.md#how-it-works).

**Fait avec une IA.** Le code, les tests et cette page ont été écrits surtout par [Claude](https://claude.com/claude-code), l'IA d'Anthropic. L'idée, les choix et les essais en jeu viennent d'un joueur qui ne voyait pas dans les virages. Anthropic n'a pas participé au projet et ne le cautionne pas.

## Merci

- **LoronsoDev**, pour Auto Indicators, Immersive Lights et Radio Volume, que la page Voiture active et coupe
- **Benbass**, pour le retour qui a donné la caméra en troisième personne
- **skully172**, pour avoir trouvé les cheveux qui se détachaient dans les virages, et exactement quand, puis l'à-coup de la caméra à son retour
- **Kainey**, pour l'idée de la vue fixée à la voiture
- Les auteurs de larp-more-better, dont les notes disent quelle fonction du jeu dessine les cheveux
- **letilav0** pour [VISE](https://github.com/letilav0/VISE), et **ViceHook**
- **benzobak83** pour GTA6Wheel, **ACDevkit** pour Kerosene et **ChuangHoward902** pour first-person-native : leur travail ouvert montre comment atteindre les fonctions des véhicules et la vue du jeu
- **Tsuda Kageyu** pour [MinHook](https://github.com/TsudaKageyu/minhook)

## Ce qu'il n'y a pas dedans

Aucun fichier du jeu ni du launcher, aucune image prise chez eux. DriveView ne télécharge pas et ne débloque pas le jeu. Il est gratuit et prévu pour le solo uniquement. Ne l'utilise pas en ligne.

## Licence

[MIT](LICENSE). Contient MinHook et l'en-tête des plugins de VISE : voir [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).

Projet de fan non officiel, sans lien avec Rockstar Games, Take-Two, Sony, Microsoft ou les launchers cités.
