# Changelog — SignalJammer

## 0.1.4 — 2026-12-03 « Republication »

Dépend de / requires **SignalCore 0.3.0** ou plus / or later.

Aucun changement de code / no code change : même contenu que 0.1.3, republié sur le Workshop pour tester le
serveur dédié (« Addon has dependencies which are not supported on any platform »). Same content as 0.1.3,
republished to test the dedicated server.

## 0.1.3 — 2026-12-03 « Satellite dans la fenêtre de debug »

Dépend de / requires **SignalCore 0.3.0**. (0.1.2 : numéro déjà pris sur le Workshop / number already used on the Workshop.)

### Ajouté (FR)
- Fenêtre de debug : ligne **Satellite** (traits qui passent sur 9, dont sous feuillage, visibilité, qualité finale).
- **Dessin 3D** du calcul : boule jaune = satellite, traits verts = passent, orange = passent sous un feuillage,
  rouges = coupés (boule rouge sur l'obstacle). Visibles à travers les murs.

### Added (EN)
- Debug window: **Satellite** line (rays getting through out of 9, how many under foliage, visibility, final quality).
- **3D drawing** of the calculation: yellow ball = satellite, green rays = clear, orange = clear under foliage,
  red = blocked (red ball on the obstacle). Visible through walls.

### Limites connues / Known limitations
- Le dessin 3D utilise les formes de debug du moteur : à vérifier sur un serveur dédié.
  The 3D drawing uses engine debug shapes: to be checked on a dedicated server.

## 0.1.1 — 2026-12-03 « Fenêtre de debug en jeu »

Dépend de / requires **SignalCore 0.2.0**.

### Corrigé (FR)
- **Fenêtre de debug invisible sur serveur** (DbgUI ne s'affiche que dans le Workbench) : refaite avec des widgets
  créés par script, visible en jeu. Toujours activée par l'attribut GM « Fenêtre de debug ».

### Ajouté (FR)
- Fenêtre de debug : **position réelle** et **position GPS brouillée** (calculée par SignalCore, la même que dans
  les autres mods, ex. tablette ArtySupport) avec l'écart en mètres.
- Journal du client : ligne `[JAM] Debug (client) : RADIO x GPS y SATELLITE z` à chaque changement d'intensité.

### Fixed (EN)
- **Debug window invisible on servers** (DbgUI only shows in Workbench): rebuilt with script-created widgets,
  visible in game. Still toggled by the "Debug window" GM attribute.

### Added (EN)
- Debug window: **real position** and **jammed GPS position** (computed by SignalCore, the same as in other mods,
  e.g. the ArtySupport tablet) with the offset in metres.
- Client log: `[JAM] Debug (client) : RADIO x GPS y SATELLITE z` line whenever an intensity changes.

## 0.1.0 — 2026-12-02 (première version / first release)

Dépend de / requires **SignalCore 0.1.0**.

### Ajouté (FR)
- Composant brouilleur (`JAM_JammerComponent`) à ajouter sur n'importe quel prefab : rayon de brouillage complet,
  rayon total, signaux brouillés (radio, GPS, satellite, types d'autres mods), allumé au départ. Gêne tous les camps.
- Objets posables en Game Master, avec vignettes : **Boîte de brouillage** (200 / 800 m) et **Mât de brouillage** (500 / 2000 m).
- Contre-jeu : action **Allumer / Éteindre le brouilleur** sur l'objet ; brouillage arrêté si l'objet est détruit.
- Attributs Game Master (onglet « Brouilleur ») : allumé, rayons, signaux brouillés, fenêtre de debug.
- Attribut « **Brouilleur attaché** » : transforme n'importe quel véhicule ou objet posé en brouilleur, qui le suit
  et disparaît avec lui.
- Voix radio dans la zone :
  - portée d'émission des radios portatives et sacs radio réduite selon l'intensité, puis rendue en sortie de zone ;
  - récepteurs coupés à partir de 90 % de brouillage ;
  - grésillements à l'émission (touche radio) et à la réception, 3 niveaux de volume selon l'intensité.
- Fenêtre de debug (outil de test) : intensité de chaque signal à la position du joueur, portée de ses radios.

### Added (EN)
- Jammer component (`JAM_JammerComponent`) for any prefab: full-jamming radius, total radius, jammed signals
  (radio, GPS, satellite, types from other mods), on at start. Affects every faction.
- Game Master placeable objects, with thumbnails: **Jamming box** (200 / 800 m) and **Jamming mast** (500 / 2000 m).
- Counterplay: **Turn the jammer on / off** action on the object; jamming stops when the object is destroyed.
- Game Master attributes ("Jammer" tab): on, radii, jammed signals, debug window.
- "**Attached jammer**" attribute: turns any placed vehicle or object into a jammer that follows it and is removed with it.
- Radio voice inside the area:
  - transmit range of handheld and backpack radios reduced with intensity, restored when leaving the area;
  - receivers muted from 90 % jamming;
  - static noise when transmitting (radio key) and receiving, 3 volume levels depending on intensity.
- Debug window (test tool): intensity of each signal at the player's position, range of their radios.

### Limites connues / Known limitations
- Testé en solo dans le Workbench ; effets radio à valider à deux joueurs et sur serveur dédié.
  Tested solo in Workbench; radio effects to be validated with two players and on a dedicated server.
- Radios fixes et radios de véhicule non concernées par la réduction de portée.
  Fixed and vehicle radios are not affected by the range reduction.
- La fenêtre de debug (DbgUI) ne s'affiche en principe que dans le Workbench / la version diag du jeu.
  The debug window (DbgUI) normally only shows in Workbench / the game's diag build.
- Le GPS et le satellite sont brouillés dans l'API, mais seuls les mods qui lisent SignalCore en tiennent compte.
  GPS and satellite are jammed in the API, but only mods reading SignalCore react to it.
