#include "OWDCharacterAppearanceComponent.h"
#include "OWDCharacterModule.h"
#include "OWDContentRegistrySubsystem.h"
#include "OWDGameplayTags.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/GameInstance.h"

UOWDCharacterAppearanceComponent::UOWDCharacterAppearanceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UOWDCharacterAppearanceComponent::BeginPlay()
{
	Super::BeginPlay();
}

USkeletalMeshComponent* UOWDCharacterAppearanceComponent::GetBaseCharacterMesh() const
{
	if (const ACharacter* OwnerChar = Cast<ACharacter>(GetOwner()))
	{
		return OwnerChar->GetMesh();
	}
	return nullptr;
}

void UOWDCharacterAppearanceComponent::ApplyAppearanceData(const FOWDCharacterAppearanceSaveData& Data)
{
	CurrentData = Data;

	if (USkeletalMeshComponent* BaseMesh = GetBaseCharacterMesh())
	{
		for (const TPair<FName, float>& Morph : CurrentData.MorphTargets)
		{
			BaseMesh->SetMorphTarget(Morph.Key, FMath::Clamp(Morph.Value, -1.0f, 1.0f));
		}
	}

	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UOWDContentRegistrySubsystem* Registry = GI->GetSubsystem<UOWDContentRegistrySubsystem>())
		{
			for (const TPair<FGameplayTag, FPrimaryAssetId>& Entry : CurrentData.EquippedItems)
			{
				if (UOWDCharacterItemDataAsset* Item = Cast<UOWDCharacterItemDataAsset>(Registry->LoadAssetSync(Entry.Value)))
				{
					EquipItem(Item);
				}
			}
		}
	}

	RefreshColors();
	OnAppearanceChanged.Broadcast();
}

void UOWDCharacterAppearanceComponent::SetMorphTargetValue(FName MorphName, float Value)
{
	const float Clamped = FMath::Clamp(Value, -1.0f, 1.0f);
	CurrentData.MorphTargets.Add(MorphName, Clamped);

	if (USkeletalMeshComponent* BaseMesh = GetBaseCharacterMesh())
	{
		BaseMesh->SetMorphTarget(MorphName, Clamped);
	}
	for (const TPair<FGameplayTag, TObjectPtr<USkeletalMeshComponent>>& Pair : EquippedSkeletalMeshes)
	{
		if (Pair.Value)
		{
			Pair.Value->SetMorphTarget(MorphName, Clamped);
		}
	}

	OnAppearanceChanged.Broadcast();
}

void UOWDCharacterAppearanceComponent::SetSkinTone(FLinearColor Color)
{
	CurrentData.SkinTone = Color;
	RefreshColors();
	OnAppearanceChanged.Broadcast();
}

void UOWDCharacterAppearanceComponent::SetHairColor(FLinearColor Color)
{
	CurrentData.HairColor = Color;
	RefreshColors();
	OnAppearanceChanged.Broadcast();
}

void UOWDCharacterAppearanceComponent::SetEyeColor(FLinearColor Color)
{
	CurrentData.EyeColor = Color;
	RefreshColors();
	OnAppearanceChanged.Broadcast();
}

bool UOWDCharacterAppearanceComponent::EquipItem(UOWDCharacterItemDataAsset* ItemAsset)
{
	if (!ItemAsset || !ItemAsset->SlotTag.IsValid())
	{
		return false;
	}

	USkeletalMeshComponent* BaseMesh = GetBaseCharacterMesh();
	AActor* Owner = GetOwner();
	if (!BaseMesh || !Owner)
	{
		return false;
	}

	// Remove incompatible slots (e.g. full helmet removes hat)
	for (const FGameplayTag& IncompatibleTag : ItemAsset->IncompatibleSlotTags)
	{
		UnequipSlot(IncompatibleTag);
	}

	UnequipSlot(ItemAsset->SlotTag);
	CurrentData.EquippedItems.Add(ItemAsset->SlotTag, ItemAsset->GetPrimaryAssetId());

	if (!ItemAsset->SkeletalMeshAsset.IsNull())
	{
		if (USkeletalMesh* SkelMesh = ItemAsset->SkeletalMeshAsset.LoadSynchronous())
		{
			USkeletalMeshComponent* Comp = NewObject<USkeletalMeshComponent>(Owner);
			Comp->SetSkeletalMesh(SkelMesh);
			Comp->SetupAttachment(BaseMesh);
			Comp->SetLeaderPoseComponent(BaseMesh);
			Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);

			if (!ItemAsset->OptionalMaterialOverride.IsNull())
			{
				if (UMaterialInterface* Mat = ItemAsset->OptionalMaterialOverride.LoadSynchronous())
				{
					Comp->SetMaterial(0, Mat);
				}
			}

			for (const TPair<FName, float>& Morph : CurrentData.MorphTargets)
			{
				Comp->SetMorphTarget(Morph.Key, Morph.Value);
			}

			Comp->RegisterComponent();
			EquippedSkeletalMeshes.Add(ItemAsset->SlotTag, Comp);
		}
	}
	else if (!ItemAsset->StaticMeshAsset.IsNull())
	{
		if (UStaticMesh* StaticMesh = ItemAsset->StaticMeshAsset.LoadSynchronous())
		{
			UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(Owner);
			Comp->SetStaticMesh(StaticMesh);
			Comp->SetupAttachment(BaseMesh, ItemAsset->AttachSocketName);
			Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);

			if (!ItemAsset->OptionalMaterialOverride.IsNull())
			{
				if (UMaterialInterface* Mat = ItemAsset->OptionalMaterialOverride.LoadSynchronous())
				{
					Comp->SetMaterial(0, Mat);
				}
			}

			Comp->RegisterComponent();
			EquippedStaticMeshes.Add(ItemAsset->SlotTag, Comp);
		}
	}

	RefreshColors();
	OnAppearanceChanged.Broadcast();
	return true;
}

void UOWDCharacterAppearanceComponent::UnequipSlot(FGameplayTag SlotTag)
{
	if (TObjectPtr<USkeletalMeshComponent>* SkelComp = EquippedSkeletalMeshes.Find(SlotTag))
	{
		if (*SkelComp)
		{
			(*SkelComp)->DestroyComponent();
		}
		EquippedSkeletalMeshes.Remove(SlotTag);
	}

	if (TObjectPtr<UStaticMeshComponent>* StaticComp = EquippedStaticMeshes.Find(SlotTag))
	{
		if (*StaticComp)
		{
			(*StaticComp)->DestroyComponent();
		}
		EquippedStaticMeshes.Remove(SlotTag);
	}

	CurrentData.EquippedItems.Remove(SlotTag);
	OnAppearanceChanged.Broadcast();
}

void UOWDCharacterAppearanceComponent::RefreshColors()
{
	if (USkeletalMeshComponent* BaseMesh = GetBaseCharacterMesh())
	{
		if (BaseMesh->GetNumMaterials() > 0)
		{
			if (UMaterialInstanceDynamic* SkinMID = BaseMesh->CreateDynamicMaterialInstance(0))
			{
				SkinMID->SetVectorParameterValue(TEXT("SkinTone"), CurrentData.SkinTone);
				SkinMID->SetVectorParameterValue(TEXT("EyeColor"), CurrentData.EyeColor);
			}
		}
	}

	if (TObjectPtr<USkeletalMeshComponent>* HairComp = EquippedSkeletalMeshes.Find(OWDGameplayTags::Character_Slot_Hair))
	{
		if (*HairComp && (*HairComp)->GetNumMaterials() > 0)
		{
			if (UMaterialInstanceDynamic* HairMID = (*HairComp)->CreateDynamicMaterialInstance(0))
			{
				HairMID->SetVectorParameterValue(TEXT("HairColor"), CurrentData.HairColor);
			}
		}
	}
}
