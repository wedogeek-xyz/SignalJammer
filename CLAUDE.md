# SignalJammer — contexte pour reprendre le travail

Mod **Arma Reforger** (Enfusion / Enforce Script), projet Workbench, jeu **1.9**.
Brouilleurs radio / GPS / satellite : composant à ajouter à un prefab, objets posables en Game Master, attribut GM
pour transformer n'importe quel objet en brouilleur. Effets sur la voix radio (portée réduite, parasites).
Dépendances : SignalCore (`6B04B12CC0835C1B`), ArmaReforger (`58D0FB3206B6F859`). GUID du projet : `6B04B155C8759562`.
Version actuelle : **aucune (v0.1.0 en cours, 1re étape à tester)**. Suite : voir `ROADMAP.md`.
Conception : `../SignalCore/docs/CONCEPTION.md`.

Préfixe des classes et dossiers : **`JAM_`** (`scripts/Game/JAM/`, `prefabs/JAM/`, `UI/layouts/JAM/`).

## Façon de travailler
Voir les préférences globales (`~/.claude/CLAUDE.md`) et le skill **reforger-modding** (pièges, fiches, outils).
Spécifique à ce mod :
- L'API (types de signaux, registre, calcul d'intensité) est dans **SignalCore** : ici on ne fait qu'enregistrer
  des sources et appliquer les effets RADIO.
- Tester en multijoueur (hébergement local) : la portée radio est modifiée par le serveur, les parasites chez le client.

## Principe de conception
- Un brouilleur gêne **tout le monde** (pas de camp). Contre-jeu : action Allumer / Éteindre, destruction.
- **Pas d'indicateur** à l'écran : le joueur devine le brouillage aux effets.
- Attribut GM sur un objet quelconque : entité invisible `JAM_AttachedJammer` **sans hiérarchie** ; le serveur suit
  la cible et réplique sa position (on ne peut pas ajouter un composant à une entité existante ; une entité enfant
  d'un véhicule « streamé » poserait problème chez les clients loin).

## Fichiers
| Fichier | Rôle |
|---|---|
| `scripts/Game/JAM/JAM_JammerComponent.c` | `JAM_JammerSource` (source SignalCore éteinte si l'objet est détruit) + `JAM_JammerComponent` : attributs, état répliqué (`RplProp`), setters serveur |
| `scripts/Game/JAM/JAM_ToggleJammerAction.c` | Action Allumer / Éteindre (serveur seulement, pas de rediffusion) |
| `scripts/Game/JAM/JAM_DebugDisplay.c` | Fenêtre de debug (widgets créés par script, pas DbgUI) : intensité par type, radios ; journal client `[JAM] Debug (client)` |
| `scripts/Game/JAM/Radio/JAM_RadioJammingServer.c` | Serveur : portée d'émission des radios d'inventaire × (1 − intensité), portée d'origine mémorisée et rendue |
| `scripts/Game/JAM/Radio/JAM_RadioRegistry.c` | `modded SCR_RadioComponent` : registre des radios d'inventaire (portatives, sacs radio) |
| `scripts/Game/JAM/Radio/JAM_RadioJammingClient.c` | Joueur : parasites à l'émission (modded `SCR_VONController.ActivateVON` + tick) et à la réception (modded `SCR_VoNComponent.OnReceive`), coupure des récepteurs ≥ 90 % |
| `Sounds/JAM/JAM_Radio.acp` + `Samples/JAM_Static_0X.wav` | Projet son des parasites : `SOUND_JAM_STATIC_LOW / MEDIUM / HIGH`, sortie UI (2D). Écrit à la main, `.wav` générés par `_dev/tools/genstatic.js` |
| `_dev/tools/thumbs.ps1`, `_dev/tools/genstatic.js` | Générateurs des vignettes GM et des grésillements |
| `prefabs/JAM/JAM_AttachedJammer.et` | (GUID `661CF81525ADC638`) Brouilleur invisible créé par l'attribut GM « Brouilleur attaché » (suit sa cible) |
| `prefabs/JAM/JAM_JammerBox.et` | Boîte de brouillage (GUID `5382B491589ED636`, hérite de `RadioStation_ANGRC160_01.et`, destructible) |
| `prefabs/JAM/JAM_JammerMast.et` | (GUID `D0BF85650B427268`) Mât de brouillage : hérite de la boîte, + antenne RC-292 enfant (visuel seul), rayons 500 / 2000 m |
| `Configs/Editors/PlaceableEntities/JAM_PlaceableEntities.conf` | Registre GM (GUID `0D3E4B56416C5E7C`) |
| `scripts/Game/JAM/Editor/JAM_EditorAttributes.c` | Attributs GM : allumé, rayons (complet / total), une case par type de signal |
| `Configs/Editors/AttributeLists/JAM_AttributeList.conf` | Liste des attributs GM |
| `Configs/Editors/AttributeCategories/JAM_Category_Jammer.conf` | Onglet GM « Brouilleur » |
| `prefabs/Editor/Modes/EditorModeEdit.et` | Surcharge vanilla (GUID `59EF8ECAE1DCD417`) : branche le registre GM |

## Savoir-faire propre à ce mod
- **`RadioManagerEntity.GetTransceiversInRange` fait planter le Workbench** (Access violation, 1.9.0.42 ; aucun script vanilla ne l'appelle). Registre maison des `SCR_RadioComponent` à la place.
- Ne pas hériter des antennes vanilla (`Antenna_Base.et`) : elles portent une vraie radio (`ScriptedRadioComponent`) et un service d'antenne Conflict. Le mât réutilise seulement le modèle `.xob`.
- Les props destructibles vanilla (`DestructibleMultiPhase_Props_Base.et`) ont `RplComponent` **et** `SCR_DestructionMultiPhaseComponent` en `Enabled 0` (via leurs `.ct`). Un prefab qui en hérite doit les réactiver (`Enabled 1`), sinon : « Editable entity … is missing RplComponent », actions ignorées (« non-replicated entity »), objet indestructible.
