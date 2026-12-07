#include "OWDContentRegistrySubsystem.h"
#include "OWDCoreModule.h"
#include "Engine/AssetManager.h"

const FPrimaryAssetType UOWDContentRegistrySubsystem::Type_VehicleDefinition(TEXT("VehicleDefinition"));
const FPrimaryAssetType UOWDContentRegistrySubsystem::Type_VehiclePart(TEXT("VehiclePart"));
const FPrimaryAssetType UOWDContentRegistrySubsystem::Type_CharacterItem(TEXT("CharacterItem"));

void UOWDContentRegistrySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	RefreshRegistry();
}

void UOWDContentRegistrySubsystem::RefreshRegistry()
{
	CachedAssetIds.Reset();

	UAssetManager& AssetManager = UAssetManager::Get();
	const TArray<FPrimaryAssetType> ManagedTypes = {
		Type_VehicleDefinition,
		Type_VehiclePart,
		Type_CharacterItem
	};

	for (const FPrimaryAssetType& Type : ManagedTypes)
	{
		TArray<FPrimaryAssetId> FoundIds;
		AssetManager.GetPrimaryAssetIdList(Type, FoundIds);
		CachedAssetIds.Add(Type, FoundIds);

		UE_LOG(LogOWDCore, Log, TEXT("ContentRegistry: discovered %d assets of type %s"),
			FoundIds.Num(), *Type.ToString());
	}
}

TArray<FPrimaryAssetId> UOWDContentRegistrySubsystem::GetAssetIdsByType(FPrimaryAssetType AssetType) const
{
	if (const TArray<FPrimaryAssetId>* Found = CachedAssetIds.Find(AssetType))
	{
		return *Found;
	}
	return {};
}

void UOWDContentRegistrySubsystem::LoadAssetsOfTypeAsync(FPrimaryAssetType AssetType, const FOWDOnContentAssetsLoaded& OnComplete)
{
	const TArray<FPrimaryAssetId> Ids = GetAssetIdsByType(AssetType);
	if (Ids.IsEmpty())
	{
		TArray<UObject*> Empty;
		OnComplete.Broadcast(Empty);
		return;
	}

	UAssetManager& AssetManager = UAssetManager::Get();
	AssetManager.LoadPrimaryAssets(
		Ids,
		TArray<FName>(),
		FStreamableDelegate::CreateLambda([Ids, OnComplete]()
		{
			UAssetManager& AM = UAssetManager::Get();
			TArray<UObject*> Loaded;
			Loaded.Reserve(Ids.Num());
			for (const FPrimaryAssetId& Id : Ids)
			{
				if (UObject* Obj = AM.GetPrimaryAssetObject(Id))
				{
					Loaded.Add(Obj);
				}
			}
			OnComplete.Broadcast(Loaded);
		})
	);
}

UObject* UOWDContentRegistrySubsystem::LoadAssetSync(const FPrimaryAssetId& AssetId) const
{
	if (!AssetId.IsValid())
	{
		return nullptr;
	}

	UAssetManager& AssetManager = UAssetManager::Get();
	if (UObject* Existing = AssetManager.GetPrimaryAssetObject(AssetId))
	{
		return Existing;
	}

	const FSoftObjectPath Path = AssetManager.GetPrimaryAssetPath(AssetId);
	return Path.IsValid() ? Path.TryLoad() : nullptr;
}
