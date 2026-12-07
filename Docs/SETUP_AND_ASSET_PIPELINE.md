# OpenWorldDrive — Guide de compilation & pipeline d'assets (Unreal Engine 5.4+)

## 1. Architecture des modules C++

| Module | Rôle |
| --- | --- |
| `OWDCore` | GameplayTags natifs, interface `IOWDInteractable`, `UOWDContentRegistrySubsystem` (`UAssetManager`), sauvegarde (`UOWDSaveGame` / `UOWDSaveSubsystem`). |
| `OWDVehicle` | Physique Chaos (`AOWDVehiclePawn`), boîte auto/manuelle, frein à main/drift, dégâts par zone, caméras (extérieure, cockpit, capot), portes/coffre/capot, `UOWDVehicleCustomizationComponent`, `AOWDGarageStation`. |
| `OWDCharacter` | Déplacements à pied (`AOWDCharacter`), transition animée entrée/sortie véhicule, `UOWDCharacterAppearanceComponent` (`LeaderPose` + morph targets), `AOWDPlayerController` (Enhanced Input). |
| `OWDWorld` | Cycle jour/nuit & météo (`UOWDTimeAndWeatherSubsystem`), zones (`AOWDWorldZoneVolume`), bâtiments interactifs (`AOWDInteractiveBuilding`), IA trafic spline & piétons LOD (`OWDTrafficAndPedestrianAI`). |
| `OpenWorldDrive` | `AOWDGameMode`, base HUD UMG (`UOWDHUDWidget`). |

## 2. Compilation et ouverture sur votre PC

1. Installer **Unreal Engine 5.4+** (ou 5.5) et **Visual Studio 2022** (Desktop C++ + Game Dev with C++) ou **Rider / Xcode**.
2. Clic droit sur `OpenWorldDrive.uproject` → **Generate Visual Studio project files** (ou ouvrir directement dans Rider / UE5).
3. Compiler la cible `OpenWorldDriveEditor` en configuration `Development Editor`.
4. Ouvrir `OpenWorldDrive.uproject` dans l'éditeur Unreal.

## 3. Configuration initiale dans l'éditeur (Phase 1 Vertical Slice)

- **Enhanced Input** : créer les `InputMappingContext` (`IMC_OnFoot`, `IMC_Driving`, `IMC_Garage`, `IMC_CharacterCreator`, `IMC_MenuUI`) et les assigner dans un Blueprint enfant de `AOWDPlayerController` (`BP_OWDPlayerController`).
- **Personnage** : créer `BP_OWDCharacter` (enfant de `AOWDCharacter`), assigner votre squelette (UE5 Mannequin ou **MetaHuman**), les `InputAction` et les montages d'entrée/sortie de véhicule.
- **Véhicules** : créer `BP_SportsCar` (enfant de `AOWDVehiclePawn`), configurer le `SkeletalMesh` (avec sockets `Seat_Driver`, `Entry_Driver`, `Camera_Cockpit`, `Camera_Hood`, `Socket_Spoiler`, `Socket_FrontBumper`, etc.) et les roues Chaos.
- **Environnement dynamique** : créer `MPC_WorldEnvironment` (paramètres scalaires : `RoadWetness`, `WindIntensity`, `FogDensity`, `TimeOfDayHours`) et le passer à `UOWDTimeAndWeatherSubsystem::SetEnvironmentMPC`.

## 4. Ajout modulaire de nouveaux contenus (sans toucher au C++)

Le projet utilise `UAssetManager` (configuré dans `Config/DefaultEngine.ini`) :

- **Nouvelle voiture / moto** : importer le modèle 3D (FBX ou glTF via Interchange), créer un `DataAsset` de classe `OWDVehicleDefinitionDataAsset` dans `Content/DataAssets/Vehicles/`.
- **Nouvelle pièce auto (pare-chocs, aileron, jantes, moteur, turbo...)** : créer un `OWDVehiclePartDataAsset` dans `Content/DataAssets/VehicleParts/` avec le `SlotTag` (`Vehicle.Part.*` ou `Vehicle.Perf.*`).
- **Nouveau vêtement / coiffure / accessoire** : créer un `OWDCharacterItemDataAsset` dans `Content/DataAssets/CharacterItems/` avec le `SlotTag` (`Character.Slot.*`).
- **Packs d'extension** : compatibles avec les plugins **Game Features** UE5 pour ajouter du contenu dynamiquement.
