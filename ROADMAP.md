# Roadmap — SignalJammer

Légende : `[x]` codé · « à tester » tant que ce n'est pas validé en jeu · une version = un tag git.
Conception : `../SignalCore/docs/CONCEPTION.md` (décisions du 2026-12-02). Dépend de **SignalCore**.

## v0.1.0 — Brouilleurs radio / GPS / satellite (demandes du 2026-12-02)

> Statut : 1re étape codée et **testée OK le 2026-12-02** en solo dans le Workbench (pose GM, debug, intensité dégressive, Allumer / Éteindre, destruction). Multijoueur à tester. Attributs GM testés OK. Brouilleur attaché testé OK. Mât testé OK. Images GM testées OK. Version 0.1.0 (tag) pour tester sur le serveur : effets radio à valider à deux joueurs.

### A. Composant brouilleur
- [x] `JAM_JammerComponent` à ajouter sur n'importe quel prefab : rayon plein (déf. 200 m), rayon total (déf. 800 m),
      types brouillés (déf. tous), allumé au départ.
- [x] État répliqué (actif, rayons, types) ; objet visible de tous les clients (`Streamable Disabled`).
- [x] Gêne **tout le monde**, sans distinction de camp.

### B. Contre-jeu
- [x] Action **Allumer / Éteindre** sur l'objet (tout joueur proche).
- [x] Objet **détruit** → brouillage arrêté.
- [x] **Pas d'indicateur** à l'écran : le joueur le devine aux effets.

### C. Objets prêts en Game Master
- [x] **Boîte de brouillage** `prefabs/JAM/JAM_JammerBox.et` (modèle radio AN/GRC-160, destructible), posable en GM.
- [x] **Mât de brouillage** `prefabs/JAM/JAM_JammerMast.et` : hérite de la boîte (action, destruction) + antenne RC-292 visuelle à côté ; 500 / 2000 m. **Testé OK le 2026-12-02.**
- [x] Images GM des deux objets (`UI/Textures/JAM/*_Preview.edds`, générées par `_dev/tools/thumbs.ps1`). Testé OK le 2026-12-02.
- [x] Attributs GM (onglet « Brouilleur ») : allumé, rayon complet (0–5000 m), rayon total (50–10000 m), cases Radio / GPS / Satellite. **Testé OK le 2026-12-02.**
      Les types déclarés par d'autres mods n'ont pas de case automatique : en ajouter une par type dans `JAM_AttributeList.conf` (`m_sSignalType`).

### D. Attribut GM « Brouilleur » sur n'importe quel objet
- [x] Attribut GM « Brouilleur attaché » sur un objet déjà posé (véhicule, bâtiment, objet) : entité invisible `JAM_AttachedJammer`
      qui suit l'objet (position répliquée par le serveur) et disparaît s'il est supprimé ou détruit. **Testé OK le 2026-12-02** (solo).
- [x] Réglages identiques aux objets prêts (rayons, types, allumé) : visibles après réouverture de la fenêtre d'attributs.

### E. Effets sur la radio (voix)
- [x] Serveur : **portée d'émission réduite** des radios dans la zone (`SetRange`), portée d'origine rendue en sortie de zone
      ou à l'arrêt du brouilleur ; radios du GM exclues.
- [x] Client : **parasites** en continu à l'émission (touche radio enfoncée) et à la réception radio, 3 niveaux de volume (faible < 40 %, moyen < 70 %, fort). Grésillements générés (`_dev/tools/genstatic.js`) joués par le projet son `Sounds/JAM/JAM_Radio.acp`. Émission testée OK seul le 2026-12-02 ; réception à tester à deux.
- [x] Client : récepteurs **coupés** au-delà de 90 % d'intensité, état rendu ensuite.
- [x] Debug : portée, fréquence et coupure des radios du joueur dans la fenêtre DbgUI.
> E codé le 2026-12-02 ; plantage au 1er test (`GetTransceiversInRange`) → remplacé par un registre des radios d'inventaire (les radios fixes / de véhicule ne sont pas encore concernées). Testé seul le 2026-12-02 : plus de plantage, portée réduite selon l'intensité puis rendue, coupure à 90 % et plus. **Reste à tester** à deux joueurs (voix, parasites).

### Outil de test
- [x] Attribut GM « Fenêtre de debug » (par brouilleur, répliqué), décoché par défaut dans les prefabs. Testé OK le 2026-12-02.
- [x] Fenêtre de debug (DbgUI, remplacée en 0.1.1) : intensité de chaque type à la position du joueur, nombre de sources (attribut « Debug » du composant, décoché par défaut).

### F. Vérifications préalables (avant de coder E et D)
- [ ] `SetRange` agit sur la voix VoN ? `SetMuteState` côté client ? Son de parasites : fait (grésillements maison).
- [ ] Brouilleur attaché à un véhicule qui roule : position suivie chez un client (multijoueur).

## v0.1.1 — Retours du test sur serveur dédié (2026-12-02)

> Test serveur dédié du 2026-12-02 : portée réduite, parasites et coupure radio OK ; satellite ArtySupport refusé OK.
> Fenêtre de debug invisible ; GPS de la tablette ArtySupport (page Outils) non brouillé.
> **Version 0.1.1 (tag) le 2026-12-03**, testée dans le Workbench ; à revalider sur le serveur dédié.

- [x] Fenêtre de debug refaite en **widgets créés par script** : DbgUI ne s'affiche pas dans la version publique du jeu. Testé OK dans le Workbench le 2026-12-03 ; à revoir sur le serveur.
- [x] Journal client `[JAM] Debug (client) : RADIO x GPS y SATELLITE z` à chaque changement d'intensité (diagnostic GPS). Testé OK le 2026-12-03.
- [x] Debug GPS : position réelle et **position GPS brouillée exacte** (calculée par SignalCore 0.2.0, la même que la tablette ArtySupport), au format de la tablette, avec l'écart. **Testé OK le 2026-12-03** (Workbench, fenêtre de debug visible). Nécessite SignalCore 0.2.0.
- [x] GPS de la tablette « non brouillé » sur serveur : il l'était (décalage discret de ~127 m à 42 %), sans indicateur. Calcul déplacé dans SignalCore 0.2.0 (ArtySupport 0.7.1) : tablette et fenêtre de debug affichent la même position (testé OK le 2026-12-03).

## v0.1.3 — Satellite selon l'environnement (2026-12-03)

> **Version 0.1.3 (tag) le 2026-12-03**, testée dans le Workbench. Nécessite SignalCore 0.3.0.
> Numéro 0.1.2 sauté : déjà utilisé sur le Workshop par une publication ratée.

- [x] Fenêtre de debug : ligne « Satellite : x/9 traits (y % visible), qualité z % » (SignalCore 0.3.0). Testé OK le 2026-12-03.
- [x] Dessin 3D (demande du 2026-12-03) : boule jaune = satellite, traits verts = passent, rouges = coupés (boule rouge
      sur l'obstacle, gris ensuite), visibles à travers les murs. Testé OK le 2026-12-03 (Workbench) ;
      à vérifier sur serveur (les formes de debug s'affichent-elles dans la version publique ?).
- [x] Traits **orange** = passent sous un feuillage ; ligne « dont n sous feuillage ». Testé OK le 2026-12-03.

## v0.1.4 — Republication (2026-12-03)

> Même code que 0.1.3, republié sur le Workshop après SignalCore 0.3.1 : le serveur dédié refusait SignalJammer
> (« Addon has dependencies which are not supported on any platform ») et proposait la 0.1.1. **Version 0.1.4 (tag).**
> Serveur dédié : démarre avec SignalJammer 0.1.4 (testé OK le 2026-12-03, après un délai de traitement du Workshop).

## Plus tard (non prioritaire)
- [ ] **Brouilleur portable** (sac, action allumer/éteindre).
- [ ] **Goniométrie** : trouver la direction d'un brouilleur.
- [ ] Indicateur de brouillage optionnel (réglage serveur).
- [ ] Option « épargner le camp X » (scénarios arcade).
- [ ] Déplacer les **effets radio** (portée, grésillements, coupure, sons) vers **SignalCore** si un autre mod de brouilleurs
      apparaît : aujourd'hui seules les sources de SignalJammer brouillent la radio du jeu. Décision du 2026-12-03 : garder dans SignalJammer.
