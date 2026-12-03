# SignalJammer

![SignalJammer](Workshop/cover.png)

**FR** — Brouilleurs radio / GPS / satellite posables en Game Master pour **Arma Reforger** : la voix radio porte moins
loin, grésille puis se coupe près du brouilleur. Détruisez-le ou éteignez-le.

**EN** — Radio / GPS / satellite jammers placeable as Game Master in **Arma Reforger**: radio voice range drops,
crackles, then cuts out near the jammer. Destroy it or switch it off.

Version **0.1.4** · Nécessite / requires [SignalCore](https://github.com/wedogeek-xyz/SignalCore) **0.3.0+** ·
[Changelog](CHANGELOG.md) · [Roadmap](ROADMAP.md)

---

## Français

### Game Master
- **Boîte de brouillage** : 100 % jusqu'à 200 m, puis de moins en moins jusqu'à 800 m.
- **Mât de brouillage** : 500 / 2 000 m.
- **Brouilleur attaché** : à cocher sur n'importe quel véhicule ou objet posé ; il le suit et disparaît avec lui.
- Onglet **Brouilleur** des attributs : allumé, rayon complet, rayon total, signaux brouillés (radio, GPS, satellite).

### Joueurs dans la zone
- La **portée de la radio** baisse avec le brouillage.
- **Grésillements** à l'émission et à la réception, plus forts près du brouilleur.
- À partir de 90 %, **plus rien ne passe**.
- Aucun indicateur à l'écran : à vous de trouver la source.
- **Contre-jeu** : action **Allumer / Éteindre le brouilleur**, ou détruire l'objet.

### GPS et satellite
Brouillés pour les mods qui utilisent SignalCore (ex. [ArtySupport](https://github.com/wedogeek-xyz/ArtySupport) 0.7.2).

### Fenêtre de debug
Affiche le brouillage à la position du joueur et la ligne **Satellite** (traits qui passent sur 9, dont sous feuillage,
visibilité, qualité). Dessin 3D du calcul : boule jaune = satellite, traits verts = passent, orange = sous un feuillage,
rouges = coupés (boule rouge sur l'obstacle).

### Installation
- Joueurs et serveurs : abonnement sur le **Workshop** (SignalJammer, qui ajoute SignalCore).
- Développement : cloner ce dépôt et [SignalCore](https://github.com/wedogeek-xyz/SignalCore) dans
  `Documents/My Games/ArmaReforgerWorkbench/addons/`, puis ouvrir `addon.gproj` dans le Workbench.

---

## English

### Game Master
- **Jamming box**: 100 % up to 200 m, then decreasing up to 800 m.
- **Jamming mast**: 500 / 2,000 m.
- **Attached jammer**: tick it on any placed vehicle or object; it follows it and is removed with it.
- **Jammer** attribute tab: on, full radius, total radius, jammed signals (radio, GPS, satellite).

### Players inside the area
- **Radio range** drops with jamming.
- **Static noise** when talking and receiving, louder near the jammer.
- From 90 %, **nothing gets through**.
- No on-screen indicator: find the source yourself.
- **Counterplay**: **Turn the jammer on / off** action, or destroy the object.

### GPS and satellite
Jammed for mods using SignalCore (e.g. [ArtySupport](https://github.com/wedogeek-xyz/ArtySupport) 0.7.2).

### Debug window
Shows jamming at the player's position and a **Satellite** line (clear rays out of 9, under foliage, visibility, quality).
3D drawing: yellow ball = satellite, green rays = clear, orange = under foliage, red = blocked.

### Install
- Players and servers: subscribe on the **Workshop** (SignalJammer, which pulls SignalCore).
- Development: clone this repository and [SignalCore](https://github.com/wedogeek-xyz/SignalCore) into
  `Documents/My Games/ArmaReforgerWorkbench/addons/`, then open `addon.gproj` in Workbench.
